// t320: range dependent emitter updates.
#include "ga2gen.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"

#include <bit>

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

constexpr uint32_t rangeSys[] = {0x2cca6c, 0x2e8fbc, 0x2ce58c, 0x2f7070, 0x2ea06c};
constexpr uint32_t rangeRoot[] = {0x2b6640, 0x2d2b40, 0x2b8140, 0x2e0bc0, 0x2d3bc0};
constexpr float randomMax = std::bit_cast<float>(0x4effffffu);

float wordFloat(uint32_t p, uint32_t offset) { return load<float>(p + offset); }
uint32_t word(uint32_t p, uint32_t offset) { return load<uint32_t>(p + offset); }
void putFloat(uint32_t p, uint32_t offset, float value) { store<float>(p + offset, value); }
gptr<void> ptr(uint32_t p) { return gptr<void>(p); }
uint32_t systemRange() { return load<uint32_t>(rangeSys[GA2_DISC]); }

float randomFraction()
{
    return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())), randomMax);
}

// The original uses two independent draws for the lateral components.
float lateralOffset(float spread)
{
    const float half = spread * 0.5f;
    return randomFraction() * spread - half;
}

void vectorWords(uint32_t dest, float x, float y, float z, float w)
{
    putFloat(dest, 0, x);
    putFloat(dest, 4, y);
    putFloat(dest, 8, z);
    putFloat(dest, 12, w);
}

void positionDifference(uint32_t dest, uint32_t target, uint32_t matrix)
{
    vu::set(4, vu::lqc2(target + 0x180));
    vu::set(5, vu::lqc2(matrix + 0x30));
    vu::set(4, vu::sub<vu::XYZW>(vu::reg(4), vu::reg(4), vu::reg(5)));
    vu::sqc2(dest, vu::reg(4));
}

// Match the VU length, divide and multiply sequence, including its zero vector behavior.
float vectorLength(vu::Vec v)
{
    vu::set(4, v);
    vu::set(5, vu::mul<vu::XYZ>(vu::reg(5), vu::reg(4), vu::reg(4)));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<1>(vu::reg(5))));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<2>(vu::reg(5))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
    return vu::q();
}

void normalizeVector(uint32_t dest, uint32_t source)
{
    const vu::Vec v = vu::lqc2(source);
    const float length = vectorLength(v);
    vu::set(5, vu::blend<vu::X>(vu::reg(5), _mm_add_ps(vu::reg(0), _mm_set1_ps(length))));
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(vu::reg(5))));
    vu::set(6, vu::sub<vu::XYZW>(vu::reg(6), vu::reg(0), vu::reg(0)));
    vu::set(6, vu::mulq<vu::XYZ>(vu::reg(6), vu::reg(4), vu::q()));
    vu::sqc2(dest, vu::reg(6));
}

void transformVector(uint32_t dest, uint32_t matrix, uint32_t source)
{
    vu::set(4, vu::lqc2(matrix));
    vu::set(5, vu::lqc2(matrix + 0x10));
    vu::set(6, vu::lqc2(matrix + 0x20));
    vu::set(7, vu::lqc2(matrix + 0x30));
    vu::set(8, vu::lqc2(source));
    vu::setAcc(vu::mula<vu::XYZW>(vu::acc(), vu::reg(4), vu::bc<0>(vu::reg(8))));
    vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(5), vu::bc<1>(vu::reg(8))));
    vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(6), vu::bc<2>(vu::reg(8))));
    vu::set(9, vu::madd<vu::XYZW>(vu::reg(9), vu::acc(), vu::reg(7), vu::bc<3>(vu::reg(8))));
    vu::sqc2(dest, vu::reg(9));
}

float dotVectors(uint32_t first, uint32_t second)
{
    vu::set(4, vu::lqc2(first));
    vu::set(5, vu::lqc2(second));
    vu::set(4, vu::mul<vu::XYZ>(vu::reg(4), vu::reg(4), vu::reg(5)));
    vu::set(4, vu::add<vu::X>(vu::reg(4), vu::reg(4), vu::bc<1>(vu::reg(4))));
    vu::set(4, vu::add<vu::X>(vu::reg(4), vu::reg(4), vu::bc<2>(vu::reg(4))));
    ::ga2::setGpr128(25, vu::qmfc2(vu::reg(4)));
    return vu::lane<vu::x>(vu::reg(4));
}

