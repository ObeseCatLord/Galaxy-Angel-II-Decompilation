#include "ga2gen.h"
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
uint64_t c06916CallSlot(uint32_t object, uint32_t slot)
{
    const uint32_t vtable = ::ga2::load<uint32_t>(object);
    const int32_t adjust = ::ga2::load<int16_t>(vtable + slot);
    const uint32_t function = ::ga2::load<uint32_t>(vtable + slot + 4u);
    const uint32_t adjustedThis = object + static_cast<uint32_t>(adjust);
    return ::ga2::call<uint64_t(::ga2::gptr<void>)>(function, ::ga2::gptr<void>(adjustedThis));
}

uint64_t c06916CallSlotWithPath(uint32_t object, uint32_t slot, ::ga2::gptr<const char> path)
{
    const uint32_t vtable = ::ga2::load<uint32_t>(object);
    const int32_t adjust = ::ga2::load<int16_t>(vtable + slot);
    const uint32_t function = ::ga2::load<uint32_t>(vtable + slot + 4u);
    const uint32_t adjustedThis = object + static_cast<uint32_t>(adjust);
    return ::ga2::call<uint64_t(::ga2::gptr<void>, ::ga2::gptr<const char>)>(function, ::ga2::gptr<void>(adjustedThis),
                                                                             path);
}

void c06916SaveFpr(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
{
    ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
}

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t k06916Global = 0x002cca6cu;
constexpr uint32_t k06916RangeSection = 0x002e1570u;
constexpr uint32_t k06916RangeKey = 0x002e1578u;
constexpr uint32_t k06916RangeFormat = 0x002e1588u;
constexpr uint32_t k06916ModelSection = 0x002e1598u;
constexpr uint32_t k06916FrameSection = 0x002e15a8u;
constexpr uint32_t k06916SubFrameSection = 0x002e15c0u;
constexpr uint32_t k06916AngleSection = 0x002e15d8u;
constexpr uint32_t k06916AngleKeys[4] = {0x002e15f0u, 0x002e1600u, 0x002e1610u, 0x002e1618u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t k06916Global = 0x002ce58cu;
constexpr uint32_t k06916RangeSection = 0x002e3210u;
constexpr uint32_t k06916RangeKey = 0x002e3218u;
constexpr uint32_t k06916RangeFormat = 0x002e3228u;
constexpr uint32_t k06916ModelSection = 0x002e3238u;
constexpr uint32_t k06916FrameSection = 0x002e3248u;
constexpr uint32_t k06916SubFrameSection = 0x002e3260u;
constexpr uint32_t k06916AngleSection = 0x002e3278u;
constexpr uint32_t k06916AngleKeys[4] = {0x002e3290u, 0x002e32a0u, 0x002e32b0u, 0x002e32b8u};
#endif
} // namespace

// orig zettai 0x183b28, mugen-2 0x1855c8; cluster C06916
// Initialize the selected subobject, then read its model, frame and weapon settings.
void C06916(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x400u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x390u, 16u); // s0
    w114::save(frame, 0x398u, 17u); // s1
    w114::save(frame, 0x3a0u, 18u); // s2
    w114::save(frame, 0x3a8u, 19u); // s3
    w114::save(frame, 0x3b0u, 20u); // s4
    w114::save(frame, 0x3b8u, 21u); // s5
    w114::save(frame, 0x3c0u, 22u); // s6
    w114::save(frame, 0x3c8u, 23u); // s7
    w114::save(frame, 0x3d0u, 30u); // fp
    w114::save(frame, 0x3d8u, 31u); // ra
    c06916SaveFpr(frame, 0x3e0u, 20u);
    c06916SaveFpr(frame, 0x3e8u, 21u);
    c06916SaveFpr(frame, 0x3f0u, 22u);
    c06916SaveFpr(frame, 0x3f8u, 23u);

    const uint32_t oldSubobject = ::ga2::load<uint32_t>(self.addr + 0x624u);
    if (oldSubobject != 0u)
        Game_ReleaseSubObject_C02216(self);

    const int32_t rangeBaseBeforeInit = Game_RangeBaseOfWord168(self);
    const uint32_t subobject = self.addr + (rangeBaseBeforeInit == 10 ? 0x650u : 0x628u);
    if (rangeBaseBeforeInit == 10)
        ::ga2::store<uint32_t>(subobject + 0x58u, self.addr);
    ::ga2::store<uint32_t>(self.addr + 0x624u, subobject);

    (void)c06916CallSlotWithPath(subobject, 0x10u, path);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(c06916CallSlot(load<uint32_t>(self.addr + 0x624u), 0x80u)), 1u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(c06916CallSlot(load<uint32_t>(self.addr + 0x624u), 0x88u)), 0u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(c06916CallSlot(load<uint32_t>(self.addr + 0x624u), 0x90u)), 1u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(c06916CallSlot(load<uint32_t>(self.addr + 0x624u), 0x60u)), 0u);
    const uint32_t parsedObject = static_cast<uint32_t>(c06916CallSlot(load<uint32_t>(self.addr + 0x624u), 0xa8u));
    ::ga2::store<uint32_t>(frame.addr() + 0x370u, parsedObject);

    CIdxRead_CIdxRead(frame.ptr<void>(0u));
    (void)C00234(frame.ptr<void>(0u), path, 0u);
    const int32_t rangeBaseAfterLoad = Game_RangeBaseOfWord168(self);

    const auto reader = ::ga2::gptr<::ga2::types::CIdxRead>(frame.addr());
    if (rangeBaseAfterLoad == 10 && CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916RangeSection)) != 0)
    {
        const auto callbackPath =
            CIdxRead_GetStrPtrFromKey(reader, ::ga2::gptr<const char>(k06916RangeKey), ::ga2::gptr<const char>(0u));
        C02136(self, callbackPath);
        const auto rangeReaderRaw =
            Game_LoadIdxForSection_C01739(::ga2::gptr<void>(::ga2::load<uint32_t>(k06916Global)), reader,
                                          ::ga2::gptr<const char>(k06916RangeSection));
        const auto rangeReader = ::ga2::gptr<::ga2::types::CIdxRead>(rangeReaderRaw.addr);

        int32_t record = 0;
        for (;;)
        {
            const uint32_t keyBuffer = frame.addr() + 0x20u;
            (void)Libc_snprintf(::ga2::gptr<void>(keyBuffer), 0x100u, ::ga2::gptr<const char>(k06916RangeFormat),
                                static_cast<uint64_t>(static_cast<int64_t>(record)), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            (void)CIdxRead_OpenSection(rangeReader, ::ga2::gptr<const char>(keyBuffer));
            if (CIdxRead_OpenSection(rangeReader, ::ga2::gptr<const char>(keyBuffer)) == 0)
                break;

            const uint32_t recordBase = self.addr + static_cast<uint32_t>(record) * 0x10u;
            ++record;
            const float x0 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 0, 0.0f);
            ::ga2::store<float>(recordBase + 0x980u, x0);
            const float x1 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 100, 0.0f);
            ::ga2::store<float>(recordBase + 0x984u, x1);
            const float x2 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 200, 0.0f);
            ::ga2::store<float>(recordBase + 0x988u, x2);
            const float y0 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 700, 0.0f);
            ::ga2::store<float>(recordBase + 0xa00u, y0);
            const float y1 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 800, 0.0f);
            ::ga2::store<float>(recordBase + 0xa04u, y1);
            const float y2 = CIdxRead_GetFloatFromIdx_C00244(rangeReader, 900, 0.0f);
            ::ga2::store<float>(recordBase + 0xa08u, y2);
        }
    }

    if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916ModelSection)) != 0)
    {
        const auto modelPath = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
        if (modelPath.addr != 0u)
        {
            const uint32_t out = ::ga2::load<uint32_t>(self.addr + 0x7e8u);
            Game_FindCurrentModelCol_C01796(::ga2::gptr<uint32_t>(out), modelPath);
            ::ga2::store<uint32_t>(load<uint32_t>(self.addr + 0x7e8u) + 4u, ::ga2::load<uint32_t>(self.addr + 0x624u));
        }
    }

    if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916FrameSection)) != 0 && parsedObject != 0u)
    {
        const int32_t frameId = CIdxRead_GetIntFromIdx(reader, 0, 0);
        const auto frameObject =
            AxlClumpGetFrameByUserId(parsedObject, static_cast<uint64_t>(static_cast<int64_t>(frameId)));
        if (frameObject.addr != 0u)
            ::ga2::store<uint32_t>(self.addr + 0x974u, frameObject.addr + 0x70u);
    }

    if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916SubFrameSection)) != 0 && parsedObject != 0u)
    {
        const int32_t frameId = CIdxRead_GetIntFromIdx(reader, 0, 0);
        const auto frameObject =
            AxlClumpGetFrameByUserId(parsedObject, static_cast<uint64_t>(static_cast<int64_t>(frameId)));
        if (frameObject.addr != 0u)
            ::ga2::store<uint32_t>(self.addr + 0x2bcu, frameObject.addr + 0x70u);
    }

    if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916AngleSection)) != 0)
    {
        const float zero = ::ga2::floatFromBits(0x00000000u);
        const float radiansPerDegree = ::ga2::floatFromBits(0x3c8efa34u);
        const float fullTurn = ::ga2::floatFromBits(0x40c90fdau);
        const float halfTurn = ::ga2::floatFromBits(0x40490fdau);
        const float negativeHalfTurn = ::ga2::floatFromBits(0xc0490fdau);
        const float degrees0 =
            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(k06916AngleKeys[0]), zero);
        ::ga2::store<float>(self.addr + 0xad8u, degrees0);
        const float degrees1 =
            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(k06916AngleKeys[1]), zero);
        ::ga2::store<float>(self.addr + 0xadcu, degrees1);

        const auto wrapAngle = [&](float degrees, uint32_t output) {
            const float turns = Libc_modff((degrees * radiansPerDegree) / fullTurn, ::ga2::gptr<float>(output));
            float angle = turns * fullTurn;
            if (angle > halfTurn)
                angle -= fullTurn;
            else if (angle <= negativeHalfTurn)
                angle += fullTurn;
            return angle;
        };

        const float angle0 = CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(k06916AngleKeys[2]), zero);
        ::ga2::store<float>(self.addr + 0xae0u, wrapAngle(angle0, frame.addr() + 0x120u));
        const float angle1 = CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(k06916AngleKeys[3]), zero);
        ::ga2::store<float>(self.addr + 0xae4u, wrapAngle(angle1, frame.addr() + 0x120u));
    }

    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t k06916SceneSection = 0x002e1620u;
        constexpr uint32_t k06916SceneFormat = 0x002e1630u;
        constexpr uint32_t k06916SceneKey1640 = 0x002e1640u;
        constexpr uint32_t k06916SceneKey1648 = 0x002e1648u;
        constexpr uint32_t k06916SceneKey1658 = 0x002e1658u;
        constexpr uint32_t k06916SceneKey1660 = 0x002e1660u;
        constexpr uint32_t k06916SceneKey1668 = 0x002e1668u;
        constexpr uint32_t k06916SceneKey1670 = 0x002e1670u;
        constexpr uint32_t k06916SceneKey1678 = 0x002e1678u;
        constexpr uint32_t k06916SceneKey1688 = 0x002e1688u;
        constexpr uint32_t k06916SceneKey1698 = 0x002e1698u;
        constexpr uint32_t k06916SceneKey16a8 = 0x002e16a8u;
        constexpr uint32_t k06916SceneKey16b8 = 0x002e16b8u;
        constexpr uint32_t k06916SceneGlobalSlot = 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t k06916SceneSection = 0x002e32c0u;
        constexpr uint32_t k06916SceneFormat = 0x002e32d0u;
        constexpr uint32_t k06916SceneKey1640 = 0x002e32e0u;
        constexpr uint32_t k06916SceneKey1648 = 0x002e32e8u;
        constexpr uint32_t k06916SceneKey1658 = 0x002e32f8u;
        constexpr uint32_t k06916SceneKey1660 = 0x002e3300u;
        constexpr uint32_t k06916SceneKey1668 = 0x002e3308u;
        constexpr uint32_t k06916SceneKey1670 = 0x002e3310u;
        constexpr uint32_t k06916SceneKey1678 = 0x002e3318u;
        constexpr uint32_t k06916SceneKey1688 = 0x002e3328u;
        constexpr uint32_t k06916SceneKey1698 = 0x002e3338u;
        constexpr uint32_t k06916SceneKey16a8 = 0x002e3348u;
        constexpr uint32_t k06916SceneKey16b8 = 0x002e3358u;
        constexpr uint32_t k06916SceneGlobalSlot = 0x002ce58cu;
