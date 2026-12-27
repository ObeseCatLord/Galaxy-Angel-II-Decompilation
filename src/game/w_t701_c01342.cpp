#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct SceneData701 {
    uint32_t sectionParts, sectionFiles, sectionFiles2, sectionRows, baseKey, fallback;
    uint32_t pairFunction0, pairFunction1;
    uint32_t rowsOffset, rowStride, rowCount, rowCells, rowIndexStep;
    uint32_t fileArrayOffset, fileCount, fileArray2Offset, fileCount2;
};
constexpr uint32_t kNoPartDestination701=0xffffffffu;
// Ordered from each disc listing: Cg_FindPart(manager=self[0], object=self[4], key),
// then the listed word store (if any), then Cg_SetBit30(manager, result, 0) when marked.
struct PartStep701 { uint32_t key, keyStride, destination, destinationStride; uint32_t setBit30; };
struct PartBatch701 { uint32_t repeat, firstStep, stepCount; };
struct PartPlan701 { const PartStep701 *steps; const PartBatch701 *batches; uint32_t batchCount; };
constexpr PartStep701 zettaiSteps701[]={
    {0x0a,1,0x08,4,0},{0x0f,1,0x1c,4,0},{0x1e,1,0x30,4,0},
    {0x14,1,0x44,4,0},{0x28,1,0x6c,4,0},{0,1,0x110,4,0},{0x51,0,0x118,0,0}};
constexpr PartBatch701 zettaiBatches701[]={{5,0,3},{10,3,1},{41,4,1},{2,5,1},{1,6,1}};
constexpr PartStep701 mugen1Steps701[]={
    {0x0a,1,0x08,4,0},{0x14,1,0x20,4,0},{0x1e,1,0x38,4,0},{0x64,1,0x50,4,0},
    {0x6e,1,0x6c,8,0},{0x78,1,0x84,8,0},{0x7d,1,0x9c,8,0},{0x73,1,0xb4,8,0},
    {0x28,1,0xc8,4,0},{0x32,1,0xec,4,0},{0,1,0x180,4,0},
    {0x57,0,0x188,0,0},{0x5c,1,0x18c,4,0}};
constexpr PartBatch701 mugen1Batches701[]={{6,0,4},{3,4,4},{9,8,1},{37,9,1},{2,10,1},{1,11,1},{6,12,1}};
constexpr PartStep701 mugen2Steps701[]={
    {0x0a,1,0x08,4,0},{0x0f,1,0x1c,4,0},{0x1e,1,0x30,4,0},
    {0x14,1,0x60,4,0},{0x28,1,0x6c,4,0},{0,1,0x110,4,0},{0x51,0,0x118,0,0}};
constexpr PartBatch701 mugen2Batches701[]={{5,0,3},{3,3,1},{41,4,1},{2,5,1},{1,6,1}};
constexpr PartStep701 eigou1Steps701[]={
    {0x0a,0,0x08,0,0},{0x6e,0,0x0c,0,0},{0x0c,0,0x10,0,0},{0x6f,0,0x14,0,0},
    {0x0e,0,0x18,0,0},{0x70,0,0x1c,0,0},{0x0b,0,kNoPartDestination701,0,1},
    {0x0d,0,kNoPartDestination701,0,1},{0x14,0,0x20,0,0},{0x78,0,0x24,0,0},
    {0x16,0,0x28,0,0},{0x79,0,0x2c,0,0},{0x18,0,0x30,0,0},{0x7a,0,0x34,0,0},
    {0x15,0,kNoPartDestination701,0,1},{0x17,0,kNoPartDestination701,0,1},
    {0x1e,0,0x38,0,0},{0x7d,0,0x3c,0,0},
    {0x20,0,0x40,0,0},{0x7e,0,0x44,0,0},{0x22,0,0x48,0,0},{0x7f,0,0x4c,0,0},
    {0x1f,0,kNoPartDestination701,0,1},{0x21,0,kNoPartDestination701,0,1},
    {0x64,0,0x50,0,0},{0x73,0,0x54,0,0},{0x66,0,0x58,0,0},{0x74,0,0x5c,0,0},
    {0x68,0,0x60,0,0},{0x75,0,0x64,0,0},{0x65,0,kNoPartDestination701,0,1},
    {0x67,0,kNoPartDestination701,0,1},{0x28,1,0x68,4,0},{0x08,0,0x8c,0,0},
    {0x09,0,0x90,0,0},{0x32,1,0x94,4,1},{0x0f,0,0x124,0,0},
    {0x10,0,0x128,0,0},{0x11,0,0x12c,0,0},{0x12,0,0x130,0,0},
    {0x13,0,0x134,0,0},{0x19,0,0x138,0,0},{0x1a,0,0x13c,0,0},
    {0x1b,0,0x140,0,0},{0x56,0,0x144,0,0},{0,1,0x148,4,0},
    {0x57,0,0x150,0,0},{0x5c,1,0x154,4,0}};
