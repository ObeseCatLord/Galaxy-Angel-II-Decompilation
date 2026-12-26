#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
#include <optional>
#include "ga2/fpu.h"
#include "w_t104_singletons.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
gptr<void> getObject717(uint32_t index)
{
    constexpr uint32_t tables[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t events[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
    constexpr uint32_t bytes=0x138u;
    uint32_t table=load<uint32_t>(tables[GA2_DISC]);
    if(!table) {
        table=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(tables[GA2_DISC],table);
    }
    uint32_t manager=load<uint32_t>(events[GA2_DISC]);
    if(!manager) {
        manager=C00059(bytes).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(manager));
        store<uint32_t>(events[GA2_DISC],manager);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(manager),index);
    return gptr<void>(HandleTable_GetValue(gptr<void>(table),handle));
}
}

// orig eigou-1 0x20b7a8; cluster C03748
// Dispatch event commands. Mode 2 has its own table and tail transfers without a live caller frame.
uint64_t C03748(gptr<void> caller, uint64_t mode, uint64_t opcode, int64_t count,
                gptr<int32_t> args, gptr<int32_t> output, gptr<void> event)
{
    std::optional<::ga2::GuestFrame> frame(std::in_place,0x70u);
    for(unsigned i=0;i<8;++i) w114::save(*frame,0x10u+8u*i,16u+i);
    w114::save(*frame,0x50u,30u);
    w114::save(*frame,0x58u,31u);
    store<float>(frame->addr()+0x60u,::ga2::g_env.ctx->f[20]);
    store<uint32_t>(frame->addr(),static_cast<uint32_t>(opcode));
    if(mode==2u && load<uint32_t>(event.addr+0x44u) &&
       (static_cast<uint32_t>(opcode)-0x13u<2u || opcode==0x56u)) {
        store<uint32_t>(frame->addr()+4u,load<uint32_t>(args.addr));
        if(static_cast<uint32_t>(opcode)==0x56u)
            store<uint32_t>(frame->addr()+4u,load<uint32_t>(args.addr+4u));
        const auto table=t104::handleTable();
        const auto h=Game_GetTableWord4OrDefault(t104::interfaceMgr(),0);
        const auto target=gptr<void>(HandleTable_GetValue(table,h));
        Game_SetWordAC(target,load<uint32_t>(frame->addr()+4u));
        store<uint32_t>(event.addr+0x44u,0u);
    }
    opcode=load<uint32_t>(frame->addr());
    if(mode==2u) {
        switch(opcode) {
        case 0x27: case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c: case 0x2e:
            return 5;
        case 0x73: case 0x6f: case 0x70: case 0x41: case 0x10: case 0x36: case 0x54: case 0x19: {
            if(opcode!=0x19 && opcode!=0x70) {
                const uint64_t user=load<int32_t>(event.addr+0x40u)>0?3u:2u;
                const int32_t key=load<int32_t>(args.addr);
                Game_RequestAdvEventResource_C03374(getObject717(0),key,user);
                if(opcode==0x41 || opcode==0x73) return 0;
            }
            int32_t first=opcode==0x10?2:(opcode==0x19 || opcode==0x70)?0:5;
            const int32_t stride=(opcode==0x54 || opcode==0x6f)?3:2;
            const int32_t step=(opcode==0x6f || opcode==0x70)?1:2;
            for(int32_t i=0;i<5 && first+1<count;i+=step,first+=stride) {
                const uint32_t p=args.addr+4u*static_cast<uint32_t>(first);
                C03750(event,i,load<int32_t>(p),load<uint32_t>(p+4u));
            }
            return 0;
        }
        case 0x71: case 0x72: case 0x1a: case 0x1b: case 0x1c:
            C03750(event,opcode==0x71?0:opcode==0x1b?1:opcode==0x1a?2:opcode==0x1c?3:4,
                   load<int32_t>(args.addr),load<uint32_t>(args.addr+4u));
            return 0;
        case 0x1d: {
            const auto target=getObject717(1);
            const int32_t key=load<int32_t>(args.addr);
            if(key>=0) Game_ClearPairById(target,key&0xffff);
            return 0;
        }
        case 0x1e:
            Game_ResetEntryPairs(getObject717(1));
            return 0;
        case 0x3c:
            if(count>=2) {
                const uint64_t user=load<int32_t>(event.addr+0x40u)>0?3u:2u;
                const int64_t arg=load<int32_t>(args.addr+4u);
                const int64_t key=load<int32_t>(args.addr);
                Game_RequestThumbnail_C04138(getObject717(3),key,arg,user);
            }
            return 0;
        default: break;
        }
        frame.reset();
        switch(opcode) {
        case 0x00:
            return C03751(event);
        case 0x01: case 0x02:
            return C03752(event);
        case 0x13: case 0x14: case 0x56:
            return Game_StoreEventParams(event, static_cast<uint32_t>(caller.addr), static_cast<uint32_t>(mode), static_cast<int32_t>(opcode), static_cast<int32_t>(count), gptr<uint32_t>(args.addr));
        case 0x2f:
            return Game_NextRandomInRange_C03772(event, caller.addr, mode, count, args, output);
        case 0x30:
            return C03773(event.addr, caller.addr, mode, count, args, output);
        case 0x49:
            return C03827(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr), gptr<uint32_t>(output.addr));
        case 0x4b:
            return Game_EventModeSetParameters_C03829(event, caller.addr, mode, count, gptr<void>(args.addr));
        case 0x52:
            return Game_CopyWordIfFlagClear_C03836(event, caller.addr, mode, count, args.addr, gptr<void>(output.addr));
        case 0x6b:
            return Game_SetRandomSlotInRange(event.addr, caller.addr, mode, count, gptr<const int32_t>(args.addr), output);
        default: return 0;
        }
    }
    uint64_t result=0;
    switch(opcode) {
        case 0x00:
            result = C03753(event, caller, mode, static_cast<int32_t>(count), gptr<const uint32_t>(args.addr)); break;
        case 0x01:
            result = C03754(event, caller, mode, static_cast<int32_t>(0u), static_cast<int32_t>(count), gptr<const int32_t>(args.addr), output); break;
        case 0x02:
            result = C03754(event, caller, mode, static_cast<int32_t>(0x1u), static_cast<int32_t>(count), gptr<const int32_t>(args.addr), output); break;
        case 0x10: case 0x36: case 0x54: case 0x6f:
            result = C03755(event, caller.addr, mode, opcode, count, gptr<const uint32_t>(args.addr)); break;
        case 0x11:
            result = C03761(event, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x12:
            result = Game_StopBgmTimed_C03784(event.addr, caller.addr, mode, count, args); break;
        case 0x13: case 0x14: case 0x56:
            result = Game_StoreEventParams(event, static_cast<uint32_t>(caller.addr), static_cast<uint32_t>(mode), static_cast<int32_t>(opcode), static_cast<int32_t>(count), gptr<uint32_t>(args.addr)); break;
        case 0x15:
            result = ShortC3_C03812(event, caller.addr, mode, static_cast<int32_t>(count)); break;
        case 0x16:
            result = C03800(); break;
        case 0x18:
            result = C03763(event, caller.addr, static_cast<int64_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x19: case 0x1a: case 0x1b: case 0x1c: case 0x70: case 0x71: case 0x72:
            result = C03766(event, caller.addr, mode, static_cast<int64_t>(opcode), count, gptr<const uint32_t>(args.addr)); break;
        case 0x1d:
            result = Game_RetireEventPanel_C03767(event, caller.addr, mode, count, gptr<void>(args.addr), output.addr, event.addr); break;
        case 0x1e:
            result = C03768(event, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x1f:
            result = Game_RaHandleNodeNotBusy_C03793(event); break;
        case 0x20:
            result = C03794(event, caller.addr, mode, count, args); break;
        case 0x21:
            result = Game_InitBlendRecord_C03795(event, caller.addr, mode, count, args); break;
        case 0x22:
            result = Game_StepTimedState_C03796(event, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x23:
            result = ShortB3_C03797(event); break;
        case 0x24:
            result = C03798(event, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x25: case 0x26:
            result = Game_EventCgFade_C03799(event, caller.addr, mode, count, gptr<void>(args.addr), output.addr, static_cast<int64_t>((opcode==0x25u))); break;
        case 0x27:
            result = Game_EnsureGalaxyScene_C03811(); break;
        case 0x28:
            result = Game_C03801(static_cast<uint32_t>(event.addr), static_cast<uint32_t>(caller.addr), static_cast<uint32_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x29:
            result = Game_SetRmbInfoWinMgrBit2_C03802(); break;
        case 0x2a:
            result = Game_SelectSceneMaterial_C03771(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x2b:
            result = C03770(event, caller.addr, static_cast<uint32_t>(mode), static_cast<uint32_t>(count), gptr<const uint32_t>(args.addr)); break;
        case 0x2c:
            result = C03808(event, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x2d:
            result = C03777(event.addr, caller.addr, mode); break;
        case 0x2e:
            result = Game_StartOrQueryInterfaceObject_C03813(event.addr, caller.addr, static_cast<int64_t>(mode)); break;
        case 0x2f:
            result = Game_NextRandomInRange_C03772(event, caller.addr, mode, count, args, output); break;
        case 0x30:
            result = C03773(event.addr, caller.addr, mode, count, args, output); break;
        case 0x31:
            result = Game_EventModeCreateSlotEffectCommand_C03814(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x32:
            result = Game_EventModeCreateSlotEffectCommand_C03815(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x33:
            result = Game_ReleaseEventModeSlot_C03816(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x34:
            result = Game_ReleaseEventModeSlots_C03817(); break;
        case 0x35:
            result = C03776(event, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x37:
            result = Game_SelectMaterialByMode_C03823(event.addr, caller.addr, mode, count); break;
        case 0x38:
            result = Game_PlaySoundOrSetEvent_C03786(event, caller.addr, static_cast<int64_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x39:
            result = Game_StartSoundOrSetEvent_C03762(event, caller.addr, static_cast<int64_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x3a:
            result = Game_StopSoundChannelCommand_C03788(event.addr, caller.addr, static_cast<int64_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x3b:
            result = Game_StopSoundsCommand_C03789(event.addr, caller.addr, static_cast<int64_t>(mode)); break;
        case 0x3c:
            result = C03774(event, caller.addr, mode, count, gptr<const uint32_t>(args.addr)); break;
        case 0x3d:
            result = Game_EventModeStartCgCommand_C03819(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x3e:
            result = Game_EventModeReleaseThumbnailCommand_C03820(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x3f:
            result = Game_EventModeReleaseThumbnailsCommand_C03821(event.addr, caller.addr, mode, count); break;
        case 0x40:
            result = Game_EventModeSlotCheckCommand_C03822(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x41:
            result = C03756(event, caller.addr, mode, count, args); break;
        case 0x42:
            result = C03759(event.addr, caller.addr, mode, count, args); break;
        case 0x43:
            result = Game_EventCgPair_C03757(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x44:
            result = C03804(event, caller.addr, mode, count, gptr<const int32_t>(args.addr)); break;
        case 0x45:
            result = Game_ReleaseSceneInterface_C03805(); break;
        case 0x46:
            result = Game_ResetSceneInterface_C03806(); break;
        case 0x47:
            result = Game_EventModeCreateSlotEffectAtOriginCommand_C03818(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x48:
            result = Game_SetRmbInfoWinMgrBit8_C03803(); break;
        case 0x49:
            result = C03827(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr), gptr<uint32_t>(output.addr)); break;
        case 0x4a:
            result = Game_EventModeSetFloatPairFromInts_C03828(event.addr, caller.addr, mode, count, args); break;
        case 0x4b:
            result = Game_EventModeSetParameters_C03829(event, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x4c:
            result = C03830(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x4d:
            result = Game_EventModeSetRateCommand_C03831(event, caller.addr, mode, count, args); break;
        case 0x4e:
            result = C03760(event.addr, caller.addr, mode, static_cast<int32_t>(count), gptr<uint32_t>(args.addr)); break;
        case 0x4f:
            result = C03833(event); break;
        case 0x50:
            result = Game_DispatchSceneEvent_C03834(event); break;
        case 0x51:
            result = ShortC3_C03835(event, caller.addr, mode, static_cast<int32_t>(count)); break;
        case 0x52:
            result = Game_CopyWordIfFlagClear_C03836(event, caller.addr, mode, count, args.addr, gptr<void>(output.addr)); break;
        case 0x53:
            result = Game_FadeBgmByKind_C03785(static_cast<uint32_t>(event.addr), static_cast<uint32_t>(caller.addr), mode, count, args); break;
        case 0x55:
            result = Game_EventModeRekeyCgSlot_C03792(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x57:
            result = Game_CheckStaffRollNode_C03840(event, caller.addr, static_cast<int64_t>(mode), count, args); break;
        case 0x58:
            result = Game_AdvNodeNotLatched_C03841(event); break;
        case 0x59:
            result = Game_ReleaseMembersOfHandle2C_C03839(event, caller.addr, mode, count); break;
        case 0x5a:
            result = C03842(event, caller.addr, mode, count, args); break;
        case 0x5b:
            result = C03779(event, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x5c:
            result = C03843(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x5d:
            result = Game_C03844(event, caller.addr, mode, count); break;
        case 0x5e:
            result = Game_C03845(event.addr, caller.addr, mode, count); break;
        case 0x5f:
            result = C03846(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x60:
            result = Game_RequestSceneEvent_C03847(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x61:
            result = Game_ChangeSoundChannelCommand_C03787(event.addr, caller.addr, static_cast<int64_t>(mode), count, gptr<uint32_t>(args.addr)); break;
        case 0x62:
            result = Game_ForwardEventModeBits_C03769(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x63:
            result = C03848(event.addr, caller.addr, mode, count, args); break;
        case 0x64:
            result = Game_SetMoviePadValue_C03849(event.addr, caller.addr, mode, count, gptr<const int32_t>(args.addr)); break;
        case 0x65:
            result = C03850(event.addr, caller.addr, mode, count, args); break;
        case 0x66:
            result = C03780(event.addr, caller.addr, mode, count, args); break;
        case 0x67:
            result = Game_SetRmbInfoWinMgrWord7C_C03807(event.addr, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x68:
            result = C03851(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x69:
            result = Game_TestSceneFlag_C03824(event.addr, caller.addr, mode, count, args, gptr<uint32_t>(output.addr)); break;
        case 0x6a:
            result = C03775(event, caller.addr, mode, count, args, output); break;
        case 0x6b:
            result = Game_SetRandomSlotInRange(event.addr, caller.addr, mode, count, gptr<const int32_t>(args.addr), output); break;
        case 0x6c:
            result = ShortB3_C03832(event, caller.addr, mode, static_cast<uint32_t>(count), args); break;
        case 0x6d:
            result = Game_ReadMillisToSeconds128(event, static_cast<uint32_t>(caller.addr), static_cast<uint32_t>(mode), count, args); break;
        case 0x6e:
            result = ShortC3_C03838(event, caller.addr, mode, static_cast<int32_t>(count)); break;
        case 0x73:
            result = C03758(event, caller.addr, mode, count, args); break;
        case 0x74:
            result = Game_RequestVoiceParams_C03764(event, caller.addr, mode, count, gptr<void>(args.addr)); break;
        case 0x75:
            result = Game_EventModeMarkSlotByKey_C03791(event.addr, caller.addr, mode, opcode, count, gptr<uint32_t>(args.addr)); break;
        case 0x76:
            result = C03825(event.addr, caller.addr, mode, count, gptr<uint32_t>(args.addr)); break;
        case 0x77:
            result = C03826(event.addr, caller.addr, mode, count, gptr<const uint32_t>(args.addr), gptr<uint32_t>(output.addr)); break;
        default: break;
    }
    if(opcode!=0x6eu && load<uint32_t>(event.addr+0x130u)==1u) return 4u;
    uint32_t fw=load<uint32_t>(0x2fe2e4u);
    if(!fw) {
        fw=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(fw));
        store<uint32_t>(0x2fe2e4u,fw);
    }
    const auto input=Common_ElementAddr50(gptr<void>(fw),0);
    const uint32_t p=event.addr;
    if(load<uint32_t>(p+0x130u)==3u &&
       (Common_DispatchKeyToObjects_C00361(input,5) ||
        Common_AnyChildVfn08ByIndex_C00360(input,16) || load<float>(p+0x134u)<0.0f)) {
        const auto seconds=[](uint32_t raw) {
            const float ms=raw<=0x7fffffffu?static_cast<float>(raw):
                2.0f*static_cast<float>((raw>>1)|(raw&1u));
            return ::ga2::fdivS(ms,1000.0f);
        };
        switch(load<uint8_t>(p+0xd4u)) {
        case 0x11: {
            const int32_t index=load<int32_t>(p+0xd8u);
            const float out=seconds(load<uint32_t>(p+0xdcu));
            const float in=seconds(load<uint32_t>(p+0xe0u));
            const uint32_t level=load<uint32_t>(p+0xe4u)*16383u/200u;
            (void)Game_SwitchBgmEntry_C00696(gptr<void>(load<uint32_t>(0x2e0e70u)),index,
                level,level,load<uint32_t>(p+0xe8u)!=0u,out,in);
            uint32_t scene=load<uint32_t>(0x2fe2e8u);
            if(!scene) {
                scene=C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(0x2fe2e8u,scene);
            }
            (void)Game_SetBitInFlagArray(gptr<void>(load<uint32_t>(scene+0x1cu)+8u),index,1);
            store<uint32_t>(p+0x130u,0u);
            break;
        }
        case 0x38: {
            const int32_t clip=load<int32_t>(p+0xd8u);
            const uint32_t level=(load<uint32_t>(p+0xdcu)<<10)/100u;
            const int32_t angle=load<int32_t>(p+0xe0u);
            Game_PlaySoundOnIdleSlot_C03550(getObject717(4),clip,level,angle);
            store<uint32_t>(p+0x130u,0u);
            break;
        }
        case 0x39: {
            const int32_t channel=load<int32_t>(p+0xd8u);
            const int32_t clip=load<int32_t>(p+0xdcu);
            const uint32_t level=(load<uint32_t>(p+0xe0u)<<10)/100u;
            const int32_t angle=load<int32_t>(p+0xe4u);
            const float time=seconds(load<uint32_t>(p+0xe8u));
            ::ga2::g_env.ctx->f[20]=time;
            Game_StartSoundChannel_C03542(getObject717(4),channel,clip,level,angle,time);
            store<uint32_t>(p+0x130u,0u);
            break;
        }
        default: break;
        }
        if(!load<uint32_t>(p+0x130u)) store<float>(p+0x134u,-1.0f);
    }
    if(result==2u) {
        Game_ClearWordF0(event);
        store<uint32_t>(p+0x118u,1u);
    }
    ::ga2::g_env.ctx->f[20]=load<float>(frame->addr()+0x60u);
    return result;
}
GA2_END_DISC_NS
#endif
