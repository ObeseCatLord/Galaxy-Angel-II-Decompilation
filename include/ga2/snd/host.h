#pragma once
// The narrow interface between the translated SCREAM driver (src/snd/scream) and what it runs on (scream-design.md section 4):
// guest memory it reads banks from, and the sound library it calls. Everything that touches the runtime lives behind these two
// classes, so the translated code has no game data and no runtime dependency.
//
// The driver's own memory is IopArena (iop_arena.h); the SPU2 is reached only through SdApi (libsd, as host code: libsd_host.h).
#include "ga2/snd/libsd_host.h"

#include <cstdint>

namespace ga2::snd::scream
{
    // The EE's memory, as the driver reads it with sceSifGetOtherData (snd_ReadBytesFromEE). false: the range is not readable
    // (the original's SIF transfer fails and the load aborts with cause "load error 257").
    class EeMemory
    {
    public:
        virtual ~EeMemory() = default;
        virtual bool read(uint32_t eeAddress, void *destination, uint32_t bytes) = 0;
    };

    // The libsd entry points the driver uses so far: SetTransIntrHandler 26 and VoiceTrans 17 (the loader), Init 4, SetParam 5 and SetCoreAttr 11
    // (the start-up and the master volume), GetParam 6, SetSwitch 7, GetSwitch 8, SetAddr 9 and Note2Pitch 13 (the voices and the tick). Calls are made in the order of the original
    // so that a recording implementation (tests) sees the same sequence as the real module's import log. SdApi is a virtual
    // interface rather than LibSd itself because the later tasks need a recording seam at exactly this boundary (design 10, L1).
    class SdApi
    {
    public:
        virtual ~SdApi() = default;
        virtual void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) = 0;
        virtual int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t spuAddress, uint32_t size) = 0;
        virtual int32_t init(int flag) = 0;                                       // sceSdInit (ordinal 4)
        virtual void setParam(uint32_t entry, uint16_t value) = 0;                // sceSdSetParam (5)
        virtual int32_t setCoreAttr(uint32_t entry, uint16_t value) = 0;          // sceSdSetCoreAttr (11)
        // task A4b (voices and the tick)
        virtual uint16_t getParam(uint32_t entry) = 0;                            // sceSdGetParam (6): the tick reads the voices' envelopes
        virtual void setSwitch(uint32_t entry, uint32_t value) = 0;               // sceSdSetSwitch (7): key on / off, noise, mixing
        virtual uint32_t getSwitch(uint32_t entry) = 0;                           // sceSdGetSwitch (8)
        virtual void setAddr(uint32_t entry, uint32_t value) = 0;                 // sceSdSetAddr (9): a voice's start address
        virtual uint16_t note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine) = 0;   // sceSdNote2Pitch (13)
    };

    // SdApi over the host libsd shim.
    class LibSdApi final : public SdApi
    {
    public:
        explicit LibSdApi(LibSd &sd) : m_sd(sd) {}
        void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) override
        {
            (void)m_sd.SetTransIntrHandler(channel, std::move(callback), argument);
        }
        int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t spuAddress, uint32_t size) override
        {
            return m_sd.VoiceTrans(channel, mode, data, spuAddress, size);
        }
        int32_t init(int flag) override { return m_sd.Init(flag); }
        void setParam(uint32_t entry, uint16_t value) override { m_sd.SetParam(entry, value); }
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override { return m_sd.SetCoreAttr(entry, value); }
        uint16_t getParam(uint32_t entry) override { return m_sd.GetParam(entry); }
        void setSwitch(uint32_t entry, uint32_t value) override { m_sd.SetSwitch(entry, value); }
        uint32_t getSwitch(uint32_t entry) override { return m_sd.GetSwitch(entry); }
        void setAddr(uint32_t entry, uint32_t value) override { m_sd.SetAddr(entry, value); }
        uint16_t note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine) override
        {
            return LibSd::Note2Pitch(centerNote, centerFine, note, fine);
        }

    private:
        LibSd &m_sd;
    };
}