void randomOffset(uint32_t dest, float spread, float depth)
{
    const float x = lateralOffset(spread);
    const float y = lateralOffset(spread);
    vectorWords(dest, x, y, depth, 0.f);
}

void queueRange(uint32_t system, uint32_t owner, int32_t group)
{
    const uint32_t root = load<uint32_t>(rangeRoot[GA2_DISC]);
    const uint32_t table = word(root, 0x0c);
    const uint32_t index = Game_GetWord448(ptr(system));
    const uint32_t manager = load<uint32_t>(table + index * 4);
    const uint32_t target = owner + 0x180;
    Game_QueueModelPair_C01837(ptr(manager), group, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(target))));
}

void voiceRange(uint32_t voice, uint32_t owner)
{
    const uint32_t target = owner + 0x180;
    Game_UpdateModelVoice_C06833(ptr(voice), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(target))));
}

// Scratch offsets are those of the guest frame: callees receive pointers into it.
void emitRandomBurst(uint32_t owner, uint32_t target, uint32_t record, uint32_t bank,
                     uint32_t frame, int32_t mode, uint32_t system)
{
    const uint32_t matrix = word(record, 4);
    const uint32_t p = bank + 8;
    const float jitter = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())) *
                                        wordFloat(p, 8), randomMax);
    putFloat(record, 0x10, wordFloat(record, 0x10) + (wordFloat(p, 4) + jitter));

    const uint32_t diff = frame + (mode == 1 ? 0 : mode == 2 ? 0x40 : 0x70);
    const uint32_t offset = frame + (mode == 1 ? 0x10 : mode == 2 ? 0x50 : 0x80);
    positionDifference(diff, target, matrix);
    if (mode == 1) randomOffset(offset, wordFloat(p, 0x14), wordFloat(p, 0x0c));
    else if (mode == 3) vectorWords(offset, 0.f, 0.f, wordFloat(p, 0x0c), 0.f);
    if (mode != 2) transformVector(offset, matrix, offset);

    if (mode == 3) {
        const uint32_t flag = randomFraction() < wordFloat(record, 0x0c);
        Game_CreateShotTask_C03009(bank, owner, target, flag,
            wordFloat(matrix, 0x30), wordFloat(matrix, 0x34), wordFloat(matrix, 0x38),
            wordFloat(offset, 0), wordFloat(offset, 4), wordFloat(offset, 8));
        Game_CreateIndexedModelTask_C06979(48, ptr(matrix), 0.f);
        queueRange(system, owner, 9);
        voiceRange(word(p, 0x1c), owner);
        return;
    }

    const uint32_t unitDiff = mode == 2 ? offset : offset + 0x10;
    const uint32_t unitOffset = offset + 0x20;
    if (mode == 2) {
        // This mode tests the transformed forward axis, with no random spread.
        vectorWords(offset + 0x10, 0.f, 0.f, 1.f, 0.f);
        transformVector(offset + 0x10, matrix, offset + 0x10);
        normalizeVector(unitDiff, diff);
        if (dotVectors(unitDiff, offset + 0x10) < 0.f) return;
    } else {
        normalizeVector(unitDiff, diff);
        normalizeVector(unitOffset, offset);
        if (dotVectors(unitDiff, unitOffset) < 0.75f) return;
    }
    if (mode == 1) {
        Game_CreateVectorTask_C02994(bank, owner,
            wordFloat(matrix, 0x30), wordFloat(matrix, 0x34), wordFloat(matrix, 0x38),
            wordFloat(offset, 0), wordFloat(offset, 4), wordFloat(offset, 8));
        Game_CreateIndexedModelTask_C06979(47, ptr(matrix), 0.f);
    } else {
        Game_CreateMatrixTask_C03001(ptr(bank), owner, ptr(matrix));
        Game_CreateIndexedModelTask_C06979(54, ptr(matrix), 0.f);
    }
    queueRange(system, owner, mode == 1 ? 8 : 10);
    voiceRange(word(p, mode == 1 ? 0x18 : 0x14), owner);
}

bool inRange(float distance, float minimum, float maximum)
{
    return minimum <= distance && distance <= maximum;
}

