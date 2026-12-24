// Synthetic range, cooldown and facing checks for C02163.
#include "ga2gen.h"
#include "w_t115_support.h"
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void emitter386(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, source=0x910000, emitter=0x920000;
    constexpr uint32_t config=0x930000, matrix=0x940000;
    put32(config+8,floatBitsOf(2.0f));
    put32(config+0xc,floatBitsOf(9.0f));
    put32(config+0x10,floatBitsOf(3.0f));
    auto run=[&](float value) {
        env.prepare();
        invoke<&C02163>(env,guest,kAddr_C02163,gptr<void>(object),gptr<void>(source),
                        gptr<void>(emitter),gptr<void>(config),value,0.25f);
        GA2T_CHECK(!guest || env.preserved());
    };
    put32(emitter+0x10,floatBitsOf(1.5f));
    run(2.0f);
    GA2T_CHECK(get32(emitter+0x10)==floatBitsOf(1.5f));
    run(3.0f);
    GA2T_CHECK(get32(emitter+0x10)==floatBitsOf(1.25f));
    put32(emitter+0x10,floatBitsOf(0.0f));
    run(9.0f);
    GA2T_CHECK(get32(emitter+0x10)==floatBitsOf(-0.25f));
    // Facing away suppresses the spawn and leaves the cooldown unchanged.
    put32(emitter+4,matrix);
    put32(emitter+0x10,floatBitsOf(0.0f));
    put32(matrix+0x00,floatBitsOf(1.0f));
    put32(matrix+0x14,floatBitsOf(1.0f));
    put32(matrix+0x28,floatBitsOf(1.0f));
    put32(matrix+0x3c,floatBitsOf(1.0f));
    put32(source+0x198,floatBitsOf(-4.0f));
    run(5.0f);
    GA2T_CHECK(get32(emitter+0x10)==floatBitsOf(0.0f));
}
}
int runW386Emitter()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) emitter386(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW386Emitter);
}
GA2_END_DISC_NS
#endif
