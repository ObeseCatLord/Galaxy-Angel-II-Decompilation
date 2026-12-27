// C01646 scene update across five disc variants.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
namespace w381_matrix {
// Zettai 0x161c90-0x161cf4: invert the rigid matrix in place.
static void invertMatrix(uint32_t matrix)
{
    namespace vu = ::ga2::vu0;
    const __m128i r0=::ga2::load128(matrix), r1=::ga2::load128(matrix+0x10);
    const __m128i r2=::ga2::load128(matrix+0x20);
    vu::Vec v4=vu::lqc2(matrix+0x30);
    const vu::Vec v5=vu::move<vu::XYZW>(vu::reg(5),v4);
    v4=vu::sub<vu::XYZ>(v4,v4,v4);
    const vu::Vec v9=vu::move<vu::XYZW>(vu::reg(9),v4);
    const __m128i r3=vu::qmfc2(v4);
    const __m128i l01=_mm_unpacklo_epi32(r0,r1), h01=_mm_unpackhi_epi32(r0,r1);
    const __m128i l23=_mm_unpacklo_epi32(r2,r3), h23=_mm_unpackhi_epi32(r2,r3);
    const __m128i c0=_mm_unpacklo_epi64(l01,l23), c1=_mm_unpackhi_epi64(l01,l23);
    const __m128i c2=_mm_unpacklo_epi64(h01,h23);
    ::ga2::setGpr128(8,c0); ::ga2::setGpr128(9,c1); ::ga2::setGpr128(10,c2);
    ::ga2::setGpr128(11,r3); ::ga2::setGpr128(12,l01); ::ga2::setGpr128(13,h01);
    ::ga2::setGpr128(14,l23); ::ga2::setGpr128(15,h23);
    const vu::Vec v6=vu::qmtc2(c0), v7=vu::qmtc2(c1), v8=vu::qmtc2(c2);
    vu::Vec acc=vu::mula<vu::XYZ>(vu::acc(),v6,vu::bc<vu::x>(v5));
    acc=vu::madda<vu::XYZ>(acc,v7,vu::bc<vu::y>(v5));
    v4=vu::madd<vu::XYZ>(v4,acc,v8,vu::bc<vu::z>(v5));
    v4=vu::sub<vu::XYZ>(v4,v9,v4);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::set(7,v7);
    vu::set(8,v8); vu::set(9,v9); vu::setAcc(acc);
    ::ga2::store128(matrix,c0); ::ga2::store128(matrix+0x10,c1);
    ::ga2::store128(matrix+0x20,c2); vu::sqc2(matrix+0x30,v4);
}

}
#if GA2_FAMILY_IS(A)
namespace w381_update {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t frameworkSlot=0x2d3be4, sceneSlot=0x2cca6c, eventSlot=0x2cca70;
constexpr uint32_t sceneMatrix=0x2cca80, inverseMatrix=0x2ccac0, managerSlot=0x2b6640;
constexpr uint32_t projectionA=0x2cf020, projectionB=0x2cefe0, sceneNames=0x2dfe90;
constexpr uint32_t fadeTable=0x2dfec0, codeDelta=0;
#else
constexpr uint32_t frameworkSlot=0x2d56e4, sceneSlot=0x2ce58c, eventSlot=0x2ce590;
constexpr uint32_t sceneMatrix=0x2ce5a0, inverseMatrix=0x2ce5e0, managerSlot=0x2b8140;
constexpr uint32_t projectionA=0x2d0b20, projectionB=0x2d0ae0, sceneNames=0x2e1b30;
constexpr uint32_t fadeTable=0x2e1b60, codeDelta=0x1aa0;
#endif

// Zettai 0x161970-0x161994, 0x1619c4-0x1619e8 and 0x161a14-0x161a38.
// Each table entry has a signed this adjustment followed by the code address.
static void callSlot(uint32_t object, uint32_t slot, float dt)
{
    if (object == 0) return;
    const uint32_t entry = load<uint32_t>(object) + slot;
    const int16_t adjustment = load<int16_t>(entry);
    ::ga2::call<void(gptr<void>,gptr<void>,float)>(load<uint32_t>(entry + 4),
        gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjustment))), gptr<void>(object), dt);
}

