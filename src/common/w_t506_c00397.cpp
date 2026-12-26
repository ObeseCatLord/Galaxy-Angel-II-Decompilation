// orig zettai 0x1169f0, mugen-1 0x116ac8, mugen-2 0x116a70, eigou-1 0x116ac8, eigou-2 0x116ac8; cluster C00397
// Load the indexed model description into the caller's model resource vectors.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/assert_trap.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
constexpr uint32_t kSectionStrings397[]{0x002d9db0u, 0x002f65c0u, 0x002db930u, 0x00304840u, 0x002f76c0u};
constexpr uint32_t kLoadContext397[]{0x002b6640u, 0x002d2b40u, 0x002b8140u, 0x002e0bc0u, 0x002d3bc0u};
constexpr uint32_t kModelSection397[]{0x002d9dd0u, 0x002f65e0u, 0x002db950u, 0x00304860u, 0x002f76e0u};
constexpr uint32_t kNumberFormat397[]{0x002d9de0u, 0x002f65f0u, 0x002db960u, 0x00304870u, 0x002f76f0u};
constexpr uint32_t kRecordIdKey397[]{0x002d9df0u, 0x002f6600u, 0x002db970u, 0x00304880u, 0x002f7700u};
constexpr uint32_t kRecordSubsectionKey397[]{0x002d9df8u, 0x002f6608u, 0x002db978u, 0x00304888u, 0x002f7708u};
constexpr uint32_t kRecordIntKeyA397[]{0x002d9df8u, 0x002f6608u, 0x002db978u, 0x00304888u, 0x002f7708u};
constexpr uint32_t kRecordIntKeyB397[]{0x002d9e00u, 0x002f6610u, 0x002db980u, 0x00304890u, 0x002f7710u};
constexpr uint32_t kRecordFloatKeyFirst397[]{0x002d9e08u, 0x002f6618u, 0x002db988u, 0x00304898u, 0x002f7718u};
constexpr uint32_t kRecordFloatKey397[]{0x002d9e18u, 0x002f6628u, 0x002db998u, 0x003048a8u, 0x002f7728u};
constexpr uint32_t kFrameworkSlot397[]{0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t kEntry397[]{0x001169f0u, 0x00116ac8u, 0x00116a70u, 0x00116ac8u, 0x00116ac8u};
constexpr uint32_t kAssertFormat397[]{0x002d9e28u, 0x002f6638u, 0x002db9a8u, 0x003048b8u, 0x002f7738u};
constexpr uint32_t kAssertFile397[]{0x002d9d78u, 0x002f6588u, 0x002db8f8u, 0x00304808u, 0x002f7688u};
constexpr uint32_t kAssertFunction397[]{0x002d9da8u, 0x002f65b8u, 0x002db928u, 0x00304838u, 0x002f76b8u};
constexpr uint32_t kAssertExpression397[]{0x002d9e48u, 0x002f6658u, 0x002db9c8u, 0x003048d8u, 0x002f7758u};
constexpr uint32_t kAssertLine397[]{0x17au, 0x189u, 0x17au, 0x189u, 0x189u};

struct SavedF20_397
{
    uint32_t at;
    float value;
    explicit SavedF20_397(uint32_t address) : at(address), value(::ga2::g_env.ctx->f[20])
    {
        store<float>(at, value);
    }
    ~SavedF20_397() { ::ga2::g_env.ctx->f[20] = load<float>(at); }
};

}

