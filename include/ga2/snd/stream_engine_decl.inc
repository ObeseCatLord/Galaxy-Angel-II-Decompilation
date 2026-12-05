// Generated once from the decompilation (research/native-decomp/stream/stream.c) by the task owner: one declaration per function of the streamer engine (task A5b), named by image offset.
// Types: pointers, `undefined` and unsigned -> uint32_t (IOP addresses are 32-bit values into the arena), int -> int32_t. The translator of a function may change types of its own declaration
// (and must then fix every call site); the decompiled signature is in the comment. Included in the class body of Driver (stream_driver.h).

        // The module calls function pointers it keeps in memory (the stage callbacks of a CD request, image addresses such as 0x19d04, 0x1aa30, 0x16f74, 0x170c0, 0x1710c, 0x17158, 0x171a4,
        // 0x189b0, 0x18a20, 0x193f4): the host dispatches on the image offset. Group A implements it, with the thunks (no decompilation: read the disassembly); the other groups call it.
        // CONTRACT: the pointers in memory (0x1f244, 0x1f2cc) and the pointer arguments (f_9340's a3, f_881c's a4, f_4b88's a7) are IOP ADDRESSES, i.e. `at(0x16f74)`, as the
        // real module stores them; callStage takes the pointer minus the module's base (`ptr - m_base`). The entries: 0x16f74 0x17020 0x1706c 0x170c0 0x1710c 0x17158 0x171a4 0x189b0
        // 0x18a20 0x193f4 0x19d04 0x1aa30; anything else (a null pointer included) is notTranslated.
        uint32_t callStage(uint32_t imageOffset, uint32_t a0, uint32_t a1, uint32_t a2);

        // ---- group A (cdread.cpp): CD read, segments, the CD stage callbacks and the ADPCM end marks
        uint32_t f_4b88(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, int32_t a6, uint32_t a7);   // decompiled: undefined4 F_4b88(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,       undefined4 param_5,int param_6,undefined4 param_7)
        uint32_t f_4dec();   // decompiled: undefined4 F_4dec(void)
        void f_4f84(int32_t a1);   // decompiled: void F_4f84(int param_1)
        void f_51d4();   // decompiled: void F_51d4(void)
        void f_60d4();   // decompiled: void F_60d4(void)
        void f_6320();   // decompiled: void F_6320(void)
        void f_9130(int32_t a1);   // decompiled: void F_9130(int param_1)
        uint32_t f_9340(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: undefined4 F_9340(int param_1,int param_2,code *param_3)
        void f_7cc0(int32_t a1);   // decompiled: void F_7cc0(int param_1)
        void f_16d3c(int32_t a1);   // decompiled: void F_16d3c(int param_1)
        void f_16e24();   // decompiled: void F_16e24(void)
        uint32_t f_1a1dc(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: undefined4 F_1a1dc(undefined4 param_1,int param_2,int param_3)
        uint32_t f_1a124(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: undefined4 F_1a124(undefined4 param_1,int param_2,int param_3)
        uint32_t f_1a294(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: undefined4 F_1a294(undefined4 param_1,int param_2,int param_3)
        uint32_t f_1a34c(uint32_t a1, int32_t a2);   // decompiled: undefined4 F_1a34c(undefined4 param_1,int param_2)
        uint32_t f_1a3f4(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: undefined4 F_1a3f4(undefined4 param_1,int param_2,int param_3)
        uint32_t f_1a070(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: undefined4 F_1a070(undefined4 param_1,int param_2,int param_3)
        void f_1a678();   // decompiled: void F_1a678(void)
        void f_1a6d4();   // decompiled: void F_1a6d4(void)
        void f_19d04();   // decompiled: void F_19d04(void)
        uint32_t f_1aab4(int32_t a1);   // decompiled: int * F_1aab4(int param_1)
        void f_1a904(int32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);   // decompiled: void F_1a904(char param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,             undefined4 param_5)
        void f_1a558();   // decompiled: void F_1a558(void)
        // the stage callbacks (code pointers kept in memory; no decompilation for these: disassembled), reached through callStage
        void f_16f74();   // no decompilation: stage callback, the stream's buffer fill was requested (status 5)
        void f_17020();   // no decompilation: stage callback
        void f_1706c();   // no decompilation: stage callback (no reference to it is known in the module)
        void f_170c0();   // no decompilation: stage callback
        void f_1710c();   // no decompilation: stage callback
        void f_17158();   // no decompilation: stage callback
        void f_171a4();   // no decompilation: stage callback
        void f_189b0();   // no decompilation: stage callback caller of F_881c
        void f_18a20();   // no decompilation: stage callback caller of F_881c
        void f_193f4();   // no decompilation: stage callback caller of F_881c
        uint32_t f_1a9c0(int32_t a1);   // no decompilation: takes the pending end offset of a stream whose segment ended (no caller is known)
        void f_1aa30();   // no decompilation: second stage callback entry after 0x1a9c0

        // ---- group B (xfer.cpp): the SPU transfer machinery, PCM layout, the delivery to the EE
        void f_7d98(uint32_t a1, int32_t a2, int32_t a3, int32_t a4);   // decompiled: void F_7d98(uint param_1,int param_2,int param_3,int param_4)
        void f_8230(int32_t a1, uint32_t a2, uint32_t a3);   // decompiled: void F_8230(int param_1,uint param_2,undefined4 param_3)
        uint32_t f_8398(int32_t a1, uint32_t a2);   // decompiled: undefined4 F_8398(int param_1,int *param_2)
        void f_85c4(int32_t a1, int32_t a2, int32_t a3);   // decompiled: void F_85c4(int param_1,int param_2,int param_3)
        void f_881c(uint32_t a1, int32_t a2, int32_t a3, uint32_t a4);   // decompiled: void F_881c(uint param_1,int param_2,int param_3,code *param_4)
        void f_12c14(int32_t a1);   // decompiled: void F_12c14(int param_1)
        void f_1288c(uint32_t a1, uint32_t a2, uint32_t a3);   // decompiled: void F_1288c(uint *param_1,uint *param_2,uint param_3)
        void f_a0(uint32_t a1, uint32_t a2, int32_t a3);   // decompiled: void F_a0(uint *param_1,uint *param_2,int param_3)
        void f_132e0(int32_t a1, uint32_t a2, int32_t a3, uint32_t a4);   // decompiled: void F_132e0(int param_1,undefined4 param_2,int param_3,undefined4 param_4)
        void f_13488(int32_t a1);   // decompiled: void F_13488(int param_1)
        uint32_t f_13550();   // decompiled: undefined4 F_13550(void)
        void f_136b8(uint32_t a1);   // decompiled: void F_136b8(uint param_1)
        bool f_138b8(uint32_t a1, int32_t a2, uint32_t a3);   // decompiled: bool F_138b8(undefined4 param_1,int param_2,int param_3)
        void f_13a4c(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_13a4c(int param_1,int param_2,int param_3)
        uint32_t f_13d00(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: undefined4 F_13d00(int param_1,int param_2,int param_3)
        uint32_t f_13f00(int32_t a1);   // decompiled: undefined4 F_13f00(int param_1)
        void f_14044(int32_t a1, uint32_t a2);   // decompiled: void F_14044(int param_1,int param_2)
        uint32_t f_141dc(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: undefined4 F_141dc(int param_1,undefined4 param_2,int param_3)
        void f_1433c(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_1433c(int param_1,int param_2,int param_3)
        void f_14514(int32_t a1, uint32_t a2, uint32_t a3);   // decompiled: void F_14514(int param_1,uint param_2,undefined4 *param_3)
        void f_146c8(int32_t a1, uint32_t a2);   // decompiled: void F_146c8(int param_1,int param_2)
        void f_147f4(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_147f4(int param_1,int param_2,int param_3)
        void f_14c54();   // decompiled: void F_14c54(void)
        void f_18c78(uint32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_18c78(undefined4 param_1,int param_2,int param_3)
        void f_18d08(uint32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_18d08(undefined4 param_1,int param_2,undefined4 *param_3)
        void f_18de4(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_18de4(int param_1,uint param_2,int param_3)
        uint32_t f_18ee8(int32_t a1);   // decompiled: void F_18ee8(int param_1)
        bool f_18f5c(int32_t a1, uint32_t a2);   // decompiled: bool F_18f5c(int param_1,int param_2)
        uint32_t f_18fec(int32_t a1, uint32_t a2);   // decompiled: undefined4 F_18fec(int param_1,int param_2)
        uint32_t f_1909c(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: undefined4 F_1909c(int param_1,int param_2,int param_3)
        bool f_19164(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: bool F_19164(undefined4 param_1,undefined4 param_2,undefined4 param_3)
        void f_191f0(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_191f0(int param_1,int param_2,int param_3)
        void f_1925c(uint32_t a1, uint32_t a2, uint32_t a3);   // decompiled: void F_1925c(undefined4 param_1,uint param_2,int param_3)
        uint32_t f_174b0(uint32_t a1, uint32_t a2, uint32_t a3);   // decompiled: undefined4 F_174b0(undefined4 param_1,undefined4 param_2,undefined4 param_3)
        int32_t f_12d84(uint32_t a1, uint32_t a2, int32_t a3, uint32_t a4);   // decompiled: int F_12d84(uint param_1,undefined4 param_2,int param_3,undefined4 param_4)
        void f_17cb8(int32_t a1, uint32_t a2, int32_t a3, int32_t a4, uint32_t a5);   // decompiled: void F_17cb8(int param_1,undefined4 param_2,int param_3,int param_4,undefined4 param_5)
        void f_19f28(int32_t a1, int32_t a2, uint32_t a3);   // decompiled: void F_19f28(int param_1,int param_2,undefined4 param_3)
        void f_19fb0(int32_t a1);   // decompiled: void F_19fb0(int param_1)
        uint32_t f_1a4b4(int32_t a1, uint32_t a2);   // decompiled: undefined4 F_1a4b4(int param_1,uint param_2)
        int32_t f_1a50c(int32_t a1);   // decompiled: int F_1a50c(int param_1)
        void f_18948(int32_t a1, uint32_t a2);   // decompiled: void F_18948(int param_1,undefined4 param_2)

        // ---- group C (engine.cpp): the streamer pass and the per-channel state machine, key on, volume slides, SFX end
        void f_6e24(int32_t a1);   // decompiled: void F_6e24(int param_1)
        void f_6f54(int32_t a1);   // decompiled: void F_6f54(int param_1)
        void f_7154(int32_t a1, int32_t a2);   // decompiled: void F_7154(int param_1,int param_2)
        void f_740c(int32_t a1);   // decompiled: void F_740c(int param_1)
        uint32_t f_7528();   // decompiled: undefined4 F_7528(void)
        void f_7948();   // decompiled: void F_7948(void)
        void f_7a90(int32_t a1);   // decompiled: void F_7a90(int param_1)
        int32_t f_4170(int32_t a1, int32_t a2, int32_t a3, uint32_t a4, uint32_t a5);   // decompiled: int F_4170(int param_1,int param_2,int param_3,undefined1 param_4,undefined4 param_5)
        int32_t f_15560();   // decompiled: int F_15560(void)
        uint32_t f_19b64(uint32_t a1, uint32_t a2);   // decompiled: uint F_19b64(uint param_1,uint param_2)
        void f_e278(uint32_t a1, uint32_t a2, uint32_t a3);   // decompiled: void F_e278(uint param_1,uint param_2,undefined2 param_3)
        void f_e43c();   // decompiled: void F_e43c(void)
        void f_e530();   // decompiled: void F_e530(void)
        uint32_t f_ddb0(int32_t a1, int32_t a2);   // decompiled: undefined4 F_ddb0(int param_1,int param_2)
        uint32_t f_fe9c(int32_t a1);   // decompiled: undefined4 F_fe9c(int param_1)
        void f_16ed8(int32_t a1);   // decompiled: void F_16ed8(int param_1)
        uint32_t f_112b8(uint32_t a1, int32_t a2);   // decompiled: undefined4 F_112b8(uint param_1,int param_2)
        void f_14e70(uint32_t a1, int32_t a2, int32_t a3);   // decompiled: void F_14e70(uint param_1,int param_2,int param_3)
        uint32_t f_15054(int32_t a1, int32_t a2);   // decompiled: undefined4 F_15054(int param_1,int param_2)
        void f_196ec();   // decompiled: void F_196ec(void)
        int32_t f_196ac(int32_t a1);   // decompiled: int F_196ac(int param_1)
        void f_1621c(uint32_t a1, uint32_t a2, uint32_t a3, int32_t a4);   // decompiled: void F_1621c(uint param_1,undefined2 param_2,undefined2 param_3,int param_4)
        uint32_t f_16028(uint32_t a1, uint32_t a2);   // decompiled: undefined4 F_16028(undefined4 param_1,undefined4 *param_2)
        void f_18800();   // decompiled: void F_18800(void)
        void f_2b40();   // decompiled: void F_2b40(void)
        void f_2dd8();   // decompiled: void F_2dd8(void)
        void f_2d50();   // decompiled: void F_2d50(void)