#endif

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916SceneSection)) != 0)
        {
            const int32_t mode = ::ga2::load<int32_t>(self.addr + 0x168u);
            int32_t stringIndex = 0;
            if (mode == 2)
            {
                const uint32_t sceneObjectForChoice = ::ga2::load<uint32_t>(k06916SceneGlobalSlot);
                const uint32_t sceneMap =
                    sceneObjectForChoice == 0u ? 0u : ::ga2::load<uint32_t>(sceneObjectForChoice + 0x548u);
                if (sceneMap != 0u)
                    stringIndex = 1;
            }
            const auto selectedPath = CIdxRead_GetStrPtrFromIdx(reader, stringIndex, ::ga2::gptr<const char>(0u));

            const uint32_t tempReaderAddr = sp + 0x130u;
            CIdxRead_CIdxRead(::ga2::gptr<void>(tempReaderAddr));
            (void)C00234(::ga2::gptr<void>(tempReaderAddr), selectedPath, 0u);

            const uint32_t sceneObject = ::ga2::load<uint32_t>(k06916SceneGlobalSlot);
            const uint32_t vec270 = self.addr + 0x270u;
            const uint32_t vec274 = self.addr + 0x274u;
            const uint32_t vec280 = self.addr + 0x280u;
            ::ga2::store<uint32_t>(sp + 0x384u, vec270); // constructor call delay store
            ::ga2::store<uint32_t>(sp + 0x388u, vec274);
            ::ga2::store<uint32_t>(sp + 0x38cu, vec280); // scene-attribute call delay store
            const uint32_t sceneAttribute = Game_GetSceneMapAttribute_C01721(static_cast<uint64_t>(sceneObject), mode);

            const uint32_t formattedSection = sp + 0x150u;
            (void)Libc_snprintf(::ga2::gptr<void>(formattedSection), 0x100u, ::ga2::gptr<const char>(k06916SceneFormat),
                                static_cast<uint64_t>(sceneAttribute), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                0.0f, 0.0f, 0.0f);
            const auto tempReader = ::ga2::gptr<::ga2::types::CIdxRead>(tempReaderAddr);
            (void)CIdxRead_OpenSection(tempReader, ::ga2::gptr<const char>(formattedSection));

            const float zero = ::ga2::floatFromBits(0x00000000u);
            float value =
                CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1640), zero);
            ::ga2::store<float>(vec270, value);
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1648), zero);
            ::ga2::store<float>(vec274, value);
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1658), zero);
            ::ga2::store<float>(vec280, value);
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1660), zero);
            ::ga2::store<float>(self.addr + 0x278u, value);
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1668), zero);
            ::ga2::store<float>(self.addr + 0x27cu, value);
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey1670), zero);
            ::ga2::store<float>(self.addr + 0x284u, value);

            ::ga2::store<uint32_t>(self.addr + 0x288u,
                                   static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                                       tempReader, ::ga2::gptr<const char>(k06916SceneKey1678), 0)));
            ::ga2::store<uint32_t>(self.addr + 0x28cu,
                                   static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                                       tempReader, ::ga2::gptr<const char>(k06916SceneKey1688), 0)));
            ::ga2::store<uint32_t>(self.addr + 0x290u,
                                   static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                                       tempReader, ::ga2::gptr<const char>(k06916SceneKey1698), 0)));
            ::ga2::store<uint32_t>(self.addr + 0x294u,
                                   static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                                       tempReader, ::ga2::gptr<const char>(k06916SceneKey16a8), 0)));
            value = CIdxRead_GetFloatFromKey_C00267(tempReader, ::ga2::gptr<const char>(k06916SceneKey16b8), zero);
            ::ga2::store<float>(self.addr + 0x298u, value);
            CIdxRead_Delete_C00251(::ga2::gptr<void>(tempReaderAddr), 2u);
        }
        else
        {
            const float one = ::ga2::floatFromBits(0x3f800000u);
            const uint32_t vec270 = self.addr + 0x270u;
            const uint32_t vec274 = self.addr + 0x274u;
            const uint32_t vec280 = self.addr + 0x280u;
            ::ga2::store<uint32_t>(sp + 0x384u, vec270);
            ::ga2::store<uint32_t>(sp + 0x388u, vec274);
            ::ga2::store<uint32_t>(sp + 0x38cu, vec280);
            ::ga2::store<float>(vec270, one);
            ::ga2::store<float>(vec274, one);
            ::ga2::store<float>(self.addr + 0x278u, one);
            ::ga2::store<float>(self.addr + 0x27cu, one);
            ::ga2::store<float>(vec280, one);
            ::ga2::store<float>(self.addr + 0x298u, one);
            ::ga2::store<float>(self.addr + 0x284u, one);
        }
    }
    const auto key06916 = [](uint32_t offset) {
        return gptr<const char>((GA2_DISC_IS(ZETTAI) ? 0x2e0000u : 0x2e1ca0u) + offset);
    };
    const bool hasExtra = CIdxRead_OpenSection(reader, key06916(0x16c8u)) != 0;
    if (hasExtra)
    {
        const auto integer = [&](uint32_t key) { return CIdxRead_GetIntFromKey(reader, key06916(key), 0); };
        const auto scalar = [&](uint32_t key) { return CIdxRead_GetFloatFromKey_C00267(reader, key06916(key), 0.0f); };
        const uint32_t obj = self.addr;
        store<int32_t>(obj + 0x1ccu, integer(0x16d8u));
        store<int32_t>(obj + 0x1d8u, integer(0x16e8u));
        store<int32_t>(obj + 0x1e4u, integer(0x16f8u));
        store<float>(obj + 0x204u, scalar(0x1708u));
        store<float>(obj + 0x208u, scalar(0x1708u));
        store<float>(obj + 0x210u, scalar(0x1720u));
        store<uint32_t>(sp + 0x374u, obj + 0x214u);
        const float a = scalar(0x1720u);
        store<float>(load<uint32_t>(sp + 0x374u), a);
        store<uint32_t>(sp + 0x378u, obj + 0x218u);
        const float b = scalar(0x1730u);
        store<float>(load<uint32_t>(sp + 0x378u), b);
        store<float>(obj + 0x21cu, scalar(0x1730u));
        const float radians = ::ga2::floatFromBits(0x3c8efa34u);
        const float x = static_cast<float>(integer(0x1740u));
        store<uint32_t>(sp + 0x37cu, obj + 0x224u);
        store<uint32_t>(sp + 0x380u, obj + 0x234u);
        store<float>(obj + 0x220u, x * radians);
        const float y = static_cast<float>(integer(0x1750u));
        store<float>(load<uint32_t>(sp + 0x37cu), y * radians);
        store<float>(obj + 0x228u, scalar(0x1760u));
        store<float>(obj + 0x22cu, scalar(0x1770u));
        store<float>(obj + 0x230u, static_cast<float>(integer(0x1780u)) * radians);
        const float z = static_cast<float>(integer(0x1790u));
        store<float>(load<uint32_t>(sp + 0x380u), z * radians);
        store<int32_t>(obj + 0x334u, integer(0x1668u));
        store<float>(obj + 0x1c8u, scalar(0x17a0u) == 0.0f ? 4000.0f : scalar(0x17a0u));
        store<float>(obj + 0x260u, scalar(0x17b8u));
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t key17d0_06916 = 0x002e17d0u;
    constexpr uint32_t key17e8_06916 = 0x002e17e8u;
    constexpr uint32_t key1800_06916 = 0x002e1800u;
    constexpr uint32_t key1818_06916 = 0x002e1818u;
    constexpr uint32_t key1828_06916 = 0x002e1828u;
    constexpr uint32_t key1840_06916 = 0x002e1840u;
    constexpr uint32_t key1850_06916 = 0x002e1850u;
    constexpr uint32_t key1878_06916 = 0x002e1878u;
    constexpr uint32_t key1890_06916 = 0x002e1890u;
    constexpr uint32_t global_06916 = 0x002cca6cu;
#else
    constexpr uint32_t key17d0_06916 = 0x002e3470u;
    constexpr uint32_t key17e8_06916 = 0x002e3488u;
    constexpr uint32_t key1800_06916 = 0x002e34a0u;
    constexpr uint32_t key1818_06916 = 0x002e34b8u;
    constexpr uint32_t key1828_06916 = 0x002e34c8u;
    constexpr uint32_t key1840_06916 = 0x002e34e0u;
    constexpr uint32_t key1850_06916 = 0x002e34f0u;
    constexpr uint32_t key1878_06916 = 0x002e3518u;
    constexpr uint32_t key1890_06916 = 0x002e3530u;
    constexpr uint32_t global_06916 = 0x002ce58cu;
#endif

    if (hasExtra)
    {
        const uint32_t s7 = self.addr + 0x208u;
        const uint32_t s6 = self.addr + 0x210u;
        const uint32_t s1 = self.addr + 0x220u;
        const uint32_t s5Data = self.addr + 0x228u;
        const uint32_t fp = self.addr + 0x22cu;
        const uint32_t s2 = self.addr + 0x230u;
        const uint32_t s3 = self.addr + 0x334u;

        const int32_t rangeBaseAt260 = Game_RangeBaseOfWord168(self);

        if (rangeBaseAt260 == 1)
        {
            const uint32_t t0 = ::ga2::load<uint32_t>(sp + 0x388u);
            float f3 = static_cast<float>(::ga2::load<int32_t>(s3));
            float f1 = ::ga2::load<float>(s7);
            float f0 = ::ga2::load<float>(t0);
            const uint32_t v0ptr = ::ga2::load<uint32_t>(sp + 0x374u);
            ::ga2::store<float>(s7, f1 * f0);

            f1 = ::ga2::load<float>(t0);
            f0 = ::ga2::load<float>(s1);
            ::ga2::store<float>(s1, f0 * f1);
            f1 = ::ga2::load<float>(t0);
            f0 = ::ga2::load<float>(s2);
            ::ga2::store<float>(s2, f0 * f1);

            const uint32_t t1 = self.addr + 0x270u;
            f1 = ::ga2::load<float>(s6);
            f0 = ::ga2::load<float>(t1);
            f1 = f1 * f0;
            ::ga2::store<float>(s6, f1);
            ::ga2::store<float>(v0ptr, f1);

            const float f2 = ::ga2::load<float>(t1);
            f0 = ::ga2::load<float>(s5Data);
            ::ga2::store<float>(s5Data, f0 * f2);

            const uint32_t v1ptr = self.addr + 0x280u;
            f1 = ::ga2::load<float>(v1ptr);
            const int32_t converted = ::ga2::cvtWS(f3 * f1);
            ::ga2::store<int32_t>(s3, converted != 0 ? converted : 1);
        }

        const uint32_t v1base = ::ga2::load<uint32_t>(sp + 0x378u);
        const uint32_t v0base = ::ga2::load<uint32_t>(sp + 0x37cu);
        const uint32_t a2base = ::ga2::load<uint32_t>(sp + 0x380u);
        const float fAtV1 = ::ga2::load<float>(v1base);
        const float fAtV0 = ::ga2::load<float>(v0base);
        const float fAtS1 = ::ga2::load<float>(s1);
        const float fAtS6 = ::ga2::load<float>(s6);
        const float ratioA = ::ga2::fdivS(fAtV0 - fAtS1, fAtS6 - fAtV1);
        ::ga2::store<float>(self.addr + 0x238u, ratioA);
        ::ga2::store<float>(self.addr + 0x23cu, fAtS1 - ratioA * fAtV1);

        const float fAtA2 = ::ga2::load<float>(a2base);
        const float fAtS2 = ::ga2::load<float>(s2);
        const float fAtFp = ::ga2::load<float>(fp);
        const float fAtS5 = ::ga2::load<float>(s5Data);
        const float ratioB = ::ga2::fdivS(fAtA2 - fAtS2, fAtS5 - fAtFp);
        ::ga2::store<float>(self.addr + 0x240u, ratioB);
        ::ga2::store<float>(self.addr + 0x244u, ::ga2::fdivS(fAtS2, ratioB * fAtFp));

        ::ga2::store<float>(self.addr + 0x34cu,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key17d0_06916),
                                                            ::ga2::floatFromBits(0x00000000u)));
        ::ga2::store<float>(self.addr + 0x350u,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key17e8_06916),
                                                            ::ga2::floatFromBits(0x00000000u)));

        const uint32_t globalObject = ::ga2::load<uint32_t>(global_06916);
        const uint32_t globalWord544 = ::ga2::load<uint32_t>(globalObject + 0x544u);
        if (load<uint32_t>(self.addr + 0x168u) == globalWord544)
            store<int32_t>(self.addr + 0xad4u, CIdxRead_GetIntFromKey(reader, gptr<const char>(key1800_06916), 0));

        if (Game_RangeBaseOfWord168(self) == 10)
        {
            ::ga2::store<float>(self.addr + 0xa90u,
                                CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key1818_06916),
                                                                ::ga2::floatFromBits(0x00000000u)));
            ::ga2::store<uint32_t>(self.addr + 0xa94u, static_cast<uint32_t>(CIdxRead_GetIntFromKey(
                                                           reader, ::ga2::gptr<const char>(key1828_06916), 0)));
        }

        ::ga2::store<float>(self.addr + 0x7ecu,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key1840_06916),
                                                            ::ga2::floatFromBits(0x3f800000u)));
        ::ga2::store<float>(self.addr + 0x7f0u,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key1850_06916),
                                                            ::ga2::floatFromBits(0x40000000u)));
        ::ga2::store<float>(self.addr + 0x7e0u,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key1878_06916),
                                                            ::ga2::floatFromBits(0x3fb33333u)));
        ::ga2::store<float>(self.addr + 0x7e4u,
                            CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(key1890_06916),
                                                            ::ga2::floatFromBits(0x42480000u)));
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t k06916OuterListSection = 0x002e18a8u;
    constexpr uint32_t k06916NestedLoadSection = 0x002e18b8u;
    constexpr uint32_t k06916NestedLinkSection = 0x002e18c8u;
    constexpr uint32_t k06916NestedFrameSection = 0x002e18d8u;
    constexpr uint32_t k06916NestedScaleSection = 0x002e18f0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t k06916OuterListSection = 0x002e3548u;
    constexpr uint32_t k06916NestedLoadSection = 0x002e3558u;
    constexpr uint32_t k06916NestedLinkSection = 0x002e3568u;
    constexpr uint32_t k06916NestedFrameSection = 0x002e3578u;
    constexpr uint32_t k06916NestedScaleSection = 0x002e3590u;
