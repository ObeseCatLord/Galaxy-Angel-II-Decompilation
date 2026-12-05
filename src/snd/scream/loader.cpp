// loader.c (and the parts of 989snd.c, playsnd.c, sndhand.c and init.c it needs) of SCREAM: bank loading from EE memory, the transfer of
// the samples to sound RAM, linking and unloading of banks. Translated from SCREAM_D (-O0, names and types); each function names its
// debug address and the release offset of its counterpart (the release module is what the game runs and the oracle). Statement-for-
// statement where the host allows it; what the host changes is stated in place and in docs/DIVERGENCES.md.
//
// Host changes common to all functions: no interrupt suspend/resume, no thread waits (single-threaded and synchronous: the sound-RAM
// transfer is finished when libsd's VoiceTrans returns, and it has called snd_TransCallback by then), semaphores are counters, EE reads
// copy straight from guest memory (the original pulls 16-byte aligned blocks with SIF DMA into a bounce buffer).
#include "ga2/snd/scream_driver.h"

#include <cstring>
#include <stdexcept>

namespace ga2::snd::scream
{
    namespace
    {
        // The 32-byte file header snd_ReadBank reads (FileAttributes with three entries; scream_types.h declares one).
        struct FileHeader
        {
            uint32_t type, numChunks;
            LocAndSize where[3];
        };
        static_assert(sizeof(FileHeader) == 32);
        constexpr uint32_t kSBlk = 0x6b6c4253u;   // 'SBlk'

        // SFXBlock.Flags bits [code]
        constexpr uint32_t kFlagRelocated = 0x1;       // FirstSound / FirstGrain hold addresses
        constexpr uint32_t kFlagXrefsResolved = 0x2;   // set by snd_ResolveBankXREFS
        constexpr uint32_t kFlagDynamicSram = 0x4;     // sound RAM is allocated at load time (otherwise the bank has a fixed place)
        constexpr uint32_t kFlagNames = 0x100;         // BlockNames present
        constexpr uint32_t kFlagUserData = 0x200;      // SFXUD present
        constexpr uint32_t kGrainTypeTone = 1;
    }

    Driver::Driver(IopArena &arena, EeMemory &ee, SdApi &sd, Options options)
        : m_arena(arena), m_ee(ee), m_sd(sd), m_options(std::move(options))
    {
        initModuleData();
        ensureEngineData();
        // snd_SFXOwnerProc (task A3b): the callback every block sound's voice carries; registered first, so its slot is 1
        m_sfxOwnerProc = registerOwnerProc([this](int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t) { sfxOwnerProc(voice, owner.addr); });
    }

