// orig mugen-1 0x18f618, eigou-1 0x194c68, eigou-2 0x190178; cluster C02212
#include "ga2gen.h"
#include "ga2/assert_trap.h"
#include <immintrin.h>
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

void C02212(gptr<void> self, gptr<const char> path)
{
    struct C02212DiscLayout122
    {
        uint32_t ownedSlot, selectorValue, selectedWrapper, alternateWrapper;
        uint32_t sceneMapSlot, resourceField, gateOffset;
        uint32_t firstSection, firstKey, secondSection, thirdSection, format;
        uint32_t floatKeys[6], floatFields[6];
        uint32_t intKeys[4], intFields[4];
        uint32_t finalFloatKey, finalFloatField;
        uint32_t extraKeys[10];
        uint32_t tableCountOffset, tableCountFactor, tableScaleA, tableScaleB;
    };
#if GA2_DISC_IS(MUGEN_1)
    constexpr C02212DiscLayout122 modelLayout{
        0x684u,
        0x0au,
        0x6b0u,
        0x688u,
        0x2e8fbcu,
        0x388u,
        0x558u,
        0x2fe840u,
        0x2fe848u,
        0x2fe850u,
        0x2fe860u,
        0x2fe870u,
        {0x2fe880u, 0x2fe888u, 0x2fe898u, 0x2fe8a0u, 0x2fe8a8u, 0x2fe8b0u},
        {0x2bcu, 0x2c0u, 0x2c4u, 0x2c8u, 0x2ccu, 0x2d0u},
        {0x2fe8b8u, 0x2fe8c8u, 0x2fe8d8u, 0x2fe8e8u},
        {0x2d4u, 0x2d8u, 0x2dcu, 0x2e0u},
        0x2fe8f8u,
        0x2e4u,
        {0x2fe908u, 0x2fe918u, 0x2fe928u, 0x2fe938u, 0x2fe948u, 0x2fe958u, 0x2fe968u, 0x2fe978u, 0x2fe980u, 0x2fe988u},
        0x5a8u,
        9u,
        0x5bcu,
        0x5b0u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr C02212DiscLayout122 modelLayout{
        0x764u,
        0x14u,
        0x790u,
        0x768u,
        0x2f7070u,
        0x3a8u,
        0x600u,
        0x30cd80u,
        0x30cd88u,
        0x30cd90u,
        0x30cda0u,
        0x30cdb0u,
        {0x30cdc0u, 0x30cdc8u, 0x30cdd8u, 0x30cde0u, 0x30cde8u, 0x30cdf0u},
        {0x2d0u, 0x2d4u, 0x2d8u, 0x2dcu, 0x2e0u, 0x2e4u},
        {0x30cdf8u, 0x30ce08u, 0x30ce18u, 0x30ce28u},
        {0x2e8u, 0x2ecu, 0x2f0u, 0x2f4u},
        0x30ce38u,
        0x2f8u,
        {0x30ce48u, 0x30ce58u, 0x30ce68u, 0x30ce78u, 0x30ce88u, 0x30ce98u, 0x30cea8u, 0x30ceb8u, 0x30cec0u, 0x30cec8u},
        0x654u,
        11u,
        0x668u,
        0x65cu};
#elif GA2_DISC_IS(EIGOU_2)
    constexpr C02212DiscLayout122 modelLayout{
        0x684u,
        0x0au,
        0x6b0u,
        0x688u,
        0x2ea06cu,
        0x388u,
        0x558u,
        0x2ffc70u,
        0x2ffc78u,
        0x2ffc80u,
        0x2ffc90u,
        0x2ffca0u,
        {0x2ffcb0u, 0x2ffcb8u, 0x2ffcc8u, 0x2ffcd0u, 0x2ffcd8u, 0x2ffce0u},
        {0x2bcu, 0x2c0u, 0x2c4u, 0x2c8u, 0x2ccu, 0x2d0u},
        {0x2ffce8u, 0x2ffcf8u, 0x2ffd08u, 0x2ffd18u},
        {0x2d4u, 0x2d8u, 0x2dcu, 0x2e0u},
        0x2ffd28u,
        0x2e4u,
        {0x2ffd38u, 0x2ffd48u, 0x2ffd58u, 0x2ffd68u, 0x2ffd78u, 0x2ffd88u, 0x2ffd98u, 0x2ffda8u, 0x2ffdb0u, 0x2ffdb8u},
        0x5a8u,
        9u,
        0x5bcu,
        0x5b0u};
#else
#error C02212 is present only on Mugen-1, Eigou-1, and Eigou-2
#endif
    const uint32_t selfAddr = self.addr;
    const uint32_t pathAddr = path.addr;
    ::ga2::GuestFrame frame(0x4a0u);
    const uint32_t sp = frame.addr();
    for (uint32_t reg = 16u; reg <= 23u; ++reg)
        w114::save(frame, 0x3f0u + 8u * (reg - 16u), reg);
    w114::save(frame, 0x430u, 30u);
    w114::save(frame, 0x438u, 31u);
    for (uint32_t reg = 20u; reg <= 31u; ++reg)
        ::ga2::store<float>(sp + 0x440u + 8u * (reg - 20u), ::ga2::g_env.ctx->f[reg]);

    const auto modelCallAdjusted = [](uint32_t object, uint32_t slot) -> uint32_t {
        const uint32_t vtable = ::ga2::load<uint32_t>(object);
        const int32_t adjust = ::ga2::load<int16_t>(vtable + slot);
        const uint32_t target = ::ga2::load<uint32_t>(vtable + slot + 4u);
        return ::ga2::call<uint32_t(::ga2::gptr<void>)>(target,
                                                        ::ga2::gptr<void>(object + static_cast<uint32_t>(adjust)));
    };

    // The path copy is the delay slot of the old-wrapper branch and happens on
    // both edges. The existing wrapper is released only when its slot is nonzero.
    if (::ga2::load<uint32_t>(selfAddr + modelLayout.ownedSlot) != 0u)
        Game_ReleaseSubObject_C02216(::ga2::gptr<void>(selfAddr));
    const uint32_t modelSelectorPtr = selfAddr + 0x16cu;
    ::ga2::store<uint32_t>(sp + 0x3a0u, modelSelectorPtr);
    const uint32_t modelSelector = ::ga2::load<uint32_t>(modelSelectorPtr);
    const uint32_t modelWrapper =
        selfAddr +
        (modelSelector == modelLayout.selectorValue ? modelLayout.selectedWrapper : modelLayout.alternateWrapper);
    if (modelSelector == modelLayout.selectorValue)
        ::ga2::store<uint32_t>(modelWrapper + 0x58u, selfAddr);
    ::ga2::store<uint32_t>(selfAddr + modelLayout.ownedSlot, modelWrapper);

    const uint32_t modelOwned = ::ga2::load<uint32_t>(selfAddr + modelLayout.ownedSlot);
    ::ga2::store<uint32_t>(sp + 0x3a8u, 0u);
    {
        const uint32_t slot = load<uint32_t>(modelOwned) + 0x10u;
        ::ga2::call<void(gptr<void>, gptr<const char>)>(
            load<uint32_t>(slot + 4u), gptr<void>(modelOwned + static_cast<uint32_t>(load<int16_t>(slot))), path);
    }
    ::ga2::store<uint32_t>(modelCallAdjusted(load<uint32_t>(selfAddr + modelLayout.ownedSlot), 0x80u), 1u);
    ::ga2::store<uint32_t>(modelCallAdjusted(load<uint32_t>(selfAddr + modelLayout.ownedSlot), 0x88u), 0u);
    ::ga2::store<uint32_t>(modelCallAdjusted(load<uint32_t>(selfAddr + modelLayout.ownedSlot), 0x90u), 1u);
    ::ga2::store<uint32_t>(modelCallAdjusted(load<uint32_t>(selfAddr + modelLayout.ownedSlot), 0x60u), 0u);
    ::ga2::store<uint32_t>(sp + 0x3a4u, modelCallAdjusted(load<uint32_t>(selfAddr + modelLayout.ownedSlot), 0xa8u));

    const uint32_t modelSceneMapValue = ::ga2::load<uint32_t>(modelLayout.sceneMapSlot);
    const uint32_t modelMapAttribute = Game_GetSceneMapAttribute_C01721(static_cast<uint64_t>(modelSceneMapValue),
                                                                        ::ga2::load<int32_t>(selfAddr + 0x170u));
    for (uint32_t off : {0x3acu, 0x3b0u, 0x3b4u})
        store<uint32_t>(sp + off, modelMapAttribute);
    for (uint32_t i = 0; i != 4u; ++i)
        ::ga2::store<uint32_t>(sp + i * 4u, modelMapAttribute);

    const uint32_t modelReaderAddr = sp + 0x10u;
    const ::ga2::gptr<::ga2::types::CIdxRead> modelReader(modelReaderAddr);
    CIdxRead_CIdxRead(::ga2::gptr<void>(modelReaderAddr));
    (void)C00234(::ga2::gptr<void>(modelReaderAddr), ::ga2::gptr<const char>(pathAddr), uint64_t{0});

    // The first two section misses fall through to the following open. The third
    // miss jumps to the per-disc defaults block (M1 0x18fb80, E1 0x1951d0,
    // E2 0x1906e0). The stack +0x3a8 flag gates the later dimension-key section.
    if (CIdxRead_OpenSection(modelReader, ::ga2::gptr<const char>(modelLayout.firstSection)) != 0)
    {
        const int32_t value = CIdxRead_GetIntFromKey(modelReader, ::ga2::gptr<const char>(modelLayout.firstKey), 0);
        ::ga2::store<int32_t>(sp + 0x3a8u, value);
    }
    if (CIdxRead_OpenSection(modelReader, ::ga2::gptr<const char>(modelLayout.secondSection)) != 0)
    {
        const int32_t value = CIdxRead_GetIntFromKey(modelReader, ::ga2::gptr<const char>(modelLayout.firstKey), 0);
        ::ga2::store<int32_t>(selfAddr + modelLayout.resourceField, value);
    }

    uint32_t modelFp = modelMapAttribute;
    uint32_t modelS7 = modelMapAttribute;
    uint32_t modelS4 = modelMapAttribute;
    uint32_t modelS3 = modelMapAttribute;
    uint32_t modelS2 = modelMapAttribute;
    if (CIdxRead_OpenSection(modelReader, ::ga2::gptr<const char>(modelLayout.thirdSection)) == 0)
    {
        // Equivalent to the listing's branch to its model-default block.
        const float one = 1.0f;
        ::ga2::store<uint32_t>(sp + 0x3dcu, selfAddr + modelLayout.floatFields[0]);
        ::ga2::store<uint32_t>(sp + 0x3e0u, selfAddr + modelLayout.floatFields[1]);
        ::ga2::store<uint32_t>(sp + 0x3e4u, selfAddr + modelLayout.floatFields[4]);
        ::ga2::g_env.ctx->f[0] = one;
        for (uint32_t field : modelLayout.floatFields)
            ::ga2::store<float>(selfAddr + field, one);
        for (uint32_t field : modelLayout.intFields)
            ::ga2::store<uint32_t>(selfAddr + field, 0u);
        ::ga2::store<float>(selfAddr + modelLayout.finalFloatField, one);
    }
    else
    {
        ::ga2::gptr<const char> selectedPath = CIdxRead_GetStrPtrFromIdx(modelReader, 0, ::ga2::gptr<const char>(0u));
        if (::ga2::load<uint32_t>(selfAddr + 0x170u) == 2u)
        {
            const uint32_t global = ::ga2::load<uint32_t>(modelLayout.sceneMapSlot);
            if (::ga2::load<uint32_t>(global + modelLayout.gateOffset) != 0u)
                selectedPath = CIdxRead_GetStrPtrFromIdx(modelReader, 1, selectedPath);
        }

        const uint32_t modelModelReaderAddr = sp + 0x30u;
        const ::ga2::gptr<::ga2::types::CIdxRead> modelModelReader(modelModelReaderAddr);
        ::ga2::store<uint32_t>(sp + 0x3dcu, selfAddr + modelLayout.floatFields[0]);
        CIdxRead_CIdxRead(::ga2::gptr<void>(modelModelReaderAddr));
        (void)C00234(::ga2::gptr<void>(modelModelReaderAddr), selectedPath, uint64_t{0});

        // snprintf's f12..f19 arguments are live EE FPU registers at this call.
        const uint32_t modelFormat = sp + 0x50u;
        const uint32_t modelT0 = selfAddr + modelLayout.floatFields[0];
        const uint32_t modelT1 = selfAddr + modelLayout.floatFields[1];
        const uint64_t modelT2 = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[10]));
        const uint64_t modelT3 = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[11]));
        ::ga2::store<uint32_t>(sp + 0x3e0u, selfAddr + modelLayout.floatFields[1]);
        (void)Libc_snprintf(::ga2::gptr<void>(modelFormat), uint64_t{0x100u},
                            ::ga2::gptr<const char>(modelLayout.format), static_cast<uint64_t>(modelMapAttribute),
                            static_cast<uint64_t>(modelT0), static_cast<uint64_t>(modelT1), modelT2, modelT3,
                            ::ga2::g_env.ctx->f[12], ::ga2::g_env.ctx->f[13], ::ga2::g_env.ctx->f[14],
                            ::ga2::g_env.ctx->f[15], ::ga2::g_env.ctx->f[16], ::ga2::g_env.ctx->f[17],
                            ::ga2::g_env.ctx->f[18], ::ga2::g_env.ctx->f[19]);
        ::ga2::g_env.ctx->f[20] = 1.0f;
        ::ga2::store<uint32_t>(sp + 0x3e4u, selfAddr + modelLayout.floatFields[4]);
        (void)CIdxRead_OpenSection(modelModelReader, ::ga2::gptr<const char>(modelFormat));

        for (uint32_t i = 0; i != 6u; ++i)
        {
            const float value = CIdxRead_GetFloatFromKey_C00267(
                modelModelReader, ::ga2::gptr<const char>(modelLayout.floatKeys[i]), 1.0f);
            ::ga2::store<float>(selfAddr + modelLayout.floatFields[i], value);
        }
        constexpr int32_t intDefaults[4] = {10, 25, 10, 25};
        for (uint32_t i = 0; i != 4u; ++i)
        {
            const int32_t value = CIdxRead_GetIntFromKey(
                modelModelReader, ::ga2::gptr<const char>(modelLayout.intKeys[i]), intDefaults[i]);
            ::ga2::store<int32_t>(selfAddr + modelLayout.intFields[i], value);
        }
        const float finalFloat =
            CIdxRead_GetFloatFromKey_C00267(modelModelReader, ::ga2::gptr<const char>(modelLayout.finalFloatKey), 1.0f);
        ::ga2::store<float>(selfAddr + modelLayout.finalFloatField, finalFloat);

        if (::ga2::load<uint32_t>(sp + 0x3a8u) != 0u &&
            CIdxRead_OpenSection(modelModelReader, ::ga2::gptr<const char>(modelLayout.firstSection)) != 0)
        {
            // s0 still holds the fifth float key from the earlier lookup.
            uint32_t modelSum = modelMapAttribute + static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                modelModelReader, gptr<const char>(modelLayout.floatKeys[4]), 0));
            ::ga2::store<uint32_t>(sp + 0x3acu, modelSum);
            int32_t key =
                CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[0]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            ::ga2::store<uint32_t>(sp + 0x3b0u, modelSum);
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[1]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            ::ga2::store<uint32_t>(sp + 0x3b4u, modelSum);
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[2]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            modelFp = modelSum;
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[3]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            modelS7 = modelSum;
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[4]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            modelS4 = modelSum;
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[5]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            modelS3 = modelSum;
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[6]), 0);
            modelSum = modelMapAttribute + static_cast<uint32_t>(key);
            modelS2 = modelSum;
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[7]), 0);
            ::ga2::store<uint32_t>(sp + 0x00u, ::ga2::load<uint32_t>(sp + 0x00u) + static_cast<uint32_t>(key));
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[8]), 0);
            ::ga2::store<uint32_t>(sp + 0x04u, ::ga2::load<uint32_t>(sp + 0x04u) + static_cast<uint32_t>(key));
            key = CIdxRead_GetIntFromKey(modelModelReader, ::ga2::gptr<const char>(modelLayout.extraKeys[9]), 0);
            ::ga2::store<uint32_t>(sp + 0x08u, ::ga2::load<uint32_t>(sp + 0x08u) + static_cast<uint32_t>(key));
        }
        CIdxRead_Delete_C00251(::ga2::gptr<void>(modelModelReaderAddr), 2u);
    }

    // Read the exact signed integer values consumed by the EE cvt.s.w sequence.
    const auto modelMinusTwo = [](uint32_t value) -> int32_t { return static_cast<int32_t>(value - 2u); };
    const int32_t modelMinA = modelMinusTwo(::ga2::load<uint32_t>(sp + 0x3acu));
    const int32_t modelMinB = modelMinusTwo(modelS4);
    const int32_t modelMinC = modelMinusTwo(modelS3);
    const int32_t modelMinD = modelMinusTwo(::ga2::load<uint32_t>(sp + 0x3b0u));
    const int32_t modelMinE = modelMinusTwo(::ga2::load<uint32_t>(sp + 0x3b4u));
    const int32_t modelMinF = modelMinusTwo(modelFp);
    const int32_t modelMinG = modelMinusTwo(modelS7);
    const int32_t modelMinH = modelMinusTwo(modelS2);
    const float modelScale = ::ga2::floatFromBits(0x3dccccccu);
    const float modelOne = ::ga2::floatFromBits(0x3f800000u);
    const float modelA = static_cast<float>(modelMinA) * modelScale;
    const float modelB = static_cast<float>(modelMinB) * modelScale;
    const float modelC = static_cast<float>(modelMinC) * modelScale;
    const float modelD = static_cast<float>(modelMinD) * modelScale;
    const float modelE = static_cast<float>(modelMinE) * modelScale;
    const float modelF = static_cast<float>(modelMinF) * modelScale;
    const float modelG = static_cast<float>(modelMinG) * modelScale;
    const float modelH = static_cast<float>(modelMinH) * modelScale;
    float modelF8 = modelOne - modelA;
    float modelF3 = modelB + modelOne;
    float modelF2 = modelC + modelOne;
    float modelF28 = modelD + modelOne;
    float modelF29 = modelOne - modelE;
    float modelF30 = modelF + modelOne;
    float modelF31 = modelG + modelOne;
    float modelF21 = modelH + modelOne;
    ::ga2::store<float>(sp + 0x3b8u, modelF8);
    ::ga2::store<float>(sp + 0x3bcu, modelF3);
    ::ga2::store<float>(sp + 0x3c0u, modelF2);
    ::ga2::g_env.ctx->f[8] = modelF8;
    ::ga2::g_env.ctx->f[3] = modelF3;
    ::ga2::g_env.ctx->f[2] = modelF2;
    ::ga2::g_env.ctx->f[28] = modelF28;
    ::ga2::g_env.ctx->f[29] = modelF29;
    ::ga2::g_env.ctx->f[30] = modelF30;
    ::ga2::g_env.ctx->f[31] = modelF31;
    ::ga2::g_env.ctx->f[21] = modelF21;

    // The table walk is shared; Eigou-1's listing forms count*11 while the
    // other two form count*9. All arithmetic wraps as EE 32-bit unsigned math.
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const auto value = modelMinusTwo(load<uint32_t>(sp + i * 4u));
        store<float>(sp + 0x150u + i * 4u, static_cast<float>(value) * modelScale + 1.0f);
    }
    const uint32_t modelGlobal = ::ga2::load<uint32_t>(modelLayout.sceneMapSlot);
    const uint32_t modelSelectedIndex = ::ga2::load<uint32_t>(selfAddr + 0x174u);
    const uint32_t modelTableCount = ::ga2::load<uint32_t>(modelGlobal + modelLayout.tableCountOffset);
    const uint32_t modelTableRows = modelTableCount * modelLayout.tableCountFactor;
    const uint32_t modelTableCell = modelGlobal + (modelTableRows << 2) + (modelSelectedIndex << 2);
    modelF29 = modelF29 * ::ga2::load<float>(modelTableCell + modelLayout.tableScaleA);
    modelF28 = modelF28 * ::ga2::load<float>(modelTableCell + modelLayout.tableScaleB);
    ::ga2::g_env.ctx->f[29] = modelF29;
    ::ga2::g_env.ctx->f[28] = modelF28;

    ::ga2::store<uint32_t>(sp + 0x174u, 0u);
    ::ga2::store<uint32_t>(sp + 0x178u, 0u);
    ::ga2::store<uint32_t>(sp + 0x17cu, 0u);
    const uint32_t modelVectorPosition = sp + 0x170u;
    const uint32_t modelVectorValue = sp + 0x160u;
    uint32_t modelVectorCursor = 0u;
    uint32_t modelLastRecord = 0u;
    for (uint32_t modelRecordIndex = 0u; modelRecordIndex != 4u; ++modelRecordIndex)
    {
        const uint32_t modelRecord = C00059(uint64_t{0xe0u}).addr;
        modelLastRecord = modelRecord;
        Game_InitRecord_C01949(::ga2::gptr<void>(modelRecord));
        ::ga2::store<uint32_t>(sp + 0x160u, modelRecord);

        modelVectorCursor = ::ga2::load<uint32_t>(sp + 0x178u);
        const uint32_t modelVectorEnd = ::ga2::load<uint32_t>(sp + 0x17cu);
        if (modelVectorCursor == modelVectorEnd)
        {
            C06462(::ga2::gptr<void>(modelVectorPosition), ::ga2::gptr<void>(modelVectorCursor),
                   ::ga2::gptr<const uint32_t>(modelVectorValue));
        }
        else
        {
            if (modelVectorCursor == 0u)
            {
                modelVectorCursor += 4u;
            }
            else
            {
                const uint32_t value = ::ga2::load<uint32_t>(modelVectorValue);
                ::ga2::store<uint32_t>(modelVectorCursor, value);
                modelVectorCursor += 4u;
            }
            ::ga2::store<uint32_t>(sp + 0x178u, modelVectorCursor);
        }
    }

    bool hasModelSection = false;
    {
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kC02212Sections[17] = {0x002fe990u, 0x002fe9a0u, 0x002fe9b8u, 0x002fe9b8u, 0x002fe9d0u,
                                                  0x002fe9e8u, 0x002fea00u, 0x002fea20u, 0x002fea30u, 0x002fea48u,
                                                  0x002fea60u, 0x002fea80u, 0x002feaa0u, 0x002feab0u, 0x002feac0u,
                                                  0x002fead0u, 0x002feae0u};
        constexpr uint32_t kC02212Global = 0x002e8fbcu, kC02212DelayA1 = 0x00300000u;
        constexpr uint32_t kC02212ScaleA = 0x5a0u, kC02212ScaleB = 0x5a4u, kC02212VectorOffset = 0x390u;
        constexpr uint32_t kC02212DiagFormat1 = 0x002feb08u, kC02212DiagFormat2 = 0x002feb78u,
                           kC02212DiagFormat3 = 0x002febb8u, kC02212DiagFormat4 = 0x002febe0u;
        constexpr uint32_t kC02212DiagFile = 0x002feb28u, kC02212DiagFunction = 0x002feaf0u,
                           kC02212DiagExpression1 = 0x002feb58u, kC02212DiagExpression2 = 0x002feb98u;
        constexpr uint32_t kC02212Break1 = 0x001904d8u, kC02212Break2 = 0x00190538u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kC02212Sections[17] = {0x0030ced0u, 0x0030cee0u, 0x0030cef8u, 0x0030cef8u, 0x0030cf10u,
                                                  0x0030cf28u, 0x0030cf40u, 0x0030cf60u, 0x0030cf70u, 0x0030cf88u,
                                                  0x0030cfa0u, 0x0030cfc0u, 0x0030cfe0u, 0x0030cff0u, 0x0030d000u,
                                                  0x0030d010u, 0x0030d020u};
        constexpr uint32_t kC02212Global = 0x002f7070u, kC02212DelayA1 = 0x00310000u;
        constexpr uint32_t kC02212ScaleA = 0x64cu, kC02212ScaleB = 0x650u, kC02212VectorOffset = 0x3c0u;
        constexpr uint32_t kC02212DiagFormat1 = 0x0030d048u, kC02212DiagFormat2 = 0x0030d0b8u,
                           kC02212DiagFormat3 = 0x0030d0f8u, kC02212DiagFormat4 = 0x0030d120u;
        constexpr uint32_t kC02212DiagFile = 0x0030d068u, kC02212DiagFunction = 0x0030d030u,
                           kC02212DiagExpression1 = 0x0030d098u, kC02212DiagExpression2 = 0x0030d0d8u;
        constexpr uint32_t kC02212Break1 = 0x00195b30u, kC02212Break2 = 0x00195b90u;
#else // EIGOU_2
        constexpr uint32_t kC02212Sections[17] = {0x002ffdc0u, 0x002ffdd0u, 0x002ffde8u, 0x002ffde8u, 0x002ffe00u,
                                                  0x002ffe18u, 0x002ffe30u, 0x002ffe50u, 0x002ffe60u, 0x002ffe78u,
                                                  0x002ffe90u, 0x002ffeb0u, 0x002ffed0u, 0x002ffee0u, 0x002ffef0u,
                                                  0x002fff00u, 0x002fff10u};
        constexpr uint32_t kC02212Global = 0x002ea06cu, kC02212DelayA1 = 0x00300000u;
        constexpr uint32_t kC02212ScaleA = 0x5a0u, kC02212ScaleB = 0x5a4u, kC02212VectorOffset = 0x390u;
        constexpr uint32_t kC02212DiagFormat1 = 0x002fff38u, kC02212DiagFormat2 = 0x002fffa8u,
                           kC02212DiagFormat3 = 0x002fffe8u, kC02212DiagFormat4 = 0x00300010u;
        constexpr uint32_t kC02212DiagFile = 0x002fff58u, kC02212DiagFunction = 0x002fff20u,
                           kC02212DiagExpression1 = 0x002fff88u, kC02212DiagExpression2 = 0x002fffc8u;
        constexpr uint32_t kC02212Break1 = 0x00191038u, kC02212Break2 = 0x00191098u;
#endif

        // The four insertions leave s0 at the last allocation, s1 at the insertion
        // cursor, s2 and s3 at four, and s7 pointing to the stack value slot.
        const uint32_t s7 = modelVectorValue;
        const float f21 = modelF21;
        const uint32_t s5 = selfAddr;
        const uint32_t s6 = sp + 0x10u;
        uint32_t s4 = modelVectorPosition;
        uint32_t s0 = modelLastRecord, s1 = modelVectorCursor, s2 = 4u, s3 = 4u;
        const ::ga2::gptr<::ga2::types::CIdxRead> mainReader(s6);

        hasModelSection = CIdxRead_OpenSection(mainReader, gptr<const char>(kC02212Sections[0])) != 0;
        if (hasModelSection)
        {
            const auto nestedPath = CIdxRead_GetStrPtrFromIdx(mainReader, 0, ::ga2::gptr<const char>());
            s4 = sp + 0x190u;
            s0 = nestedPath.addr;
            CIdxRead_CIdxRead(::ga2::gptr<void>(s4));
            (void)C00234(::ga2::gptr<void>(s4), nestedPath, 0u);
            const ::ga2::gptr<::ga2::types::CIdxRead> nestedReader(s4);

            // Section 0x2fe9a0 -> object +0x0c.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[1])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int64_t index = static_cast<int64_t>(static_cast<int32_t>(s2));
                    s2 += 1u;
                    const float value = CIdxRead_GetFloatFromIdx_C00244(nestedReader, index, 0.0f);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<float>(object + 0x0cu, value);
                    if (s0 != end)
                        continue;
                }
            }

            // The first open sets s3 on either edge, including the taken likely branch.
            s3 = kC02212DelayA1;
            // The next two independent opens use the same section name; both write +0x10.
            const uint32_t angleSection = s3 + static_cast<int16_t>(kC02212Sections[2]);
            if (CIdxRead_OpenSection(nestedReader, gptr<const char>(angleSection)) != 0)
            {
                s1 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                if (s1 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const float scale = ::ga2::floatFromBits(0x3c8efa34u);
                    ::ga2::g_env.ctx->f[20] = scale;
                    do
                    {
                        s0 = ::ga2::load<uint32_t>(s1);
                        const float value = CIdxRead_GetFloatFromIdx_C00244(
                            nestedReader, static_cast<int64_t>(static_cast<int32_t>(s2)), 0.0f);
                        s1 += 4u;
                        const float scaled = value * scale;
                        const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                        s2 += 1u;
                        ::ga2::store<float>(s0 + 0x10u, scaled);
                        if (s1 == end)
                            break;
                    } while (true);
                }
            }
            if (CIdxRead_OpenSection(nestedReader, gptr<const char>(angleSection)) != 0)
            {
                s1 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                if (s1 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const float scale = ::ga2::floatFromBits(0x3c8efa34u);
                    ::ga2::g_env.ctx->f[20] = scale;
                    do
                    {
                        s0 = ::ga2::load<uint32_t>(s1);
                        const float value = CIdxRead_GetFloatFromIdx_C00244(
                            nestedReader, static_cast<int64_t>(static_cast<int32_t>(s2)), 0.0f);
                        s1 += 4u;
                        const float scaled = value * scale;
                        const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                        s2 += 1u;
                        ::ga2::store<float>(s0 + 0x10u, scaled);
                        if (s1 == end)
                            break;
                    } while (true);
                }
            }

            // The section branch loads the list head on both edges.
            const bool hasScaleSection =
                CIdxRead_OpenSection(nestedReader, gptr<const char>(kC02212Sections[4])) != 0;
            s0 = load<uint32_t>(sp + 0x174u);
            if (hasScaleSection)
            {
                s2 = 0u;
                s1 = s0;
                if (s1 != load<uint32_t>(sp + 0x178u))
                {
                    s0 = s4;
                    do
                    {
                        // The back edge returns to the index-2 lookup.
                        const float base = CIdxRead_GetFloatFromIdx_C00244(nestedReader, 2, 0.0f);
                        const uint32_t global = load<uint32_t>(kC02212Global);
                        const float defaultValue = base * load<float>(global + kC02212ScaleA);
                        const int64_t index = static_cast<int64_t>(static_cast<int32_t>(s2));
                        ++s2;
                        const float value = CIdxRead_GetFloatFromIdx_C00244(nestedReader, index, defaultValue * f21);
                        const uint32_t object = load<uint32_t>(s1);
                        const uint32_t end = load<uint32_t>(sp + 0x178u);
                        s1 += 4u;
                        store<float>(object + 0x14u, value);
                        if (s1 == end)
                            break;
                    } while (true);
                    s0 = load<uint32_t>(sp + 0x174u);
                }
            }

            // The third entry is scaled in the delay slot of the next section open.
            const uint32_t thirdRecord = load<uint32_t>(s0 + 8u);
            store<float>(thirdRecord + 0x14u, load<float>(thirdRecord + 0x14u) * f21);
            const bool hasHeightSection =
                CIdxRead_OpenSection(nestedReader, gptr<const char>(kC02212Sections[5])) != 0;
            s0 = load<uint32_t>(sp + 0x174u);
            if (hasHeightSection)
            {
                s2 = 0u;
                s1 = s0;
                if (s1 != load<uint32_t>(sp + 0x178u))
                {
                    do
                    {
                        // s0 is the vector head, while s1 walks the destinations.
                        const uint32_t reference = load<uint32_t>(s0 + 8u);
                        const float current = load<float>(reference + 0x14u);
                        const float scale = load<float>(load<uint32_t>(kC02212Global) + kC02212ScaleB);
                        const int64_t index = static_cast<int64_t>(static_cast<int32_t>(s2));
                        ++s2;
                        const float value = CIdxRead_GetFloatFromIdx_C00244(nestedReader, index, current * scale);
                        const uint32_t object = load<uint32_t>(s1);
                        const uint32_t end = load<uint32_t>(sp + 0x178u);
                        s1 += 4u;
                        store<float>(object + 0x18u, value);
                        if (s1 == end)
                            break;
                        s0 = load<uint32_t>(sp + 0x174u);
                    } while (true);
                }
            }

            // Section 0x2fea00 -> each element +0x1c.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[6])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t index = static_cast<int32_t>(s2);
                    s2 += 1u;
                    const float value =
                        CIdxRead_GetFloatFromIdx_C00244(nestedReader, static_cast<int64_t>(index), 0.0f);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<float>(object + 0x1cu, value);
                    if (s0 != end)
                        continue;
                }
            }

            // Section 0x2fea20: id i -> +0x20; id i+100, default first result -> +0xb4.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[7])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                if (s0 != load<uint32_t>(sp + 0x178u))
                    s1 = s4;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t first = CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2), 0);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    s2 += 1u;
                    ::ga2::store<int32_t>(object + 0x20u, first);
                    const int32_t second =
                        CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2 + 0x63u), first);
                    const uint32_t objectAfterCall = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(objectAfterCall + 0xb4u, second);
                    if (s0 != end)
                        continue;
                }
            }

            // Section 0x2fea30: float pair at +0x24/+0xb8, with the first value as default.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[8])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                if (s0 != load<uint32_t>(sp + 0x178u))
                    s1 = s4;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const float first = CIdxRead_GetFloatFromIdx_C00244(
                        nestedReader, static_cast<int64_t>(static_cast<int32_t>(s2)), 0.0f);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    s2 += 1u;
                    ::ga2::store<float>(object + 0x24u, first);
                    const float second = CIdxRead_GetFloatFromIdx_C00244(
                        nestedReader, static_cast<int64_t>(static_cast<int32_t>(s2 + 0x63u)), first);
                    const uint32_t objectAfterCall = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<float>(objectAfterCall + 0xb8u, second);
                    if (s0 != end)
                        continue;
                }
            }

            // Section 0x2fea48 -> integer +0x28.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[9])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t index = static_cast<int32_t>(s2);
                    s2 += 1u;
                    const int32_t value = CIdxRead_GetIntFromIdx(nestedReader, index, 0);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(object + 0x28u, value);
                    if (s0 != end)
                        continue;
                }
            }

            // Sections 0x2fea60 and 0x2fea80 each write an integer pair.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[10])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t first = CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2), 0);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    s2 += 1u;
                    ::ga2::store<int32_t>(object + 0x2cu, first);
                    const int32_t second =
                        CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2 + 0x63u), first);
                    const uint32_t objectAfterCall = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(objectAfterCall + 0xbcu, second);
                    if (s0 != end)
                        continue;
                }
            }
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[11])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t first = CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2), 0);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    s2 += 1u;
                    ::ga2::store<int32_t>(object + 0x30u, first);
                    const int32_t second =
                        CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2 + 0x63u), first);
                    const uint32_t objectAfterCall = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(objectAfterCall + 0xc0u, second);
                    if (s0 != end)
                        continue;
                }
            }

            // Section 0x2feaa0: convert the first indexed integer to float at +0x34,
            // round it away from zero for the second lookup, and store that integer as a
            // float at +0xc4.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[12])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                if (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const float half = ::ga2::floatFromBits(0x3f000000u);
                    do
                    {
                        const int32_t firstIndex = static_cast<int32_t>(s2);
                        const int32_t first = CIdxRead_GetIntFromIdx(nestedReader, firstIndex, 0);
                        const uint32_t object = ::ga2::load<uint32_t>(s0);
                        const float firstFloat = static_cast<float>(first);
                        const int32_t secondIndex = static_cast<int32_t>(s2 + 0x64u);
                        s2 += 1u;
                        ::ga2::store<float>(object + 0x34u, firstFloat);
                        const float adjusted = firstFloat + (firstFloat < 0.0f ? -half : half);
                        const int32_t rounded = ::ga2::cvtWS(adjusted);
                        const int32_t second = CIdxRead_GetIntFromIdx(nestedReader, secondIndex, rounded);
                        const uint32_t objectAfterCall = ::ga2::load<uint32_t>(s0);
                        const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                        s0 += 4u;
                        ::ga2::store<float>(objectAfterCall + 0xc4u, static_cast<float>(second));
                        if (s0 == end)
                            break;
                    } while (true);
                }
            }

            // Sections 0x2feab0/+0x58 and 0x2feac0/+0x5c use -1 as their indexed default.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[13])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t index = static_cast<int32_t>(s2);
                    s2 += 1u;
                    const int32_t value = CIdxRead_GetIntFromIdx(nestedReader, index, -1);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(object + 0x58u, value);
                    if (s0 != end)
                        continue;
                }
            }
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[14])) != 0)
            {
                s0 = ::ga2::load<uint32_t>(sp + 0x174u);
                s2 = 0u;
                while (s0 != ::ga2::load<uint32_t>(sp + 0x178u))
                {
                    const int32_t index = static_cast<int32_t>(s2);
                    s2 += 1u;
                    const int32_t value = CIdxRead_GetIntFromIdx(nestedReader, index, -1);
                    const uint32_t object = ::ga2::load<uint32_t>(s0);
                    const uint32_t end = ::ga2::load<uint32_t>(sp + 0x178u);
                    s0 += 4u;
                    ::ga2::store<int32_t>(object + 0x5cu, value);
                    if (s0 != end)
                        continue;
                }
            }

            // Section 0x2fead0 is a zero-terminated integer list. Each nonzero value
            // allocates a record; the vector receives the live-in scene-map value at s7,
            // and the indexed integer is then stored at record +0.
            if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(kC02212Sections[15])) != 0)
            {
                s2 = 0u;
                for (;;)
                {
                    const int32_t value = CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2), 0);
                    s2 += 1u;
                    s1 = static_cast<uint32_t>(value);
                    if (value == 0)
                        break;

                    const ::ga2::gptr<void> record = C00059(0xe0u);
                    Game_InitRecord_C01949(record);
                    const uint32_t vector = s5 + kC02212VectorOffset;
                    const uint32_t begin = ::ga2::load<uint32_t>(vector + 8u);
                    const uint32_t end = ::ga2::load<uint32_t>(vector + 0xcu);
                    ::ga2::store<uint32_t>(sp + 0x160u, record.addr);
                    if (begin == end)
                    {
                        C06462(::ga2::gptr<void>(vector), ::ga2::gptr<void>(begin), ::ga2::gptr<const uint32_t>(s7));
                    }
                    else if (begin == 0u)
                    {
                        ::ga2::store<uint32_t>(vector + 8u, begin + 4u);
                    }
                    else
                    {
                        ::ga2::store<uint32_t>(begin, ::ga2::load<uint32_t>(s7));
                        ::ga2::store<uint32_t>(vector + 8u, begin + 4u);
                    }
                    ::ga2::store<uint32_t>(::ga2::load<uint32_t>(sp + 0x160u), static_cast<uint32_t>(s1));
                }
            }

            // Section 0x2feae0 resolves each list record's user id through the current clump.
            if (CIdxRead_OpenSection(nestedReader, gptr<const char>(kC02212Sections[16])) != 0)
            {
                const uint32_t recordVector = s5 + kC02212VectorOffset;
                uint32_t recordCursor = ::ga2::load<uint32_t>(recordVector + 4u);
                uint32_t recordEnd = ::ga2::load<uint32_t>(recordVector + 8u);
                s2 = 0u;
                while (recordCursor != recordEnd)
                {
                    const int32_t userId = CIdxRead_GetIntFromIdx(nestedReader, static_cast<int32_t>(s2), 0);
                    uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                    if (clump != 0u)
                    {
                        const uint32_t record = ::ga2::load<uint32_t>(recordCursor);
                        ::ga2::store<uint32_t>(record + 4u, static_cast<uint32_t>(userId));
                        const ::ga2::gptr<void> frame = AxlClumpGetFrameByUserId(
                            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))),
                            static_cast<uint64_t>(static_cast<int64_t>(userId)));
                        if (frame)
                        {
                            ::ga2::store<uint32_t>(::ga2::load<uint32_t>(recordCursor) + 8u, frame.addr + 0x70u);
                        }
                        else
                        {
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            const uint32_t clumpFrame = ::ga2::load<uint32_t>(clump + 4u);
                            if (clumpFrame == 0u)
                            {
                                // Original diagnostics are followed by BREAK and then continue at 0x1904dc.
                                trap::assertionFailed({kC02212DiagFormat1, kC02212DiagFile, 0x1c4u, kC02212DiagFunction,
                                                       kC02212DiagExpression1},
                                                      kC02212Break1);
                            }
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            const uint32_t frameCount = ::ga2::load<uint32_t>(clump + 8u);
                            if (frameCount == 0u)
                            {
                                (void)Libc_printf(::ga2::gptr<const char>(kC02212DiagFormat2), kC02212DiagFile, 0x1c5u,
                                                  kC02212DiagFunction, kC02212DiagExpression2, 0u, 0u, 0u, 0.0f, 0.0f,
                                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                                clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                                const uint32_t count = ::ga2::load<uint32_t>(clump + 8u);
                                (void)Libc_printf(::ga2::gptr<const char>(kC02212DiagFormat3), 0u, count, clump,
                                                  kC02212DelayA1, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                  0.0f);
                                (void)Libc_printf(::ga2::gptr<const char>(kC02212DiagFormat4), 0u, 0u, 0u, 0u,
                                                  0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                                trap::breakAt(kC02212Break2);
                            }
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            const uint32_t fallbackFrame = ::ga2::load<uint32_t>(clump + 4u);
                            if (fallbackFrame != 0u)
                                ::ga2::store<uint32_t>(::ga2::load<uint32_t>(recordCursor) + 8u, fallbackFrame + 0x70u);
                        }
                    }
                    recordCursor += 4u;
                    s2 += 1u;
                    recordEnd = ::ga2::load<uint32_t>(recordVector + 8u);
                    if (recordCursor != recordEnd)
                        continue;
                    // 0x190560 is the delay slot of the in-range branch at 0x19055c; s2++ occurs either way.
                }
            }
