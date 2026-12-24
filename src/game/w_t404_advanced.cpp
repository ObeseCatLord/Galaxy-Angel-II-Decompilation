// Selection, scrolling and indicator display of CSlgAdvanced.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t gameSlots404a[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t openSlots404a[]{0,0x2e9f84,0,0x2f8074,0x2eb034};
constexpr uint32_t sceneSlots404a[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
constexpr uint32_t mode404a=GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u;
constexpr uint32_t flag404a=GA2_DISC_IS(EIGOU_1)?0x5e0u:0x540u;
constexpr uint32_t map404a=GA2_DISC_IS(EIGOU_1)?0x5c4u:0x524u;
constexpr uint32_t callback404a=GA2_DISC_IS(EIGOU_1)?0x5d0u:0x530u;
constexpr uint32_t groupCounts404a=0x13f8, itemCounts404a=0x1678;
constexpr uint32_t group404a=0x1688, next404a=0x168c, previous404a=0x1690;
constexpr uint32_t horizontal404a=0x1694, horizontalStep404a=0x1698;
constexpr uint32_t vertical404a=0x169c, verticalStep404a=0x16a0, first404a=0x16a4;
constexpr uint32_t selecting404a=0x16a8, opening404a=0x16ac, enabled404a=0x16b0, accept404a=0x16b4;
gptr<void> ptr404a(uint32_t p) { return gptr<void>(p); }
uint32_t game404a() { return load<uint32_t>(gameSlots404a[GA2_DISC]); }
int32_t word404a(uint32_t self,uint32_t off) { return load<int32_t>(self+off); }
void set404a(uint32_t self,uint32_t off,int32_t v) { store<int32_t>(self+off,v); }
int32_t add404a(int32_t a,int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b)); }
int32_t mul404a(int32_t a,int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a)*static_cast<uint32_t>(b)); }
int32_t neg404a(int32_t a) { return static_cast<int32_t>(0u-static_cast<uint32_t>(a)); }
int32_t count404a(uint32_t self,int32_t group) { return word404a(self,itemCounts404a+4u*static_cast<uint32_t>(group)); }
void visible404a(uint32_t self,uint32_t offset,int32_t visible)
{
    (void)Cg_SetVisible(ptr404a(load<uint32_t>(self+0x48)),ptr404a(load<uint32_t>(self+offset)),visible);
}
void position404a(uint32_t self,uint32_t offset,int32_t x,int32_t y)
{
    (void)Common_SetFloatPairIfState0Or2(load<uint32_t>(self+0x48),ptr404a(load<uint32_t>(self+offset)),x,y);
}
int32_t key404a(uint32_t self,int32_t key,int32_t mode)
{
    const int32_t index=Game_GetIndexIfWord71C(ptr404a(game404a()),key);
    const auto controls=ptr404a(load<uint32_t>(self+0x4c));
    if(mode==0) return Common_DispatchKeyToObjects_C00361(controls,index);
    if(mode==1) return Common_AnyChildVfn08ByIndex_C00360(controls,index);
    return Common_AnyChildVfn20ByIndex_C00363(controls,index);
}
void hide404a(uint32_t self)
{
    for(uint32_t group=0;group<4;++group) {
        int32_t index=0;
        while(index<word404a(self,groupCounts404a+4u*group)) {
            const uint32_t row=group*0x4e0u+static_cast<uint32_t>(index)*0x20u;
            Game_SetThreeCgListsVisible(ptr404a(load<uint32_t>(self+0x78+row)),0);
            (void)Cg_SetVisible(ptr404a(load<uint32_t>(self+0x48)),ptr404a(load<uint32_t>(self+0x7c+row)),0);
            for(uint32_t i=0;i<3;++i) {
                visible404a(self,0x80+row+4*i,0);
                visible404a(self,0x8c+row+4*i,0);
            }
            visible404a(self,0x54,0); visible404a(self,0x58,0);
            ++index;
        }
    }
    visible404a(self,0x50,0); visible404a(self,0x5c,0);
    for(uint32_t i=0;i<2;++i) { visible404a(self,0x60+4*i,0); visible404a(self,0x68+4*i,0); }
    visible404a(self,0x70,0);
}
void choose404a(uint32_t self)
{
    const int32_t group=word404a(self,group404a), index=word404a(self,0x74);
    const uint32_t groupBase=39u*static_cast<uint32_t>(group);
    const uint32_t mapped=load<uint32_t>(self+0x1408+4u*(groupBase+static_cast<uint32_t>(index)));
    const uint32_t entry=load<uint32_t>(self+0x78+32u*(groupBase+mapped));
    const uint32_t game=game404a();
    const uint32_t scene=load<uint32_t>(load<uint32_t>(load<uint32_t>(sceneSlots404a[GA2_DISC])+0xc)+4u*load<uint32_t>(game+mode404a));
    if(Game_GetWord_C02734(ptr404a(scene))!=0 || load<uint32_t>(load<uint32_t>(game404a()+map404a)+0x28)!=entry) {
        store<uint32_t>(scene+0x184,0);
        Game_CopyFloatWords_C02716(ptr404a(scene));
        Game_SetStateAndStoreReturn_C02570(ptr404a(load<uint32_t>(game404a()+map404a)),entry);
        const uint32_t object=load<uint32_t>(game404a()+callback404a);
        const uint32_t slot=load<uint32_t>(object)+0x18;
        const int32_t adjustment=load<int16_t>(slot);
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(slot+4),ptr404a(object+static_cast<uint32_t>(adjustment)),0.f);
    }
}
// Apply opening/closing motion and the independent vertical scroll. Closing can return immediately.
bool motion404a(uint32_t self)
{
    int32_t step=word404a(self,horizontalStep404a);
    if(word404a(self,opening404a)!=0) {
        const int32_t x=add404a(word404a(self,horizontal404a),step);
        set404a(self,horizontal404a,x);
        if(step>0) {
            if(x>=0) { set404a(self,horizontal404a,0); set404a(self,horizontalStep404a,0); set404a(self,opening404a,0); step=0; }
        } else if(step<0) {
            if(x< -95) {
                set404a(self,opening404a,0); set404a(self,horizontalStep404a,0);
                store<uint32_t>(openSlots404a[GA2_DISC],0);
                Game_SetFlagBit1(ptr404a(load<uint32_t>(game404a()+flag404a)),1);
                return false;
            }
        } else set404a(self,opening404a,0);
    } else if(step!=0) {
        const int32_t x=add404a(word404a(self,horizontal404a),step);
        set404a(self,horizontal404a,x);
        if(x>=96 || x< -95) {
            set404a(self,group404a,word404a(self,x>=96?previous404a:next404a));
            set404a(self,horizontalStep404a,0); set404a(self,horizontal404a,0); step=0;
        }
        if(step==0) {
            const int32_t count=count404a(self,word404a(self,group404a));
            if(word404a(self,first404a)>=add404a(count,-7)) {
                int32_t y=word404a(self,vertical404a), limit=mul404a(count,42);
                if(limit<y) { y=limit; set404a(self,vertical404a,y); }
                int32_t first=add404a(count,-7); if(first<0) first=0;
                set404a(self,first404a,first);
                set404a(self,verticalStep404a,add404a(mul404a(first,42),neg404a(y))/4);
            }
        }
    }
    int32_t verticalStep=word404a(self,verticalStep404a);
    if(verticalStep!=0) {
        const int32_t y=add404a(word404a(self,vertical404a),verticalStep);
        const int32_t target=mul404a(neg404a(word404a(self,first404a)),42);
        set404a(self,vertical404a,y);
        if((verticalStep<0 && target>=y) || (verticalStep>0 && y>=target)) {
            set404a(self,vertical404a,target); set404a(self,verticalStep404a,0); verticalStep=0;
        }
    }
    if(step==0 && verticalStep==0) Game_UpdateGroupMarks_C03192(ptr404a(self));
    return true;
}
void navigation404a(uint32_t self)
{
    if(key404a(self,4,2) && word404a(self,next404a)!=-1 && word404a(self,verticalStep404a)==0) {
        (void)Common_C00842(0); set404a(self,horizontal404a,0); set404a(self,horizontalStep404a,24); return;
    }
    if(key404a(self,3,2) && word404a(self,previous404a)!=-1 && word404a(self,verticalStep404a)==0) {
        (void)Common_C00842(0); set404a(self,horizontal404a,0); set404a(self,horizontalStep404a,-24); return;
    }
    if(key404a(self,1,2) && word404a(self,horizontalStep404a)==0) {
        if(word404a(self,selecting404a)!=0) {
            (void)Common_C00842(0);
            const int32_t index=add404a(word404a(self,0x74),-1);
            set404a(self,0x74,index);
            if(index<0) {
                const int32_t count=count404a(self,word404a(self,group404a));
                set404a(self,0x74,add404a(count,-1));
                int32_t first=add404a(count,-7); set404a(self,first404a,first);
                if(first<0) set404a(self,first404a,0);
                else set404a(self,verticalStep404a,first<3?-21:mul404a(neg404a(first),42)/4);
            } else if(index<word404a(self,first404a)) {
                set404a(self,first404a,add404a(word404a(self,first404a),-1)); set404a(self,verticalStep404a,10);
            }
        } else if(word404a(self,first404a)>0) {
            (void)Common_C00842(0);
            set404a(self,first404a,add404a(word404a(self,first404a),-1)); set404a(self,verticalStep404a,10);
        }
        return;
    }
    if(key404a(self,2,2) && word404a(self,horizontalStep404a)==0) {
        const int32_t group=word404a(self,group404a), count=count404a(self,group);
        if(word404a(self,selecting404a)!=0) {
            (void)Common_C00842(0);
            const int32_t index=add404a(word404a(self,0x74),1);
            set404a(self,0x74,index);
            if(index>=count) {
                set404a(self,0x74,0); set404a(self,first404a,0);
                const int32_t last=add404a(count,-7);
                set404a(self,verticalStep404a,last<2?21:mul404a(last,42)/4);
            } else if(index>=add404a(word404a(self,first404a),7)) {
                set404a(self,first404a,add404a(word404a(self,first404a),1)); set404a(self,verticalStep404a,-10);
            }
        } else if(add404a(count,neg404a(word404a(self,first404a)))>=8) {
            (void)Common_C00842(0);
            set404a(self,first404a,add404a(word404a(self,first404a),1)); set404a(self,verticalStep404a,-10);
        }
    }
}
void draw404a(uint32_t self)
{
    int32_t group=word404a(self,group404a), x=word404a(self,horizontal404a);
    int32_t y=72;
    for(int32_t i=0;i<count404a(self,group);i=add404a(i,1),y=add404a(y,42)) {
        const int32_t first=word404a(self,first404a);
        if(word404a(self,verticalStep404a)!=0 || (i>=first && i<add404a(first,7)))
            Game_UpdateSelectionIndicators_C03190(ptr404a(self),group,i,add404a(x,32),add404a(word404a(self,vertical404a),y));
        x=word404a(self,horizontal404a); group=word404a(self,group404a);
    }
    if(x!=0) {
        const int32_t other=word404a(self,x<0?next404a:previous404a);
        const int32_t shift=x<0?128:-64;
        if(other!=-1) {
            const int32_t first=word404a(self,first404a);
            int32_t otherY=add404a(72,neg404a(mul404a(first,42)));
            for(int32_t i=0;i<count404a(self,other);i=add404a(i,1),otherY=add404a(otherY,42)) {
                const int32_t currentFirst=word404a(self,first404a);
                if(i>=currentFirst && i<add404a(currentFirst,7))
                    Game_UpdateSelectionIndicators_C03190(ptr404a(self),other,i,add404a(word404a(self,horizontal404a),shift),otherY);
            }
        }
    }
    if(word404a(self,selecting404a)!=0) {
        visible404a(self,0x50,1);
        position404a(self,0x50,28,add404a(add404a(mul404a(word404a(self,0x74),42),word404a(self,vertical404a)),68));
    }
}
}