// Zettai 0x1618c0-0x161a40. Called inside the C01646 guest frame.
static void updateState(uint32_t self, float dt)
{
    const int32_t state = load<int32_t>(self + 0x454);
    if (state == 0) {
        const uint32_t current = load<uint32_t>(self + 0x448);
        const uint32_t next = load<uint32_t>(self + 0x44c);
        if (current != next) {
            store<uint32_t>(self + 0x450, current);
            uint32_t framework = load<uint32_t>(frameworkSlot);
            store<uint32_t>(self + 0x448, next);
            if (framework == 0) {
                framework = C00059(0xc8).addr;
                CFramework_Init_C00296(gptr<void>(framework));
                store<uint32_t>(frameworkSlot, framework);
            }
            const uint32_t index = load<uint32_t>(self + 0x448);
            (void)Common_ExchangeWord20AndSetAxlWord(gptr<void>(framework),
                load<uint32_t>(sceneNames + index * 4));
        }
        const uint32_t index = load<uint32_t>(self + 0x448);
        callSlot(load<uint32_t>(self + 0x514 + index * 4), 0x18, dt);
        store<uint32_t>(self + 0x454, 1);
    }
    if (state == 0 || state == 1) {
        const uint32_t index = load<uint32_t>(self + 0x448);
        callSlot(load<uint32_t>(self + 0x514 + index * 4), 0x20, dt);
        if (load<uint32_t>(self + 0x448) != load<uint32_t>(self + 0x44c))
            store<uint32_t>(self + 0x454, 2);
    } else if (state == 2) {
        const uint32_t index = load<uint32_t>(self + 0x448);
        callSlot(load<uint32_t>(self + 0x514 + index * 4), 0x28, dt);
        store<uint32_t>(self + 0x454, 0);
    }
}
// Zettai 0x161a40-0x161ac0; the caller continues regardless of the result.
static void updateControl(uint32_t self, float dt, uint32_t sp)
{
    if (load<uint32_t>(self + 0x614) == 0) {
        const int32_t next = Game_ScanSlotsSetState6810(gptr<void>(self));
        store<uint32_t>(sp,static_cast<uint32_t>(next));
        if (next != 0 && load<uint32_t>(self + 0x614) != 2)
            store<uint32_t>(self + 0x614, static_cast<uint32_t>(next));
        const uint32_t value = load<uint32_t>(self + 0x614);
        if (value == 1 || value == 2)
            store<uint32_t>(self + 0x160, value);
    }
    const uint32_t object = load<uint32_t>(self + 0x65c);
    const uint64_t arg = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object)));
    if (Game_RunOpcodeStreamNonZero_C02832(arg, dt) != 0)
        store<uint32_t>(self + 0x16c, 6);
}
// Zettai 0x161ac4-0x161b68: update the active camera and projection.
// Returns the selected object needed by the following matrix/event block.
static uint32_t updateCamera(uint32_t self, float dt)
{
    const uint32_t manager = load<uint32_t>(managerSlot);
    Common_EndChildren_C00462(gptr<void>(load<uint32_t>(manager + 0xc)),
        static_cast<int32_t>(load<uint32_t>(self + 0x448)), dt);
    sceVu0MulMatrix(gptr<float>(self + 0x4c0), gptr<float>(projectionA),
        gptr<float>(projectionB));
    const uint32_t list = load<uint32_t>(load<uint32_t>(managerSlot) + 0xc);
    const uint32_t selected = Game_GetWord448(gptr<void>(load<uint32_t>(sceneSlot)));
    const uint32_t object = load<uint32_t>(list + selected * 4);
    const uint32_t dimensions = Common_AddressOfA0(gptr<void>(object)).addr;
    const float x = ::ga2::fdivS(640.0f, load<float>(object + 0xc0));
    const float y = ::ga2::fdivS(480.0f, load<float>(object + 0xc4));
    Common_BuildSixRowsMulTransposed(gptr<float>(self + 0x460),
        gptr<const float>(projectionB), x, y, load<float>(object + 0xbc),
        load<float>(dimensions + 0xc), load<float>(dimensions + 0x10));
    return object;
}

