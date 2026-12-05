// init.c of SCREAM (task A3a): the start-up of the sound system, run by the INIT command, and the module's initial data. Translated from SCREAM_D
// (-O0); each function names its debug address and the release offset of its counterpart.
//
// Host changes: the timer and thread of the sound tick (snd_InstallSoundTick) do not exist; the tick is stick.cpp's (task A4b). See the notes in place.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    // The module's initial .data and .bss (SCREAM_D 0x1ed64..0x277b4) for the variables the A3a code owns: gMasterVol (1024 each), gGroupDuckMult
    // (0x10000 each), gStereoOrMono (2), gPanTable (gPanTable1), gVoiceRanges ({0, 47}), gTickMode (-1), gPrefs_ShowMissingSounds (1), gPrefs_Silent (0),
    // and word 0 of the return buffer, which snd_StartEEMessaging sets to -1 when the module registers its command server.
    void Driver::initModuleData()
    {
        m_masterVol.fill(1024);
        m_groupDuckMult.fill(0x10000);
        for (VoiceRange &r : m_valloc.voiceRanges) r = {0, 47};
        m_returnBuffer[0] = -1;
        // r250_buffer is initialised data in the module (the same 250 words in the debug and the release build): the buffer snd_RandInit(12345) makes, with
        // the generator's own LCG seed left at its initial value 1 (DV-115: generated here, not copied from the module; identical word for word)
        randInit(12345);
        m_randSeed = 1;
    }

    // snd_StartSoundSystemEx [SCREAM_D 0xc9b0, release 0x6780]. flags: bit 0 clear shows missing sounds, bit 1 silent, bit 2 skips the libsd set-up,
    // bit 3 sets core attribute 0x800, bit 4 clear sets core attribute 0x80 [code]. -1: already started; otherwise 0 (or the tick installer's error).
    int32_t Driver::startSoundSystemEx(uint32_t flags)
    {
        if (m_tickMode != -1) return -1;
        m_prefsShowMissingSounds = (flags & 0x1) != 0 ? 0 : 1;
        m_prefsSilent = (flags & 0x2) != 0 ? 1 : 0;
        sramInitMalloc();
        initLoader();
        initVoiceAllocator();
        initSoundHandlers();
        initDuckers();
        if ((flags & 0x4) == 0)
        {
            m_sd.init(0);
            // the reverb/effect-area and master-volume registers, as libsd writes them through sceSdSetParam: entry = register | core | voice << 1
            m_sd.setParam(0x800, 0xf00);
            m_sd.setParam(0x801, 0xf0c);
            m_sd.setParam(0x980, 0x3fff);
            m_sd.setParam(0xa80, 0x3fff);
            m_sd.setParam(0xb80, 0);
            m_sd.setParam(0xc80, 0);
            m_sd.setParam(0xb81, 0);
            m_sd.setParam(0xc81, 0);
            m_sd.setParam(0xd81, 0x7fff);
            m_sd.setParam(0xe81, 0x7fff);
            uint16_t attr = 0;
            if ((flags & 0x8) != 0) attr |= 0x800;
            if ((flags & 0x10) == 0) attr |= 0x80;
            m_sd.setCoreAttr(10, attr);
            m_sd.setCoreAttr(2, 0);
            m_sd.setCoreAttr(3, 0);
        }
        m_tickMode = 1;
        const int32_t error = installSoundTick();
        if (error != 0)
        {
            m_tickMode = -1;
            return error;
        }
        setPlaybackMode(2);
        for (int32_t group = 0; group < 15; ++group) setMasterVolume(group, 1024);
        setMasterVolume(16, 1024);
        m_lockMasterTick = 0;
        return 0;
    }

    // snd_InstallSoundTick [init.c, SCREAM_D 0xcc94, release 0x6950]: creates the tick semaphore, the hardware timer (240 Hz) and the tick thread. The
    // host has neither: the timer's start is the tick grid's anchor (stick.cpp: installSoundTickTimer), which the owner of the clock reads through
    // advanceTicks. An installer given in `engine` runs in addition and its return value is the error.
    int32_t Driver::installSoundTick()
    {
        const int32_t error = installSoundTickTimer();
        if (error != 0) return error;
        if (engine.installSoundTick) return engine.installSoundTick();
        return 0;
    }
}