#endif

    {
        const uint32_t subobject = ::ga2::load<uint32_t>(self.addr + 8u);
        const uint32_t slot = subobject + 0x30u;
        const int32_t thisAdjust = ::ga2::load<int16_t>(slot);
        const uint32_t target = ::ga2::load<uint32_t>(slot + 4u);
        (void)::ga2::call<void(::ga2::gptr<void>, ::ga2::gptr<void>)>(
            target, ::ga2::gptr<void>(self.addr + static_cast<uint32_t>(thisAdjust)), ::ga2::gptr<void>(sp));
    }

    if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916OuterListSection)) != 0)
    {
        const auto nestedPath = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
        const uint32_t nestedReaderAddr = sp + 0x260u;
        const auto nestedReader = ::ga2::gptr<::ga2::types::CIdxRead>(nestedReaderAddr);
        CIdxRead_CIdxRead(::ga2::gptr<void>(nestedReaderAddr));
        (void)C00234(::ga2::gptr<void>(nestedReaderAddr), nestedPath, 0u);

        if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(k06916NestedLoadSection)) != 0)
        {
            int32_t keyIndex = 0;
            for (;;)
            {
                const int32_t linkedId = CIdxRead_GetIntFromIdx(nestedReader, keyIndex, 0);
                ++keyIndex;
                if (linkedId == 0)
                    break;

#if GA2_DISC_IS(ZETTAI)
                const uint32_t model = C00059(0xb0u).addr;
                Game_ClearFieldBlock80(::ga2::gptr<void>(model));
#elif GA2_DISC_IS(MUGEN_2)
                const uint32_t model = C00059(0xb0u).addr;
                Game_ClearFieldBlock80(::ga2::gptr<void>(model));
#endif
                const uint32_t vector = self.addr + 0x33cu;
                const uint32_t end = ::ga2::load<uint32_t>(vector + 8u);
                const uint32_t capacity = ::ga2::load<uint32_t>(vector + 0xcu);
                // The branch delay slot publishes this record on both insertion paths.
                ::ga2::store<uint32_t>(sp + 0x250u, model);
                if (end == capacity)
                {
                    C06462(::ga2::gptr<void>(vector), ::ga2::gptr<void>(end), ::ga2::gptr<const uint32_t>(sp + 0x250u));
                }
                else
                {
                    if (end)
                        ::ga2::store<uint32_t>(end, model);
                    ::ga2::store<uint32_t>(vector + 8u, end + 4u);
                }
                ::ga2::store<uint32_t>(load<uint32_t>(sp + 0x250u), static_cast<uint32_t>(linkedId));
            }
        }

        if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(k06916NestedLinkSection)) != 0)
        {
            const uint32_t vector = self.addr + 0x33cu;
            uint32_t cursor = ::ga2::load<uint32_t>(vector + 4u);
            int32_t keyIndex = 0;
            while (cursor != load<uint32_t>(vector + 8u))
            {
                const int32_t userId = CIdxRead_GetIntFromIdx(nestedReader, keyIndex, 0);
                ++keyIndex;
                const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x370u);
                if (clump != 0u)
                {
                    const uint32_t model = ::ga2::load<uint32_t>(cursor);
                    ::ga2::store<uint32_t>(model + 4u, static_cast<uint32_t>(userId));
                    const auto found = AxlClumpGetFrameByUserId(static_cast<uint64_t>(clump),
                                                                static_cast<uint64_t>(static_cast<int64_t>(userId)));
                    if (found.addr != 0u)
                        ::ga2::store<uint32_t>(load<uint32_t>(cursor) + 8u, found.addr + 0x70u);
                }
                cursor += 4u;
            }
        }

        if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(k06916NestedFrameSection)) != 0)
        {
            const uint32_t clump = ::ga2::load<uint32_t>(sp + 0x370u);
            if (clump != 0u)
            {
                const int32_t userId = CIdxRead_GetIntFromIdx(nestedReader, 0, 0);
                const auto found = AxlClumpGetFrameByUserId(static_cast<uint64_t>(clump),
                                                            static_cast<uint64_t>(static_cast<int64_t>(userId)));
                if (found.addr != 0u)
                    ::ga2::store<uint32_t>(self.addr + 0x978u, found.addr + 0x70u);
            }
        }

        if (CIdxRead_OpenSection(nestedReader, ::ga2::gptr<const char>(k06916NestedScaleSection)) != 0)
        {
            const uint32_t vector = self.addr + 0x33cu;
            uint32_t cursor = ::ga2::load<uint32_t>(vector + 4u);
            int32_t keyIndex = 0;
            while (cursor != load<uint32_t>(vector + 8u))
            {
                const float value = CIdxRead_GetFloatFromIdx_C00244(nestedReader, static_cast<int64_t>(keyIndex),
                                                                    ::ga2::floatFromBits(0x00000000u));
                const uint32_t model = ::ga2::load<uint32_t>(cursor);
                ::ga2::store<float>(model + 0x0cu, value);
                cursor += 4u;
                ++keyIndex;
            }
        }

        {
            const gptr<::ga2::types::CIdxRead> reader(sp + 0x260u);
            {

#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t k06916Key1900 = 0x002e1900u;
                constexpr uint32_t k06916Key1910 = 0x002e1910u;
                constexpr uint32_t k06916Key1920 = 0x002e1920u;
                constexpr uint32_t k06916Key1930 = 0x002e1930u;
                constexpr uint32_t k06916Key1938 = 0x002e1938u;
                constexpr uint32_t k06916Key1948 = 0x002e1948u;
                constexpr uint32_t k06916Key1958 = 0x002e1958u;
                constexpr uint32_t k06916Key1970 = 0x002e1970u;
                constexpr uint32_t k06916Key1988 = 0x002e1988u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t k06916Key1900 = 0x002e35a0u;
                constexpr uint32_t k06916Key1910 = 0x002e35b0u;
                constexpr uint32_t k06916Key1920 = 0x002e35c0u;
                constexpr uint32_t k06916Key1930 = 0x002e35d0u;
                constexpr uint32_t k06916Key1938 = 0x002e35d8u;
                constexpr uint32_t k06916Key1948 = 0x002e35e8u;
                constexpr uint32_t k06916Key1958 = 0x002e35f8u;
                constexpr uint32_t k06916Key1970 = 0x002e3610u;
                constexpr uint32_t k06916Key1988 = 0x002e3628u;
#endif

                const auto c06916Open = [&](uint32_t key) {
                    return CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(key));
                };
                const uint32_t c06916List = self.addr + 0x33cu;
                const auto c06916ForEach = [&](auto &&body) {
                    uint32_t current = ::ga2::load<uint32_t>(c06916List + 4u);
                    const uint32_t finish = ::ga2::load<uint32_t>(c06916List + 8u);
                    int32_t index = 0;
                    while (current != finish)
                    {
                        body(current, index);
                        current += 4u;
                        index += 1;
                    }
                };
                const float c06916Zero = ::ga2::floatFromBits(0x00000000u);

                if (c06916Open(k06916Key1900) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const float value =
                            CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index), c06916Zero);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<float>(record + 0x0cu, value);
                    });
                }

                if (c06916Open(k06916Key1910) != 0)
                {
                    const float radiansPerDegree = ::ga2::floatFromBits(0x3c8efa34u);
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const float degrees =
                            CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index), c06916Zero);
                        const float radians = degrees * radiansPerDegree;
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<float>(record + 0x10u, radians);
                    });
                }

                if (c06916Open(k06916Key1920) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const float value =
                            CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index), c06916Zero);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<float>(record + 0x14u, value);
                    });
                }

                if (c06916Open(k06916Key1930) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const int32_t first = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<int32_t>(record + 0x1cu, first);
                        const int32_t second = CIdxRead_GetIntFromIdx(reader, index + 0x64, 0);
                        ::ga2::store<int32_t>(record + 0x84u, second);
                    });
                }

                if (c06916Open(k06916Key1938) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const float first =
                            CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index), c06916Zero);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<float>(record + 0x20u, first);
                        const float second =
                            CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index + 0x64), c06916Zero);
                        ::ga2::store<float>(record + 0x88u, second);
                    });
                }

                if (c06916Open(k06916Key1948) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const int32_t value = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<int32_t>(record + 0x24u, value);
                    });
                }

                if (c06916Open(k06916Key1958) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const int32_t first = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<int32_t>(record + 0x28u, first);
                        const int32_t second = CIdxRead_GetIntFromIdx(reader, index + 0x64, 0);
                        ::ga2::store<int32_t>(record + 0x8cu, second);
                    });
                }

                if (c06916Open(k06916Key1970) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const int32_t value = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        ::ga2::store<int32_t>(record + 0x2cu, value);
                    });
                }

                if (c06916Open(k06916Key1988) != 0)
                {
                    c06916ForEach([&](uint32_t slot, int32_t index) {
                        const int32_t firstWord = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const uint32_t record = ::ga2::load<uint32_t>(slot);
                        const float first = static_cast<float>(firstWord);
                        ::ga2::store<float>(record + 0x30u, first);
                        const int32_t secondWord = CIdxRead_GetIntFromIdx(reader, index, 0);
                        const float second = static_cast<float>(secondWord);
                        ::ga2::store<float>(record + 0x94u, second);
                    });
                }
            }
            {

#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t k06916TailSection = 0x002e1990u;
                constexpr uint32_t k06916TailKeys[32] = {
                    0x19a0u, 0x19b0u, 0x19c8u, 0x19e0u, 0x19f8u, 0x1a08u, 0x1a18u, 0x1a28u, 0x1a38u, 0x1a48u, 0x1a58u,
                    0x1a68u, 0x1a78u, 0x1a90u, 0x1aa0u, 0x1ab0u, 0x1ac0u, 0x1ad0u, 0x1ae0u, 0x1af0u, 0x1b00u, 0x1b10u,
                    0x1b20u, 0x1b30u, 0x1b40u, 0x1b50u, 0x1b68u, 0x1b78u, 0x1b88u, 0x1ba0u, 0x1bb0u, 0x1bc0u,
                };
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t k06916TailSection = 0x002e3630u;
                constexpr uint32_t k06916TailKeys[32] = {
                    0x3640u, 0x3650u, 0x3668u, 0x3680u, 0x3698u, 0x36a8u, 0x36b8u, 0x36c8u, 0x36d8u, 0x36e8u, 0x36f8u,
                    0x3708u, 0x3718u, 0x3730u, 0x3740u, 0x3750u, 0x3760u, 0x3770u, 0x3780u, 0x3790u, 0x37a0u, 0x37b0u,
                    0x37c0u, 0x37d0u, 0x37e0u, 0x37f0u, 0x3808u, 0x3818u, 0x3828u, 0x3840u, 0x3850u, 0x3860u,
                };
#else
#error "C06916 assigned fragment is for Zettai and Mugen-2 only"
#endif

                const auto k06916TailKey = [&](uint32_t index) {
                    return ::ga2::gptr<const char>(0x002e0000u + k06916TailKeys[index]);
                };
                const float k06916TailZero = ::ga2::floatFromBits(0x00000000u);

                const int32_t k06916TailOpened =
                    CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailSection));
                if (k06916TailOpened == 0)
                {
                    const uint32_t k06916OpenDelayValue = ::ga2::load<uint32_t>(self.addr + 0x168u);
                    (void)k06916OpenDelayValue;
                }
                else
                {
                    const uint32_t k06916Vector = self.addr + 0x33cu;                 // s1
                    uint32_t k06916Record = ::ga2::load<uint32_t>(k06916Vector + 4u); // s0
                    const uint32_t k06916RecordEnd = ::ga2::load<uint32_t>(k06916Vector + 8u);

                    if (k06916Record != k06916RecordEnd)
                    {
                        ::ga2::store<float>(sp + 0x280u,
                                            CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(0u), k06916TailZero));
                        ::ga2::store<int32_t>(sp + 0x284u, CIdxRead_GetIntFromKey(reader, k06916TailKey(1u), 0));
                        ::ga2::store<int32_t>(sp + 0x288u, CIdxRead_GetIntFromKey(reader, k06916TailKey(2u), 0));
                        ::ga2::store<int32_t>(sp + 0x28cu, CIdxRead_GetIntFromKey(reader, k06916TailKey(3u), 0));
                        ::ga2::store<int32_t>(sp + 0x290u, CIdxRead_GetIntFromKey(reader, k06916TailKey(4u), 0));
                        ::ga2::store<int32_t>(sp + 0x294u, CIdxRead_GetIntFromKey(reader, k06916TailKey(5u), 0));
                        ::ga2::store<int32_t>(sp + 0x298u, CIdxRead_GetIntFromKey(reader, k06916TailKey(6u), 0));
                        ::ga2::store<int32_t>(sp + 0x29cu, CIdxRead_GetIntFromKey(reader, k06916TailKey(7u), 0));
                        ::ga2::store<float>(sp + 0x2a0u,
                                            CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(8u), k06916TailZero));
                        ::ga2::store<int32_t>(sp + 0x2a4u, CIdxRead_GetIntFromKey(reader, k06916TailKey(9u), 0));
                        ::ga2::store<int32_t>(sp + 0x2a8u, CIdxRead_GetIntFromKey(reader, k06916TailKey(10u), 0));
                        ::ga2::store<float>(
                            sp + 0x2acu, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(11u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2b0u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(12u), k06916TailZero));
                        ::ga2::store<int32_t>(sp + 0x2c0u, CIdxRead_GetIntFromKey(reader, k06916TailKey(13u), 0));
                        ::ga2::store<float>(
                            sp + 0x2c4u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(14u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2c8u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(15u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2ccu, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(16u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2d0u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(17u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2d4u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(18u), k06916TailZero));
                        ::ga2::store<int32_t>(sp + 0x2e0u, CIdxRead_GetIntFromKey(reader, k06916TailKey(19u), 0));
                        ::ga2::store<float>(
                            sp + 0x2e4u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(20u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2e8u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(21u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2ecu, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(22u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2f0u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(23u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x2f4u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(24u), k06916TailZero));
                        ::ga2::store<int32_t>(sp + 0x300u, CIdxRead_GetIntFromKey(reader, k06916TailKey(25u), 0));
                        ::ga2::store<float>(
                            sp + 0x304u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(26u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x308u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(27u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x30cu, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(28u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x310u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(29u), k06916TailZero));
                        ::ga2::store<float>(
                            sp + 0x314u, CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(30u), k06916TailZero));

                        uint32_t k06916RecordIndex = 0u;
                        do
                        {
                            const int32_t k06916HasRecord =
                                CIdxRead_GetIntFromIdx(reader, static_cast<int32_t>(k06916RecordIndex), 0);
                            if (k06916HasRecord != 0)
                            {
                                const float k06916HasOverride =
                                    CIdxRead_GetFloatFromKey_C00267(reader, k06916TailKey(31u), k06916TailZero);
                                if (k06916HasOverride != k06916TailZero)
                                {
                                    const uint32_t k06916FirstObject = ::ga2::load<uint32_t>(k06916Record);
                                    const uint64_t k06916Word280 = ::ga2::load<uint64_t>(sp + 0x280u);
                                    const uint64_t k06916Word288 = ::ga2::load<uint64_t>(sp + 0x288u);
                                    const uint64_t k06916Word290 = ::ga2::load<uint64_t>(sp + 0x290u);
                                    const uint64_t k06916Word298 = ::ga2::load<uint64_t>(sp + 0x298u);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x34u, k06916Word280);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x3cu, k06916Word288);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x44u, k06916Word290);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x4cu, k06916Word298);
                                    const uint64_t k06916Word2a0 = ::ga2::load<uint64_t>(sp + 0x2a0u);
                                    const uint64_t k06916Word2a8 = ::ga2::load<uint64_t>(sp + 0x2a8u);
                                    const uint32_t k06916Word2b0 = ::ga2::load<uint32_t>(sp + 0x2b0u);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x54u, k06916Word2a0);
                                    ::ga2::store<uint64_t>(k06916FirstObject + 0x5cu, k06916Word2a8);
                                    ::ga2::store<uint32_t>(k06916FirstObject + 0x64u, k06916Word2b0);
                                }

                                const int32_t k06916RecordKind =
                                    CIdxRead_GetIntFromIdx(reader, static_cast<int32_t>(k06916RecordIndex), 0);
                                const uint32_t k06916Object = ::ga2::load<uint32_t>(k06916Record);
                                if (k06916RecordKind == 1)
                                {
                                    const uint64_t k06916Word2c0 = ::ga2::load<uint64_t>(sp + 0x2c0u);
                                    const uint64_t k06916Word2c8 = ::ga2::load<uint64_t>(sp + 0x2c8u);
                                    const uint64_t k06916Word2d0 = ::ga2::load<uint64_t>(sp + 0x2d0u);
                                    ::ga2::store<uint64_t>(k06916Object + 0x68u, k06916Word2c0);
                                    ::ga2::store<uint64_t>(k06916Object + 0x70u, k06916Word2c8);
                                    ::ga2::store<uint64_t>(k06916Object + 0x78u, k06916Word2d0);
                                    const uint64_t k06916Word2e0 = ::ga2::load<uint64_t>(sp + 0x2e0u);
                                    const uint64_t k06916Word2e8 = ::ga2::load<uint64_t>(sp + 0x2e8u);
                                    const uint64_t k06916Word2f0 = ::ga2::load<uint64_t>(sp + 0x2f0u);
                                    ::ga2::store<uint64_t>(k06916Object + 0x98u, k06916Word2e0);
                                    ::ga2::store<uint64_t>(k06916Object + 0xa0u, k06916Word2e8);
                                    ::ga2::store<uint64_t>(k06916Object + 0xa8u, k06916Word2f0);
                                }
                                else
                                {
                                    const uint64_t k06916Word300 = ::ga2::load<uint64_t>(sp + 0x300u);
                                    const uint64_t k06916Word308 = ::ga2::load<uint64_t>(sp + 0x308u);
                                    const uint64_t k06916Word310 = ::ga2::load<uint64_t>(sp + 0x310u);
                                    ::ga2::store<uint64_t>(k06916Object + 0x68u, k06916Word300);
                                    ::ga2::store<uint64_t>(k06916Object + 0x70u, k06916Word308);
                                    ::ga2::store<uint64_t>(k06916Object + 0x78u, k06916Word310);
                                }
                            }
                            k06916Record += 4u;
                            ++k06916RecordIndex;
                        } while (k06916Record != k06916RecordEnd);
                    }
                }
            }
            if (load<int32_t>(self.addr + 0x168u) == 3 && CIdxRead_OpenSection(reader, key06916(0x1bd0u)) != 0)
            {
                store<float>(self.addr + 0x9a0u, CIdxRead_GetFloatFromKey_C00267(reader, key06916(0x1be0u), 0.5f));
                store<float>(self.addr + 0x9a4u, CIdxRead_GetFloatFromKey_C00267(reader, key06916(0x1bf8u),
                                                                                 ::ga2::floatFromBits(0x3dcccccCu)));
                store<float>(self.addr + 0x9a8u, CIdxRead_GetFloatFromKey_C00267(reader, key06916(0x1c18u), 1.5f));
            }
            CIdxRead_Delete_C00251(gptr<void>(sp + 0x260u), 2u);
        }
    }

    {
#if GA2_DISC_IS(ZETTAI)
        {
            const int32_t rangeBase = Game_RangeBaseOfWord168(self);
            int32_t availableCount = 0;
            if (rangeBase != 10)
            {
                constexpr uint32_t section = 0x2e1c30u;
                constexpr uint32_t countKey = 0x2e1bc0u;
                constexpr uint32_t floatKey = 0x2e19a0u;
                constexpr uint32_t intKeys[7] = {0x2e19b0u, 0x2e19c8u, 0x2e19e0u, 0x2e19f8u,
                                                 0x2e1a08u, 0x2e1a18u, 0x2e1a28u};
                constexpr uint32_t floatKeys[3] = {0x2e1a38u, 0x2e1a68u, 0x2e1a78u};
                constexpr uint32_t tailIntKeys[2] = {0x2e1a48u, 0x2e1a58u};
                constexpr uint32_t capacityKey = 0x2e1c40u;
                if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(section)) != 0)
                {
                    const float zero = ::ga2::floatFromBits(0u);
                    availableCount = CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(countKey), 0);
                    ::ga2::store<float>(
                        sp + 0x320u, CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(floatKey), zero));
                    for (uint32_t i = 0; i < 7u; ++i)
                        ::ga2::store<int32_t>(sp + 0x324u + i * 4u,
                                              CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(intKeys[i]), 0));
                    ::ga2::store<float>(sp + 0x340u, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[0]), zero));
                    ::ga2::store<int32_t>(sp + 0x344u,
                                          CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(tailIntKeys[0]), 0));
                    ::ga2::store<int32_t>(sp + 0x348u,
                                          CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(tailIntKeys[1]), 0));
                    ::ga2::store<float>(sp + 0x34cu, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[1]), zero));
                    ::ga2::store<float>(sp + 0x350u, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[2]), zero));
                    int32_t configuredCapacity =
                        CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(capacityKey), -1);
                    if (configuredCapacity == -1)
                        configuredCapacity = 16;

                    uint32_t i = 0;
                    uint32_t objectSlot = self.addr + 0x29cu;
                    while (static_cast<int32_t>(i) < availableCount)
                    {
                        const int32_t frameId = CIdxRead_GetIntFromIdx(reader, static_cast<int32_t>(i), 0);
                        const uint32_t parsedObject = load<uint32_t>(sp + 0x370u);
                        if (parsedObject != 0u)
                        {
                            const auto frameObject = AxlClumpGetFrameByUserId(
                                parsedObject, static_cast<uint64_t>(static_cast<int64_t>(frameId)));
                            if (frameObject.addr != 0u)
                            {
                                const auto object = C00059(0x240u);
                                Game_ConstructShotObject_C01900(object, ::ga2::gptr<const void>(sp + 0x320u),
                                                                static_cast<uint64_t>(frameObject.addr + 0x70u),
                                                                self.addr);
                                ::ga2::store<uint32_t>(objectSlot, object.addr);
                            }
                        }

                        ++i;
                        objectSlot += 4u;
                    }
                    if (availableCount > 0)
                    {
                        (void)Game_CreateVoiceObject_C01866(gptr<void>(static_cast<uint32_t>(configuredCapacity)),
                                                            self.addr + 0x180u,
                                                            gptr<void>(load<uint32_t>(self.addr + 0x29cu)));
                    }
                }
            }
        }
