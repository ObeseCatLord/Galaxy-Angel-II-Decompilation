#include "ga2gen.h"

GA2_BEGIN_DISC_NS
namespace {
struct HashGlobals {
    uint32_t buckets;
    uint32_t nodes;
    uint32_t count;
};
#if GA2_DISC_IS(ZETTAI)
constexpr HashGlobals kHash{0x7eb374u,0x7eb370u,0x7eb378u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr HashGlobals kHash{0x508ebcu,0x508eb8u,0x508ec0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr HashGlobals kHash{0x7ecff4u,0x7ecff0u,0x7ecff8u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr HashGlobals kHash{0x51773cu,0x517738u,0x517740u};
#else
constexpr HashGlobals kHash{0x50a33cu,0x50a338u,0x50a340u};
#endif

void hashBackedge(uint32_t targetPc,uint32_t branchPc) {
    auto &ctx=*::ga2::g_env.ctx;
    ctx.pc=targetPc;
    ctx.branch_pc=branchPc;
    ctx.in_delay_slot=false;
    ::ga2::abi::spin(32u); // emitted backward branches call eeCheckpointDue() with its 32-cycle default
}

void clearBuckets(uint32_t bucketBase,uint32_t entryPc) {
    for (uint32_t i=0;i<0x1000u;++i) {
        const uint32_t address=bucketBase+(i<<2);
        ::ga2::store<uint32_t>(address,0xffffffffu);
        if (i+1u<0x1000u)
            hashBackedge(entryPc+0x58u,entryPc+0x6cu);
    }
}

int32_t callC00975(ga2::gptr<const uint8_t> key,uint32_t callerEntry,uint32_t callOffset,uint32_t returnOffset,
                   uint32_t delayWord,uint32_t delayStoreAddress=0u) {
    auto &ctx=*::ga2::g_env.ctx;
    const uint32_t callPc=callerEntry+callOffset;
    const uint32_t returnPc=callerEntry+returnOffset;
    ::ga2::abi::setScalarReg(ctx.r[4],static_cast<uint64_t>(key.addr));
    ::ga2::abi::setScalarReg(ctx.r[31],returnPc);
    ctx.pc=callPc;
    ctx.in_delay_slot=true;
    ctx.branch_pc=callPc;
    if (delayStoreAddress!=0u)
        ::ga2::store<uint32_t>(delayStoreAddress,delayWord);
    ctx.in_delay_slot=false;
    ctx.pc=kAddr_C00975;
    ::ga2::abi::spin(8u); // generated JAL dispatch checkpoint and charge
    const int32_t index=C00975(key);
    ::ga2::abi::setScalarReg(ctx.r[2],static_cast<uint64_t>(static_cast<int64_t>(index)));
    ctx.pc=returnPc;
    return index;
}

int32_t finishC00975(R5900Context &ctx,int32_t result) {
    ctx.in_delay_slot=false;
    ctx.pc=static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    return result;
}
}

// orig zettai 0x1387c0, mugen-1 0x139338, mugen-2 0x138fe8, eigou-1 0x139498, eigou-2 0x13a050; cluster C00975
// Looks up the four-byte key's 12-bit hash chain and inserts a new 16-byte node when its key word is not present.
int32_t C00975(ga2::gptr<const uint8_t> key)
{
    auto &ctx=*::ga2::g_env.ctx;
    const uint32_t entryPc=ctx.pc;
    const uint32_t b3=::ga2::load<uint8_t>(key.addr+3u);
    const uint32_t b2=::ga2::load<uint8_t>(key.addr+2u);
    const uint32_t b1=::ga2::load<uint8_t>(key.addr+1u);
    const uint32_t b0=::ga2::load<uint8_t>(key.addr+0u);
    const uint32_t hash=((b3&7u)<<9)|((b2&7u)<<6)|((b1&7u)<<3)|(b0&7u);
    const uint32_t bucketBase=::ga2::load<uint32_t>(kHash.buckets);
    const uint32_t bucketAddress=bucketBase+(hash<<2);
    int32_t index=::ga2::load<int32_t>(bucketAddress);
    ctx.branch_pc=entryPc+0x54u; // The bucket's empty check loads the key word in its delay slot.
    const int32_t keyWord=::ga2::load<int32_t>(key.addr);
    if (index!=-1 && index<::ga2::load<int32_t>(kHash.count)) {
        const uint32_t nodeBase=::ga2::load<uint32_t>(kHash.nodes);
        for (;;) {
            const uint32_t nodeAddress=nodeBase+(static_cast<uint32_t>(index)<<4);
            if (::ga2::load<int32_t>(nodeAddress)==keyWord)
                return finishC00975(ctx,index);
            const int32_t next=::ga2::load<int32_t>(nodeAddress+8u);
            if (next==-1) {
                ctx.branch_pc=entryPc+0xa8u;
                break;
            }
            if (next>=::ga2::load<int32_t>(kHash.count)) {
                ctx.branch_pc=entryPc+0xc0u;
                break;
            }
            index=next;
            hashBackedge(entryPc+0x90u,entryPc+0xb8u);
        }
    }

    const int32_t newIndex=::ga2::load<int32_t>(kHash.count);
    const uint32_t nodeBase=::ga2::load<uint32_t>(kHash.nodes);
    const uint32_t nodeAddress=nodeBase+(static_cast<uint32_t>(newIndex)<<4);
    ::ga2::store<uint32_t>(nodeAddress,static_cast<uint32_t>(keyWord));
    const int32_t oldHead=::ga2::load<int32_t>(bucketAddress);
    ::ga2::store<uint32_t>(nodeAddress+8u,static_cast<uint32_t>(oldHead));
    ::ga2::store<uint32_t>(bucketAddress,static_cast<uint32_t>(newIndex));
    ::ga2::store<uint32_t>(kHash.count,static_cast<uint32_t>(newIndex)+1u);
    return finishC00975(ctx,newIndex);
}

// orig zettai 0x1388d8, mugen-1 0x139450, mugen-2 0x139100, eigou-1 0x1395b0, eigou-2 0x13a168; cluster C00976
// Clears the 4096 hash heads, indexes contiguous four-byte keys, and counts references.
int32_t C00976(ga2::gptr<const uint32_t> keys,int32_t count,ga2::gptr<void> backing)
{
    auto &ctx=*::ga2::g_env.ctx;
    const uint32_t entryPc=ctx.pc;
    const uint32_t rawCount=static_cast<uint32_t>(count);
    const uint32_t bucketBase=backing.addr+(rawCount<<4);
    const uint64_t entryRa=static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31]));
    ::ga2::store<uint32_t>(kHash.buckets,bucketBase);
    ::ga2::store<uint32_t>(kHash.count,0u);
    ::ga2::store<uint32_t>(kHash.nodes,backing.addr);
    clearBuckets(bucketBase,entryPc);