// C02212 continuation over shared record-update logic, Mugen-1/Eigou-1/Eigou-2.
// The three listings are section-equivalent across [M1 0x190560,0x190f34),
// [E1 0x195bb8,0x19658c), [E2 0x1910c0,0x191a94). `path.addr` was consumed by
// the earlier C00234 load; this interval does not read it again.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            {
#if GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t kRecordsOffset = 0x390u;
                constexpr uint32_t kFrameOutput = 0xa58u;
                constexpr uint32_t kFrameBreak0 = 0x001905e0u;
                constexpr uint32_t kFrameBreak1 = 0x00190644u;
                constexpr uint32_t kSectionFrame = 0x002febe8u;
                constexpr uint32_t kSectionFloat0 = 0x002fec00u;
                constexpr uint32_t kSectionFloatScale = 0x002fec10u;
                constexpr uint32_t kSectionFloat14 = 0x002fe968u;
                constexpr uint32_t kSectionFloat18 = 0x002fec20u;
                constexpr uint32_t kSectionFloat1c = 0x002fec30u;
                constexpr uint32_t kSectionPair20b4 = 0x002fec48u;
                constexpr uint32_t kSectionPair24b8 = 0x002fec50u;
                constexpr uint32_t kSectionInt28 = 0x002fec60u;
                constexpr uint32_t kSectionPair2cbc = 0x002fec70u;
                constexpr uint32_t kSectionPair30c0 = 0x002fec88u;
                constexpr uint32_t kSectionPair34c4 = 0x002feca0u;
                constexpr uint32_t kSectionInt58 = 0x002feca8u;
                constexpr uint32_t kSectionInt5c = 0x002fecb0u;
                constexpr uint32_t kSectionFloatPack = 0x002fecb8u;
                constexpr uint32_t kPack3c = 0x002fecc8u, kPack40 = 0x002fecd0u, kPack44 = 0x002fecd8u,
                                   kPack48 = 0x002fece0u;
                constexpr uint32_t kPack4c = 0x002fecf0u, kPack38 = 0x002fed00u, kPack50 = 0x002fed08u,
                                   kPack54 = 0x002fed18u;
                constexpr uint32_t kFrameErrorFmt0 = 0x002feb08u, kFrameErrorArg1 = 0x002feb28u,
                                   kFrameErrorArg3 = 0x002feaf0u, kFrameErrorArg4 = 0x002feb58u;
                constexpr uint32_t kFrameErrorFmt1 = 0x002feb78u, kFrameErrorArg4b = 0x002feb98u,
                                   kFrameErrorFmt2 = 0x002febb8u, kFrameErrorFmt3 = 0x002febe0u;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kRecordsOffset = 0x3c0u;
                constexpr uint32_t kFrameOutput = 0xb58u;
                constexpr uint32_t kFrameBreak0 = 0x00195c38u;
                constexpr uint32_t kFrameBreak1 = 0x00195c9cu;
                constexpr uint32_t kSectionFrame = 0x0030d128u, kSectionFloat0 = 0x0030d140u,
                                   kSectionFloatScale = 0x0030d150u;
                constexpr uint32_t kSectionFloat14 = 0x0030cea8u, kSectionFloat18 = 0x0030d160u,
                                   kSectionFloat1c = 0x0030d170u;
                constexpr uint32_t kSectionPair20b4 = 0x0030d188u, kSectionPair24b8 = 0x0030d190u,
                                   kSectionInt28 = 0x0030d1a0u;
                constexpr uint32_t kSectionPair2cbc = 0x0030d1b0u, kSectionPair30c0 = 0x0030d1c8u,
                                   kSectionPair34c4 = 0x0030d1e0u;
                constexpr uint32_t kSectionInt58 = 0x0030d1e8u, kSectionInt5c = 0x0030d1f0u,
                                   kSectionFloatPack = 0x0030d1f8u;
                constexpr uint32_t kPack3c = 0x0030d208u, kPack40 = 0x0030d210u, kPack44 = 0x0030d218u,
                                   kPack48 = 0x0030d220u;
                constexpr uint32_t kPack4c = 0x0030d230u, kPack38 = 0x0030d240u, kPack50 = 0x0030d248u,
                                   kPack54 = 0x0030d258u;
                constexpr uint32_t kFrameErrorFmt0 = 0x0030d048u, kFrameErrorArg1 = 0x0030d068u,
                                   kFrameErrorArg3 = 0x0030d030u, kFrameErrorArg4 = 0x0030d098u;
                constexpr uint32_t kFrameErrorFmt1 = 0x0030d0b8u, kFrameErrorArg4b = 0x0030d0d8u,
                                   kFrameErrorFmt2 = 0x0030d0f8u, kFrameErrorFmt3 = 0x0030d120u;