#elif GA2_DISC_IS(MUGEN_2)
        {
            const int32_t rangeBase = Game_RangeBaseOfWord168(self);
            int32_t availableCount = 0;
            if (rangeBase != 10)
            {
                constexpr uint32_t section = 0x2e38d0u;
                constexpr uint32_t countKey = 0x2e3860u;
                constexpr uint32_t floatKey = 0x2e3640u;
                constexpr uint32_t intKeys[7] = {0x2e3650u, 0x2e3668u, 0x2e3680u, 0x2e3698u,
                                                 0x2e36a8u, 0x2e36b8u, 0x2e36c8u};
                constexpr uint32_t floatKeys[3] = {0x2e36d8u, 0x2e3708u, 0x2e3718u};
                constexpr uint32_t tailIntKeys[2] = {0x2e36e8u, 0x2e36f8u};
                constexpr uint32_t capacityKey = 0x2e38e0u;
                if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(section)) != 0)
                {
                    const float zero = ::ga2::floatFromBits(0u);
                    availableCount = CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(countKey), 0);
                    ::ga2::store<float>(
                        sp + 0x320u, CIdxRead_GetFloatFromKey_C00267(reader, ::ga2::gptr<const char>(floatKey), zero));
                    for (uint32_t i = 0; i < 7u; ++i)
                        ::ga2::store<int32_t>(sp + 0x324u + i * 4u,
                                              CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(intKeys[i]), 0));
                    ::ga2::store<float>(sp + 0x340u, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[0]), zero));
                    ::ga2::store<int32_t>(sp + 0x344u,
                                          CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(tailIntKeys[0]), 0));
                    ::ga2::store<int32_t>(sp + 0x348u,
                                          CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(tailIntKeys[1]), 0));
                    ::ga2::store<float>(sp + 0x34cu, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[1]), zero));
                    ::ga2::store<float>(sp + 0x350u, CIdxRead_GetFloatFromKey_C00267(
                                                         reader, ::ga2::gptr<const char>(floatKeys[2]), zero));
                    int32_t configuredCapacity =
                        CIdxRead_GetIntFromKey(reader, ::ga2::gptr<const char>(capacityKey), -1);
                    if (configuredCapacity == -1)
                        configuredCapacity = 16;

                    uint32_t i = 0;
                    uint32_t objectSlot = self.addr + 0x29cu;
                    while (static_cast<int32_t>(i) < availableCount)
                    {
                        const int32_t frameId = CIdxRead_GetIntFromIdx(reader, static_cast<int32_t>(i), 0);
                        const uint32_t parsedObject = load<uint32_t>(sp + 0x370u);
                        if (parsedObject != 0u)
                        {
                            const auto frameObject = AxlClumpGetFrameByUserId(
                                parsedObject, static_cast<uint64_t>(static_cast<int64_t>(frameId)));
                            if (frameObject.addr != 0u)
                            {
                                const auto object = C00059(0x240u);
                                Game_ConstructShotObject_C01900(object, ::ga2::gptr<const void>(sp + 0x320u),
                                                                static_cast<uint64_t>(frameObject.addr + 0x70u),
                                                                self.addr);
                                ::ga2::store<uint32_t>(objectSlot, object.addr);
                            }
                        }

                        ++i;
                        objectSlot += 4u;
                    }
                    if (availableCount > 0)
                    {
                        (void)Game_CreateVoiceObject_C01866(gptr<void>(static_cast<uint32_t>(configuredCapacity)),
                                                            self.addr + 0x180u,
                                                            gptr<void>(load<uint32_t>(self.addr + 0x29cu)));
                    }
                }
            }
        }
