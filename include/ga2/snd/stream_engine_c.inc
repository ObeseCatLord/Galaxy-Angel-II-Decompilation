// Private declarations of group c of the A5b engine translation (helpers that no other group calls). Included in the class body of Driver.
        // the entry selector of a voice in the libsd parameter space (core | voice-in-core << 1): the module computes it inline with 0x171f0 and 0x17210
        uint32_t voiceSelector(uint32_t voice) { return voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) << 1; }
        // the voice set-up that the key-on (image 0xfe9c) repeats for a voice and for each of its extra voices: volume, pitch, the two ADSR words and the start address
        void keyOnVoiceSetup(uint32_t voice, uint32_t volumeL, uint32_t volumeR, uint32_t pitch, uint32_t adsr, uint32_t address);
        // the variant with volumes 0 (and the volume-slide flag set), the ADSR words 0xff / 0x1fc0 and the start address 0x5000
        void keyOnVoiceSilent(uint32_t voice, uint32_t pitch);