// Zettai 0x161b6c-0x161d20: choose and publish the scene matrix.
static void publishMatrix(uint32_t self, uint32_t camera, float dt)
{
    if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu) != 0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(sceneMatrix));
        return;
    }
    const int32_t mode=load<int32_t>(self+0x448);
    uint32_t target=0;
    if (mode == 0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(sceneMatrix));
        return;
    }
    if (mode == 1) {
        const uint32_t scene=load<uint32_t>(sceneSlot);
        target=Game_GetTableWord174(gptr<void>(scene),
            static_cast<int32_t>(load<uint32_t>(scene+0x544)));
    } else if (mode == 3) {
        const uint32_t scene=load<uint32_t>(sceneSlot);
        target=load<uint32_t>(load<uint32_t>(scene+0x514)+0x28);
    } else {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(camera+0x20));
        return;
    }
    if (target == 0 || load<uint32_t>(target+0x364) == 0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(camera+0x20));
        return;
    }
    constexpr uint32_t matrix=inverseMatrix;
    const __m128i a=::ga2::load128(camera+0x60), b=::ga2::load128(camera+0x70);
    const __m128i c=::ga2::load128(camera+0x80), d=::ga2::load128(camera+0x90);
    ::ga2::setGpr128(8,a); ::ga2::setGpr128(9,b);
    ::ga2::setGpr128(10,c); ::ga2::setGpr128(11,d);
    ::ga2::store128(matrix,a); ::ga2::store128(matrix+0x10,b);
    ::ga2::store128(matrix+0x20,c); ::ga2::store128(matrix+0x30,d);
    uint32_t obj=load<uint32_t>(target+0x624);
    uint32_t table=load<uint32_t>(obj);
    for (uint32_t offset=0x30; offset<=0x38; offset+=4) {
        const uint32_t entry=table+0x78;
        const int16_t adjustment=load<int16_t>(entry);
        const uint32_t result=static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>,gptr<void>)>(
            load<uint32_t>(entry+4),gptr<void>(obj+static_cast<uint32_t>(static_cast<int32_t>(adjustment))),gptr<void>(obj)));
        // The next link and its vtable are read before this coordinate is stored.
        const uint32_t nextObj=offset!=0x38 ? load<uint32_t>(target+0x624) : 0;
        const uint32_t coordinate=load<uint32_t>(result+offset);
        const uint32_t nextTable=offset!=0x38 ? load<uint32_t>(nextObj) : 0;
        store<uint32_t>(matrix+offset,coordinate);
        obj=nextObj; table=nextTable;
    }
    w381_matrix::invertMatrix(matrix);
    Game_SetScreamBankMatrixSource_C01872(gptr<void>(matrix));
    (void)dt;
}

// Zettai 0x161d20-0x161e88: monitor the selected record and its timer.
static void updateSelectedRecord(uint32_t self, float dt)
{
    const uint32_t scene=load<uint32_t>(sceneSlot);
    const uint32_t current=Game_GetWord20IfWord24(gptr<void>(load<uint32_t>(scene+0x514)));
    const uint32_t previous=load<uint32_t>(self+0x664);
    if (previous != current) {
        store<uint32_t>(self+0x668,0);
        store<uint32_t>(self+0x664,current);
        if (current != 0) {
            const uint32_t index=load<uint32_t>(current+0x620);
            if (index != 0xffffffffu) store<uint32_t>(self+0x670+index*4,0xffffffffu);
        }
        return;
    }
    if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu) == 0)
        store<float>(self+0x668,load<float>(self+0x668)+dt);
    if (!(load<float>(self+0x66c) <= load<float>(self+0x668))) return;
    if (previous == 0 || load<uint32_t>(previous+0x364) == 0) return;
    const float factor=::ga2::floatFromBits(0x3f199999u);
    bool eligible=true;
    if (load<uint32_t>(previous+0x1d4) != 0 &&
        !(static_cast<float>(load<int32_t>(previous+0x1cc))*factor <=
          static_cast<float>(load<int32_t>(previous+0x1d0)))) eligible=false;
    if (eligible && load<uint32_t>(previous+0x1e0) != 0 &&
        !(static_cast<float>(load<int32_t>(previous+0x1d8))*factor <=
          static_cast<float>(load<int32_t>(previous+0x1dc)))) eligible=false;
    if (eligible && Game_GetWord448(gptr<void>(load<uint32_t>(sceneSlot))) != 0 &&
        Game_GetWord448(gptr<void>(load<uint32_t>(sceneSlot))) == 3)
        C06849(gptr<void>(previous));
    const int32_t random=static_cast<int32_t>(Common_RandomNext31());
    store<uint32_t>(self+0x668,0);
    const float scaled=static_cast<float>(random)*5.0f;
    store<float>(self+0x66c,::ga2::fdivS(scaled,::ga2::floatFromBits(0x4effffffu))+5.0f);
}

// Zettai 0x161e88-0x161f10, including the game's read-only jump table.
static void updateFade(uint32_t self, float dt)
{
    Game_UpdateEventSlots_C01813(gptr<void>(load<uint32_t>(eventSlot)),dt);
    const uint32_t mode=Game_GetWord448(gptr<void>(load<uint32_t>(sceneSlot)));
    if (mode >= 6) return;
    switch (load<uint32_t>(fadeTable+mode*4)) {
    case 0x161ec8+codeDelta:
        store<float>(self+0x5f4,1.0f);
        break;
    case 0x161ed8+codeDelta:
        store<uint32_t>(self+0x5f4,0);
        break;
    case 0x161ee0+codeDelta:
        if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu) == 0) {
            const float value=load<float>(self+0x5f4)-dt;
            store<float>(self+0x5f4,value);
            if (value < 0.0f) store<uint32_t>(self+0x5f4,0);
        }
        break;
    case 0x161f10+codeDelta:
        break;
    }
}