#endif
    }

    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t k06916TypeSection = 0x002e1c48u;
        constexpr uint32_t k06916Type2OwnerSlot = 0x002b6640u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t k06916TypeSection = 0x002e38e8u;
        constexpr uint32_t k06916Type2OwnerSlot = 0x002b8140u;
#else
#error "C06916 type fragment is for Zettai and Mugen-2 only"
#endif

        const int32_t k06916TypeSectionOpen = CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TypeSection));
        if (k06916TypeSectionOpen != 0)
        {
            const uint32_t k06916Mode = ::ga2::load<uint32_t>(self.addr + 0x168u);

            if (k06916Mode == 0x34u)
            {
                const auto k06916Path = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
                for (uint32_t k06916Index = 0u; k06916Index < 2u; ++k06916Index)
                {
                    const auto k06916Frame =
                        AxlClumpGetFrameByUserId(static_cast<uint64_t>(::ga2::load<uint32_t>(sp + 0x370u)),
                                                 static_cast<uint64_t>(k06916Index + 0x2bcu));
                    if (k06916Frame.addr != 0u)
                        C02064(self, k06916Path, k06916Frame.addr, k06916Index);
                }
            }
            else if (k06916Mode == 0x35u)
            {
                const auto k06916Path = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
                C02045(self, k06916Path);
            }
            else if (k06916Mode == 2u)
            {
                const auto k06916Path = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
                const uint32_t k06916Type2Owner =
                    ::ga2::load<uint32_t>(::ga2::load<uint32_t>(k06916Type2OwnerSlot) + 4u);
                const auto k06916Loaded = C00419(::ga2::gptr<void>(k06916Type2Owner), k06916Path, 0u);
                ::ga2::store<uint32_t>(k06916Loaded.addr + 0xdcu, 1u);
                ::ga2::store<uint32_t>(self.addr + 0x984u, k06916Loaded.addr);
                (void)Libc_memset(::ga2::gptr<void>(sp + 0x360u), 0, 0x10u);

                const float k06916F20 = ::ga2::floatFromBits(0x41700000u);
                const float k06916F23 = ::ga2::floatFromBits(0xc1f00000u);
                const float k06916F22 = ::ga2::floatFromBits(0xc1200000u);
                const float k06916F21 = ::ga2::floatFromBits(0x417fae14u);
                for (uint32_t k06916Index = 0u; k06916Index < 3u; ++k06916Index)
                {
                    if (k06916Index == 0u)
                    {
                        ::ga2::store<uint32_t>(sp + 0x360u, 0u);
                        ::ga2::store<float>(sp + 0x364u, k06916F21);
                        ::ga2::store<float>(sp + 0x368u, k06916F20);
                    }
                    else
                    {
                        const uint32_t k06916Half = k06916Index >> 1u;
                        const int32_t k06916Delta = static_cast<int32_t>(k06916Index - (k06916Half << 1u));
                        const float k06916X = static_cast<float>(k06916Delta) * k06916F23 + k06916F20;
                        ::ga2::store<float>(sp + 0x360u, k06916X);
                        ::ga2::store<float>(sp + 0x364u, k06916F22);
                        ::ga2::store<float>(sp + 0x368u, k06916F20);
                    }

                    (void)Game_NewModelColourObject_C06937(self, ::ga2::gptr<const void>(sp + 0x360u), k06916Index);
                    const uint32_t k06916StoredObject = ::ga2::load<uint32_t>(self.addr + 0x984u);
                    ::ga2::store<uint32_t>(k06916StoredObject + 0xd0u, 0u);
                }
            }
        }

        const uint32_t k06916TailMode = ::ga2::load<uint32_t>(self.addr + 0x168u);
        if (k06916TailMode == 0x36u)
            Game_LoadRecordSettings_C02070(self, reader);

        if (k06916TailMode == 0x33u)
        {
            const auto k06916Frame =
                AxlClumpGetFrameByUserId(static_cast<uint64_t>(::ga2::load<uint32_t>(sp + 0x370u)), 0xc8u);
            Game_SetWord_C02109(self, k06916Frame.addr);
        }

        if (k06916TailMode == 0x38u)
        {
            const auto k06916Frame =
                AxlClumpGetFrameByUserId(static_cast<uint64_t>(::ga2::load<uint32_t>(sp + 0x370u)), 0x1f4u);
            Game_SetWord_C02095(self, k06916Frame.addr);
        }
    }

    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t k06916TailLoadSection = 0x002e1c58u;
        constexpr uint32_t k06916TailVectorSection = 0x002e1c60u;
        constexpr uint32_t k06916TailIntVectorSection = 0x002e1c78u;
        constexpr uint32_t k06916TailScaledIntSection = 0x002e1c90u;
        constexpr uint32_t k06916TailAddFloatSection = 0x002e1cb0u;
        constexpr uint32_t k06916TailGlobal = 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t k06916TailLoadSection = 0x002e38f8u;
        constexpr uint32_t k06916TailVectorSection = 0x002e3900u;
        constexpr uint32_t k06916TailIntVectorSection = 0x002e3918u;
        constexpr uint32_t k06916TailScaledIntSection = 0x002e3930u;
        constexpr uint32_t k06916TailAddFloatSection = 0x002e3950u;
        constexpr uint32_t k06916TailGlobal = 0x002ce58cu;