#else // EIGOU_2
                constexpr uint32_t kRecordsOffset = 0x390u;
                constexpr uint32_t kFrameOutput = 0xa58u;
                constexpr uint32_t kFrameBreak0 = 0x00191140u;
                constexpr uint32_t kFrameBreak1 = 0x001911a4u;
                constexpr uint32_t kSectionFrame = 0x00300018u, kSectionFloat0 = 0x00300030u,
                                   kSectionFloatScale = 0x00300040u;
                constexpr uint32_t kSectionFloat14 = 0x002ffd98u, kSectionFloat18 = 0x00300050u,
                                   kSectionFloat1c = 0x00300060u;
                constexpr uint32_t kSectionPair20b4 = 0x00300078u, kSectionPair24b8 = 0x00300080u,
                                   kSectionInt28 = 0x00300090u;
                constexpr uint32_t kSectionPair2cbc = 0x003000a0u, kSectionPair30c0 = 0x003000b8u,
                                   kSectionPair34c4 = 0x003000d0u;
                constexpr uint32_t kSectionInt58 = 0x003000d8u, kSectionInt5c = 0x003000e0u,
                                   kSectionFloatPack = 0x003000e8u;
                constexpr uint32_t kPack3c = 0x003000f8u, kPack40 = 0x00300100u, kPack44 = 0x00300108u,
                                   kPack48 = 0x00300110u;
                constexpr uint32_t kPack4c = 0x00300120u, kPack38 = 0x00300130u, kPack50 = 0x00300138u,
                                   kPack54 = 0x00300148u;
                constexpr uint32_t kFrameErrorFmt0 = 0x002fff38u, kFrameErrorArg1 = 0x002fff58u,
                                   kFrameErrorArg3 = 0x002fff20u, kFrameErrorArg4 = 0x002fff88u;
                constexpr uint32_t kFrameErrorFmt1 = 0x002fffa8u, kFrameErrorArg4b = 0x002fffc8u,
                                   kFrameErrorFmt2 = 0x002fffe8u, kFrameErrorFmt3 = 0x00300010u;