// Zettai 0x161f10-0x161fb0, following the scene-mode dispatch.
static void dispatchEvent(uint32_t self)
{
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if (framework == 0) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const gptr<void> objects=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t index=Game_GetIndexIfWord71C(gptr<void>(load<uint32_t>(sceneSlot)),8);
    if (Common_DispatchKeyToObjects_C00361(objects,index) != 0 &&
        Game_TestWord700Bit2(gptr<void>(self)) != 0 &&
        Game_GetBit0OfWord6C(gptr<void>(load<uint32_t>(self+0x538))) == 0 &&
        Game_TestWord700Mask(gptr<void>(self),2) == 0) {
        (void)Game_SetFlag2AndRunHandlers_C01713(gptr<void>(self));
        Game_StartSlotAndNotify_C01517(gptr<void>(load<uint32_t>(self+0x538)),1);
    }
}

// Zettai 0x161fb0-0x161fd0, after the scene and event updates.
static void advanceTimer(uint32_t self, float dt)
{
    if (load<uint32_t>(self + 0x600) == 0 && load<uint32_t>(self + 0x5f8) != 0)
        store<float>(self + 0x604, load<float>(self + 0x604) + dt);
}
// Zettai and Mugen-2 use the smaller frame and update the selected record separately.
static void familyABody(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17); w114::save(frame,0x20,18);
    w114::save(frame,0x28,19); w114::save(frame,0x30,20); w114::save(frame,0x38,21);
    w114::save(frame,0x40,22); w114::save(frame,0x48,31);
    store<uint32_t>(frame.addr()+0x50,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    ::ga2::g_env.ctx->f[20]=dt;
    updateState(self.addr,dt);
    updateControl(self.addr,dt,frame.addr());
    const uint32_t camera=updateCamera(self.addr,dt);
    publishMatrix(self.addr,camera,dt);
    updateSelectedRecord(self.addr,dt);
    updateFade(self.addr,dt);
    dispatchEvent(self.addr);
    advanceTimer(self.addr,dt);
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0x50));
}
} // namespace w381_update
#else
// Mugen-1 and both Eigou discs update groups before processing the camera.
namespace w381_update_later {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t currentOffset=0x4f0, stateOffset=0x4fc, colorOffset=0x504;
constexpr uint32_t slotOffset=0x5c4, frameworkSlot=0x2fe2e4, namesTable=0x30b6b8;
constexpr uint32_t clearWord=0x2f75f8;
constexpr uint32_t managerSlot=0x2e0bc0, sceneSlot=0x2f7070, eventSlot=0x2f7074;
constexpr uint32_t projectionA=0x2f9720, projectionB=0x2f96e0;
constexpr uint32_t defaultMatrix=0x2f7080, inverseMatrix=0x2f70c0;
constexpr uint32_t objectFlag=0x3ec, objectLink=0x764, nextKey=0x5fc;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t currentOffset=0x450, stateOffset=0x45c, colorOffset=0x464;
constexpr uint32_t slotOffset=0x524, frameworkSlot=0x2f01e4, namesTable=0x2fd0e0;
constexpr uint32_t clearWord=0x2e9548;
constexpr uint32_t managerSlot=0x2d2b40, sceneSlot=0x2e8fbc, eventSlot=0x2e8fc0;
constexpr uint32_t projectionA=0x2eb620, projectionB=0x2eb5e0;
constexpr uint32_t defaultMatrix=0x2e8fd0, inverseMatrix=0x2e9010;
constexpr uint32_t objectFlag=0x3bc, objectLink=0x684, nextKey=0x554;
#else
constexpr uint32_t currentOffset=0x450, stateOffset=0x45c, colorOffset=0x464;
constexpr uint32_t slotOffset=0x524, frameworkSlot=0x2f12a4, namesTable=0x2fe510;
constexpr uint32_t clearWord=0x2ea5f8;
constexpr uint32_t managerSlot=0x2d3bc0, sceneSlot=0x2ea06c, eventSlot=0x2ea070;
constexpr uint32_t projectionA=0x2ec6e0, projectionB=0x2ec6a0;
constexpr uint32_t defaultMatrix=0x2ea080, inverseMatrix=0x2ea0c0;
constexpr uint32_t objectFlag=0x3bc, objectLink=0x684, nextKey=0x554;
#endif

static void callSlot(uint32_t object,uint32_t slot,float dt)
{
    if (object == 0) return;
    const uint32_t entry=load<uint32_t>(object)+slot;
    const int32_t adjustment=load<int16_t>(entry);
    ::ga2::call<void(gptr<void>,gptr<void>,float)>(load<uint32_t>(entry+4),
        gptr<void>(object+static_cast<uint32_t>(adjustment)),gptr<void>(object),dt);
}

// Mugen-1 0x16b3d4-0x16b5cc, Eigou-1 0x16e0f4-0x16e2f4,
// Eigou-2 0x16bef4-0x16c0ec.
static void updateInitial(uint32_t self,float dt)
{
    const uint32_t color=load<uint32_t>(self+colorOffset);
    switch(color) {
    case 0xff00ffffu: store<uint32_t>(self+colorOffset,0xffff00ffu); break;
    case 0xffff00ffu: store<uint32_t>(self+colorOffset,0xffffff00u); break;
    case 0xffffff00u: store<uint32_t>(self+colorOffset,0xffffffffu); break;
    case 0xffffffffu: store<uint32_t>(self+colorOffset,0xff00ffffu); break;
    }
    store<uint32_t>(clearWord,0);
#if GA2_DISC_IS(EIGOU_1)
    Game_BuildSlotIndexLists7D8(gptr<void>(self));
    Game_BuildSlotIndexLists904(gptr<void>(self));
#else
    Game_BuildSlotIndexLists714(gptr<void>(self));
    Game_BuildSlotIndexLists804(gptr<void>(self));
#endif
    const int32_t state=load<int32_t>(self+stateOffset);
    if (state==0) {
        const uint32_t current=load<uint32_t>(self+currentOffset);
        const uint32_t desired=load<uint32_t>(self+currentOffset+4);
        if (current!=desired) {
            store<uint32_t>(self+currentOffset+8,current);
            uint32_t framework=load<uint32_t>(frameworkSlot);
            store<uint32_t>(self+currentOffset,desired);
            if (framework==0) {
                framework=C00059(0xc8).addr;
                CFramework_Init_C00296(gptr<void>(framework));
                store<uint32_t>(frameworkSlot,framework);
            }
            const uint32_t index=load<uint32_t>(self+currentOffset);
            (void)Common_ExchangeWord20AndSetAxlWord(gptr<void>(framework),
                load<uint32_t>(namesTable+4*index));
        }
        const uint32_t index=load<uint32_t>(self+currentOffset);
        callSlot(load<uint32_t>(self+slotOffset+4*index),0x18,dt);
        store<uint32_t>(self+stateOffset,1);
    }
    if (state==0 || state==1) {
        const uint32_t index=load<uint32_t>(self+currentOffset);
        callSlot(load<uint32_t>(self+slotOffset+4*index),0x20,dt);
        if (load<uint32_t>(self+currentOffset)!=load<uint32_t>(self+currentOffset+4))
            store<uint32_t>(self+stateOffset,2);
    } else if (state==2) {
        const uint32_t index=load<uint32_t>(self+currentOffset);
        callSlot(load<uint32_t>(self+slotOffset+4*index),0x28,dt);
        store<uint32_t>(self+stateOffset,0);
    }
}
// Mugen-1 0x16b95c, Eigou-1 0x16e488, Eigou-2 0x16c47c.
static uint32_t updateCamera(uint32_t self,float dt)
{
    const uint32_t manager=load<uint32_t>(managerSlot);
    Common_EndChildren_C00462(gptr<void>(load<uint32_t>(manager+0xc)),
        load<int32_t>(self+currentOffset),dt);
    sceVu0MulMatrix(gptr<float>(self+currentOffset+0x80),gptr<float>(projectionA),
                    gptr<float>(projectionB));
    const uint32_t list=load<uint32_t>(load<uint32_t>(managerSlot)+0xc);
    const uint32_t scene=load<uint32_t>(sceneSlot);
    const uint32_t camera=load<uint32_t>(list+4*load<uint32_t>(scene+currentOffset));
    const uint32_t dimensions=Common_AddressOfA0(gptr<void>(camera)).addr;
    const float x=::ga2::fdivS(640.0f,load<float>(camera+0xc0));
    const float y=::ga2::fdivS(480.0f,load<float>(camera+0xc4));
    Common_BuildSixRowsMulTransposed(gptr<float>(self+currentOffset+0x20),
        gptr<const float>(projectionB),x,y,load<float>(camera+0xbc),
        load<float>(dimensions+0xc),load<float>(dimensions+0x10));
    return camera;
}

// Mugen-1 0x16ba04, Eigou-1 0x16e52c, Eigou-2 0x16c524.
static void publishMatrix(uint32_t self,uint32_t camera)
{
    if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu)!=0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(defaultMatrix));
        return;
    }
    const int32_t mode=load<int32_t>(self+currentOffset);
    uint32_t target=0;
    if (mode==0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(defaultMatrix));
        return;
    }
    if (mode==1) {
        const uint32_t scene=load<uint32_t>(sceneSlot);
#if GA2_DISC_IS(EIGOU_1)
        target=Game_GetTableWord174(gptr<void>(scene),load<int32_t>(scene+nextKey));
#else
        target=Game_GetTableWord178(gptr<void>(scene),load<int32_t>(scene+nextKey));
#endif
    } else if (mode==3) {
        if (Game_GetWord_C02734(gptr<void>(camera))!=0) {
            Game_SetScreamBankMatrixSource_C01872(gptr<void>(camera+0x20));
            return;
        }
        const uint32_t scene=load<uint32_t>(sceneSlot);
        target=load<uint32_t>(load<uint32_t>(scene+slotOffset)+0x28);
    } else {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(camera+0x20));
        return;
    }
    if (target==0 || load<uint32_t>(target+objectFlag)==0) {
        Game_SetScreamBankMatrixSource_C01872(gptr<void>(camera+0x20));
        return;
    }
    const __m128i a=::ga2::load128(camera+0x60),b=::ga2::load128(camera+0x70);
    const __m128i c=::ga2::load128(camera+0x80),d=::ga2::load128(camera+0x90);
    ::ga2::setGpr128(8,a); ::ga2::setGpr128(9,b);
    ::ga2::setGpr128(10,c); ::ga2::setGpr128(11,d);
    ::ga2::store128(inverseMatrix,a); ::ga2::store128(inverseMatrix+0x10,b);
    ::ga2::store128(inverseMatrix+0x20,c); ::ga2::store128(inverseMatrix+0x30,d);
    uint32_t object=load<uint32_t>(target+objectLink);
    uint32_t table=load<uint32_t>(object);
    for (uint32_t off=0x30;off<=0x38;off+=4) {
        const uint32_t entry=table+0x78;
        const int32_t adjust=load<int16_t>(entry);
        const uint32_t value=static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>,gptr<void>)>(
            load<uint32_t>(entry+4),gptr<void>(object+static_cast<uint32_t>(adjust)),gptr<void>(object)));
        // Preserve the original reload order even if the destination aliases a link.
        const uint32_t nextObject=off!=0x38 ? load<uint32_t>(target+objectLink) : 0;
        const uint32_t coordinate=load<uint32_t>(value+off);
        const uint32_t nextTable=off!=0x38 ? load<uint32_t>(nextObject) : 0;
        store<uint32_t>(inverseMatrix+off,coordinate);
        object=nextObject; table=nextTable;
    }
    w381_matrix::invertMatrix(inverseMatrix);
    Game_SetScreamBankMatrixSource_C01872(gptr<void>(inverseMatrix));
}