#endif

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailLoadSection)) != 0)
        {
            const auto loadPath = CIdxRead_GetStrPtrFromIdx(reader, 0, ::ga2::gptr<const char>(0u));
            if (loadPath.addr != 0u)
            {
                const uint32_t globalObject = ::ga2::load<uint32_t>(k06916TailGlobal);
                const uint32_t owner = ::ga2::load<uint32_t>(globalObject + 0x7c4u);
                C07170(gptr<void>(owner), loadPath, 0u);
            }
        }

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailVectorSection)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t item = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                if (item == -1)
                    break;

                Game_CommonWeaponVectorPush_C06850(self, static_cast<uint32_t>(item), 0u);
                const uint32_t parsedObject = load<uint32_t>(sp + 0x370u);
                if (parsedObject != 0u)
                {
                    const auto frameObject = AxlClumpGetFrameByUserId(
                        static_cast<uint64_t>(parsedObject), static_cast<uint64_t>(static_cast<int64_t>(item)));
                    if (frameObject.addr != 0u)
                    {
                        const uint32_t vectorBegin = ::ga2::load<uint32_t>(self.addr + 0x358u);
                        ::ga2::store<uint32_t>(vectorBegin + recordOffset + 4u, frameObject.addr + 0x70u);
                    }
                }
                recordOffset += 0x14u;
            }
        }

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailIntVectorSection)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t value = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                if (value == -1)
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(self.addr + 0x358u);
                ::ga2::store<uint32_t>(vectorBegin + recordOffset + 8u, static_cast<uint32_t>(value));
                recordOffset += 0x14u;
            }
        }

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailScaledIntSection)) != 0)
        {
            const float scale = ::ga2::floatFromBits(0x3c23d70au);
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const int32_t value = CIdxRead_GetIntFromIdx(reader, index, -1);
                index += 1;
                const float scaled = static_cast<float>(value) * scale;
                if (scaled < ::ga2::floatFromBits(0x00000000u))
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(self.addr + 0x358u);
                ::ga2::store<float>(vectorBegin + recordOffset + 0x0cu, scaled);
                recordOffset += 0x14u;
            }
        }

        if (CIdxRead_OpenSection(reader, ::ga2::gptr<const char>(k06916TailAddFloatSection)) != 0)
        {
            uint32_t recordOffset = 0u;
            int32_t index = 0;
            for (;;)
            {
                const float adjustment = CIdxRead_GetFloatFromIdx_C00244(reader, static_cast<int64_t>(index),
                                                                         ::ga2::floatFromBits(0xbf800000u));
                index += 1;
                if (adjustment < ::ga2::floatFromBits(0x00000000u))
                    break;
                const uint32_t vectorBegin = ::ga2::load<uint32_t>(self.addr + 0x358u);
                const uint32_t record = vectorBegin + recordOffset;
                const float current = ::ga2::load<float>(record + 0x10u);
                ::ga2::store<float>(record + 0x10u, current + adjustment);
                recordOffset += 0x14u;
            }
        }

        CIdxRead_Delete_C00251(gptr<void>(sp), 2u);
    }
}
GA2_END_DISC_NS
#endif
