#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
// Exercise the interpreter entry, not its private opcode helpers.
void interpreterCases504(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t entries[]{0x21cf58u,0x236950u,0x21ea08u,0x243650u,0x2379c0u};
    constexpr uint32_t obj=0x009a0000u, header=0x009a1000u, script=0x009a2000u, bytes=0x009a3000u;
    constexpr uint32_t base=header+0x30u;
    struct Example { uint32_t op, left, right, result; };
    constexpr Example examples[] = {
        {17,14,9,9}, {18,0,5,0xfffffffbu}, {18,0,0x80000000u,0x80000000u},
        {19,0xffffffffu,2,1}, {20,3,7,0xfffffffcu}, {21,0x80000001u,2,2},
        {22,0xfffffff9u,2,0xfffffffdu}, {23,0xfffffff9u,2,0xffffffffu},
        {22,0x80000000u,0xffffffffu,0x80000000u}, {23,0x80000000u,0xffffffffu,0},
        {24,0,2,0}, {24,3,0,0}, {24,3,4,1}, {25,0,0,0}, {25,0,5,1}, {25,5,0,1},
        {26,0,0,1}, {26,0,4,0}, {27,5,5,1}, {27,5,6,0}, {28,5,5,0}, {28,6,5,1},
        {29,0xffffffffu,0,1}, {29,0,0,0}, {30,0,0xffffffffu,1}, {30,0,0,0},
        {31,5,5,1}, {31,1,0xffffffffu,0}, {32,5,5,1}, {32,0xffffffffu,1,0}
    };
    auto prepare = [&](uint32_t op, uint32_t words, uint32_t capacity) {
        env.prepare();
        std::memset(mem(obj), 0, 0x80u);
        std::memset(mem(header), 0, 0x60u);
        put32(obj,6u);
        put32(obj+4u,base);
        put32(obj+8u,capacity*4u);
        put32(obj+0xcu,base+4u*words);
        put32(obj+0x10u,base+0x40u);
        put32(obj+0x18u,base);
        put32(obj+0x1cu,header);
        put32(obj+0x30u,1u);
        put32(obj+0x5cu,0xffffffffu);
        put32(header+0x24u,script);
        put32(script+0x2cu,bytes);
        put32(script+0x30u,2u);
        put32(bytes,op | (44u<<8));
    };
    auto execute = [&](uint32_t error) {
        const auto got=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(got==(error?2u:1u));
        GA2T_CHECK(get32(obj+0x30u)==got && get32(obj+0x2cu)==error);
        GA2T_CHECK(get32(obj+0x20u)==1u);
        GA2T_CHECK(get32(kStack-0x90u+0x1cu)==get32(bytes)%256u);
        GA2T_CHECK(env.preserved());
    };
    // Targets are unaligned little-endian operands. Check both the taken
    // destination and the post-operand cursor for a skipped branch.
    const auto writeTarget = [&](uint32_t offset, uint32_t value) {
        for (unsigned j=0;j<4u;++j)
            mem(bytes+offset)[j]=static_cast<uint8_t>(value>>(8u*j));
    };
    const auto checkBranch = [&](uint32_t cursor, uint32_t status) {
        const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(result==(status?2u:1u));
        GA2T_CHECK(get32(obj+0x30u)==result && get32(obj+0x2cu)==status);
        GA2T_CHECK(get32(obj+0x20u)==cursor && get32(obj+0xcu)==base);
        GA2T_CHECK(env.preserved());
    };
    for (uint32_t op : {3u,4u}) {
        for (uint32_t success : {0u,1u}) {
            prepare(op,0,2);
            put32(script+0x30u,5u);
            writeTarget(1u,0x87654321u);
            put32(obj+0x28u,0xfffffffeu);
            put32(obj+0x88u,stubAddress(0));
            put32(obj+0x90u,stubAddress(1));
            put32(base,0xcafebabeu);
            stubs().reset();
            stubs().results[op-3u]={success};
            stubs().effect=[](unsigned, R5900Context *ctx) {
                put32(static_cast<uint32_t>(::t115test::get(*ctx,6u)),0x5678abcdu);
            };
            const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
            GA2T_CHECK(result==(success?1u:2u));
            GA2T_CHECK(get32(obj+0x30u)==result && get32(obj+0x2cu)==(success?0u:3u));
            GA2T_CHECK(get32(obj+0x20u)==5u);
            GA2T_CHECK(get32(obj+0xcu)==base+4u*success);
            GA2T_CHECK(get32(base)==(success?0x5678abcdu:0xcafebabeu));
            GA2T_CHECK(stubs().seen.size()==1u);
            if (stubs().seen.size()==1u) {
                const auto &call=stubs().seen.front();
                GA2T_CHECK(call.stub==op-3u && call.a0==obj);
                GA2T_CHECK(call.a1==0xffffffff87654321ull && call.a3==0xfffffffffffffffeull);
                GA2T_CHECK(call.a2==kStack-0x90u+(op==3u?4u:8u));
                GA2T_CHECK(get32(static_cast<uint32_t>(call.a2))==0x5678abcdu);
            }
            GA2T_CHECK(env.preserved());
            stubs().reset();
        }
    }
    for (uint32_t op : {1u,2u,5u}) {
        prepare(op,0u,2u);
        put32(script+0x30u,5u);
        if (op==1u) writeTarget(1u,0x13572468u);
        if (op==2u) {
            put16(header+0x2au,1u);
            mem(bytes)[1]=0u;
            put32(header+0x30u,0x13572468u);
            put32(obj+0xcu,base+4u);
        }
        if (op==5u) put32(obj+0x24u,0x13572468u);
        const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(result==1u && get32(obj+0x2cu)==0u);
        GA2T_CHECK(get32(obj+0x20u)==(op==1u?5u:op==2u?2u:1u));
        const uint32_t slot=base+(op==2u?4u:0u);
        GA2T_CHECK(get32(obj+0xcu)==slot+4u && get32(slot)==0x13572468u);
        GA2T_CHECK(get32(kStack-0x90u)==0x13572468u);
        GA2T_CHECK(env.preserved());
    }
    prepare(2,0,2);
    mem(bytes)[1]=0u;
    checkBranch(2u,2u);
    prepare(6,1,2);
    put32(base,0x12345678u);
    checkBranch(1u,0u);
    GA2T_CHECK(get32(kStack-0x90u)==0x12345678u);
    prepare(6,0,2);
    checkBranch(1u,12u);
    for (uint32_t op : {7u,10u,13u,14u}) {
        prepare(op,op==7u?2u:1u,3u);
        put16(header+0x2au,1u);
        put32(script+0x30u,6u);
        mem(bytes)[1]=0u;
        writeTarget(2u,0x12345678u);
        put32(base,op==13u?0xffffffffu:0u);
        put32(base+4u,0x80000102u);
        const uint32_t expected=op==7u?0x80000102u:op==10u?0x12345678u:op==13u?0u:0xffffffffu;
        const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(result==1u && get32(obj+0x2cu)==0u);
        GA2T_CHECK(get32(obj+0x20u)==(op==10u?6u:2u));
        GA2T_CHECK(get32(base)==expected && get32(kStack-0x90u)==expected);
        GA2T_CHECK(get32(obj+0xcu)==base+4u && get32(obj+0x10u)==base);
        GA2T_CHECK(stubs().seen.empty() && env.preserved());
        prepare(op,op==7u?1u:0u,3u);
        mem(bytes)[1]=1u;
        put32(script+0x30u,6u);
        checkBranch(op==10u?6u:2u,2u);
    }
    for (uint32_t op : {8u,9u,11u,12u,15u,16u}) {
        for (uint32_t success : {0u,1u}) {
            const bool readFirst=op>=15u, boolean=op==9u || op==12u;
            const bool twoWords=op==11u || op==12u;
            prepare(op,op<=9u?1u:0u,2u);
            put32(script+0x30u,9u);
            writeTarget(1u,0x87654321u);
            writeTarget(5u,0xfffffffeu);
            put32(base,0xfffffffeu);
            put32(obj+0x28u,7u);
            put32(obj+0x84u,stubAddress(0));
            put32(obj+0x88u,stubAddress(1));
            put32(obj+0x8cu,stubAddress(2));
            stubs().reset();
            stubs().results[1]={1u};
            stubs().results[boolean?2u:0u]={success};
            stubs().effect=[](unsigned stub,R5900Context *ctx) {
                if (stub==1u) put32(static_cast<uint32_t>(::t115test::get(*ctx,6u)),100u);
            };
            checkBranch(twoWords?9u:5u,success?0u:3u);
            const uint32_t expected=readFirst?(op==15u?101u:99u):0xfffffffeu;
            GA2T_CHECK(get32(kStack-0x90u)==expected);
            GA2T_CHECK(stubs().seen.size()==(readFirst?2u:1u));
            if (readFirst && !stubs().seen.empty()) {
                const auto &read=stubs().seen.front();
                GA2T_CHECK(read.stub==1u && read.a0==obj && read.a1==0xffffffff87654321ull);
                GA2T_CHECK(read.a2==kStack-0x90u+(op==15u?12u:16u) && read.a3==7u);
            }
            if (!stubs().seen.empty()) {
                const auto &write=stubs().seen.back();
                GA2T_CHECK(write.stub==(boolean?2u:0u) && write.a0==obj);
                GA2T_CHECK(write.a1==0xffffffff87654321ull && write.a3==7u);
                GA2T_CHECK(write.a2==(boolean?1ull:readFirst?expected:0xfffffffffffffffeull));
            }
            stubs().reset();
        }
    }
    for (uint32_t op : {33u,34u,35u}) {
        for (uint32_t condition : {0u,1u}) {
            for (uint32_t target : {9u,16u,0xffffffffu}) {
                prepare(op,op==33u?0u:1u,2u);
                put32(script+0x30u,16u);
                put32(base,condition);
                writeTarget(1u,target);
                const bool take=op==33u || (op==34u ? condition==0u : condition!=0u);
                const bool valid=target<16u;
                checkBranch(take && valid?target:5u,take && !valid?9u:0u);
                if (op!=33u) GA2T_CHECK(get32(kStack-0x90u)==condition);
            }
        }
        prepare(op,op==33u?0u:1u,2u);
        checkBranch(1u,9u);
        if (op!=33u) {
            prepare(op,0u,2u);
            checkBranch(1u,12u);
        }
    }
    for (uint32_t selector : {0u,1u,2u,3u,0xffffffffu}) {
        prepare(36,1,2);
        put32(script+0x30u,32u);
        put32(base,selector);
        mem(bytes)[1]=3u;
        writeTarget(2u,18u);
        writeTarget(6u,21u);
        writeTarget(10u,24u);
        const uint32_t destination=selector<3u ? 18u+selector*3u : 24u;
        checkBranch(destination,0u);
        GA2T_CHECK(get32(kStack-0x90u+0x18u)==destination);
        GA2T_CHECK(get32(kStack-0x90u+0x34u)==24u);
        GA2T_CHECK(get32(kStack-0x90u+0x38u)==selector);
    }
    prepare(36,1,2);
    put32(script+0x30u,8u);
    mem(bytes)[1]=2u;
    writeTarget(2u,5u);
    checkBranch(6u,9u);
    constexpr uint32_t otherImage=0x009a4000u, records=0x009a5000u, cache=0x009a6000u;
    constexpr uint32_t ownerName=0x009a7000u, keyName=0x009a7100u, names=0x009a7200u;
    for (uint32_t op : {37u,38u,39u,40u}) {
        const bool named=op==38u || op==40u, nested=op>=39u;
        for (unsigned mode=0;mode<(named?5u:3u);++mode) {
            prepare(op,1u,64u);
            std::memset(mem(script),0,0x50u);
            std::memset(mem(otherImage),0,0x50u);
            std::memset(mem(records),0,0x40u);
            const uint32_t image=named?otherImage:script;
            const uint32_t after=5u+(named?4u:0u)+(nested?1u:0u);
            put32(script+0x2cu,bytes);
            put32(script+0x30u,32u);
            put32(image+0x24u,records);
            put32(image+0x28u,2u);
            put32(records,0u);
            put32(records+20u,4u);
            put16(records+28u,2u);
            put16(records+30u,mode==2u?3u:(nested?1u:0u));
            put32(records+32u,17u);
            put32(base,0x98765432u);
            writeTarget(1u,mode==1u?0xffffffffu:(named?0u:1u));
            if (named) {
                writeTarget(5u,0u);
                std::strcpy(reinterpret_cast<char*>(mem(ownerName)),"other.vm");
                std::strcpy(reinterpret_cast<char*>(mem(otherImage+4u)),"other");
                std::strcpy(reinterpret_cast<char*>(mem(keyName)),mode==3u?"absent":"second");
                std::strcpy(reinterpret_cast<char*>(mem(names)),"one");
                std::strcpy(reinterpret_cast<char*>(mem(names+4u)),"second");
                put32(script+0x3cu,ownerName); put32(script+0x40u,9u);
                put32(script+0x34u,keyName); put32(script+0x38u,8u);
                put32(otherImage+0x34u,names); put32(otherImage+0x38u,11u);
                const uint32_t head=obj+0x34u;
                put32(head,mode==4u?head:cache); put32(head+4u,mode==4u?head:cache);
                put32(cache,head); put32(cache+4u,head); put32(cache+8u,otherImage);
            }
            if (nested) mem(bytes)[after-1u]=1u;
            const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
            const uint32_t error=mode==0u?0u:mode==1u?(named?14u:6u):mode==2u?7u:mode==3u?14u:15u;
            GA2T_CHECK(result==(error?2u:1u) && get32(obj+0x2cu)==error);
            GA2T_CHECK(get32(obj+0x20u)==(error?after:17u));
            const uint32_t frame=nested && !error?base+4u:header;
            GA2T_CHECK(get32(obj+0x1cu)==frame);
            GA2T_CHECK(get32(obj+0xcu)==(error?base+4u:frame+0x38u));
            if (!error) {
                GA2T_CHECK(get32(frame+0x24u)==image);
                GA2T_CHECK(get32(frame+0x28u)==(nested?0x20001u:0x20000u));
                if (nested) {
                    GA2T_CHECK(get32(frame)==frame-header && get32(frame+0x2cu)==after);
                    GA2T_CHECK(get32(frame+0x30u)==0x98765432u);
                }
            }
            GA2T_CHECK(env.preserved());
        }
    }
    prepare(42,0,2);
    put32(obj+0x24u,0x76543210u);
    execute(12);
    GA2T_CHECK(get32(obj+0xcu)==base && get32(obj+0x24u)==0x76543210u);
    for (uint32_t op : {42u,43u}) {
        prepare(op,1,2);
        put32(obj+4u,header);
        put32(base,0xaabbccddu);
        put32(obj+0x24u,0x76543210u);
        const auto result=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(result==0u && get32(obj+0x30u)==0u && get32(obj+0x2cu)==0u);
        GA2T_CHECK(get32(obj+0x20u)==1u && get32(obj+0x1cu)==header);
        GA2T_CHECK(get32(obj+0xcu)==(op==42u?base:base+4u));
        GA2T_CHECK(get32(obj+0x24u)==(op==42u?0xaabbccddu:0u));
        GA2T_CHECK(get32(kStack-0x90u)==get32(obj+0x24u));
        GA2T_CHECK(env.preserved());

        prepare(op,1,2);
        constexpr uint32_t parent=header-0x80u;
        put32(obj+4u,parent);
        put32(parent+0x24u,script);
        put32(header,header-parent);
        put16(header+0x28u,2u);
        put32(header+0x2cu,19u);
        put32(base,0x11223344u);
        const auto resumed=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(resumed==1u && get32(obj+0x30u)==1u && get32(obj+0x2cu)==0u);
        GA2T_CHECK(get32(obj+0x20u)==19u && get32(obj+0x1cu)==parent);
        GA2T_CHECK(get32(obj+0xcu)==header-8u);
        GA2T_CHECK(get32(obj+0x24u)==(op==42u?0x11223344u:0u));
        GA2T_CHECK(env.preserved());
    }
    for (uint32_t outcome : {0u,2u,3u,4u,5u}) {
        constexpr uint32_t table=0x009a8000u, methods=table+0x100u, heads=table+0x200u;
        constexpr uint32_t node=table+0x300u, handler=table+0x400u;
        prepare(41,1,2);
        put32(obj+4u,header);
        put32(script+0x30u,6u);
        writeTarget(1u,0x81234567u);
        mem(bytes)[5]=1u;
        put32(obj+0x68u,table);
        put32(table,methods); put32(table+4u,1u); put32(table+12u,heads);
        put32(methods,stubAddress(2)); put32(methods+4u,stubAddress(0));
        put32(heads,node); put32(node,0x77u); put32(node+4u,0x81234567u);
        put32(node+8u,handler); put32(node+12u,0u);
        put32(handler,stubAddress(1)); put32(handler+4u,0x1234u);
        stubs().reset();
        stubs().results[0]={0x77u}; stubs().results[1]={outcome};
        const auto got=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        const uint32_t state=outcome==4u?2u:outcome==2u || outcome==3u?0u:1u;
        GA2T_CHECK(got==state && get32(obj+0x30u)==state);
        GA2T_CHECK(get32(obj+0x2cu)==(outcome==4u?5u:0u));
        GA2T_CHECK(get32(obj+0x20u)==6u && get32(kStack-0x90u+0x38u)==1u);
        GA2T_CHECK(get32(obj+0xcu)==(outcome==3u || outcome==5u?base+4u:base));
        GA2T_CHECK(get32(obj+0x5cu)==(outcome==5u?0x81234567u:0xffffffffu));
        GA2T_CHECK(stubs().seen.size()==2u);
        if (stubs().seen.size()==2u) {
            const auto &call=stubs().seen.back();
            GA2T_CHECK(call.stub==1u && call.a0==obj && call.a1==2u);
            GA2T_CHECK(call.a2==0xffffffff81234567ull && call.a3==1u);
        }
        GA2T_CHECK(env.preserved());
        stubs().reset();
    }
    // With single-step flags clear, execute two pushes, add, skip a bad
    // instruction with an unconditional jump, then stop at the explicit yield.
    prepare(1,0,4);
    put32(obj,0u);
    put32(script+0x30u,18u);
    writeTarget(1u,7u); mem(bytes)[5]=1u; writeTarget(6u,8u);
    mem(bytes)[10]=19u; mem(bytes)[11]=33u; writeTarget(12u,17u);
    mem(bytes)[16]=255u; mem(bytes)[17]=44u;
    const auto yielded=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
    GA2T_CHECK(yielded==1u && get32(obj+0x2cu)==0u);
    GA2T_CHECK(get32(obj+0x20u)==18u && get32(obj+0xcu)==base+4u);
    GA2T_CHECK(get32(base)==15u && get32(obj+0x18u)==base+8u);
    GA2T_CHECK(env.preserved());
    prepare(0,0,2);
    execute(0u);
    for (uint32_t state : {0u,1u,2u}) {
        prepare(45,0,2);
        put32(obj+0x30u,state);
        put32(obj+0x2cu,state==1u?15u:0u);
        const auto got=invoke<&C04494>(env,guest,entries[GA2_DISC],gptr<void>(obj));
        GA2T_CHECK(got==state && get32(obj+0x20u)==0u);
        GA2T_CHECK(get32(obj+0x2cu)==(state==1u?15u:0u));
        GA2T_CHECK(env.preserved());
    }
    prepare(41,0,2);
    execute(9);
    prepare(44,0,2);
    execute(0);
    prepare(45,0,2);
    execute(1);
    for (const auto &e:examples) {
        const bool unary=e.op==18 || e.op==26;
        prepare(e.op,unary?1u:2u,2u);
        put32(base,unary?e.right:e.left);
        put32(base+4u,unary?0xfeed1234u:e.right);
        execute(0);
        const uint32_t next=base+(e.op==17?8u:4u);
        GA2T_CHECK(get32(obj+0xcu)==next);
        GA2T_CHECK(get32(obj+0x10u)==base && get32(obj+0x18u)==next);
        GA2T_CHECK(get32(base)==e.result);
        GA2T_CHECK(get32(base+4u)==(unary?0xfeed1234u:(e.op==17?e.left:e.right)));
        GA2T_CHECK(get32(kStack-0x90u)==e.result);
        if (!unary) GA2T_CHECK(get32(kStack-0x60u)==e.left);
    }
    for (uint32_t op=17;op<=32;++op) {
        prepare(op,0,2);
        execute(12);
        GA2T_CHECK(get32(obj+0xcu)==base);
        if (op!=18 && op!=26) {
            prepare(op,1,2);
            put32(base,7u);
            execute(12);
            GA2T_CHECK(get32(obj+0xcu)==base && get32(kStack-0x90u)==7u);
        }
        prepare(op,(op==18 || op==26)?1u:2u,0);
        put32(base,7u); put32(base+4u,3u);
        execute(11);
        GA2T_CHECK(get32(obj+0xcu)==base && get32(base)==7u);
    }
    prepare(17,2,1);
    put32(base,7u); put32(base+4u,3u);
    execute(11);
    GA2T_CHECK(get32(obj+0xcu)==base+4u && get32(base)==3u);
    for (uint32_t op:{22u,23u}) {
        prepare(op,2,2);
        put32(base,7u);
        execute(10);
        GA2T_CHECK(get32(obj+0xcu)==base && get32(base)==7u);
    }
}


}
int runW504C04494()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false,true}) interpreterCases504(guest);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW504C04494);
}
GA2_END_DISC_NS