// orig mugen-1 0x1e10f0, eigou-1 0x1eb030, eigou-2 0x1e1cd0; cluster C03193
// Update the advanced selection panel, input, animated transitions and displayed entries.
void CSlgAdvanced_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70);
    w114::save(frame,0x20,16); w114::save(frame,0x28,17);
    w114::save(frame,0x30,18); w114::save(frame,0x38,19);
    w114::save(frame,0x40,20); w114::save(frame,0x48,21);
    w114::save(frame,0x50,22); w114::save(frame,0x58,23);
    w114::save(frame,0x60,30); w114::save(frame,0x68,31);
    const uint32_t s=self.addr;
    if(!Game_IsWord48NonZeroB(self) || !load<uint32_t>(s+0x4c)) return;
    hide404a(s);
    if(load<uint32_t>(game404a()+mode404a)!=3) { set404a(s,selecting404a,0); return; }
    if(word404a(s,enabled404a)!=0 && key404a(s,0x24,0)) {
        if(word404a(s,selecting404a)==0 && !Game_GetFlagBit0(ptr404a(load<uint32_t>(game404a()+flag404a)))) {
            if(!load<uint32_t>(openSlots404a[GA2_DISC])) {
                store<uint32_t>(openSlots404a[GA2_DISC],1);
                Game_UpdateGroupMarks_C03192(self);
                set404a(s,opening404a,1); set404a(s,horizontal404a,-96); set404a(s,horizontalStep404a,33);
                set404a(s,previous404a,-1); set404a(s,next404a,-1);
            } else {
                set404a(s,opening404a,1); set404a(s,horizontalStep404a,-31); set404a(s,previous404a,-1);
                set404a(s,horizontal404a,0); set404a(s,next404a,-1);
            }
        }
        set404a(s,selecting404a,0);
    }
    if(!load<uint32_t>(openSlots404a[GA2_DISC])) return;
    visible404a(s,0x54,1); visible404a(s,0x58,1);
    if(!motion404a(s)) return;
    visible404a(s,0x5c,1); position404a(s,0x5c,44,48);
    visible404a(s,0x60,1); position404a(s,0x60,56,51);
    visible404a(s,0x64,1); position404a(s,0x64,84,51);
    if(word404a(s,first404a)>0) { visible404a(s,0x68,1); position404a(s,0x68,24,60); }
    if(add404a(word404a(s,first404a),7)<count404a(s,word404a(s,group404a))) {
        visible404a(s,0x6c,1); position404a(s,0x6c,24,374);
    }
    Game_SetFlagBit1(ptr404a(load<uint32_t>(game404a()+flag404a)),0);
    if(word404a(s,enabled404a)!=0 && word404a(s,horizontal404a)==0) {
        if(word404a(s,accept404a)!=0 && key404a(s,9,0)) {
            set404a(s,selecting404a,1);
            set404a(s,0x74,Game_FindMatchingEntryIndex_C03191(self));
        }
        if(word404a(s,selecting404a)!=0 && word404a(s,horizontalStep404a)==0 && word404a(s,verticalStep404a)==0 && !key404a(s,9,1)) {
            set404a(s,selecting404a,0);
            choose404a(s);
        }
        navigation404a(s);
    }
    draw404a(s);
}
GA2_END_DISC_NS
#endif