void emitAimedShot(uint32_t owner, uint32_t target, uint32_t record, uint32_t bank,
                   uint32_t frame, int32_t mode, uint32_t system, float distance, float dt)
{
    const uint32_t p = bank + 8;
    const uint32_t matrix = word(record, 4);
    const uint32_t diff = frame + (mode == 4 ? 0x90 : 0xb0);
    const uint32_t direction = diff + 0x10;
    positionDifference(diff, target, matrix);
    normalizeVector(diff, diff);
    if (!inRange(distance, wordFloat(p, 0x0c), wordFloat(p, 8))) return;
    const float cone = Libc_cosf(wordFloat(p, 0));
    if (!(cone <= dotVectors(matrix + 0x20, diff))) return;

    const float timer = wordFloat(record, 0x10);
    if (!(timer <= 0.f) || !word(record, 4)) {
        putFloat(record, 0x10, timer - dt);
        return;
    }
    const float strength = wordFloat(record, 0x0c) * 100.f;
    putFloat(record, 0x0c, strength);
    Game_RandomDirection_C06811(system, ptr(direction), ptr(owner), ::ga2::cvtWS(strength));
    if (mode == 4) {
        Game_NewShotTask_C03015(gptr<const void>(bank), ptr(owner), target,
            gptr<const void>(matrix), gptr<const void>(direction));
        Game_CreateIndexedModelTask_C06979(word(bank, 0) == 0x13 ? 58 : 54, ptr(matrix), 0.f);
    } else {
        Game_NewShotObject_C03022(ptr(bank), ptr(owner), target, ptr(matrix),
            gptr<const void>(direction), 0.f);
        Game_CreateIndexedModelTask_C06979(49, ptr(matrix), 0.f);
    }
    queueRange(system, owner, 2);
    putFloat(record, 0x10, timer + wordFloat(p, 4));
    voiceRange(word(p, mode == 4 ? 0x70 : 0x50), owner);
}

void emitModelBurst(uint32_t owner, uint32_t target, uint32_t record, uint32_t bank,
                    uint32_t frame, uint32_t system, float distance, float dt)
{
    const uint32_t p = bank + 8;
    if (!inRange(distance, wordFloat(p, 8), wordFloat(p, 4))) return;
    const float timer = wordFloat(record, 0x10);
    const uint32_t matrix = word(record, 4);
    if (!(timer <= 0.f) || !matrix) {
        putFloat(record, 0x10, timer - dt);
        return;
    }
    putFloat(record, 0x10, timer + wordFloat(p, 0));
    const uint32_t diff = frame + 0xd0, offset = frame + 0xe0;
    positionDifference(diff, target, matrix);
    randomOffset(offset, wordFloat(p, 0x14), wordFloat(p, 0x10));
    transformVector(offset, matrix, offset);
    normalizeVector(frame + 0xf0, diff);
    normalizeVector(frame + 0x100, offset);
    if (dotVectors(frame + 0xf0, frame + 0x100) < 0.75f) return;

    const uint32_t type = word(owner, 0x168);
    const float x = wordFloat(matrix, 0x30), y = wordFloat(matrix, 0x34), z = wordFloat(matrix, 0x38);
    const float u = wordFloat(offset, 0), v = wordFloat(offset, 4), w = wordFloat(offset, 8);
    switch (type) {
    case 0x33: case 0x34: case 0x38:
        Game_CreateIndexedModelTask_C06979(47, ptr(matrix), 0.f);
        Game_CreateModelAtValues_C03028(ptr(bank), ptr(owner), -1, x, y, z, u, v, w);
        break;
    case 0x36:
        Game_CreateModelAtValues_C03028(ptr(bank), ptr(owner), 0x39, x, y, z, u, v, w);
        Game_CreateIndexedModelTask_C06979(62, ptr(matrix), 0.f);
        break;
    case 0x37:
        Game_CreateIndexedModelTask_C06979(54, ptr(matrix), 0.f);
        Game_CreateModelAtValues_C03028(ptr(bank), ptr(owner), -1, x, y, z, u, v, w);
        break;
    default: break; // 0x35 queues without creating a model.
    }
    queueRange(system, owner, 8);
    voiceRange(word(p, 0x28), owner);
}