    if (count>0) {
        for (uint32_t i=0;i<rawCount;++i) {
            const uint32_t node=backing.addr+(i<<4);
            ::ga2::store<uint32_t>(node,0u);
            ::ga2::store<uint32_t>(node+4u,0u);
            ::ga2::store<uint32_t>(node+8u,0xffffffffu);
            if (i+1u<rawCount)
                hashBackedge(entryPc+0x88u,entryPc+0x9cu);
        }
    }

    for (uint32_t i=0;i<rawCount;++i) {
        const uint32_t keySlot=keys.addr+(i<<2);
        const int32_t index=callC00975(ga2::gptr<const uint8_t>(keySlot),entryPc,0xb4u,0xbcu,0u);
        const uint32_t nodeBase=::ga2::load<uint32_t>(kHash.nodes);
        const uint32_t refAddress=nodeBase+(static_cast<uint32_t>(index)<<4)+4u;
        ::ga2::store<uint32_t>(refAddress,::ga2::load<uint32_t>(refAddress)+1u);
        if (i+1u<rawCount)
            hashBackedge(entryPc+0xb0u,entryPc+0xd8u);
    }
    ::ga2::abi::setScalarReg(ctx.r[31],entryRa);
    ctx.branch_pc=entryPc+0xfcu;
    ctx.in_delay_slot=false;
    ctx.pc=static_cast<uint32_t>(entryRa);
    return static_cast<int32_t>(::ga2::load<uint32_t>(kHash.count));
}

// orig zettai 0x1389e0, mugen-1 0x139558, mugen-2 0x139208, eigou-1 0x1396b8, eigou-2 0x13a270; cluster C00977
// Clears the hash nodes, packs each input triplet as 0x80BBGGRR, inserts its guest stack word, and counts references.
int32_t C00977(ga2::gptr<const uint8_t> triplets,int32_t count,ga2::gptr<void> backing)
{
    auto &ctx=*::ga2::g_env.ctx;
    const uint32_t entryPc=ctx.pc;
    const uint32_t rawCount=static_cast<uint32_t>(count);
    const uint32_t entryStack=static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29]));
    const uint32_t guestLocal=entryStack-0x60u;
    const uint64_t entryRa=static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31]));
    const uint32_t bucketBase=backing.addr+(rawCount<<4);
    ::ga2::store<uint32_t>(kHash.buckets,bucketBase);
    ::ga2::store<uint32_t>(kHash.count,0u);
    ::ga2::store<uint32_t>(kHash.nodes,backing.addr);
    clearBuckets(bucketBase,entryPc+0x10u);

    if (count>0) {
        for (uint32_t i=0;i<rawCount;++i) {
            const uint32_t node=backing.addr+(i<<4);
            ::ga2::store<uint32_t>(node,0u);
            ::ga2::store<uint32_t>(node+4u,0u);
            ::ga2::store<uint32_t>(node+8u,0xffffffffu);
            if (i+1u<rawCount)
                hashBackedge(entryPc+0x98u,entryPc+0xacu);
        }
    }

    for (uint32_t i=0;i<rawCount;++i) {
        const uint32_t source=triplets.addr+i*3u;
        const uint32_t packed=0x80000000u|
            static_cast<uint32_t>(::ga2::load<uint8_t>(source))|
            (static_cast<uint32_t>(::ga2::load<uint8_t>(source+1u))<<8)|
            (static_cast<uint32_t>(::ga2::load<uint8_t>(source+2u))<<16);
        const int32_t index=callC00975(ga2::gptr<const uint8_t>(guestLocal),entryPc,0x124u,0x12cu,packed,guestLocal);
        const uint32_t nodeBase=::ga2::load<uint32_t>(kHash.nodes);
        const uint32_t node=nodeBase+(static_cast<uint32_t>(index)<<4)+4u;
        ::ga2::store<uint32_t>(node,::ga2::load<uint32_t>(node)+1u);
        if (i+1u<rawCount)
            hashBackedge(entryPc+0xe0u,entryPc+0x144u);
    }
    ::ga2::abi::setScalarReg(ctx.r[31],entryRa);
    ctx.branch_pc=entryPc+0x17cu;
    ctx.in_delay_slot=false;
    ctx.pc=static_cast<uint32_t>(entryRa);
    return static_cast<int32_t>(::ga2::load<uint32_t>(kHash.count));
}

GA2_END_DISC_NS
