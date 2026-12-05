// Private declarations of group a of the A5b engine translation (helpers that no other group calls). Included in the class body of Driver.
        // the module's inline search of the file table for an id (it is open-coded in 0x4b88, 0x51d4 and 0x9130): the slot index, or 0xffffffff when the id is not in the table
        uint32_t findFileSlot(uint32_t id);
        // memcpy of the module's memory (sysclib 12 is not an import of the replay: it is done in the arena)
        void copyBytes(uint32_t destination, uint32_t source, uint32_t bytes);
        // the three error lines shared by the _AdpcmSetMark* functions (the format of the first one differs)
        void adpcmMarkError(uint32_t format, uint32_t address, uint32_t owner);