constexpr PartBatch701 eigou1Batches701[]={
    {1,0,32},{9,32,1},{1,33,2},{36,35,1},{1,36,9},{2,45,1},{1,46,1},{6,47,1}};
constexpr PartStep701 eigou2Steps701[]={
    {0x0a,1,0x08,4,0},{0x14,1,0x20,4,0},{0x1e,1,0x38,4,0},{0x64,1,0x50,4,0},
    {0x6e,1,0x6c,8,0},{0x78,1,0x84,8,0},{0x7d,1,0x9c,8,0},{0x73,1,0xb4,8,0},
    {0x28,1,0xc8,4,1},{0x32,1,0xec,4,1},{0,1,0x180,4,0},
    {0x57,0,0x188,0,0},{0x5c,1,0x18c,4,1}};
constexpr PartBatch701 eigou2Batches701[]={{6,0,4},{3,4,4},{9,8,1},{37,9,1},{2,10,1},{1,11,1},{6,12,1}};
constexpr PartPlan701 plans701[]={
    {zettaiSteps701,zettaiBatches701,5},{mugen1Steps701,mugen1Batches701,7},
    {mugen2Steps701,mugen2Batches701,5},{eigou1Steps701,eigou1Batches701,8},
    {eigou2Steps701,eigou2Batches701,7}};
constexpr SceneData701 data701[5] = {
    {0x2de1a0,0x2de1a8,0,0x2de1b8,0x2de1b0,0x2de1c8,0x286b50,0x286be8,
     0x14c,0xc0,12,6,10,0x11c,5,0,0},
    {0x2facf0,0x2facf8,0x2fad08,0x2fad10,0x2fad00,0x2fad20,0x2a2ae0,0x2a2b78,
     0x1e8,0xe0,11,7,7,0x1a4,5,0x1d0,5},
    {0x2dfd50,0x2dfd58,0,0x2dfd68,0x2dfd60,0x2dfd78,0x288610,0x2886a8,
     0x14c,0xc0,12,6,10,0x11c,5,0,0},
    {0x3090e0,0x3090e8,0x3090f8,0x309100,0x3090f0,0x309110,0x2afa30,0x2afac8,
     0x1b4,0xe0,14,7,10,0x16c,5,0x198,6},
    {0x2fc000,0x2fc008,0x2fc018,0x2fc020,0x2fc010,0x2fc030,0x2a3b60,0x2a3bf8,
     0x1ec,0xe0,11,7,7,0x1a4,5,0x1d0,6}
};
uint64_t signed701(uint32_t value) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
}

