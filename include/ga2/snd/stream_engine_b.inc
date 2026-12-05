// Private declarations of group b of the A5b engine translation (helpers that no other group calls). Included in the class body of Driver.
        // the pending IOP -> SPU transfer record (image 0x21d10..) and the channel's copy of it (0x23374..), set the same way at 0x13d00, 0x1433c, 0x14514 and 0x1909c
        void setPendingXfer(uint32_t ch, uint32_t source, uint32_t destination, uint32_t size);
        // sysclib memset on the module's memory (not an import: done natively)
        void memsetIop(uint32_t address, uint8_t value, uint32_t bytes);
        // the 16 bytes of stack that 0x174b0 builds its sceSifSetDma descriptor in: a scratch area just past the module's image (stack memory is outside the module's state; it is
        // written through the arena directly, not through the probe)
        uint32_t sifDescriptorScratch() const { return at(m_scratch); }
        // one 0x200-byte block of the PCM auto-DMA layout copy (0x1288c): 32 words, 4 words at a time, unaligned allowed
        void copyBlock512(uint32_t source, uint32_t destination);