// Mugen-1 0x16b8c8, Eigou-1 0x16e3f0, Eigou-2 0x16c3e8.
static void updateControl(uint32_t self,float dt,uint32_t frame)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t control=0xbb0, program=0xc68, temporary=0;
#else
    constexpr uint32_t control=0xaa4, program=0xafc, temporary=0x20;
#endif
    if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu)==0 &&
        load<uint32_t>(self+control)==0) {
        const int32_t next=Game_ScanSlotsSetState1659(gptr<void>(self));
        store<uint32_t>(frame+temporary,static_cast<uint32_t>(next));
        if (next!=0 && load<uint32_t>(self+control)!=2)
            store<uint32_t>(self+control,static_cast<uint32_t>(next));
        const uint32_t value=load<uint32_t>(self+control);
        if (value==1 || value==2) store<uint32_t>(self+0x164,value);
    }
    const int32_t object=load<int32_t>(self+program);
    if (Game_RunOpcodeStreamNonZero_C02832(static_cast<uint64_t>(static_cast<int64_t>(object)),dt)!=0)
        store<uint32_t>(self+0x170,6);
}

// Mugen-1 0x16bbc8, Eigou-1 0x16e6f0, Eigou-2 0x16c6e8.
static void updateFadeAndEvents(uint32_t self,float dt)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t table=0x2fd100, fade=0x6a4, one=0x16bc08, zero=0x16bc18, step=0x16bc20;
    constexpr uint32_t blocked=0xa8c, active=0xa84, timer1=0xa90, timer2=0xa98, child=0x548;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t table=0x30b6e0, fade=0x768, one=0x16e730, zero=0x16e740, step=0x16e748;
    constexpr uint32_t blocked=0xb98, active=0xb90, timer1=0xb9c, timer2=0xba4, child=0x5e8;