void emitOwnedEffect(uint32_t owner, uint32_t target, uint32_t record, uint32_t bank,
                     uint32_t frame, uint32_t system, float distance, float dt)
{
    const uint32_t p = bank + 8;
    if (!inRange(distance, wordFloat(p, 8), wordFloat(p, 4))) return;
    const float timer = wordFloat(record, 0x10);
    const uint32_t matrix = word(record, 4);
    if (!(timer <= 0.f) || !matrix) {
        putFloat(record, 0x10, timer - dt);
        return;
    }
    putFloat(record, 0x10, timer + wordFloat(p, 0));
    if (word(owner, 0x168) == 0x35) {
        Game_SwapCollisionEffect_C02054(ptr(record), ptr(owner));
        return;
    }
    positionDifference(frame + 0x110, target, matrix);
    normalizeVector(frame + 0x120, frame + 0x110);
    vectorWords(frame + 0x130, 0.f, 0.f, 1.f, 0.f);
    transformVector(frame + 0x130, matrix, frame + 0x130);
    if (dotVectors(frame + 0x120, frame + 0x130) < 0.f) return;
    Game_NewOwnedEffect_C03034(ptr(bank), ptr(owner), gptr<float>(matrix));
    Game_CreateIndexedModelTask_C06979(54, ptr(matrix), 0.f);
    queueRange(system, owner, 10);
    voiceRange(word(p, 0x1c), owner);
}

struct RangeFrame
{
    ::ga2::GuestFrame frame{0x1d0};
    uint32_t floats[7];
    RangeFrame()
    {
        for (unsigned i = 0; i < 8; ++i) w114::save(frame, 0x140 + 8 * i, 16 + i);
        w114::save(frame, 0x180, 30);
        w114::save(frame, 0x188, 31);
        for (unsigned i = 0; i < 7; ++i) {
            floats[i] = std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20 + i]);
            store<uint32_t>(frame.addr() + 0x190 + 8 * i, floats[i]);
        }
    }
    ~RangeFrame()
    {
        auto *ctx = ::ga2::g_env.ctx;
        for (unsigned i = 0; i < 8; ++i)
            ::ga2::abi::setScalarReg(ctx->r[16 + i], load<uint64_t>(frame.addr() + 0x140 + 8 * i));
        ::ga2::abi::setScalarReg(ctx->r[30], load<uint64_t>(frame.addr() + 0x180));
        ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(frame.addr() + 0x188));
        for (unsigned i = 0; i < 7; ++i)
            ctx->f[20 + i] = std::bit_cast<float>(load<uint32_t>(frame.addr() + 0x190 + 8 * i));
    }
};
}

// orig zettai 0x1806c8, mugen-2 0x182168; cluster C06897
// Update the range dependent emitter list.
void Game_UpdateRangeEmitters_C06897(float dt, gptr<void> self)
{
    RangeFrame frame;
    const uint32_t owner = self.addr;
    const uint32_t begin = word(owner, 0x358), end = word(owner, 0x35c);
    // The guest multiply keeps the low 32 bits. Use unsigned arithmetic for wraparound.
    const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2) * 0xcccccccdu;
    if (!count) return;

    const uint32_t target = word(owner, 0x2fc);
    const float radius = Game_GetFloatByRange168(ptr(target));
    vu::set(4, vu::lqc2(owner + 0x180));
    vu::set(5, vu::lqc2(target + 0x180));
    vu::set(5, vu::sub<vu::XYZ>(vu::reg(5), vu::reg(4), vu::reg(5)));
    vu::set(5, vu::mul<vu::XYZ>(vu::reg(5), vu::reg(5), vu::reg(5)));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<1>(vu::reg(5))));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<2>(vu::reg(5))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
    const float distance = vu::q() - radius * wordFloat(target, 0x7f0);
    if (!inRange(distance, wordFloat(owner, 0x350), wordFloat(owner, 0x34c))) return;

    for (uint32_t record = begin; record != word(owner, 0x35c); record += 0x14) {
        const uint32_t system = systemRange();
        const uint32_t bank = word(system, 0x800) + word(record, 8) * 0x7c;
        const int32_t mode = static_cast<int32_t>(word(bank, 4));
        if (mode < 4) {
            const float timer = wordFloat(record, 0x10) - dt;
            putFloat(record, 0x10, timer);
            if (!(timer <= 0.f) || !word(record, 4)) continue;
            if (mode == 1 || mode == 2 || mode == 3)
                emitRandomBurst(owner, target, record, bank, frame.frame.addr(), mode, system);
        } else if (mode == 4 || mode == 5) {
            emitAimedShot(owner, target, record, bank, frame.frame.addr(), mode, system, distance, dt);
        } else if (mode == 6) {
            emitModelBurst(owner, target, record, bank, frame.frame.addr(), system, distance, dt);
        } else if (mode == 7) {
            emitOwnedEffect(owner, target, record, bank, frame.frame.addr(), system, distance, dt);
        }
    }
}
#endif
GA2_END_DISC_NS