#endif
                const uint32_t records = selfAddr + kRecordsOffset;
                const uint32_t readerAddr = sp + 0x190u;
                const uint32_t scaleBase = sp + 0x150u;

                auto recordIndex = [&](uint32_t record) -> uint32_t {
                    const uint32_t index = ::ga2::load<uint32_t>(record);
                    const uint32_t mapBase = ::ga2::load<uint32_t>(sp + 0x174u);
                    return ::ga2::load<uint32_t>(mapBase + index * 4u);
                };
                auto eachRecord = [&](uint32_t section, auto &&body) {
                    if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(readerAddr), gptr<const char>(section)) == 0)
                        return;
                    const uint32_t begin = ::ga2::load<uint32_t>(records + 4u);
                    s2 = 0;
                    for (uint32_t cursor = begin; cursor != ::ga2::load<uint32_t>(records + 8u); cursor += 4u)
                    {
                        body(cursor, s2);
                        s2 = static_cast<int32_t>(static_cast<uint32_t>(s2) + 1u);
                    }
                };
                auto readerInt = [&](int32_t index, int32_t def) -> int32_t {
                    return CIdxRead_GetIntFromIdx(gptr<::ga2::types::CIdxRead>(readerAddr), index, def);
                };
                auto readerFloat = [&](int64_t index, float def) -> float {
                    return CIdxRead_GetFloatFromIdx_C00244(gptr<::ga2::types::CIdxRead>(readerAddr), index, def);
                };
                auto roundAdjusted = [](float value) -> int32_t {
                    const float half = (value >= 0.0f) ? 0.5f : -0.5f;
                    return ::ga2::cvtWS(value + half);
                };
                // Resolve an optional user frame and retain the selected frame payload.
                if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(readerAddr), gptr<const char>(kSectionFrame)) !=
                    0)
                {
                    uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                    if (clump != 0u)
                    {
                        const int32_t userId = readerInt(0, 0);
                        clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                        const uint32_t frame = AxlClumpGetFrameByUserId(
                            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))),
                            static_cast<uint64_t>(static_cast<int64_t>(userId))).addr;
                        uint32_t selected = frame;
                        if (selected == 0u)
                        {
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            const uint32_t firstFrame = ::ga2::load<uint32_t>(clump + 4u);
                            if (firstFrame == 0u)
                            {
                                (void)Libc_printf(gptr<const char>(kFrameErrorFmt0), uint64_t{kFrameErrorArg1},
                                                  uint64_t{0x1c4u}, uint64_t{kFrameErrorArg3},
                                                  uint64_t{kFrameErrorArg4}, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                  0.0f, 0.0f, 0.0f);
                                trap::breakAt(kFrameBreak0);
                            }
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            if (::ga2::load<uint32_t>(clump + 8u) == 0u)
                            {
                                (void)Libc_printf(gptr<const char>(kFrameErrorFmt1), uint64_t{kFrameErrorArg1},
                                                  uint64_t{0x1c5u}, uint64_t{kFrameErrorArg3},
                                                  uint64_t{kFrameErrorArg4b}, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                  0.0f, 0.0f, 0.0f);
                                clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                                const uint32_t frameCount = ::ga2::load<uint32_t>(clump + 8u);
                                (void)Libc_printf(gptr<const char>(kFrameErrorFmt2), 0, uint64_t{frameCount},
                                                  uint64_t{clump}, kC02212DelayA1, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                  0.0f);
                                (void)Libc_printf(gptr<const char>(kFrameErrorFmt3), 0, 0,
                                                  0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                  0.0f);
                                trap::breakAt(kFrameBreak1);
                            }
                            clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                            selected = ::ga2::load<uint32_t>(clump + 4u);
                        }
                        if (selected != 0u)
                            ::ga2::store<uint32_t>(selfAddr + kFrameOutput, selected + 0x70u);
                    }
                }

                eachRecord(kSectionFloat0, [&](uint32_t cursor, int32_t index) {
                    const uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const float def = ::ga2::load<float>(mapped + 0x0cu);
                    const float value = readerFloat(index, def);
                    ::ga2::store<float>(::ga2::load<uint32_t>(cursor) + 0x0cu, value);
                });

                eachRecord(kSectionFloatScale, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const float def = ::ga2::load<float>(mapped + 0x10u);
                    const float factor = readerFloat(index, def);
                    ::ga2::store<float>(record + 0x10u, factor * ::ga2::floatFromBits(0x3c8efa34u));
                });

                eachRecord(kSectionFloat14, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const float value = readerFloat(index, ::ga2::load<float>(mapped + 0x14u));
                    ::ga2::store<float>(::ga2::load<uint32_t>(cursor) + 0x14u, value);
                });
                eachRecord(kSectionFloat18, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const float value = readerFloat(index, ::ga2::load<float>(mapped + 0x18u));
                    ::ga2::store<float>(::ga2::load<uint32_t>(cursor) + 0x18u, value);
                });
                eachRecord(kSectionFloat1c, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const float value = readerFloat(index, ::ga2::load<float>(mapped + 0x1cu));
                    ::ga2::store<float>(::ga2::load<uint32_t>(cursor) + 0x1cu, value);
                });

                eachRecord(kSectionPair20b4, [&](uint32_t cursor, int32_t index) {
                    uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const int32_t first = readerInt(index, ::ga2::load<int32_t>(mapped + 0x20u));
                    const uint32_t firstRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(firstRecord + 0x20u, first);
                    mapped = recordIndex(firstRecord);
                    const int32_t second = readerInt(index + 0x64, ::ga2::load<int32_t>(mapped + 0xb4u));
                    const uint32_t secondRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(secondRecord + 0xb4u, second);
                    const uint32_t scaleAddress = scaleBase + ::ga2::load<uint32_t>(secondRecord) * 4u;
                    const float scale = ::ga2::load<float>(scaleAddress);
                    const int32_t raw20 = ::ga2::load<int32_t>(secondRecord + 0x20u);
                    ::ga2::store<int32_t>(secondRecord + 0x20u, roundAdjusted(static_cast<float>(raw20) * scale));
                    ::ga2::store<int32_t>(secondRecord + 0xb4u, roundAdjusted(static_cast<float>(second) * scale));
                });

                eachRecord(kSectionPair24b8, [&](uint32_t cursor, int32_t index) {
                    uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const float first = readerFloat(index, ::ga2::load<float>(mapped + 0x24u));
                    const uint32_t firstRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<float>(firstRecord + 0x24u, first);
                    mapped = recordIndex(firstRecord);
                    const float second = readerFloat(index + 0x64, ::ga2::load<float>(mapped + 0xb8u));
                    const uint32_t secondRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<float>(secondRecord + 0xb8u, second);
                });
                eachRecord(kSectionInt28, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const int32_t value = readerInt(index, ::ga2::load<int32_t>(mapped + 0x28u));
                    ::ga2::store<int32_t>(::ga2::load<uint32_t>(cursor) + 0x28u, value);
                });
                eachRecord(kSectionPair2cbc, [&](uint32_t cursor, int32_t index) {
                    uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const int32_t first = readerInt(index, ::ga2::load<int32_t>(mapped + 0x2cu));
                    const uint32_t firstRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(firstRecord + 0x2cu, first);
                    mapped = recordIndex(firstRecord);
                    const int32_t second = readerInt(index + 0x64, ::ga2::load<int32_t>(mapped + 0xbcu));
                    const uint32_t secondRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(secondRecord + 0xbcu, second);
                });
                eachRecord(kSectionPair30c0, [&](uint32_t cursor, int32_t index) {
                    uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const int32_t first = readerInt(index, ::ga2::load<int32_t>(mapped + 0x30u));
                    const uint32_t firstRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(firstRecord + 0x30u, first);
                    mapped = recordIndex(firstRecord);
                    // The second lookup takes the same index before s2 advances.
                    const int32_t second = readerInt(index, ::ga2::load<int32_t>(mapped + 0xc0u));
                    const uint32_t secondRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<int32_t>(secondRecord + 0xc0u, second);
                });

                eachRecord(kSectionPair34c4, [&](uint32_t cursor, int32_t index) {
                    uint32_t mapped = recordIndex(::ga2::load<uint32_t>(cursor));
                    const int32_t rounded34 = roundAdjusted(::ga2::load<float>(mapped + 0x34u));
                    const float first = static_cast<float>(readerInt(index, rounded34));
                    const uint32_t firstRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<float>(firstRecord + 0x34u, first);
                    mapped = recordIndex(firstRecord);
                    const int32_t roundedC4 = roundAdjusted(::ga2::load<float>(mapped + 0xc4u));
                    const float second = static_cast<float>(readerInt(index, roundedC4));
                    const uint32_t secondRecord = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<float>(secondRecord + 0xc4u, second);
                });
                eachRecord(kSectionInt58, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const int32_t value = readerInt(index, ::ga2::load<int32_t>(mapped + 0x58u));
                    ::ga2::store<int32_t>(::ga2::load<uint32_t>(cursor) + 0x58u, value);
                });
                eachRecord(kSectionInt5c, [&](uint32_t cursor, int32_t index) {
                    const uint32_t record = ::ga2::load<uint32_t>(cursor);
                    const uint32_t mapped = recordIndex(record);
                    const int32_t value = readerInt(index, ::ga2::load<int32_t>(mapped + 0x5cu));
                    ::ga2::store<int32_t>(::ga2::load<uint32_t>(cursor) + 0x5cu, value);
                });

                if (CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(readerAddr),
                                         gptr<const char>(kSectionFloatPack)) != 0)
                {
                    const uint32_t begin = ::ga2::load<uint32_t>(records + 4u);
                    const uint32_t end = ::ga2::load<uint32_t>(records + 8u);
                    if (begin != end)
                    {
                        const float f27 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack3c), 0.0f);
                        const float f26 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack40), 0.0f);
                        const float f25 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack44), 0.0f);
                        const float f24 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack48), 0.0f);
                        const float f23 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack4c), 0.0f);
                        const float f22 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack38), 0.0f);
                        const float f21 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack50), 0.0f);
                        const float f20 = CIdxRead_GetFloatFromKey_C00267(gptr<::ga2::types::CIdxRead>(readerAddr),
                                                                          gptr<const char>(kPack54), 0.0f);
                        s2 = 0;
                        for (uint32_t cursor = ::ga2::load<uint32_t>(records + 4u);
                             cursor != ::ga2::load<uint32_t>(records + 8u); cursor += 4u)
                        {
                            if (readerInt(s2, 0) == 0)
                            {
                                s2 = static_cast<int32_t>(static_cast<uint32_t>(s2) + 1u);
                                continue;
                            }
                            const uint32_t record = ::ga2::load<uint32_t>(cursor);
                            ::ga2::store<float>(record + 0x54u, f20);
                            ::ga2::store<float>(record + 0x3cu, f27);
                            ::ga2::store<float>(record + 0x40u, f26);
                            ::ga2::store<float>(record + 0x44u, f25);
                            ::ga2::store<float>(record + 0x48u, f24);
                            ::ga2::store<float>(record + 0x4cu, f23);
                            ::ga2::store<float>(record + 0x38u, f22);
                            ::ga2::store<float>(record + 0x50u, f21);
                            s2 = static_cast<int32_t>(static_cast<uint32_t>(s2) + 1u);
                        }
                    }
                }
            }
