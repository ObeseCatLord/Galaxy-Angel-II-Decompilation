#pragma once
// MultiStream message layer as host code (task A5a): the module's RPC dispatcher (image 0xc4b8) and the message handlers, translated from the release
// module (docs/snd/STREAM.md). The module's memory is an IopArena addressed with the module's own load address plus the image offsets of stream_types.h;
// everything the module imports is reached through `Imports`, the seam where the replay tool compares the call sequence with the real module's.
//
// What this layer does not do (A5b): the streamer thread, the CD read state machine, the SPU transfer/ADPCM machinery and the stream-to-EE delivery
// (the module's threads and interrupt handlers); messages that depend on them are listed in STREAM.md as translated at the message level or not at all.
#include "ga2/snd/scream_types.h"
#include "ga2/snd/iop_arena.h"
#include "ga2/snd/stream_types.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace ga2::snd::stream
{
    // The imports of STREAM.IRX that the translated handlers call (names from the SDK; the ordinal is the module's import slot). Pointers are IOP addresses.
    class Imports
    {
    public:
        virtual ~Imports() = default;
        // libsd
        virtual int32_t sdInit(int32_t flag) = 0;                                                         // 4
        virtual void sdSetParam(uint32_t entry, uint16_t value) = 0;                                      // 5
        virtual uint16_t sdGetParam(uint32_t entry) = 0;                                                  // 6
        virtual void sdSetSwitch(uint32_t entry, uint32_t value) = 0;                                     // 7
        virtual uint32_t sdGetSwitch(uint32_t entry) = 0;                                                 // 8
        virtual void sdSetAddr(uint32_t entry, uint32_t value) = 0;                                       // 9
        virtual uint32_t sdGetAddr(uint32_t entry) = 0;                                                   // 10
        virtual int32_t sdSetCoreAttr(uint32_t entry, uint16_t value) = 0;                                // 11
        virtual int32_t sdProcBatch(uint32_t batch, uint32_t result, uint32_t count) = 0;                 // 15
        virtual int32_t sdVoiceTransStatus(int32_t channel, int32_t flag) = 0;                            // 19
        virtual int32_t sdSetTransIntrHandler(int32_t channel, uint32_t function, uint32_t argument) = 0; // 26
        virtual int32_t sdBlockTrans(int32_t channel, uint32_t mode, uint32_t address, uint32_t size, uint32_t start) = 0;   // 18
        virtual uint32_t sdBlockTransStatus(int32_t channel, int32_t flag) = 0;                           // 20
        virtual int32_t sdSetEffectAttr(int32_t core, uint32_t attributes) = 0;                           // 23
        virtual int32_t sdClearEffectWorkArea(int32_t core, int32_t channel, int32_t effect) = 0;         // 25
        // sysmem
        virtual uint32_t allocSysMemory(uint32_t flags, uint32_t size, uint32_t address) = 0;             // 4
        virtual int32_t freeSysMemory(uint32_t address) = 0;                                              // 5
        virtual uint32_t queryMaxFreeMemSize() = 0;                                                       // 7
        // cdvdman and ioman
        virtual int32_t cdSearchFile(uint32_t file /* sceCdlFILE */, uint32_t name) = 0;                  // cdvdman 10
        virtual int32_t cdInit(int32_t mode) = 0;                                                         // 4
        virtual int32_t cdSetMode(int32_t mode) = 0;                                                      // 75 (named sceCdMmode by the notes; not verified)
        virtual int32_t cdSync(int32_t mode) = 0;                                                         // 11
        virtual int32_t cdDiskType() = 0;                                                                 // 12
        virtual int32_t cdDiskReady(int32_t mode) = 0;                                                    // 13
        virtual int32_t cdCallback(uint32_t function) = 0;                                                // 37
        virtual int32_t ioOpen(uint32_t path, int32_t flags) = 0;                                         // ioman 4
        virtual int32_t ioClose(int32_t fd) = 0;                                                          // 5
        virtual int32_t ioSeek(int32_t fd, int32_t offset, int32_t whence) = 0;                           // 8
        // stdio printf: the format string's address and up to three integer arguments (the module never prints floats or strings with %s except through
        // the format address itself)
        virtual void print(uint32_t format, uint32_t a1, uint32_t a2, uint32_t a3) = 0;
        // threads and semaphores: the host runs everything on one thread, the calls are no-ops there (kept for the recording tests)
        virtual void delayThread(uint32_t microseconds) = 0;
        // thbase / timrman / sifcmd used by the engine start (messages 12 and 81). The thread and the clock conversion are not in the capture: their results are
        // the values the module stores (`globalOffset`: where the result goes), supplied by the replay.
        virtual int32_t createStreamerThread(uint32_t priority, uint32_t globalOffset) = 0;               // CreateThread(attr 0x2000000, entry 0x6730, stack 0x4000) + StartThread
        virtual uint32_t usec2SysClock(uint32_t microseconds, uint32_t globalOffset) = 0;                  // thbase 39
        virtual int32_t timerAlloc(int32_t a, int32_t b, int32_t c) = 0;                                  // timrman 4
        virtual int32_t timerSetHandler(int32_t timer, uint32_t clock, uint32_t function) = 0;            // 20
        virtual int32_t timerSetup(int32_t timer, int32_t a, int32_t b, int32_t c) = 0;                   // 22
        virtual int32_t timerStart(int32_t timer) = 0;                                                    // 23
        virtual int32_t sifBindRpc(uint32_t client, uint32_t serverId) = 0;                               // sifcmd 15: fills the client structure (server pointer at +0x24)
        // thsemap CreateSema: returns the id the module stores in the global at `globalOffset` (a hint for the replay, which has no kernel)
        virtual int32_t createSema(uint32_t globalOffset) = 0;
        // scream imports 89 (snd_SetSPUSema) and 91 (snd_SetExternSPUMemTransFunc)
        virtual void screamSetSpuSema(int32_t sema) = 0;
        virtual void screamSetExternSpuMemTransFunc(uint32_t function, int32_t sema) = 0;
        // image 0x174b0: DMA from IOP memory to an EE address (sceSifSetDma) and wait for it
        virtual void eeDma(uint32_t iopSource, uint32_t eeDestination, uint32_t bytes) = 0;

        // ---- A5b: what the streamer thread, the CD and SPU callbacks and the delivery path import beyond the message layer. The defaults refuse (a host that runs the
        // engine overrides them): a message handler that reaches one of these in a host that has not provided it is a bug, not a no-op. ----
        // thsemap: the streamer's semaphore (0x1edf8), the SPU rights semaphore (0x1ed0c) and the DMA-done semaphore (0x1ed10); the host runs everything on one thread, WaitSema on a
        // semaphore nobody else holds returns at once (the replay compares the call and its argument)
        virtual int32_t signalSema(int32_t sema) { return unsupported<int32_t>("SignalSema"); }               // thsemap 6
        virtual int32_t iSignalSema(int32_t sema) { return unsupported<int32_t>("iSignalSema"); }             // thsemap 7 (interrupt context)
        virtual int32_t waitSema(int32_t sema) { return unsupported<int32_t>("WaitSema"); }                   // thsemap 8
        virtual int32_t pollSema(int32_t sema) { return unsupported<int32_t>("PollSema"); }                   // thsemap 9 (0: taken, -0x1a3: the count is zero); A5c, image 0x176fc
        virtual int32_t sleepThread() { return unsupported<int32_t>("SleepThread"); }                         // thbase 25
        virtual int32_t deleteThread(int32_t thread) { return unsupported<int32_t>("DeleteThread"); }         // thbase 5 (the DSP engine's shutdown, image 0x2d50)
        // libsd: the voice transfer (SPU RAM write of an IOP buffer) of the ADPCM rings
        virtual int32_t sdVoiceTrans(int32_t channel, uint32_t mode, uint32_t iopAddress, uint32_t spuAddress, uint32_t size) { return unsupported<int32_t>("sdVoiceTrans"); }   // 17
        // cdvdman: sceCdRead(lsn, sectors, buffer, mode), sceCdGetError. The data lands in the arena at `buffer` before the call returns; the completion callback is the caller's business.
        virtual int32_t cdRead(uint32_t lsn, uint32_t sectors, uint32_t buffer, uint32_t mode) { return unsupported<int32_t>("sceCdRead"); }   // 6
        virtual int32_t cdGetError() { return unsupported<int32_t>("sceCdGetError"); }                        // 8
        // ioman: read(fd, buffer, bytes) (open, close and lseek are above)
        virtual int32_t ioRead(int32_t fd, uint32_t buffer, uint32_t bytes) { return unsupported<int32_t>("read"); }   // ioman 6
        // sifman: sceSifSetDma(transfer descriptor array in IOP memory, count) and sceSifDmaStat(id); the descriptor is {iop source, ee destination, size, attribute}
        virtual int32_t sifSetDma(uint32_t transfer, int32_t count) { return unsupported<int32_t>("sceSifSetDma"); }   // 7
        virtual int32_t sifDmaStat(int32_t id) { return unsupported<int32_t>("sceSifDmaStat"); }              // 8
        // sifcmd: the blocking reverse RPC to the EE's delivery server (the reply, 0x40 bytes, is in `receive` when the call returns)
        virtual int32_t sifCallRpc(uint32_t client, uint32_t function, uint32_t mode, uint32_t send, uint32_t sendSize, uint32_t receive, uint32_t receiveSize) { return unsupported<int32_t>("sceSifCallRpc"); }   // 16

    private:
        template <class T> T unsupported(const char *what) const;
    };

    struct UnsupportedImport : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };
    template <class T> T Imports::unsupported(const char *what) const { throw UnsupportedImport(std::string("STREAM.IRX import not provided by this host: ") + what); }

    class Driver
    {
    public:
        // `base`: the IOP address the module's image is loaded at (the arena holds the module's state at base + image offset).
        Driver(scream::IopArena &arena, uint32_t base, Imports &imports) : m_a(arena), m_base(base), m_io(imports) {}

        uint32_t base() const { return m_base; }
        // The RPC entry (image 0x15e34 -> 0xc4b8) for fno 0: the request was copied to base + kRequestBuffer; returns the address of the reply buffer
        // (base + kReplyBuffer, kReplyBytes long). Messages the host has not translated are reported through `unsupported` and skipped.
        uint32_t message();
        // The ids of messages seen and not translated during the last message() call, in order.
        const std::vector<int> &unsupported() const { return m_unsupported; }
        // Probe: every read and write of the driver's memory (the replay tool installs it to compare write sets).
        struct Probe
        {
            virtual ~Probe() = default;
            virtual void onRead(uint32_t address, uint32_t bytes) = 0;
            virtual void onWrite(uint32_t address, uint32_t bytes) = 0;
        };
        void setProbe(Probe *probe) { m_probe = probe; }

        // ---- A5b: the module's other threads of control, as host functions (the real module runs them as a thread and as interrupt handlers) ----
        // One pass of the streamer thread: the body of its loop (image 0x6730) from the instruction after it has been woken (0x67a4) to the jump back to the loop top (0x6760).
        // The caller (the host's scheduler, or the replay) decides when the thread is woken: see `streamerWanted()`.
        void streamerPass();
        // The streamer's semaphore (0x1edf8) is signalled by these (and by the timer every 312 ticks, the RPC dispatcher's tail and passes themselves): the host's Imports::signalSema
        // sees the id the module stores at 0x1edf8.
        // CD completion callback (image 0x4dec), SPU transfer-done interrupt handler (0x16028, called by libsd with the channel and the argument it was registered with), the 53 us hard
        // timer's handler (0x1588c; 312 ticks make 16.5 ms): each of them is a short function the real module runs from an interrupt.
        uint32_t cdCompletionCallback() { return f_4dec(); }
        uint32_t spuTransIntr(uint32_t channel, uint32_t argument) { return f_16028(channel, argument); }
        uint32_t timerTick(uint32_t argument);
        // A5c: image 0x176fc (SOUND_TransIOPToSPU), the sound-RAM transfer function the module hands to SCREAM (snd_SetExternSPUMemTransFunc, Imports::screamSetExternSpuMemTransFunc): SCREAM calls it from its own
        // thread with an address in IOP memory (`iopSource`, an address of this driver's arena), the sound-RAM destination and the byte count. Returns -1 (range refused), 1 (the module's polling mode:
        // the transfer is parked for the streamer's next pass) or 0 (done: the semaphore of the DMA-done state, 0x1ed10, was signalled).
        uint32_t f_176fc(uint32_t iopSource, uint32_t spuAddress, uint32_t size);
        // A path of the module that no disc's traffic reaches and that is not translated (the DSP effect engine): it fails loudly instead of returning something.
        [[noreturn]] static void notTranslated(const char *what) { throw UnsupportedImport(std::string("STREAM.IRX path not translated: ") + what); }

        // Translated handlers are public so the unit tests can call one directly.
        void poll(uint32_t ch0, uint32_t ch1);
        void drainDspQueue();
        // see scratchOffset(): StreamHost sets it before the module runs
        void setScratchOffset(uint32_t imageOffset) { m_scratch = imageOffset; }

    private:
        // ---- memory by module offset ----
        uint32_t at(uint32_t imageOffset) const { return m_base + imageOffset; }
        // The scratch the translated code uses where the original uses stack frames (sceCdlFILE, the SIF DMA descriptor, the name copy of GetFileInfo): a block of the module's arena reserved before the
        // module allocates anything (StreamHost). An offset from the base, like an image offset.
        uint32_t scratchOffset() const { return m_scratch; }
        template <class T> T rd(uint32_t address)
        {
            if (m_probe) m_probe->onRead(address, sizeof(T));
            return m_a.load<T>(address);
        }
        template <class T> void wr(uint32_t address, T value)
        {
            if (m_probe) m_probe->onWrite(address, sizeof(T));
            m_a.store<T>(address, value);
        }
        template <class T> T g(uint32_t imageOffset) { return rd<T>(at(imageOffset)); }
        template <class T> void setg(uint32_t imageOffset, T value) { wr<T>(at(imageOffset), value); }
        uint32_t chan(uint32_t i) const { return m_base + kChannelBase + i * kChannelStride; }

        // the message handlers (image offset of the module's function in the comment of each definition; files: message.cpp, files.cpp, streams.cpp, voices.cpp)
        bool handleMessage(int id, const uint16_t *w);
        // files.cpp
        void setFileInfo(uint32_t id, uint32_t lsn, uint32_t size, uint32_t media, uint32_t playOffset);        // 0x16458
        int32_t getFileInfo(uint32_t tag, uint32_t name);                                                       // 0xed80
        void freeFileId(uint32_t id);                                                                           // 0xef3c
        void setFileOffsetAndPlaySize(uint32_t id, uint32_t offset, uint32_t size);                             // 0x16bf8
        // streams.cpp
        int32_t checkStream(int32_t stream);                                                                    // 0x17240
        uint32_t playStream(uint32_t chVoice, uint32_t volL, uint32_t volR, uint32_t fileId, uint32_t pitch, uint32_t type, uint32_t flags);   // 0x3c54
        bool loadFileSlot(uint32_t ch, uint32_t slot, uint32_t mode);                                           // 0x968c
        void stopStream(uint32_t id, uint32_t flag);                                                            // 0x11120
        void stopChannel(uint32_t ch, uint32_t flag);                                                           // 0x3864
        uint32_t channelVoice(uint32_t ch);                                                                     // 0x1a010
        void allocStreamBuffer(uint32_t ch, uint32_t spuAddress, uint32_t size);                                // 0x979c
        void resizeSpuBuffer(uint32_t ch, uint32_t size);                                                       // 0x9908
        void resizeStreamBuffer(uint32_t ch, uint32_t size);                                                    // 0x9a94
        void setStreamParent(int32_t ch, int32_t track, uint32_t size);                                         // 0x11fc4
        void setStreamChild(uint32_t childAndParent, int32_t voice, int32_t track, uint32_t volL, uint32_t volR, uint32_t spuAddress);   // 0xf94c
        int32_t appendStream(int32_t ch, int32_t fileId, int32_t flag);                                         // 0x491c
        void setMibEndOffset(int32_t ch, uint32_t offset, uint32_t where);                                      // 0x199c8 / 0x19a58
        // voices.cpp
        void initCd(int32_t type);                                                                              // 0xf7c8
        void initStreams(uint32_t priority, uint32_t files, uint32_t spotFx, uint32_t threadPriority);          // 0x3648
        void allocFileMemory(uint32_t count);                                                                   // 0x16618
        void allocSpotFxMemory(uint32_t count);                                                                 // 0x16860
        void freeAllSpotFxIds();                                                                                // 0x16950
        void displayStats();                                                                                    // 0x32f0
        void initFastLoad(uint32_t command, uint32_t value);                                                    // 0x18820
        void initSpu();                                                                                         // 0x9bd8
        void voiceReverb(uint32_t voice, bool on);                                                              // 0xe84c / 0xe9ac
        void resetReverb(uint32_t core);                                                                        // 0xe6d8
        void setReverb(uint32_t core, uint32_t mode, uint32_t depthL, uint32_t depthR, uint32_t delay, uint32_t feedback);   // 0x15a04
        void setReverbAreas(uint32_t a, uint32_t b);                                                            // 0x19ae8
        void setPitchOfVoice(uint32_t voice, uint16_t pitch);                                                   // 0x16364
        void clearSlides();                                                                                     // 0x197a8
        void silenceVoices();                                                                                   // 0x17b4c
        void pauseAll();                                                                                        // 0xad38
        void resumeAll();                                                                                       // 0xb3d8
        void pausePcm();                                                                                        // 0x18444
        void continuePcm();                                                                                     // 0x184a4
        void startPcm();                                                                                        // 0x181e8
        uint32_t voiceCore(int32_t voice) const { return uint32_t(voice / 0x18); }                              // 0x171f0
        uint32_t voiceInCore(int32_t voice) const { return uint32_t(voice % 0x18); }                            // 0x17210
        // A5b: the engine, one member per function of the module (names are the image offsets; the translations live in cdread.cpp (group A), xfer.cpp (B) and engine.cpp (C))
#include "ga2/snd/stream_engine_decl.inc"
#include "ga2/snd/stream_engine_a.inc"
#include "ga2/snd/stream_engine_b.inc"
#include "ga2/snd/stream_engine_c.inc"
        uint32_t argU32(const uint16_t *w, int i) const { return uint32_t(w[i]) << 16 | w[i + 1]; }

        scream::IopArena &m_a;
        uint32_t m_scratch = kImageEnd;
        uint32_t m_base;
        Imports &m_io;
        Probe *m_probe = nullptr;
        std::vector<int> m_unsupported;
        uint16_t m_args[0x100] = {};                      // the dispatcher's argument array (its stack frame): keeps the previous message's words
    };
}