    // snd_ShowError [SCREAM_D 0x2c04, release 0x1844]: the original prints one line (or calls gErrorDisplayFunc).
    void Driver::showError(int32_t cause, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
    {
        const ErrorRecord record{cause, a1, a2, a3, a4};
        m_errors.push_back(record);
        if (m_options.errorSink) m_options.errorSink(record);
    }

    // snd_InitLoader [SCREAM_D 0xd314, release 0x6d9c]
    void Driver::initLoader()
    {
        m_transSema = 0;                 // CreateSema {attr 0, option 0, initial 0, max 1}
        m_transfering = 0;
        m_transferDoneCallback = nullptr;
        m_blockListHead = {0};
        m_externTransFunc = nullptr;     // gAllocProc / gFreeProc / gDMAReqFunction are the member functions below
        m_externTransSema = -1;
        m_externSemaCount = 0;
    }

    // snd_OpenDataSourceFromEE [0xd5f0, release 0x6f54]
    bool Driver::openDataSourceFromEE(uint32_t eeLoc)
    {
        m_eeDataLocStart = eeLoc;
        m_eeDataLocNext = eeLoc;
        m_eeDataMark = eeLoc;
        m_fileHandle = 2;
        return true;
    }

    // snd_CloseDataSource [0xd650, release 0x6f80]: for an EE source only the start address is cleared.
    void Driver::closeDataSource()
    {
        if (m_fileHandle == -1) return;
        if (m_fileStartSector == 0)
        {
            if (m_eeDataLocStart != 0)
                m_eeDataLocStart = 0;
            // else: the original closes an ioman file here (disc sources are not translated)
        }
        m_fileHandle = -1;
    }

    // snd_SeekDataSource [0xd710, release 0x7010], EE source: `where` is relative to the start (fromWhere 0) or to the mark.
    uint32_t Driver::seekDataSource(uint32_t where, int32_t fromWhere)
    {
        if (m_fileHandle == -1) return 0;
        // m_fileStartSector == 0 and an EE start address: the only case the host has (disc files are not translated)
        if (m_fileStartSector != 0 || m_eeDataLocStart == 0) throw Unsupported("SCREAM: seek in a disc data source");
        m_eeDataLocNext = fromWhere == 0 ? m_eeDataLocStart + where : m_eeDataMark + where;
        return m_eeDataLocNext;
    }

    // snd_ReadBytesFromEE [0xdaa8, release 0x720c]. Returns `n`, or 0 when the EE read fails.
    // UNVERIFIED: the original works in 16-byte aligned blocks through a bounce buffer; for an unaligned `eeLoc` shorter than the next
    // 16-byte boundary it over-reads (and with part_size > bytes it fails outright). Here: the plain copy of what was asked for.
    uint32_t Driver::readBytesFromEE(uint32_t eeLoc, void *destination, uint32_t n)
    {
        if (n == 0) return 0;
        if (!m_ee.read(eeLoc, destination, n)) return 0;
        return n;
    }

    // snd_ReadBytes [0xdd74, release 0x7360], EE source
    uint32_t Driver::readBytes(void *destination, uint32_t count)
    {
        if (m_fileHandle == -1) return 0;
        if (m_fileStartSector == 0 && m_eeDataLocStart != 0)
        {
            const uint32_t ret = readBytesFromEE(m_eeDataLocNext, destination, count);
            if (ret != count)
            {
                m_lastLoadError = 257;   // UNVERIFIED: failure exit
                return 0;
            }
            m_eeDataLocNext += count;
            return ret;
        }
        throw Unsupported("SCREAM: read from a disc data source");
    }

    // snd_IOPMemAlloc [0x10764, release 0x8ad4]. `use` 1 = a whole structure (chunk 0), 8 = "the largest block up to `size`", with the
    // block's size stored in *actualSize. The arena is one region, so the sysmem "high / low" flag has no counterpart.
    uint32_t Driver::iopMemAlloc(uint32_t size, int32_t use, uint32_t *actualSize)
    {
        if (use == 8)
        {
            uint32_t maxAvail = m_arena.largestFree() & ~15u;   // QueryMaxFreeMemSize, 16-byte aligned down
            // gLimit2Meg (the "more than 2 MiB free" cap) is 0 in the module's data and nothing in the loader sets it: not translated.
            if (m_options.maxTransferPiece != 0 && maxAvail > m_options.maxTransferPiece) maxAvail = m_options.maxTransferPiece;
            if (maxAvail < size) size = maxAvail;
            if (size == 0) return 0;
        }
        else if (use == 1 && m_options.failHighAllocations)
            return 0;   // the reference port's behaviour (scream-design.md section 0), on request only
        const uint32_t mem = m_arena.allocate(size);
        if (mem != 0 && actualSize != nullptr) *actualSize = size;
        return mem;
    }

    // snd_IOPMemFree [0x10a48, release 0x8ca8]: FreeSysMemory; a pointer that is not an allocation start is refused and the memory stays.
    void Driver::iopMemFree(uint32_t mem)
    {
        (void)m_arena.free(mem);
    }

    // snd_BankLoadFromEEEx [0xf144, release 0x7e84]
    IopPtr<SFXBlock> Driver::bankLoadFromEE(uint32_t eeAddress, uint32_t spuLoc, uint32_t spuSize)
    {
        if (!openDataSourceFromEE(eeAddress)) return {0};
        m_lastLoadError = 0;
        const IopPtr<SFXBlock> ret = readBank(spuLoc, spuSize);
        closeDataSource();
        if (ret.addr != 0 && bankMonitor) bankMonitor(ret, 1);
        return ret;
    }

    // snd_EELoaderMessageParser [0x22b4, release 0x1264]
    uint32_t Driver::loaderMessage(uint32_t fno, const uint8_t *data, uint32_t size)
    {
        switch (fno)
        {
        case 59:
        {
            if (size < 4) throw std::invalid_argument("BANKLOADFROMEE: argument block shorter than one word");
            uint32_t eeAddress;
            std::memcpy(&eeAddress, data, 4);
            return bankLoadFromEE(eeAddress).addr;
        }
        case 2:
        case 3:
        case 60:
            throw Unsupported("SCREAM loader: disc file and IOP-image bank loads are not translated (the game never sends them)");
        default:
            return 0;
        }
    }

    // snd_ReadBank [0xe40c, release 0x771c]. `spuMemLoc`/`spuMemSize`: caller-chosen sound-RAM place and size (0, 0: allocate).
    IopPtr<SFXBlock> Driver::readBank(uint32_t spuMemLoc, uint32_t spuMemSize)
    {
        uint32_t bankBody = 0;
        uint32_t maxLength = 0;
        FileHeader fa{};

        uint32_t result = readBytes(&fa, sizeof(fa));
        if (result != 32)
        {
            m_readBufferHasSector = 0;
            showError(14, uint32_t(m_lastLoadError));
            return {0};
        }
        if (fa.type != 3)
        {
            // UNVERIFIED: not a bank file
            showError(84, 0, uint32_t(m_fileStartSector), uint32_t(m_readBufferHasSector));
            m_readBufferHasSector = -1;
            m_lastLoadError = 263;
            return {0};
        }

        // chunk 0: the SFXBlock and its tables, kept as the block (gAllocProc(size, 1, 0): cause 15 when refused)
        const uint32_t size = fa.where[0].size;
        const uint32_t bankHeadRam = iopMemAlloc(size, 1, nullptr);
        if (bankHeadRam == 0)
        {
            showError(15, size);
            m_lastLoadError = 258;
            return {0};
        }
        // UNVERIFIED: num_chunks == 3 (the original then reads the block at offset 4 of its buffer; no recorded bank has three chunks)
        const uint32_t bankHead = fa.numChunks == 3 ? bankHeadRam + 4 : bankHeadRam;

        if (fa.where[1].size != 0)
        {
            // chunk 1: the samples, read in pieces through a transfer buffer
            bankBody = iopMemAlloc(fa.where[1].size, 8, &maxLength);
            if (fa.where[1].size < maxLength) maxLength = fa.where[1].size;
            if (bankBody == 0)
            {
                showError(16);   // UNVERIFIED: failure exit
                iopMemFree(bankHeadRam);
                m_lastLoadError = 258;
                return {0};
            }
        }

        seekDataSource(fa.where[0].offset, 0);
        result = readBytes(m_arena.bytes(bankHead, size), size);
        if (result != size)
        {
            // UNVERIFIED: failure exit
            m_readBufferHasSector = 0;
            showError(17, uint32_t(m_lastLoadError));
            iopMemFree(bankHeadRam);
            iopMemFree(bankBody);
            return {0};
        }

        const SFXBlock head = m_arena.load<SFXBlock>(bankHead);
        if (head.DataID == kSBlk && head.Version < 2)
        {
            // UNVERIFIED: failure exit (a version 0 or 1 bank)
            showError(113);
            iopMemFree(bankHeadRam);
            iopMemFree(bankBody);
            return {0};
        }

        if (fa.where[1].size != 0)
        {
            seekDataSource(fa.where[1].offset, 0);
            uint32_t block = 0;
            uint32_t sramOffset = 0;
            while (fa.where[1].size != 0)
            {
                result = readBytes(m_arena.bytes(bankBody, maxLength), maxLength);
                if (result != maxLength)
                {
                    // UNVERIFIED: failure exit
                    m_readBufferHasSector = 0;
                    showError(14, uint32_t(m_lastLoadError));
                    iopMemFree(bankHeadRam);
                    iopMemFree(bankBody);
                    return {0};
                }
                int32_t transfer;
                if (block == 0)
                    transfer = bankTransfer({bankHead}, bankBody, maxLength, 0, 0, spuMemLoc, spuMemSize, nullptr);
                else
                    transfer = bankTransfer({bankHead}, bankBody, maxLength, sramOffset, 1, spuMemLoc, spuMemSize, nullptr);
                if (transfer < 0)
                {
                    // UNVERIFIED: failure exit
                    showError(18);
                    iopMemFree(bankHeadRam);
                    iopMemFree(bankBody);
                    return {0};
                }
                (void)isCurrentTransferComplete(true);
                sramOffset += maxLength;
                ++block;
                fa.where[1].size -= maxLength;
                if (fa.where[1].size < maxLength) maxLength = fa.where[1].size;
            }
            endBankTransfer({bankHead});
            iopMemFree(bankBody);
        }
        else
        {
            // no sample data: relocate the block here (bank_transfer would have)
            SFXBlock blockHead = m_arena.load<SFXBlock>(bankHead);
            blockHead.FirstSound.addr += bankHead;
            blockHead.FirstGrain.addr += bankHead;
            blockHead.Flags |= kFlagRelocated;
            m_arena.store(bankHead, blockHead);
            endBankTransfer({bankHead});
        }
        return {bankHead};
    }

    // snd_BankTransfer [0xf558, release 0x809c]: `state` 0 = first piece (sets up the block: sound-RAM place, relocation),
    // 1 = a later piece. `offset` is the piece's byte offset in the bank's sound RAM. Returns 0, or a negative error.
    int32_t Driver::bankTransfer(IopPtr<SFXBlock> bank, uint32_t data, uint32_t dataSize, uint32_t offset, int32_t state,
                                 uint32_t spuMemLoc, uint32_t spuMemSize, std::function<void()> callback)
    {
        const uint32_t blockAddress = bank.addr;
        SFXBlock block = m_arena.load<SFXBlock>(blockAddress);

        if (m_transfering != 0)
        {
            // UNVERIFIED: a transfer is still running
            showError(25);
            m_lastLoadError = 260;
            return -10;
        }
        if (spuMemSize != 0)
        {
            // UNVERIFIED: caller-chosen sound-RAM size
            if (spuMemSize < block.VagDataSize) showError(105, spuMemSize, block.VagDataSize);
            block.SRAMAllocSize = spuMemSize;
        }
        if (spuMemLoc != 0)
        {
            // UNVERIFIED: caller-chosen sound-RAM place
            block.Flags &= ~kFlagDynamicSram;
            block.VagsInSR.addr = spuMemLoc;
        }
        m_arena.store(blockAddress, block);
        const uint32_t sramSize = block.SRAMAllocSize;
        uint32_t sramLoc = block.VagsInSR.addr;

        if (state == 0)
        {
            if (block.Flags & kFlagDynamicSram)
            {
                sramLoc = sramMalloc(sramSize);
                if (sramLoc == 0)
                {
                    // UNVERIFIED: failure exit (sound RAM full)
                    showError(26, sramSize);
                    m_lastLoadError = 259;
                    return -11;
                }
                block.VagsInSR.addr = sramLoc;
                m_arena.store(blockAddress, block);
            }
            else if (sramMarkUsed(sramLoc, sramSize) == 0)
            {
                // UNVERIFIED: the fixed place is not free
                showError(27, sramSize, sramLoc);
                m_lastLoadError = 259;
                return -11;
            }
            block = m_arena.load<SFXBlock>(blockAddress);
            if (!(block.Flags & kFlagRelocated))
            {
                block.FirstSound.addr += blockAddress;
                block.FirstGrain.addr += blockAddress;
                block.Flags |= kFlagRelocated;
                m_arena.store(blockAddress, block);
            }
        }

        if (!callback && m_externTransFunc)
        {
            // UNVERIFIED: STREAM's own sound-RAM transfer function (not installed in the harness)
            const int32_t r = m_externTransFunc(m_arena.bytes(data, dataSize), sramLoc + offset, dataSize);
            return r < 0 ? -12 : 0;
        }

        m_transferDoneCallback = std::move(callback);
        int32_t ch;
        for (;;)
        {
            ch = spuReq(-1);
            if (ch != -1) break;
            throw Unsupported("SCREAM: no free SPU DMA channel (the original sleeps and retries; the host is single-threaded)");
        }
        m_transfering = ch + 1;
        clearTransSema();
        m_sd.setTransIntrHandler(ch, [this](int channel, void *) { transCallback(channel); }, nullptr);
        ++m_transferPieces;
        const uint32_t rounded = (dataSize + 63u) & ~63u;   // libsd's DMA moves whole 64-byte blocks
        const int32_t size = m_sd.voiceTrans(int16_t(ch), 0, m_arena.bytes(data, rounded), sramLoc + offset, dataSize);
        if (uint32_t(size) < dataSize)
        {
            // UNVERIFIED: libsd refused the transfer
            spuReq(m_transfering - 1);
            m_transfering = 0;
            m_lastLoadError = 261;
            return -12;
        }
        return 0;
    }

    // snd_ClearTransSema [0xfa54, release 0x83bc]: drains the transfer semaphore (PollSema until it is zero).
    void Driver::clearTransSema()
    {
        if (m_transSema < 0) throw std::logic_error("SCREAM: the loader was not initialised (snd_InitLoader)");
        m_transSema = 0;
    }

    // snd_IsCurrentTransferComplete [0xfaac, release 0x83fc]. wait: sleep until the transfer-done semaphore is signalled; here the
    // transfer already finished inside voiceTrans, so the semaphore is already signalled (a wait that would block throws).
    bool Driver::isCurrentTransferComplete(bool wait)
    {
        if (m_externTransSema != -1)
        {
            // UNVERIFIED: STREAM's semaphore
            if (wait)
            {
                if (m_externSemaCount <= 0) throw Unsupported("SCREAM: waiting for an extern sound-RAM transfer that has not signalled");
                --m_externSemaCount;
                return true;
            }
            if (m_externSemaCount <= 0) return false;
            --m_externSemaCount;
            return true;
        }
        if (wait)
        {
            if (m_transSema <= 0) throw Unsupported("SCREAM: waiting for a sound-RAM transfer that has not completed");
            m_transSema = 0;
        }
        return m_transfering == 0;
    }

    // snd_SetExternSPUMemTransFunc [0xfbac, release 0x847c]
    void Driver::setExternSPUMemTransFunc(ExternTransFunc func, int32_t semaphore)
    {
        m_externTransFunc = std::move(func);
        m_externTransSema = semaphore;
        m_externSemaCount = 0;
    }

    // snd_TransCallback [0xd16c, release 0x6c90]: the transfer-done interrupt handler registered with libsd for the channel.
    void Driver::transCallback(int /*channel*/)
    {
        if (m_transfering == 0) return;
        spuReq(m_transfering - 1);
        m_transfering = 0;
        if (m_transferDoneCallback) m_transferDoneCallback();
        if (m_transSema >= 0) m_transSema = 1;   // SignalSema (max count 1)
    }

    // snd_SPUReqFunc [0x10b08, release 0x8d1c]: -1 asks for a free channel, otherwise gives the channel back.
    int32_t Driver::spuReq(int32_t channel)
    {
        if (channel == -1) return getFreeSPUDMA();
        freeSPUDMA(channel);
        return 0;
    }

    // snd_GetFreeSPUDMA [0x10b74, release 0x8d54]
    int32_t Driver::getFreeSPUDMA()
    {
        for (int channel = 0; channel < 2; ++channel)
            if (m_dmaInUse[channel] == 0)
            {
                m_dmaInUse[channel] = 1;
                m_sd.setTransIntrHandler(channel, nullptr, nullptr);
                return channel;
            }
        return -1;
    }

    // snd_FreeSPUDMA [0x10c8c, release 0x8e10]
    void Driver::freeSPUDMA(int32_t channel)
    {
        m_dmaInUse[channel] = 0;
    }

    // snd_EndBankTransfer [0xfc0c, release 0x84c8]: after the last piece (or without sample data) the block's tables are relocated
    // (tones get their sound-RAM address, sounds their grain pointers, name table and user data their absolute addresses) and the
    // block is appended to the block list.
    int32_t Driver::endBankTransfer(IopPtr<SFXBlock> bank)
    {
        const uint32_t blockAddress = bank.addr;
        SFXBlock block = m_arena.load<SFXBlock>(blockAddress);

        block.GrainData.addr += blockAddress;
        m_arena.store(blockAddress, block);

        for (int32_t x = 0; x < block.NumGrains; ++x)
        {
            const SFXGrain grain = m_arena.load<SFXGrain>(block.FirstGrain.addr + uint32_t(x) * uint32_t(sizeof(SFXGrain)));
            if (grain.OpcodeData.MicroOp.Type == kGrainTypeTone)
            {
                const uint32_t toneAddress = block.GrainData.addr + (grain.OpcodeData.Opcode & 0x00ffffffu);
                Tone tone = m_arena.load<Tone>(toneAddress);
                tone.VAGInSR.addr += block.VagsInSR.addr;
                m_arena.store(toneAddress, tone);
            }
        }
        for (int32_t x = 0; x < block.NumSounds; ++x)
        {
            const uint32_t sfxAddress = block.FirstSound.addr + uint32_t(x) * uint32_t(sizeof(SFX));
            SFX sfx = m_arena.load<SFX>(sfxAddress);
            sfx.FirstGrain.addr += block.FirstGrain.addr;
            sfx.Flags = uint16_t(sfx.Flags & 0xbfffu);
            m_arena.store(sfxAddress, sfx);
        }
        if (block.Flags & kFlagNames)
        {
            // UNVERIFIED: no recorded bank carries a name table
            block.BlockNames.addr += blockAddress;
            SFXBlockNames names = m_arena.load<SFXBlockNames>(block.BlockNames.addr);
            names.SFXNameTableOffset += block.BlockNames.addr;
            names.VAGNameTableOffset += block.BlockNames.addr;
            names.VAGImportsTableOffset += block.BlockNames.addr;
            names.VAGExportsTableOffset += block.BlockNames.addr;
            m_arena.store(block.BlockNames.addr, names);
        }
        if (block.Flags & kFlagUserData) block.SFXUD.addr += blockAddress;
        m_arena.store(blockAddress, block);

        // append to the list
        if (m_blockListHead.addr == 0)
            m_blockListHead = bank;
        else
        {
            uint32_t walker = m_blockListHead.addr;
            for (;;)
            {
                SFXBlock w = m_arena.load<SFXBlock>(walker);
                if (w.NextBlock.addr == 0)
                {
                    w.NextBlock = bank;
                    m_arena.store(walker, w);
                    break;
                }
                walker = w.NextBlock.addr;
            }
        }
        return 0;
    }

    // snd_BlockLoaded [0xf490, release 0x804c]
    bool Driver::blockLoaded(IopPtr<SFXBlock> block) const
    {
        if (block.addr == 0 || block.addr == 0xffffffffu) return false;
        uint32_t walker = m_blockListHead.addr;
        while (walker != 0)
        {
            if (walker == block.addr) return true;
            walker = m_arena.load<SFXBlock>(walker).NextBlock.addr;
        }
        return false;
    }

    // snd_UnloadBank [0xf37c, release 0x7f9c] -> snd_UnloadBlock [0xf3bc, release 0x7fbc]
    void Driver::unloadBank(IopPtr<SFXBlock> block)
    {
        if (!blockLoaded(block))
        {
            showError(22);
            return;
        }
        if (bankMonitor) bankMonitor(block, 0);
        removeBlock(block);
        iopMemFree(block.addr);
    }

    // snd_RemoveBlock [0x10004, release 0x8694]: stops the bank's sounds, unlinks it, gives its sound RAM back.
    void Driver::removeBlock(IopPtr<SFXBlock> block)
    {
        uint32_t walker = m_blockListHead.addr;
        uint32_t prev = 0;
        if (block.addr == 0) return;
        while (walker != 0 && walker != block.addr)
        {
            prev = walker;
            walker = m_arena.load<SFXBlock>(walker).NextBlock.addr;
        }
        if (walker != block.addr) return;
        stopAllSoundsInBank(block, 1);
        const IopPtr<SFXBlock> next = m_arena.load<SFXBlock>(walker).NextBlock;
        if (prev != 0)
        {
            SFXBlock p = m_arena.load<SFXBlock>(prev);
            p.NextBlock = next;
            m_arena.store(prev, p);
        }
        else
            m_blockListHead = next;
        const SFXBlock b = m_arena.load<SFXBlock>(block);
        if (b.SRAMAllocSize != 0) sramFree(b.VagsInSR.addr, b.SRAMAllocSize);
    }

    // snd_StopAllSoundsInBank [playsnd.c, SCREAM_D 0x12184, release 0x9a40]
    void Driver::stopAllSoundsInBank(IopPtr<SFXBlock> bank, int32_t silence)
    {
        if (bank.addr == 0) return;
        lockMasterTick();
        const SFXBlock block = m_arena.load<SFXBlock>(bank);
        for (int32_t x = 0; x < block.NumSounds; ++x)
        {
            const IopPtr<SFX> sfx{block.FirstSound.addr + uint32_t(x) * uint32_t(sizeof(SFX))};
            if (stopAllHandlersForSound)
                stopAllHandlersForSound(sfx, silence);
            else if (m_options.hostEngine)
                stopAllHandlersForSoundImpl(sfx.addr, silence);
            else if (activeHandlers != 0)
                throw Unsupported("SCREAM: unloading a bank with playing sounds needs the sound handlers (task A3b)");
            // else: no sound can be playing yet (PLAYSOUND is not translated), so snd_StopAllHandlersForSound would find no handler
        }
        unlockMasterTick();
    }

    // snd_ResolveBankXREFS [0x101e0, release 0x87bc]: marks every loaded block (the original does nothing else).
    void Driver::resolveBankXREFs()
    {
        for (uint32_t walker = m_blockListHead.addr; walker != 0;)
        {
            SFXBlock block = m_arena.load<SFXBlock>(walker);
            block.Flags |= kFlagXrefsResolved;
            m_arena.store(walker, block);
            walker = block.NextBlock.addr;
        }
    }
}