#else
    constexpr uint32_t table=0x2fe530, fade=0x6a4, one=0x16c728, zero=0x16c738, step=0x16c740;
    constexpr uint32_t blocked=0xa8c, active=0xa84, timer1=0xa90, timer2=0xa98, child=0x548;
#endif
    Game_UpdateEventSlots_C01813(gptr<void>(load<uint32_t>(eventSlot)),dt);
    const uint32_t mode=load<uint32_t>(load<uint32_t>(sceneSlot)+currentOffset);
    if (mode<6) {
        const uint32_t target=load<uint32_t>(table+4*mode);
        if (target==one) store<float>(self+fade,1.f);
        else if (target==zero) store<uint32_t>(self+fade,0);
        else if (target==step && Game_TestWord700Mask(gptr<void>(self),0xffffffffu)==0) {
            const float value=load<float>(self+fade)-dt;
            store<float>(self+fade,value);
            if (value<0.f) store<uint32_t>(self+fade,0);
        }
    }
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if (framework==0) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const gptr<void> objects=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t key=Game_GetIndexIfWord71C(gptr<void>(load<uint32_t>(sceneSlot)),8);
    if (Common_DispatchKeyToObjects_C00361(objects,key)!=0 &&
        Game_TestWord700Bit2(gptr<void>(self))!=0 &&
        Game_GetBit0OfWord6C(gptr<void>(load<uint32_t>(self+child)))==0 &&
        Game_TestWord700Mask(gptr<void>(self),2)==0) {
        (void)Game_SetFlag2AndRunHandlers_C01713(gptr<void>(self));
        Game_StartSlotAndNotify_C01517(gptr<void>(load<uint32_t>(self+child)),1);
    }
    if (load<uint32_t>(self+blocked)==0 && load<uint32_t>(self+active)!=0) {
        const float a=load<float>(self+timer1), b=load<float>(self+timer2);
        store<float>(self+timer1,a+dt);
        store<float>(self+timer2,b+dt);
    }
}