uint32_t C00397_Load(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0x70u, 16u);
    w114::save(frame, 0x78u, 17u);
    w114::save(frame, 0x80u, 18u);
    w114::save(frame, 0x88u, 19u);
    w114::save(frame, 0x90u, 20u);
    w114::save(frame, 0x98u, 21u);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0xa8u, 23u);
    w114::save(frame, 0xb0u, 30u);
    w114::save(frame, 0xb8u, 31u);
    SavedF20_397 savedF20(frame.addr() + 0xc0u);

    const uint32_t sp = frame.addr();
    const uint32_t obj = self.addr;
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)C00234(gptr<void>(sp), path, 1u);

    if (CIdxRead_OpenSection(gptr<CIdxRead>(sp), gptr<const char>(kSectionStrings397[GA2_DISC])))
        (void)CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(sp),
            gptr<const char>(kSectionStrings397[GA2_DISC] + 8u), gptr<const char>(0u));

    if (CIdxRead_OpenSection(gptr<CIdxRead>(sp), gptr<const char>(kSectionStrings397[GA2_DISC] + 0x10u)))
    {
        uint32_t index = 0u;
        for (;; ++index)
        {
            const uint32_t axoPath = CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(sp),
                static_cast<int32_t>(index), gptr<const char>(0u)).addr;
            if (axoPath == 0u)
                break;

            const uint32_t context = load<uint32_t>(kLoadContext397[GA2_DISC]);
            const uint32_t loadedAxo = Common_LoadAxoByKeyTail_C00430(
                gptr<void>(load<uint32_t>(context + 4u)), axoPath).addr;
            const uint32_t axo = C00059(0xcu).addr;
            CAxo_CAxo(gptr<void>(axo));
            // This write is C00514's delay-slot effect and keeps the receiver for both append branches.
            store<uint32_t>(sp + 0x20u, axo);
            C00514(gptr<void>(loadedAxo), gptr<void>(axo));

            // Append the axo pointer to self + 0x20, preserving the original null-begin path.
            const uint32_t axoVector = obj + 0x20u;
            const uint32_t axoBegin = load<uint32_t>(axoVector + 8u);
            const uint32_t axoEnd = load<uint32_t>(axoVector + 0xcu);
            if (axoBegin == axoEnd)
            {
                C06134(gptr<void>(axoVector), gptr<void>(axoBegin), gptr<const uint32_t>(sp + 0x20u));
            }
            else
            {
                if (axoBegin != 0u)
                    store<uint32_t>(axoBegin, load<uint32_t>(sp + 0x20u));
                store<uint32_t>(axoVector + 8u, axoBegin + 4u);
            }

            const uint32_t atomicEntry = C00059(0x10u).addr;
            const uint32_t atomicVector = obj + 0x54u;
            const uint32_t entryBegin = load<uint32_t>(atomicVector + 8u);
            const uint32_t entryEnd = load<uint32_t>(atomicVector + 0xcu);
            store<uint32_t>(sp + 0x24u, atomicEntry);
            store<uint32_t>(atomicEntry + 4u, 0u);
            store<uint32_t>(atomicEntry + 8u, 0u);
            // The +0xc store is the compare's delay slot, after both vector bounds are read.
            store<uint32_t>(atomicEntry + 0xcu, 0u);
            if (entryBegin == entryEnd)
                C06135(gptr<void>(atomicVector), gptr<void>(entryBegin), gptr<const uint32_t>(sp + 0x24u));
            else
            {
                if (entryBegin != 0u)
                    store<uint32_t>(entryBegin, atomicEntry);
                store<uint32_t>(atomicVector + 8u, entryBegin + 4u);
            }

            const uint32_t clump = load<uint32_t>(load<uint32_t>(sp + 0x20u) + 4u);
            const uint32_t atomicCount = load<uint32_t>(clump + 0x1cu);
            for (uint32_t atomicIndex = 0u; atomicIndex < atomicCount; ++atomicIndex)
            {
                const uint32_t atomic = AxlClumpGetAtomic(clump, atomicIndex).addr;
                const uint32_t object = C00059(0x34u).addr;
                CAtomicObj_CAtomicObj(gptr<void>(object), obj, atomic);
                store<uint32_t>(sp + 0x28u, object);

                const uint32_t objectBegin = load<uint32_t>(atomicEntry + 8u);
                const uint32_t objectEnd = load<uint32_t>(atomicEntry + 0xcu);
                if (objectBegin == objectEnd)
                {
                    C06136(gptr<void>(atomicEntry), gptr<void>(objectBegin), gptr<const uint32_t>(sp + 0x28u));
                }
                else
                {
                    if (objectBegin != 0u)
                        store<uint32_t>(objectBegin, load<uint32_t>(sp + 0x28u));
                    store<uint32_t>(atomicEntry + 8u, objectBegin + 4u);
                }
                if (load<uint32_t>(obj + 0x14u) != 0u)
                {
                    const uint32_t currentObject = load<uint32_t>(sp + 0x28u);
                    store<uint32_t>(currentObject + 0x18u, 0u);
                    store<uint32_t>(currentObject + 0x14u, 1u);
                }
            }
        }
    }

    // The second section contains additional model paths, appended to self + 0x30.
    if (CIdxRead_OpenSection(gptr<CIdxRead>(sp), gptr<const char>(kModelSection397[GA2_DISC])))
    {
        for (uint32_t index = 0u;; ++index)
        {
            const uint32_t modelPath = CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(sp),
                static_cast<int32_t>(index), gptr<const char>(0u)).addr;
            if (modelPath == 0u)
                break;
            const uint32_t context = load<uint32_t>(kLoadContext397[GA2_DISC]);
            const uint32_t model = Common_LoadModelResource_C00432(
                gptr<void>(load<uint32_t>(context + 4u)), modelPath).addr;
            const uint32_t vector = obj + 0x30u;
            const uint32_t begin = load<uint32_t>(vector + 8u);
            const uint32_t capacity = load<uint32_t>(vector + 0xcu);
            // The model pointer is written in the bounds compare's delay slot on every branch.
            store<uint32_t>(sp + 0x40u, model);
            if (begin == capacity)
            {
                C06137(gptr<void>(vector), gptr<void>(begin), gptr<const uint32_t>(sp + 0x40u));
            }
            else
            {
                if (begin != 0u)
                    store<uint32_t>(begin, model);
                store<uint32_t>(vector + 8u, begin + 4u);
            }
        }
    }

    // Numbered configuration sections create one 0x1c record each.
    // The first branch lands after the increment at the bottom of the loop.
    for (uint32_t recordIndex = 0u;; ++recordIndex)
    {
        const uint32_t formatted = sp + 0x50u;
        const uint64_t signedIndex = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(recordIndex)));
        (void)Libc_sprintf_C05663(gptr<char>(formatted), gptr<const char>(kNumberFormat397[GA2_DISC]),
            signedIndex, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f);
        if (!CIdxRead_OpenSection(gptr<CIdxRead>(sp), gptr<const char>(formatted)))
            break;

        const uint32_t allocation = C00059(0x1cu).addr;
        const uint32_t vector = obj + 0x40u;
        const uint32_t begin = load<uint32_t>(vector + 8u);
        const uint32_t capacity = load<uint32_t>(vector + 0xcu);
        if (begin == capacity)
        {
            store<uint32_t>(sp + 0x60u, allocation);
            C06138(gptr<void>(vector), gptr<void>(begin), gptr<const uint32_t>(sp + 0x60u));
        }
        else
        {
            if (begin != 0u)
                store<uint32_t>(begin, allocation);
            store<uint32_t>(vector + 8u, begin + 4u);
        }

        const int32_t id = CIdxRead_GetIntFromKey(gptr<CIdxRead>(sp),
            gptr<const char>(kRecordIdKey397[GA2_DISC]), 0);
        const uint32_t record = load<uint32_t>(load<uint32_t>(obj + 0x44u) + recordIndex * 4u);
        store<uint32_t>(obj + 0x100u, 0u);
        store<uint32_t>(record, static_cast<uint32_t>(id));
        store<uint32_t>(record + 4u, 0xffffffffu);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 0xcu, 0x3f800000u);
        store<uint32_t>(record + 0x10u, 0u);
        store<uint32_t>(record + 0x14u, 0u);
        store<uint32_t>(record + 0x18u, 0u);

        if (CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(sp),
                gptr<const char>(kRecordSubsectionKey397[GA2_DISC]), gptr<const char>(0u)).addr == 0u)
            continue;
        ::ga2::g_env.ctx->f[20] = 0.0f;
        const auto entry = [&]() {
            return load<uint32_t>(load<uint32_t>(obj + 0x44u) + recordIndex * 4u);
        };
        const int32_t valueA = CIdxRead_GetIntFromKey(gptr<CIdxRead>(sp),
            gptr<const char>(kRecordIntKeyA397[GA2_DISC]), 0);
        store<uint32_t>(entry() + 4u, static_cast<uint32_t>(valueA));
        const int32_t valueB = CIdxRead_GetIntFromKey(gptr<CIdxRead>(sp),
            gptr<const char>(kRecordIntKeyB397[GA2_DISC]), 0);
        store<uint32_t>(entry() + 8u, static_cast<uint32_t>(valueB));
        const float first = CIdxRead_GetFloatFromKey_C00267(gptr<CIdxRead>(sp),
            gptr<const char>(kRecordFloatKeyFirst397[GA2_DISC]), 0.0f);
        store<float>(entry() + 0xcu, first);
        const float second = CIdxRead_GetFloatFromKey_C00267(gptr<CIdxRead>(sp),
            gptr<const char>(kRecordFloatKey397[GA2_DISC]), 0.0f);
        const uint32_t node = entry();
        store<float>(node + 0x10u, second);
        const uint32_t modelIndex = load<uint32_t>(node);
        const uint32_t motionIndex = load<uint32_t>(node + 4u);
        const uint32_t model = load<uint32_t>(load<uint32_t>(obj + 0x24u) + modelIndex * 4u);
        const uint32_t motion = load<uint32_t>(load<uint32_t>(obj + 0x34u) + motionIndex * 4u);

        uint32_t framework = load<uint32_t>(kFrameworkSlot397[GA2_DISC]);
        if (framework == 0u)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(kFrameworkSlot397[GA2_DISC], framework);
        }
        const uint32_t clump = load<uint32_t>(model + 4u);
        const uint32_t animation = AxlAnimCreate(
            gptr<void>(clump), static_cast<uint64_t>(framework + 0x2cu)).addr;
        const uint32_t currentNode = load<uint32_t>(load<uint32_t>(obj + 0x44u) + recordIndex * 4u);
        store<uint32_t>(currentNode + 0x18u, animation);
        if (animation == 0u)
        {
            const auto sx = [](uint32_t x) {
                return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));
            };
            const uint32_t pc = kEntry397[GA2_DISC] + 0x498u;
            (void)Libc_printf(gptr<const char>(kAssertFormat397[GA2_DISC]),
                sx(kAssertFile397[GA2_DISC]), kAssertLine397[GA2_DISC],
                sx(kAssertFunction397[GA2_DISC]), sx(kAssertExpression397[GA2_DISC]),
                w114::reg(9u), w114::reg(10u), w114::reg(11u),
                ::ga2::g_env.ctx->f[12], ::ga2::g_env.ctx->f[13],
                ::ga2::g_env.ctx->f[14], ::ga2::g_env.ctx->f[15],
                ::ga2::g_env.ctx->f[16], ::ga2::g_env.ctx->f[17],
                ::ga2::g_env.ctx->f[18], ::ga2::g_env.ctx->f[19]);
            trap::breakAt(pc);
            return 1u;
        }

        AxlAnimSetMotionData(gptr<void>(animation), gptr<void>(load<uint32_t>(motion)));
        const float animationDt = ::ga2::g_env.ctx->f[20];
        Axl_SetFloat_4(gptr<void>(animation), animationDt);
        Axl_SetWord_0(gptr<void>(animation), 1u);
        AxlAnimUpdate(gptr<void>(animation), animationDt);
        const uint32_t animInfo = load<uint32_t>(animation + 0x1cu);
        const uint32_t animOffset = load<uint32_t>(animInfo + 4u);
        const uint32_t frameCount = load<uint16_t>(animInfo + 0x20u + animOffset);
        const float frameRate = ::ga2::fdivS(static_cast<float>(frameCount), 60.0f);
        const uint32_t refreshedNode = load<uint32_t>(load<uint32_t>(obj + 0x44u) + recordIndex * 4u);
        store<float>(refreshedNode + 0x14u, frameRate);
    }

    (void)Common_SelectEntryByIndex(gptr<void>(obj), static_cast<int32_t>(load<uint32_t>(obj + 0x50u)));
    CIdxRead_Delete_C00251(gptr<void>(sp), 2u);
    return 1u;
}
GA2_END_DISC_NS