// orig zettai 0x1508e0, mugen-1 0x154398, mugen-2 0x151190, eigou-1 0x156080, eigou-2 0x154fc0; cluster C01342
// Resolve the scene's indexed part references and fill the per-entry material name tables.
void C01342(gptr<void> self, gptr<CIdxRead> reader) {
    const auto &d=data701[GA2_DISC];
    ::ga2::GuestFrame frame(0x60u);
    for(uint32_t i=0;i<8u;++i) w114::save(frame,0x10u+8u*i,16u+i);
    w114::save(frame,0x50u,30u);
    w114::save(frame,0x58u,31u);
    const uint32_t obj=self.addr;
    const gptr<const char> none(0u);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.sectionParts));
    const auto first=CIdxRead_GetStrPtrFromIdx(reader,0,none);
    const auto root=C00546(gptr<void>(load<uint32_t>(obj)),first,0u,0u);
    store<uint32_t>(obj+4u,root.addr);
    const auto top=Cg_FindPart(gptr<void>(load<uint32_t>(obj)),root,0x5au);
    // The scene owns the root. Part 0x5a receives a callback only.
    Cg_SetPair(gptr<void>(load<uint32_t>(obj)),top,d.pairFunction0,obj);
    const int32_t topKey=GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2)?0x57:0x51;
    const auto second=Cg_FindPart(gptr<void>(load<uint32_t>(obj)),root,topKey);
    Cg_SetPair(gptr<void>(load<uint32_t>(obj)),second,d.pairFunction1,obj);
    const PartPlan701 &plan=plans701[GA2_DISC];
    for(uint32_t b=0;b<plan.batchCount;++b) {
#if GA2_FAMILY_IS(B)
        // Alternate entries reuse the even slots of each six-part group.
        // Only the odd slots have their own part IDs.
        if(b==1u) {
            for(uint32_t i=0;i<3u;++i)
                for(uint32_t first : {0x08u,0x20u,0x38u,0x50u}) {
                    const uint32_t src=obj+first+8u*i;
                    store<uint32_t>(src+0x60u,load<uint32_t>(src));
                }
        }
#endif
        const auto &batch=plan.batches[b];
        for(uint32_t repeat=0;repeat<batch.repeat;++repeat) {
            for(uint32_t n=0;n<batch.stepCount;++n) {
                const auto &step=plan.steps[batch.firstStep+n];
                const int32_t key=static_cast<int32_t>(step.key+step.keyStride*repeat);
                const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(obj)),root,key);
                if(step.destination!=kNoPartDestination701)
                    store<uint32_t>(obj+step.destination+step.destinationStride*repeat,part.addr);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                if(step.setBit30) (void)Cg_SetBit30(gptr<void>(load<uint32_t>(obj)),part,0);
#endif
            }
        }
    }
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.sectionFiles));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.baseKey),none);
    for(uint32_t i=0;i<d.fileCount;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),none);
        store<uint32_t>(obj+d.fileArrayOffset+4u*i,C00191(path,base.addr).addr);
    }
    CIdxRead_CloseSection(reader);
    if(d.sectionFiles2) {
        (void)CIdxRead_OpenSection(reader,gptr<const char>(d.sectionFiles2));
        const auto secondBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.baseKey),none);
        for(uint32_t i=0;i<d.fileCount2;++i) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),none);
            store<uint32_t>(obj+d.fileArray2Offset+4u*i,C00191(path,secondBase.addr).addr);
        }
        CIdxRead_CloseSection(reader);
    }

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.sectionRows));
    uint32_t baseIndex=0u;
    for(uint32_t row=0;row<d.rowCount;++row) {
        int32_t selected=-1;
        const uint32_t rowAddress=obj+d.rowsOffset+d.rowStride*row;
        for(uint32_t cell=0;cell<d.rowCells;++cell) {
            const auto value=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(baseIndex+cell),none);
            const uint32_t dst=rowAddress+0x20u*cell;
            (void)Libc_memset(gptr<void>(dst),0,0x20u);
            if(value.addr) {
                (void)Libc_strncpy(gptr<char>(dst),value,0x1eu);
                if(selected<0) selected=static_cast<int32_t>(cell);
            }
        }
        if(selected<0) {
            (void)Libc_memset(gptr<void>(rowAddress),0,0x20u);
            (void)Libc_strncpy(gptr<char>(rowAddress),gptr<const char>(d.fallback),0x1eu);
            selected=0;
        }
        for(uint32_t cell=0;cell<d.rowCells;++cell) {
            const uint32_t dst=rowAddress+0x20u*cell;
            if(load<uint8_t>(dst)==0u) {
                const uint32_t src=rowAddress+0x20u*static_cast<uint32_t>(selected);
                for(uint32_t b=0;b<0x20u;++b) store<uint8_t>(dst+b,load<uint8_t>(src+b));
            }
        }
        baseIndex+=d.rowIndexStep;
    }
    CIdxRead_CloseSection(reader);
}
GA2_END_DISC_NS