#if GA2_FAMILY_IS(B)
// Mugen-1 0x16b5d0-0x16b6f4 and Eigou-2 0x16c0f0-0x16c214.
// Returns nonzero only when the completed record group has reached its timer.
static uint32_t collectGroup(uint32_t self,float dt)
{
    uint32_t end=load<uint32_t>(self+0xaf4);
    const uint32_t begin=load<uint32_t>(self+0xaf0);
    if ((static_cast<int32_t>(end-begin)>>2)==0) return 0;
    if (load<float>(self+0xa70)==0.0f) {
        store<uint32_t>(self+0xa7c,0);
        for (uint32_t cursor=begin;cursor!=end;cursor+=4) {
            const int32_t key=load<int32_t>(cursor);
            const uint32_t object=Game_GetTableWord178(gptr<void>(self),key);
            if (object==0 || load<uint32_t>(object+0x3bc)==0) {
                const uint32_t filled=load<uint32_t>(self+0xa7c);
                const uint32_t group=load<uint32_t>(self+0xa74);
                store<uint32_t>(self+0x904+group*120u+filled*40u,
                                load<uint32_t>(object+0x168));
                const uint32_t next=load<uint32_t>(self+0xa7c)+1u;
                store<uint32_t>(self+0xa7c,next);
                const uint32_t index=load<uint32_t>(self+0xa74);
                if (static_cast<int32_t>(next)>=load<int32_t>(self+0x8f8+index*4u)) break;
            }
            end=load<uint32_t>(self+0xaf4);
        }
    }
    const uint32_t index=load<uint32_t>(self+0xa74);
    if (load<int32_t>(self+0xa7c)<load<int32_t>(self+0x8f8+index*4u)) return 0;
    if (Game_TestWord700Mask(gptr<void>(self),0xffffffffu)==0)
        store<float>(self+0xa70,load<float>(self+0xa70)+dt);
    return load<float>(self+0xa6c)<load<float>(self+0xa70) ? 1u : 0u;
}
#endif
#if GA2_FAMILY_IS(B)
// Mugen-1 0x16b6f8-0x16b8c4; Eigou-2 0x16c218-0x16c3e4.
static void applyGroup(uint32_t self,uint32_t frame)
{
    uint32_t index=load<uint32_t>(self+0xa74);
    if (load<uint32_t>(self+0x8f8+4*index)!=0) {
        uint32_t n=0;
        do {
            index=load<uint32_t>(self+0xa74);
            uint32_t row=self+0x904+index*120u+n*40u;
            const uint32_t object=Game_GetTableWord178(gptr<void>(self),load<int32_t>(row));
            index=load<uint32_t>(self+0xa74);
            row=self+0x904+index*120u+n*40u;
            for (uint32_t k=0;k<3;++k)
                store<uint32_t>(frame+0x10+4*k,load<uint32_t>(row+4+4*k));
            store<uint32_t>(frame+0x1c,0x3f800000);
            store<uint64_t>(frame,load<uint64_t>(frame+0x10));
            store<uint64_t>(frame+8,load<uint64_t>(frame+0x18));
            (void)Game_InitLargeObjectAxis_C07295(gptr<void>(object),gptr<void>(frame),load<float>(row+0x10));
            (void)Game_CreateFixedModelTask_C02498(gptr<void>(object));
            index=load<uint32_t>(self+0xa74);
            row=self+0x904+index*120u+n*40u;
            const uint32_t link=load<uint32_t>(row+0x14);
            if (link==1) {
                Game_ResetSceneStateWithVector_C07300(gptr<void>(object),load<uint32_t>(row+0x14),
                    load<float>(row+0x1c),load<float>(row+0x20),load<float>(row+0x24));
            } else if (link!=0 && load<uint32_t>(row+0x18)!=0) {
                Game_SetSelectionLink_C07299(gptr<void>(object),load<int32_t>(row+0x14),
                                               load<int32_t>(row+0x18));
            }
            ++n;
            index=load<uint32_t>(self+0xa74);
        } while(n!=load<uint32_t>(self+0x8f8+4*index));
    }
    Game_ClaimPostEffectSceneRecord_C01722(gptr<void>(self),load<int32_t>(self+0xa80),0x27);
    store<uint32_t>(self+0xa78,load<uint32_t>(self+0xa74));
    const uint32_t random=Rng_NextGlobal();
    const uint32_t old=load<uint32_t>(self+0xa74);
    const uint32_t divisor=load<uint32_t>(self+0x8f4);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t break1=0x16b894,branch1=0x16b890,break2=0x16b8b0,branch2=0x16b8ac;
#else
    constexpr uint32_t break1=0x16c3b4,branch1=0x16c3b0,break2=0x16c3d0,branch2=0x16c3cc;
#endif
    if (divisor==0) trap::breakAt(break1,branch1);
    const uint32_t sum=old+random;
    const uint32_t remainder=divisor==0 ? sum : sum%divisor;
    const uint32_t previous=load<uint32_t>(self+0xa78);
    store<uint32_t>(self+0xa74,remainder);
    if (previous==remainder) {
        const uint32_t numerator=previous+1u;
        if (divisor==0) trap::breakAt(break2,branch2);
        const int32_t num=static_cast<int32_t>(numerator),den=static_cast<int32_t>(divisor);
        const int32_t quotient=trap::divLo(num,den);
        const uint32_t rest=numerator-static_cast<uint32_t>(quotient)*divisor;
        store<uint32_t>(self+0xa74,rest);
    }
    store<uint32_t>(self+0xa7c,0);
    store<uint32_t>(self+0xa70,0);
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// Eigou-1 0x16e2f8-0x16e3f0: process each enabled group.
static void updateGroups(uint32_t self,float dt)
{
    const uint32_t index=load<uint32_t>(self+0x654);
    const uint32_t descriptor=self+0x65c+index*44u;
    if (load<uint32_t>(descriptor+0x24) != 0) {
        for (uint32_t i=0;i<6;++i)
            C01683(dt,gptr<void>(self),gptr<void>(self+0xa30+i*0x30),
                   gptr<void>(self+0xc08+i*0x10),0x27);
    }
    if (load<uint32_t>(descriptor+0x28) != 0)
        C01683(dt,gptr<void>(self),gptr<void>(self+0xb50),gptr<void>(self+0xbf8),0x28);
    if (Game_FindRecordByWord170(gptr<void>(load<uint32_t>(0x2f7070)),0x3d) != 0)
        Game_StepGroupEffect_C01684(dt,gptr<void>(self));
}
#endif
// Eigou-1 saves f20 at +0x50. Mugen-1 and Eigou-2 save it at +0x80.
static void laterBody(gptr<void> self,float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x60);
    for (unsigned i=0;i<7;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x48,31);
    constexpr uint32_t savedFloat=0x50;
#else
    ::ga2::GuestFrame frame(0x90);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x30+8*i,16+i);
    w114::save(frame,0x70,30); w114::save(frame,0x78,31);
    constexpr uint32_t savedFloat=0x80;
#endif
    store<uint32_t>(frame.addr()+savedFloat,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    ::ga2::g_env.ctx->f[20]=dt;
    updateInitial(self.addr,dt);
#if GA2_DISC_IS(EIGOU_1)
    updateGroups(self.addr,dt);
#else
    if (collectGroup(self.addr,dt)!=0) applyGroup(self.addr,frame.addr());
#endif
    updateControl(self.addr,dt,frame.addr());
    const uint32_t camera=updateCamera(self.addr,dt);
    publishMatrix(self.addr,camera);
    updateFadeAndEvents(self.addr,dt);
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+savedFloat));
}
} // namespace w381_update_later
#endif
// orig zettai 0x161890, mugen-1 0x16b398, mugen-2 0x163330, eigou-1 0x16e0c0, eigou-2 0x16beb8; cluster C01646
// Update scene state, camera, event slots, and the selected records.
void C01646(::ga2::gptr<void> self,float dt)
{
#if GA2_FAMILY_IS(A)
    w381_update::familyABody(self,dt);
#else
    w381_update_later::laterBody(self,dt);
#endif
}
GA2_END_DISC_NS
