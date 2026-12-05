#pragma once
// libsd as host code (task A4a): the sceSd* entry points that SCREAM and MultiStream import from LIBSD.IRX (ordinals
// 4-11, 13, 15, 17-20, 23, 25, 26, 28), written on a narrow SPU2 bus so that they run over `ga2::spu::Device`
// (DeviceBus, device_bus.h) in the game and over a recording bus in tests.
//
// Provenance: the behaviour is read off LIBSD.IRX's code (the module on the disc, 98 functions without symbols; function
// addresses below are `.text` offsets of the module, identical on all five discs) and verified against the real module
// running in the IOP emulator (L2: the register writes and DMA blocks of the same calls, tools/snd and tests/snd).
// Marks: [code] read off the instructions, [log] seen in an oracle event log (docs/snd/EVENTLOG.md).
//
// Execution model (design: scream-design.md sections 4.3, 7): single-threaded and synchronous. The real library sleeps on
// event flags and finishes DMA from an interrupt; here VoiceTrans moves its data before it returns and calls the transfer
// callback (registered with SetTransIntrHandler) inline, before it returns. Interrupt masking (intrman CpuSuspendIntr
// pairs) has no counterpart. Register accesses happen in the order the real code makes them; reads the real code makes
// only to wait (status polls) are made once.
//
// What is not here: the ordinals the observed traffic never reaches fail loudly (Unsupported) instead of pretending; the
// list is `LibSd::coverage()`.
#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace ga2::snd
{
    // The SPU2 as libsd sees it: 16-bit registers at offsets 0..0x7ff of the window at IOP physical 0x1F900000 (core 0
    // at +0, core 1 at +0x400, the two cores' common registers from 0x760), and a block transfer into/out of the sound RAM
    // address the TSA registers currently hold.
    class SpuBus
    {
    public:
        virtual ~SpuBus() = default;
        virtual uint16_t read16(uint32_t offset) = 0;
        virtual void write16(uint32_t offset, uint16_t value) = 0;
        // Moves `words` between host memory and sound RAM of `core` at its TSA (set through write16 before). Returns when
        // the data is consumed. false: the device refused.
        virtual bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) = 0;
        // AutoDMA (ADMA, task A5c): hands the device a block the mixer consumes at the sample rate (whole 512-word units; `iopAddress` is diagnostic). false: the device refused.
        // The device reports consumed blocks through takeAdmaCompletions (a bit per core), which the owner polls after it has stepped the device (LibSd::PollAdma).
        // The defaults are for buses that have no AutoDMA: ADMA calls throw Unsupported.
        virtual bool adma(uint8_t core, uint32_t iopAddress, std::span<uint16_t> words) { (void)core; (void)iopAddress; (void)words; throw std::runtime_error("this SpuBus has no AutoDMA"); }
        virtual uint8_t takeAdmaCompletions() { return 0; }
        virtual void cancelAdma(uint8_t core) { (void)core; }
        // IOP cycles the real library spends between two register writes of its own that the device must see apart (sceSdInit keys every voice on, works for about 5,800 cycles
        // and keys them off: written at one instant the device keeps the voices playing). The owner of the timeline moves its clock; the default ignores it (replay tools stamp the writes themselves).
        virtual void elapse(uint64_t iopCycles) { (void)iopCycles; }
    };

    struct Unsupported : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    // sceSd entry ids (the first argument of SetParam/GetParam/SetSwitch/SetAddr/SetCoreAttr): bits 8-15 index the register
    // table inside the library (kRegTable in libsd_host.cpp), bit 0 is the core, bits 1-5 the voice, bit 7 selects the stride
    // between the two cores' common registers (0x28 instead of 0x400) [code 0x39a0]. The names of the entries are the SDK's
    // and are not repeated here: the table is the authority.

    class LibSd
    {
    public:
        // The transfer-done callback of a core (SetTransIntrHandler): called with the channel and the registered argument.
        using TransCallback = std::function<void(int channel, void *argument)>;

        explicit LibSd(SpuBus &bus);

        // 4: sceSdInit(flag). Resets both cores to the library's initial state [code 0x48e4]. Returns 0.
        int Init(int flag);
        // 5/6
        void SetParam(uint32_t entry, uint16_t value);
        uint16_t GetParam(uint32_t entry);
        // 7/8: a voice mask (24 bits) per core, written as two halfwords
        void SetSwitch(uint32_t entry, uint32_t value);
        uint32_t GetSwitch(uint32_t entry);
        // 9/10: sound RAM addresses (byte addresses; the registers hold them in words)
        void SetAddr(uint32_t entry, uint32_t value);
        uint32_t GetAddr(uint32_t entry);
        // 11: 0 or -100 (bad entry)
        int32_t SetCoreAttr(uint32_t entry, uint16_t value);
        // 13
        static uint16_t Note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine);
        // 17: mode bits 0-1 (0 write, 1 read; 2 and 3 are refused with -100), bit 3 (programmed I/O: not implemented).
        // `data` is the host copy of the IOP buffer; the DMA moves whole 64-byte blocks, so it must hold
        // ((size + 63) & ~63) bytes (as in the real library, what follows the buffer is transferred too). Returns the
        // rounded size, or the library's negative error (-100 bad argument, -210 core busy).
        int32_t VoiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t spuAddress, uint32_t size);
        // 19: 1 when no transfer is running (always, here: transfers are synchronous)
        int32_t VoiceTransStatus(int16_t channel, int16_t flag);
        // 15: a list of SetParam/SetSwitch/SetAddr/SetCoreAttr (funcs 1-4) and the matching reads (funcs 17-20, results
        // into `results` when given). Returns the number of entries done, or -1 - index of an invalid entry. Funcs 5-7
        // (memory writes into IOP/EE memory) and 20 (GetCoreAttr) are not implemented (Unsupported).
        struct BatchEntry
        {
            uint16_t func;
            uint16_t entry;
            uint32_t value;
        };
        int32_t ProcBatch(const BatchEntry *batch, uint32_t *results, uint32_t count);
        // 26/28
        TransCallback SetTransIntrHandler(int channel, TransCallback callback, void *argument);
        void *GetTransIntrHandlerArgument(int channel);

        // 18, 20, 23, 25: not implemented (see coverage()); each call throws Unsupported rather than pretend.
        // 18 [code 0x1c70]: AutoDMA, the stream of sound into the core's input area (MultiStream's PCM streams). `data` is the host copy of the IOP buffer, `iopAddress` its IOP address (what the position
        // reports are made of), `size` its size in bytes. Modes: bits 0-1 0 write, 3 write from `start` (an IOP address inside the buffer), 2 stop (returns the position), 1 (read) is refused;
        // bit 4 loops over the two halves of the buffer (the callback of SetTransIntrHandler runs whenever the device has consumed a half); bit 7 (the continuation callback) throws Unsupported.
        // Returns the size of a half, the position of a stop, or the library's negative error (-100 bad argument, -210 the core is busy).
        int32_t BlockTrans(int16_t channel, uint16_t mode, void *data, uint32_t iopAddress, uint32_t size, uint32_t start);
        // 20 [code 0x2eb8]: the half the device is consuming (bits 24-31, flipped by every completion) and the IOP address of the block the transfer is at (bits 0-23; 0 when no ADMA runs).
        // The IOP's DMA address register stays at the start of the block it was programmed with (the emulated reference's: the DMA is copied at its start), and so does this.
        uint32_t BlockTransStatus(int16_t channel, int16_t flag);
        // The owner calls this after it has stepped the Device: every block the device finished is replaced by the next one (the interrupt handler of the real library: flips the half, programs the
        // other one, calls the transfer callback), or ends the transfer. Cheap when no ADMA runs.
        void PollAdma();
        // Where the blocks of a running AutoDMA come from. The default is the host copy `data` handed to BlockTrans (a buffer nobody changes: MultiStream's own). The EE's streams (the games' movie audio over
        // the SDR driver, host/sdr_host.cpp) refill the IOP buffer while it plays: the owner then gives a function that reads `bytes` at IOP address `iopAddress` as it is when the block is programmed.
        using AdmaFetch = std::function<bool(uint32_t iopAddress, void *destination, uint32_t bytes)>;
        // For the next BlockTrans only (MultiStream's own transfers keep reading their host copy).
        void SetAdmaFetch(AdmaFetch fetch) { m_nextFetch = std::move(fetch); }
        bool AdmaRunning() const { return m_adma[0].active || m_adma[1].active; }
        // 23 [code 0xc2c]: the reverb/echo of a core. `attr` is the SDK's sceSdEffectAttr {s32 core, s32 mode (bits 0-7 the effect, bit 8: clear the work area, bit 9: with DMA channel 1), s16 depth_L,
        // s16 depth_R, s32 delay, s32 feedback} (at least 20 bytes). Returns 0, the error of clearing the work area, or -100 (the effect mode is out of range).
        int32_t SetEffectAttr(int32_t core, const void *attr);
        // 25 [code 0x660]: fills the work area of effect `effect` (the area ends at the core's EEA register) with zeros through the DMA channel `channel`. 0 for effect 0 (Off); -100 for an effect
        // beyond 9; -210 when the core's DMA is busy.
        int32_t ClearEffectWorkArea(int32_t core, int32_t channel, uint32_t effect);

        // Ordinals that exist in LIBSD but are not implemented: each call throws Unsupported.
        [[noreturn]] static void unsupported(const char *what) { throw Unsupported(std::string("libsd ") + what + " is not implemented"); }
        struct Coverage
        {
            int ordinal;
            const char *name;
            bool implemented;
            const char *note;
        };
        static std::vector<Coverage> coverage();

        // How many halfwords the last call to each entry point wrote (tests/diagnostics).
        uint64_t writes() const { return m_writes; }

    private:
        uint32_t paramAddress(uint32_t entry) const;
        void put(uint32_t offset, uint16_t value)
        {
            m_bus.write16(offset, value);
            ++m_writes;
        }
        SpuBus &m_bus;
        uint64_t m_writes = 0;
        struct Channel
        {
            TransCallback callback;
            void *argument = nullptr;
        };
        Channel m_channel[2];
        struct Adma
        {
            bool active = false, loop = false;
            const uint8_t *data = nullptr;       // the host copy of the buffer
            uint32_t iop = 0, bytes = 0;         // its IOP address and size
            uint32_t half = 0, halfSize = 0;
            uint32_t madr = 0;                   // IOP address the running block was programmed at
            AdmaFetch fetch;                     // the live source of the blocks (empty: `data`)
        };
        Adma m_adma[2];
        AdmaFetch m_nextFetch;
        // the library's per-core effect state (.bss 0x55f4 .. 0x5cd8): the current mode, the two echo/delay words and the start of the work area
        struct Effect
        {
            uint32_t mode = 0, delay = 0, feedback = 0, area = 0;
        };
        Effect m_effect[2];
        void writeReverbFields(uint32_t core, const uint16_t *fields);
        void startAdmaBlock(uint32_t core, uint32_t offset, uint32_t bytes);
    };
}