#endif
        }
    }
    {
        // Key addresses are generated from each listing's lui/addiu pairs; addiu
        // immediates are sign-extended before addition. Indices follow aligned sections.
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t k[46] = {
            0x002fed28u, 0x002fed38u, 0x002fed48u, 0x002fed60u, 0x002fed78u, 0x002fed90u, 0x002feda0u, 0x002fedb0u,
            0x002fedc0u, 0x002fedd0u, 0x002fede0u, 0x002fedf0u, 0x002fee00u, 0x002fee10u, 0x002fee28u, 0x002fee30u,
            0x002fee40u, 0x002fee50u, 0x002fee60u, 0x002fee70u, 0x002fee80u, 0x002fee90u, 0x002feea0u, 0x002feeb0u,
            0x002feec0u, 0x002feed0u, 0x002feee0u, 0x002feef0u, 0x002fef08u, 0x002fef18u, 0x002fef28u, 0x002fef40u,
            0x002fef50u, 0x002fef70u, 0x002fef80u, 0x002fef98u, 0x002fefb8u, 0x002fefd8u, 0x002feff8u, 0x002ff008u,
            0x002ff020u, 0x002ff038u, 0x002ff050u, 0x002ff060u, 0x002ff070u, 0x002ff078u,
        };
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t k[46] = {
            0x0030d268u, 0x0030d278u, 0x0030d288u, 0x0030d2a0u, 0x0030d2b8u, 0x0030d2d0u, 0x0030d2e0u, 0x0030d2f0u,
            0x0030d300u, 0x0030d310u, 0x0030d320u, 0x0030d330u, 0x0030d340u, 0x0030d350u, 0x0030d368u, 0x0030d370u,
            0x0030d380u, 0x0030d390u, 0x0030d3a0u, 0x0030d3b0u, 0x0030d3c0u, 0x0030d3d0u, 0x0030d3e0u, 0x0030d3f0u,
            0x0030d400u, 0x0030d410u, 0x0030d420u, 0x0030d430u, 0x0030d448u, 0x0030d458u, 0x0030d468u, 0x0030d480u,
            0x0030d490u, 0x0030d4b0u, 0x0030d4c0u, 0x0030d4d8u, 0x0030d4f8u, 0x0030d518u, 0x0030d538u, 0x0030d548u,
            0x0030d560u, 0x0030d578u, 0x0030d590u, 0x0030d5a0u, 0x0030d5b0u, 0x0030d5b8u,
        };
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t k[46] = {
            0x00300158u, 0x00300168u, 0x00300178u, 0x00300190u, 0x003001a8u, 0x003001c0u, 0x003001d0u, 0x003001e0u,
            0x003001f0u, 0x00300200u, 0x00300210u, 0x00300220u, 0x00300230u, 0x00300240u, 0x00300258u, 0x00300260u,
            0x00300270u, 0x00300280u, 0x00300290u, 0x003002a0u, 0x003002b0u, 0x003002c0u, 0x003002d0u, 0x003002e0u,
            0x003002f0u, 0x00300300u, 0x00300310u, 0x00300320u, 0x00300338u, 0x00300348u, 0x00300358u, 0x00300370u,
            0x00300380u, 0x003003a0u, 0x003003b0u, 0x003003c8u, 0x003003e8u, 0x00300408u, 0x00300428u, 0x00300438u,
            0x00300450u, 0x00300468u, 0x00300480u, 0x00300490u, 0x003004a0u, 0x003004a8u,
        };
#else
#error "C02212 implementation supports Mugen-1, Eigou-1, and Eigou-2"
#endif
        constexpr uint32_t kAnimationSection = GA2_DISC_IS(MUGEN_1)   ? 0x002fefd0u
                                               : GA2_DISC_IS(EIGOU_1) ? 0x0030d510u
                                                                      : 0x00300400u;
        constexpr uint32_t kAnimationFormat = GA2_DISC_IS(MUGEN_1)   ? 0x002fefe8u
                                              : GA2_DISC_IS(EIGOU_1) ? 0x0030d528u
                                                                     : 0x00300418u;
        constexpr uint32_t kObjectSelector = GA2_DISC_IS(MUGEN_1)   ? 0x002fef60u
                                             : GA2_DISC_IS(EIGOU_1) ? 0x0030d4a0u
                                                                    : 0x00300390u;
        constexpr uint32_t kSceneGlobal = GA2_DISC_IS(MUGEN_1)   ? 0x002e8fbcu
                                          : GA2_DISC_IS(EIGOU_1) ? 0x002f7070u
                                                                 : 0x002ea06cu;

        const uint32_t idx = sp + 0x190u;         // $s4, active input IDX
        const uint32_t secondaryIdx = sp + 0x10u; // $s6
        if (hasModelSection)
        {
            uint32_t sectionRecord = 0u; // $s2
            uint32_t sceneType = 0u;     // $v1 from self+0x170

            const int32_t sectionOpen =
                CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(idx), ::ga2::gptr<const char>(k[0]));
            if (sectionOpen == 0)
            {
                // The section-miss likely branch still executes the scene-type delay load.
                sceneType = ::ga2::load<uint32_t>(selfAddr + 0x170u);
            }
            else
            {
                const uint32_t objectVector = selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0x3c0u : 0x390u); // $s1
                uint32_t objectCursor = ::ga2::load<uint32_t>(objectVector + 4u);
                const uint32_t objectEnd = ::ga2::load<uint32_t>(objectVector + 8u);
                if (objectCursor == objectEnd)
                {
                    // Empty-vector path converges after the object loop.
                    sceneType = ::ga2::load<uint32_t>(selfAddr + 0x170u);
                }
                else
                {
                    const auto getInt = [idx](uint32_t key, int32_t def) {
                        return CIdxRead_GetIntFromKey(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                      ::ga2::gptr<const char>(key), def);
                    };
                    const auto getFloat = [idx](uint32_t key, float def) {
                        return CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                               ::ga2::gptr<const char>(key), def);
                    };
                    const auto putI = [sp](uint32_t off, int32_t value) {
                        ::ga2::store<uint32_t>(sp + off, static_cast<uint32_t>(value));
                    };
                    const auto putF = [sp](uint32_t off, float value) { ::ga2::store<float>(sp + off, value); };
                    constexpr float zero = 0.0f;

                    putF(0x1b0u, getFloat(k[1], zero));
                    putI(0x1b4u, getInt(k[2], 0));
                    putI(0x1b8u, getInt(k[3], 0));
                    putI(0x1bcu, getInt(k[4], 0));
                    putI(0x1c0u, getInt(k[5], 0));
                    putI(0x1c4u, getInt(k[6], 0));
                    putI(0x1c8u, getInt(k[7], 0));
                    putI(0x1ccu, getInt(k[8], 0));
                    putF(0x1d0u, getFloat(k[9], zero));
                    putI(0x1d4u, getInt(k[10], 0));
                    putI(0x1d8u, getInt(k[11], 0));
                    putF(0x1dcu, getFloat(k[12], zero));
                    putF(0x1e0u, getFloat(k[13], zero));
                    putI(0x1e4u, getInt(k[14], 0));
                    putI(0x1f0u, getInt(k[15], 0));
                    putF(0x1f4u, getFloat(k[16], zero));
                    putF(0x1f8u, getFloat(k[17], zero));
                    putF(0x1fcu, getFloat(k[18], zero));
                    putF(0x200u, getFloat(k[19], zero));
                    putF(0x204u, getFloat(k[20], zero));
                    putI(0x210u, getInt(k[21], 0));
                    putF(0x214u, getFloat(k[22], zero));
                    putF(0x218u, getFloat(k[23], zero));
                    putF(0x21cu, getFloat(k[24], zero));
                    putF(0x220u, getFloat(k[25], zero));
                    putF(0x224u, getFloat(k[26], zero));
                    putI(0x230u, getInt(k[27], 0));
                    putF(0x234u, getFloat(k[28], zero));
                    putF(0x238u, getFloat(k[29], zero));
                    putF(0x23cu, getFloat(k[30], zero));
                    putF(0x240u, getFloat(k[31], zero));
                    putF(0x244u, getFloat(k[32], zero));

                    sectionRecord = 0u;
                    objectCursor = ::ga2::load<uint32_t>(objectVector + 4u);
                    while (objectCursor != ::ga2::load<uint32_t>(objectVector + 8u))
                    {
                        const int32_t enabled = CIdxRead_GetIntFromIdx(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                                       static_cast<int32_t>(sectionRecord), 0);
                        if (enabled == 0)
                        {
                            objectCursor += 4u;
                            ++sectionRecord;
                            continue;
                        }
                        {
                            const float selector = getFloat(kObjectSelector, zero);
                            auto *ctx = ::ga2::g_env.ctx;
                            const uint32_t isZero = selector == zero ? 1u : 0u;
                            ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (isZero ? 0x00800000u : 0u);
                            if (isZero == 0u)
                            {
                                const uint32_t object = ::ga2::load<uint32_t>(objectCursor);
                                ::ga2::store<uint64_t>(object + 0x60u, ::ga2::load<uint64_t>(sp + 0x1b0u));
                                ::ga2::store<uint64_t>(object + 0x68u, ::ga2::load<uint64_t>(sp + 0x1b8u));
                                ::ga2::store<uint64_t>(object + 0x70u, ::ga2::load<uint64_t>(sp + 0x1c0u));
                                ::ga2::store<uint64_t>(object + 0x78u, ::ga2::load<uint64_t>(sp + 0x1c8u));
                                ::ga2::store<uint64_t>(object + 0x80u, ::ga2::load<uint64_t>(sp + 0x1d0u));
                                ::ga2::store<uint64_t>(object + 0x88u, ::ga2::load<uint64_t>(sp + 0x1d8u));
                                ::ga2::store<uint64_t>(object + 0x90u, ::ga2::load<uint64_t>(sp + 0x1e0u));
                            }
                        }

                        const int32_t mode = CIdxRead_GetIntFromIdx(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                                    static_cast<int32_t>(sectionRecord), 0);
                        const uint32_t object = ::ga2::load<uint32_t>(objectCursor);
                        if (mode == 1)
                        {
                            ::ga2::store<uint64_t>(object + 0x98u, ::ga2::load<uint64_t>(sp + 0x1f0u));
                            ::ga2::store<uint64_t>(object + 0xa0u, ::ga2::load<uint64_t>(sp + 0x1f8u));
                            ::ga2::store<uint64_t>(object + 0xa8u, ::ga2::load<uint64_t>(sp + 0x200u));
                            ::ga2::store<uint64_t>(object + 0xc8u, ::ga2::load<uint64_t>(sp + 0x210u));
                            ::ga2::store<uint64_t>(object + 0xd0u, ::ga2::load<uint64_t>(sp + 0x218u));
                            ::ga2::store<uint64_t>(object + 0xd8u, ::ga2::load<uint64_t>(sp + 0x220u));
                        }
                        else
                        {
                            ::ga2::store<uint64_t>(object + 0x98u, ::ga2::load<uint64_t>(sp + 0x230u));
                            ::ga2::store<uint64_t>(object + 0xa0u, ::ga2::load<uint64_t>(sp + 0x238u));
                            ::ga2::store<uint64_t>(object + 0xa8u, ::ga2::load<uint64_t>(sp + 0x240u));
                        }
                        objectCursor += 4u;
                        ++sectionRecord;
                    }
                    sceneType = ::ga2::load<uint32_t>(selfAddr + 0x170u);
                }
            }

            // Shared scene-type branch: equality with 3 opens the optional settings section.
            if (sceneType == 3u &&
                CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(idx), ::ga2::gptr<const char>(k[33])) != 0)
            {
                const float f0 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                                 ::ga2::gptr<const char>(k[34]), 0.5f);
                ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xb84u : 0xa84u), f0);
                const float f1 =
                    CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                    ::ga2::gptr<const char>(k[35]), ::ga2::floatFromBits(0x3dccccccu));
                ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xb88u : 0xa88u), f1);
                const float f2 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(idx),
                                                                 ::ga2::gptr<const char>(k[36]), 1.5f);
                ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xb8cu : 0xa8cu), f2);
            }

            CIdxRead_Delete_C00251(::ga2::gptr<void>(idx), 2u);
        }
        // The earlier portion left the result pointer at sp+0x3a0 and the clump at sp+0x3a4.
        const uint32_t sceneResultPtr = ::ga2::load<uint32_t>(sp + 0x3a0u);
        const uint32_t sceneResult = ::ga2::load<uint32_t>(sceneResultPtr);
        if (sceneResult != (GA2_DISC_IS(EIGOU_1) ? 20u : 10u))
        {
            // The non-animation-result likely branch takes the per-disc continuation.
        }
        else if (CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                      ::ga2::gptr<const char>(kAnimationSection)) != 0)
        {
            const auto animationPath =
                CIdxRead_GetStrPtrFromKey(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                          ::ga2::gptr<const char>(k[37]), ::ga2::gptr<const char>(0u));
            C02136(::ga2::gptr<void>(selfAddr), animationPath);
            const auto animationReader = Game_LoadIdxForSection_C01739(
                ::ga2::gptr<void>(::ga2::load<uint32_t>(kSceneGlobal)),
                ::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx), ::ga2::gptr<const char>(kAnimationSection));
            uint32_t animationIndex = 0u;
            for (;;)
            {
                (void)Libc_snprintf(::ga2::gptr<void>(sp + 0x250u), 0x100u, ::ga2::gptr<const char>(kAnimationFormat),
                                    static_cast<uint64_t>(animationIndex), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                    0.0f, 0.0f, 0.0f);
                (void)CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr),
                                           ::ga2::gptr<const char>(sp + 0x250u));
                const int32_t again = CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr),
                                                           ::ga2::gptr<const char>(sp + 0x250u));
                if (again == 0)
                    break;
                const uint32_t row = animationIndex * 0x10u;
                const uint32_t firstPair = selfAddr + row + (GA2_DISC_IS(EIGOU_1) ? 0xb60u : 0xa60u);
                const uint32_t secondPair = selfAddr + row + (GA2_DISC_IS(EIGOU_1) ? 0xbe0u : 0xae0u);
                ::ga2::store<float>(firstPair + 0x00u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0, 0.0f));
                ::ga2::store<float>(firstPair + 0x04u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0x64, 0.0f));
                ::ga2::store<float>(firstPair + 0x08u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0xc8, 0.0f));
                ::ga2::store<float>(secondPair + 0x00u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0x2bc, 0.0f));
                ::ga2::store<float>(secondPair + 0x04u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0x320, 0.0f));
                ::ga2::store<float>(secondPair + 0x08u,
                                    CIdxRead_GetFloatFromIdx_C00244(
                                        ::ga2::gptr<::ga2::types::CIdxRead>(animationReader.addr), 0x384, 0.0f));
                ++animationIndex;
            }
        }

        if (CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx), ::ga2::gptr<const char>(k[38])) !=
            0)
        {
            const auto modelPath = CIdxRead_GetStrPtrFromIdx(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx), 0,
                                                             ::ga2::gptr<const char>(0u));
            if (modelPath.addr != 0u)
            {
                Game_FindCurrentModelCol_C01796(
                    ::ga2::gptr<uint32_t>(::ga2::load<uint32_t>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0x960u : 0x858u))),
                    modelPath);
                const uint32_t resultVector =
                    ::ga2::load<uint32_t>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0x960u : 0x858u));
                ::ga2::store<uint32_t>(resultVector + 4u, ::ga2::load<uint32_t>(selfAddr + modelLayout.ownedSlot));
            }
        }

        const uint32_t frameSections[2] = {k[39], k[40]};
        for (uint32_t frameSection = 0; frameSection != 2u; ++frameSection)
        {
            const uint32_t section = frameSections[frameSection];
            if (CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                     ::ga2::gptr<const char>(section)) == 0)
                continue;
            if (::ga2::load<uint32_t>(sp + 0x3a4u) != 0u)
            {
                const int32_t frameId = CIdxRead_GetIntFromIdx(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx), 0, 0);
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                const auto frame =
                    AxlClumpGetFrameByUserId(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))),
                                             static_cast<uint64_t>(static_cast<int64_t>(frameId)));
                if (frame.addr != 0u)
                    ::ga2::store<uint32_t>(selfAddr + (frameSection == 0u ? (GA2_DISC_IS(EIGOU_1) ? 0xb54u : 0xa54u)
                                                                          : (GA2_DISC_IS(EIGOU_1) ? 0x31cu : 0x308u)),
                                           frame.addr + 0x70u);
            }
        }

        const uint32_t sceneData = selfAddr + 0x168u;
        store<uint32_t>(sp + 0x3c4u, sceneData);
        const uint32_t sceneGlobal = ::ga2::load<uint32_t>(kSceneGlobal);
        const uint32_t sceneIndex = ::ga2::load<uint32_t>(sceneData);
        if (sceneIndex == ::ga2::load<uint32_t>(sceneGlobal + (GA2_DISC_IS(EIGOU_1) ? 0x5fcu : 0x554u)) &&
            CIdxRead_OpenSection(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx), ::ga2::gptr<const char>(k[41])) !=
                0)
        {
            const float zero = 0.0f;
            const float tau = ::ga2::floatFromBits(0x40c90fdau);
            const float degreesToRadians = ::ga2::floatFromBits(0x3c8efa34u);
            const float pi = ::ga2::floatFromBits(0x40490fdau);
            const float negPi = ::ga2::floatFromBits(0xc0490fdau);
            const float angle0 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                                                 ::ga2::gptr<const char>(k[42]), zero);
            ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xda8u : 0xca8u), angle0);
            const float angle1 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                                                 ::ga2::gptr<const char>(k[43]), zero);
            ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xdacu : 0xcacu), angle1);
            const float angle2 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                                                 ::ga2::gptr<const char>(k[44]), zero);
            const float radians0 = (angle2 * degreesToRadians) / tau;
            float reduced0 = Libc_modff(radians0, ::ga2::gptr<float>(sp + 0x350u)) * tau;
            auto *ctx = ::ga2::g_env.ctx;
            const uint32_t abovePi = pi < reduced0 ? 1u : 0u;
            ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (abovePi ? 0x00800000u : 0u);
            if (abovePi != 0u)
            {
                reduced0 -= tau;
            }
            else
            {
                const uint32_t atOrBelowNegativePi = reduced0 <= negPi ? 1u : 0u;
                ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (atOrBelowNegativePi ? 0x00800000u : 0u);
                if (atOrBelowNegativePi != 0u)
                    reduced0 += tau;
            }
            ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xdb0u : 0xcb0u), reduced0);

            const float angle3 = CIdxRead_GetFloatFromKey_C00267(::ga2::gptr<::ga2::types::CIdxRead>(secondaryIdx),
                                                                 ::ga2::gptr<const char>(k[45]), zero);
            const float radians1 = (angle3 * degreesToRadians) / tau;
            float reduced1 = Libc_modff(radians1, ::ga2::gptr<float>(sp + 0x350u)) * tau;
            const uint32_t abovePi2 = pi < reduced1 ? 1u : 0u;
            ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (abovePi2 ? 0x00800000u : 0u);
            if (abovePi2 != 0u)
            {
                reduced1 -= tau;
            }
            else
            {
                const uint32_t atOrBelowNegativePi2 = reduced1 <= negPi ? 1u : 0u;
                ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (atOrBelowNegativePi2 ? 0x00800000u : 0u);
                if (atOrBelowNegativePi2 != 0u)
                    reduced1 += tau;
            }
            ::ga2::store<float>(selfAddr + (GA2_DISC_IS(EIGOU_1) ? 0xdb4u : 0xcb4u), reduced1);
        }
    }

    const auto compare = [](bool condition) {
        auto &fcr31 = ::ga2::g_env.ctx->fcr31;
        fcr31 = (fcr31 & ~0x00800000u) | (condition ? 0x00800000u : 0u);
        return condition;
    };
    {
        const gptr<CIdxRead> reader(sp + 0x10u);
        constexpr bool e1 = GA2_DISC_IS(EIGOU_1);
        constexpr uint32_t base = e1 ? 0x30d5c0u : (GA2_DISC_IS(MUGEN_1) ? 0x2ff080u : 0x3004b0u);
        const auto key = [](uint32_t offset) { return gptr<const char>(base + offset); };
        const auto getInt = [&](uint32_t offset, int32_t def = 0) {
            return CIdxRead_GetIntFromKey(reader, key(offset), def);
        };
        const auto getFloat = [&](uint32_t offset, float def = 0.f) {
            return CIdxRead_GetFloatFromKey_C00267(reader, key(offset), def);
        };
        const auto rounded = [&](float f) { return ::ga2::cvtWS(compare(0.f <= f) ? f + 0.5f : f - 0.5f); };
        const auto scene = [&]() { return load<uint32_t>(modelLayout.sceneMapSlot); };
        const auto mode = [&]() { return load<uint32_t>(load<uint32_t>(sp + 0x3a0u)); };
        const auto slot = [&](uint32_t offset) { return load<uint32_t>(selfAddr + 8u) + offset; };
        const auto adjusted = [&](uint32_t entry) {
            return gptr<void>(selfAddr + static_cast<uint32_t>(load<int16_t>(entry)));
        };
        if (CIdxRead_OpenSection(reader, key(0u)))
        {
            const int32_t rawCount = getInt(0x10u);
            store<int32_t>(selfAddr + 0x200u, rawCount);
            const int32_t count = rounded(static_cast<float>(rawCount) * modelF28);
            store<int32_t>(selfAddr + 0x200u, count);
            store<int32_t>(selfAddr + (e1 ? 0x208u : 0x204u), count);
            const uint32_t p = selfAddr + (e1 ? 12u : 0u);
            const int32_t second = getInt(0x20u);
            store<int32_t>(p + 0x210u, second);
            store<int32_t>(p + 0x20cu, second);
            const int32_t rawSecondCount = getInt(0x30u);
            store<int32_t>(p + 0x218u, rawSecondCount);
            store<int32_t>(p + 0x218u, rounded(static_cast<float>(rawSecondCount) * modelF29));
            const float x = getFloat(0x40u);
            store<uint32_t>(sp + 0x3c8u, p + 0x244u);
            store<uint32_t>(sp + 0x3ccu, p + 0x254u);
            store<float>(p + 0x240u, x);
            store<float>(p + 0x244u, x * modelF30);
            store<uint32_t>(sp + 0x3d0u, p + 0x264u);
            const float rawY = getFloat(0x58u);
            const float y = rawY * modelF31;
            store<float>(p + 0x24cu, rawY);
            store<float>(p + 0x250u, rawY);
            store<uint32_t>(sp + 0x3d4u, p + 0x268u);
            store<uint32_t>(sp + 0x3d8u, p + 0x260u);
            store<float>(p + 0x24cu, y);
            store<float>(p + 0x250u, y);
            const float z = getFloat(0x68u);
            store<float>(p + 0x254u, z);
            store<float>(p + 0x258u, z);
            const auto factor = [&](uint32_t i) { return load<float>(scene() + (e1 ? 0x638u : 0x58cu) + 4u * i); };
            store<float>(p + 0x264u, getFloat(0x78u, y * factor(0)));
            store<float>(p + 0x268u, getFloat(0x88u, z * factor(1)));
            const float rad = ::ga2::floatFromBits(0x3c8efa34u);
            const float deg = ::ga2::floatFromBits(0x42652ee1u);
            const float a = static_cast<float>(getInt(0x98u)) * rad * load<float>(sp + 0x3bcu);
            store<float>(p + 0x25cu, a);
            const float b = static_cast<float>(getInt(0xa8u)) * rad;
            store<float>(p + 0x260u, b);
            store<float>(p + 0x26cu, static_cast<float>(getInt(0xb8u, rounded(a * factor(2) * deg))) * rad);
            store<float>(p + 0x270u, static_cast<float>(getInt(0xc8u, rounded(b * factor(3) * deg))) * rad);
            const uint32_t amount = selfAddr + (e1 ? 0x394u : 0x374u);
            const int32_t value = CIdxRead_GetIntFromKey(reader, gptr<const char>(modelLayout.floatKeys[4]), 0);
            store<int32_t>(amount, value);
            store<int32_t>(amount, rounded(static_cast<float>(value) * load<float>(sp + 0x3b8u)));
            store<float>(selfAddr + 0x1d8u, compare(getFloat(0xd8u) == 0.f) ? 4000.f : getFloat(0xd8u));
            store<float>(selfAddr + (e1 ? 0x2b0u : 0x2a0u), getFloat(0xf0u));
            if (mode() == 1u)
            {
                const float scale = load<float>(load<uint32_t>(sp + 0x3e0u));
                for (uint32_t off : {0x244u, 0x25cu, 0x26cu})
                    store<float>(p + off, load<float>(p + off) * scale);
                const float sx = load<float>(load<uint32_t>(sp + 0x3dcu));
                store<float>(p + 0x24cu, load<float>(p + 0x24cu) * sx);
                store<float>(p + 0x250u, load<float>(p + 0x24cu));
                store<float>(p + 0x264u, load<float>(p + 0x264u) * sx);
                const int32_t scaled =
                    ::ga2::cvtWS(static_cast<float>(load<int32_t>(amount)) * load<float>(load<uint32_t>(sp + 0x3e4u)));
                store<int32_t>(amount, scaled == 0 ? 1 : scaled);
            }
            const auto field = [&](uint32_t off) { return load<float>(p + off); };
            const float slope = ::ga2::fdivS(field(0x260u) - field(0x25cu), field(0x24cu) - field(0x254u));
            const uint32_t record = load<uint32_t>(load<uint32_t>(sp + 0x174u) + 8u);
            store<float>(p + 0x274u, slope);
            store<float>(p + 0x278u, field(0x25cu) - slope * field(0x254u));
            const float slope2 = ::ga2::fdivS(field(0x270u) - field(0x26cu), field(0x264u) - field(0x268u));
            store<float>(p + 0x27cu, slope2);
            store<float>(p + 0x280u, ::ga2::fdivS(field(0x26cu), slope2 * field(0x268u)));
            const uint32_t output = selfAddr + (e1 ? 0x3d0u : 0x3a0u);
            store<float>(output, getFloat(0x108u, load<float>(record + 0x14u) + factor(4)) * load<float>(sp + 0x3c0u));
            store<float>(output + 4u, getFloat(0x120u));
            if (load<uint32_t>(load<uint32_t>(sp + 0x3c4u)) == load<uint32_t>(scene() + (e1 ? 0x5fcu : 0x554u)))
                store<int32_t>(selfAddr + (e1 ? 0xda4u : 0xca4u), getInt(0x138u));
            if (mode() == modelLayout.selectorValue)
            {
                store<float>(selfAddr + (e1 ? 0xc70u : 0xb70u), getFloat(0x150u));
                store<int32_t>(selfAddr + (e1 ? 0xc74u : 0xb74u), getInt(0x160u));
                if constexpr (e1)
                {
                    const auto entry = slot(0x38u);
                    ::ga2::call<void(gptr<void>)>(load<uint32_t>(entry + 4u), adjusted(entry));
                }
            }
            store<float>(selfAddr + (e1 ? 0x964u : 0x85cu), getFloat(0x178u, 1.f));
            store<float>(selfAddr + (e1 ? 0x968u : 0x860u), getFloat(0x188u, 2.f));
            store<float>(selfAddr + (e1 ? 0x940u : 0x850u), getFloat(0x1b0u, ::ga2::floatFromBits(0x3fb33333u)));
            store<float>(selfAddr + (e1 ? 0x944u : 0x854u), getFloat(0x1c8u, 50.f));
        }
        const auto entry = slot(0x30u);
        ::ga2::call<void(gptr<void>, gptr<CIdxRead>)>(load<uint32_t>(entry + 4u), adjusted(entry), reader);
        const uint32_t initialBegin = load<uint32_t>(sp + 0x174u);
        uint32_t end = load<uint32_t>(sp + 0x178u);
        for (uint32_t i = initialBegin; i != end; i += 4u)
        {
            const auto item = load<uint32_t>(i);
            if (item)
            {
                C01950(gptr<void>(item), 3u);
                end = load<uint32_t>(sp + 0x178u);
            }
        }
        const uint32_t begin = initialBegin == end ? initialBegin : load<uint32_t>(sp + 0x174u);
        (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
        store<uint32_t>(sp + 0x354u, begin);
        store<uint32_t>(sp + 0x178u, load<uint32_t>(sp + 0x178u) - (end - begin));
    }

    // C02212 three-disc continuation: Mugen-1 [0x191f6c,0x19262c), Eigou-1 [0x1975dc,0x197cb4), Eigou-2
    // [0x192acc,0x19318c). Live-ins and exits are listed in notes.md. The caller supplies selfAddr, sp, path (whose
    // addr was consumed by the reader load before this interval), and the live CIdxRead guest object at sp+0x10.
    {
        const gptr<CIdxRead> reader(sp + 0x10u);
        const auto signExtendWord = [](uint32_t value) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        struct C02212Layout
        {
            uint32_t sectionShotConfig, keyShotCount, keyBaseSpeed, keyShotSize;
            uint32_t shotParams[11], keyPayloadCount, keyMaximumShots, keyExtraBeforeMaximum;
            uint32_t sectionShotMode, sectionModeSub, sectionWeaponVector;
            uint32_t sectionWeaponWords, sectionWeaponScaled, sectionWeaponAdd;
            uint32_t shotHeap, shotPayload, sceneGlobal;
            uint32_t shotSlotsOffset, weaponVectorOffset, effectSlotsOffset;
            uint32_t effectOwnerGlobal, sceneLinkOffset, sceneOutputOffset;
            bool gateRecordModes;
        };
        constexpr C02212Layout k = [] {
            if constexpr (GA2_DISC == 1u)
            { // Mugen-1
                return C02212Layout{0x002ff260u,
                                    0x002fef60u,
                                    0x002fed38u,
                                    0x002fed48u,
                                    {0x002fed60u, 0x002fed78u, 0x002fed90u, 0x002feda0u, 0x002fedb0u, 0x002fedc0u,
                                     0x002fedd0u, 0x002fede0u, 0x002fedf0u, 0x002fee00u, 0x002fee10u},
                                    0x002fee28u,
                                    0x002ff270u,
                                    0u,
                                    0x002ff278u,
                                    0x002ff288u,
                                    0x002ff290u,
                                    0x002ff2a8u,
                                    0x002ff2c0u,
                                    0x002ff2e0u,
                                    0x002d2920u,
                                    0x002ff2f8u,
                                    0x002e8fbcu,
                                    0x2e8u,
                                    0x3a8u,
                                    0xa64u,
                                    0x002d2b40u,
                                    0x558u,
                                    0xc7cu,
                                    false};
            }
            else if constexpr (GA2_DISC == 3u)
            { // Eigou-1
                return C02212Layout{0x0030d7a0u,
                                    0x0030d4a0u,
                                    0x0030d278u,
                                    0x0030d288u,
                                    {0x0030d2a0u, 0x0030d2b8u, 0x0030d2d0u, 0x0030d2e0u, 0x0030d2f0u, 0x0030d300u,
                                     0x0030d310u, 0x0030d320u, 0x0030d330u, 0x0030d340u, 0x0030d350u},
                                    0x0030d368u,
                                    0x0030d7b8u,
                                    0x0030d7b0u,
                                    0x0030d7c8u,
                                    0x0030d7d8u,
                                    0x0030d7e0u,
                                    0x0030d7f8u,
                                    0x0030d810u,
                                    0x0030d830u,
                                    0x002e09a0u,
                                    0x0030d848u,
                                    0x002f7070u,
                                    0x2fcu,
                                    0x3d8u,
                                    0xb64u,
                                    0x002e0bc0u,
                                    0x600u,
                                    0xe68u,
                                    true};
            }
            else
            { // Eigou-2 (GA2_DISC == 4)
                return C02212Layout{0x00300690u,
                                    0x00300390u,
                                    0x00300168u,
                                    0x00300178u,
                                    {0x00300190u, 0x003001a8u, 0x003001c0u, 0x003001d0u, 0x003001e0u, 0x003001f0u,
                                     0x00300200u, 0x00300210u, 0x00300220u, 0x00300230u, 0x00300240u},
                                    0x00300258u,
                                    0x003006a0u,
                                    0u,
                                    0x003006a8u,
                                    0x003006b8u,
                                    0x003006c0u,
                                    0x003006d8u,
                                    0x003006f0u,
                                    0x00300710u,
                                    0x002d39a0u,
                                    0x00300728u,
                                    0x002ea06cu,
                                    0x2e8u,
                                    0x3a8u,
                                    0xa64u,
                                    0x002d3bc0u,
                                    0x558u,
                                    0xc7cu,
                                    false};
            }
        }();
        static_assert(GA2_DISC == 1u || GA2_DISC == 3u || GA2_DISC == 4u,
                      "C02212 is defined for Mugen-1, Eigou-1, and Eigou-2");

        if (load<uint32_t>(selfAddr + 0x16cu) != modelLayout.selectorValue &&
            CIdxRead_OpenSection(reader, gptr<const char>(k.sectionShotConfig)) != 0)
        {
            const int32_t shotCount = CIdxRead_GetIntFromKey(reader, gptr<const char>(k.keyShotCount), 0);
            ::ga2::g_env.ctx->f[20] = 0.0f;
            const float baseSpeed = CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(k.keyBaseSpeed), 0.0f);
            ::ga2::store<float>(sp + 0x360u, baseSpeed);
            uint32_t pendingBits =
                static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader, gptr<const char>(k.keyShotSize), 0));
            const auto readIntAndStorePrevious = [&](uint32_t key, uint32_t offset) {
                ::ga2::store<uint32_t>(sp + offset, pendingBits);
                const int32_t result = CIdxRead_GetIntFromKey(reader, gptr<const char>(key), 0);
                pendingBits = static_cast<uint32_t>(result);
            };
            const auto readFloatAndStorePrevious = [&](uint32_t key, uint32_t offset) {
                ::ga2::store<uint32_t>(sp + offset, pendingBits);
                const float result = CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(key), 0.0f);
                pendingBits = ::ga2::bitsOfFloat(result);
            };
            readIntAndStorePrevious(k.shotParams[0], 0x364u);
            readIntAndStorePrevious(k.shotParams[1], 0x368u);
            readIntAndStorePrevious(k.shotParams[2], 0x36cu);
            readIntAndStorePrevious(k.shotParams[3], 0x370u);
            readIntAndStorePrevious(k.shotParams[4], 0x374u);
            readIntAndStorePrevious(k.shotParams[5], 0x378u);
            readFloatAndStorePrevious(k.shotParams[6], 0x37cu);
            readIntAndStorePrevious(k.shotParams[7], 0x380u);
            readIntAndStorePrevious(k.shotParams[8], 0x384u);
            readFloatAndStorePrevious(k.shotParams[9], 0x388u);
            readFloatAndStorePrevious(k.shotParams[10], 0x38cu);
            ::ga2::store<uint32_t>(sp + 0x390u, pendingBits);
            const int32_t payloadCount = CIdxRead_GetIntFromKey(reader, gptr<const char>(k.keyPayloadCount), 0);
            store<int32_t>(sp + 0x394u, payloadCount);
            int32_t maximumShots = CIdxRead_GetIntFromKey(
                reader, gptr<const char>(k.keyExtraBeforeMaximum ? k.keyExtraBeforeMaximum : k.keyMaximumShots), -1);
            const int32_t rawMaximumShots =
                k.keyExtraBeforeMaximum ? CIdxRead_GetIntFromKey(reader, gptr<const char>(k.keyMaximumShots), 1) : 0;
            if (maximumShots == -1)
                maximumShots = 16;
            for (int32_t index = 0; index < shotCount; ++index)
            {
                const int32_t frameId = CIdxRead_GetIntFromIdx(reader, index, 0);
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                if (clump == 0u)
                    continue;
                const auto frameObject =
                    AxlClumpGetFrameByUserId(signExtendWord(clump), signExtendWord(static_cast<uint32_t>(frameId)));
                if (frameObject.addr == 0u)
                    continue;
                const uint32_t shot = C00059(uint64_t{0x270u}).addr;
                Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(sp + 0x360u),
                                                signExtendWord(frameObject.addr + 0x70u),
                                                static_cast<uint64_t>(selfAddr));
                ::ga2::store<uint32_t>(selfAddr + k.shotSlotsOffset + static_cast<uint32_t>(index) * 4u, shot);
                if constexpr (GA2_DISC == 3u)
                    ::ga2::store<uint32_t>(shot + 0x260u, static_cast<uint32_t>(rawMaximumShots));
            }
            if (shotCount > 0)
            {
                const int32_t cap = maximumShots;
                (void)Game_CreateVoiceObject_C01866(gptr<void>(static_cast<uint32_t>(cap)),
                                                    signExtendWord(selfAddr + 0x190u),
                                                    gptr<void>(::ga2::load<uint32_t>(selfAddr + k.shotSlotsOffset)));
            }
        }

        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionShotMode)) != 0)
        {
            const uint32_t shotMode = ::ga2::load<uint32_t>(selfAddr + 0x170u);
            if (shotMode == 2u)
            {
                const auto effectPath = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
                float angle = 0.0f;
                const float kAngleStep = ::ga2::floatFromBits(0x40060a91u);
                const uint32_t effectOwnerGlobal = k.effectOwnerGlobal;
                for (int32_t i = 0; i < 3; ++i)
                {
                    const uint32_t owner = ::ga2::load<uint32_t>(effectOwnerGlobal);
                    const uint32_t effectAsset =
                        C00419(gptr<void>(::ga2::load<uint32_t>(owner + 4u)), effectPath, uint64_t{0}).addr;
                    const uint32_t effectSlot = selfAddr + k.effectSlotsOffset + static_cast<uint32_t>(i) * 4u;
                    ::ga2::store<uint32_t>(effectSlot, effectAsset);
                    ::ga2::store<uint32_t>(effectAsset + 0xdcu, 1u);
                    (void)Game_NewShotEffect_C02247(gptr<void>(selfAddr), i, angle);
                    const uint32_t activeAsset = ::ga2::load<uint32_t>(effectSlot);
                    ::ga2::store<uint32_t>(activeAsset + 0xd0u, 0u);
                    angle = Axl_WrapAngle(angle + kAngleStep);
                }
            }
            else if (shotMode == 11u)
            {
                const auto pathValue = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                    const auto frameObject =
                        AxlClumpGetFrameByUserId(signExtendWord(clump), static_cast<uint64_t>(0x2bcu + i));
                    if (frameObject.addr != 0u)
                    {
                        C02064(gptr<void>(selfAddr), pathValue, frameObject.addr, i);
                    }
                }
            }
            else if (shotMode == 12u)
            {
                const auto pathValue = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
                C02045(gptr<void>(selfAddr), pathValue);
            }
        }

        if (!k.gateRecordModes || ::ga2::load<uint32_t>(selfAddr + 0x16cu) == 0x3du)
        {
            if (::ga2::load<uint32_t>(selfAddr + 0x170u) == 13u)
                Game_LoadRecordSettings_C02070(gptr<void>(selfAddr), reader);
            if (::ga2::load<uint32_t>(selfAddr + 0x170u) == 10u)
            {
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                const auto frameObject = AxlClumpGetFrameByUserId(signExtendWord(clump), 0xc8u);
                Game_SetWord_C02109(gptr<void>(selfAddr), frameObject.addr);
            }
            if (::ga2::load<uint32_t>(selfAddr + 0x170u) == 15u)
            {
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                const auto frameObject = AxlClumpGetFrameByUserId(signExtendWord(clump), 0x1f4u);
                Game_SetWord_C02095(gptr<void>(selfAddr), frameObject.addr);
            }
        }

        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionModeSub)) != 0)
        {
            const auto path0 = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
            auto selectedPath = path0;
            if (::ga2::load<uint32_t>(selfAddr + 0x170u) == 2u)
            {
                const uint32_t scene = ::ga2::load<uint32_t>(k.sceneGlobal);
                if (::ga2::load<uint32_t>(scene + k.sceneLinkOffset) != 0u)
                    selectedPath = CIdxRead_GetStrPtrFromIdx(reader, 1, path0);
            }
            if (selectedPath.addr != 0u)
            {
                const uint32_t scene = ::ga2::load<uint32_t>(k.sceneGlobal);
                C02963(gptr<void>(::ga2::load<uint32_t>(scene + k.sceneOutputOffset)), selectedPath, 0u);
            }
        }

        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionWeaponVector)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t value = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                if (value == -1)
                    break;
                Game_CommonWeaponVectorPush_C01948(gptr<void>(selfAddr), static_cast<uint32_t>(value), 0u);
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x3a4u);
                if (clump != 0u)
                {
                    const auto frameObject =
                        AxlClumpGetFrameByUserId(signExtendWord(clump), signExtendWord(static_cast<uint32_t>(value)));
                    if (frameObject.addr != 0u)
                    {
                        const uint32_t vectorBegin = ::ga2::load<uint32_t>(selfAddr + k.weaponVectorOffset + 4u);
                        ::ga2::store<uint32_t>(vectorBegin + recordOffset + 4u, frameObject.addr + 0x70u);
                    }
                }
                recordOffset += 0x18u;
            }
        }

        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionWeaponWords)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t value = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                if (value == -1)
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(selfAddr + k.weaponVectorOffset + 4u);
                ::ga2::store<uint32_t>(vectorBegin + recordOffset + 8u, static_cast<uint32_t>(value));
                recordOffset += 0x18u;
            }
        }

        // Both weapon lists end at a negative sentinel. The guest loops on bc1fl.
        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionWeaponScaled)) != 0)
        {
            const float kWeaponScale = ::ga2::floatFromBits(0x3c23d70au);
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t integer = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                const float scaled = static_cast<float>(integer) * kWeaponScale;
                if (compare(scaled < 0.0f))
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(selfAddr + k.weaponVectorOffset + 4u);
                ::ga2::store<float>(vectorBegin + recordOffset + 0x0cu, scaled);
                recordOffset += 0x18u;
            }
        }

        if (CIdxRead_OpenSection(reader, gptr<const char>(k.sectionWeaponAdd)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const float delta = CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index),
                                                                    ::ga2::floatFromBits(0xbf800000u));
                index += 1;
                if (compare(delta < 0.0f))
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(selfAddr + k.weaponVectorOffset + 4u);
                const uint32_t record = vectorBegin + recordOffset;
                const float oldValue = ::ga2::load<float>(record + 0x10u);
                ::ga2::store<float>(record + 0x10u, oldValue + delta);
                recordOffset += 0x18u;
            }
        }

        const uint32_t pending = ::ga2::load<uint32_t>(sp + 0x174u);
        ::ga2::store<uint32_t>(sp + 0x354u, pending); // delay-slot store in each disc variant
        if (pending != 0u)
        {
            (void)C00024(gptr<void>(k.shotHeap), gptr<void>(pending), uint64_t{k.shotPayload}, uint64_t{0x86u});
        }

        CIdxRead_Delete_C00251(gptr<void>(sp + 0x10u), 2u);
        const auto restoreGpr = [sp](unsigned reg, uint32_t offset) {
            const uint64_t value = ::ga2::load<uint64_t>(sp + offset);
            const __m128i old = ::ga2::g_env.ctx->r[reg];
            ::ga2::g_env.ctx->r[reg] =
                _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), static_cast<int64_t>(value));
        };
        restoreGpr(16u, 0x3f0u);
        restoreGpr(17u, 0x3f8u);
        restoreGpr(18u, 0x400u);
        restoreGpr(19u, 0x408u);
        restoreGpr(20u, 0x410u);
        restoreGpr(21u, 0x418u);
        restoreGpr(22u, 0x420u);
        restoreGpr(23u, 0x428u);
        restoreGpr(30u, 0x430u);
        restoreGpr(31u, 0x438u);
        for (uint32_t i = 0u; i < 12u; ++i)
            ::ga2::g_env.ctx->f[20u + i] = ::ga2::load<float>(sp + 0x440u + i * 8u);
    }
}
GA2_END_DISC_NS
#endif
