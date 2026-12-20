#pragma once
#include <initializer_list>
#include "Arms.h"
#include "CaptureNet.h"
#include "Scutum.h"
#include "ArenaForge.h"
namespace Sand {

inline void polearm(Mesh& m,bool trident){
    V y={0,1,0};
    m.rod(Up*(-.54f),Up*1.39f,.019f,.016f,0x784928,20);
    m.rod(Up*(-.59f),Up*(-.48f),.006f,.024f,Iron,16);
    for(int i=0;i<14;++i){
        m.rod(Up*(-.15f+i*.022f),Up*(-.134f+i*.022f),.021f,.021f,i%3?Leather:Dark,12);
    }
    for(float h:{-.46f,.17f,1.25f,1.33f})m.band(Up*(-.55f),Up*1.4f,(h+.55f)/1.95f,.023f,Gilt,.024f);
    m.rod(Up*1.32f,Up*1.46f,.023f,.037f,Iron,20);
    if(trident){
        for(float s:{-1.f,1.f}){
            V a=Up*1.39f,b=y*(s*.117f)+Up*1.46f,c=y*(s*.135f)+Up*1.72f;
            m.rod(a,b,.022f,.016f,Steel,12);
            m.rod(b,c,.016f,.003f,Edge,12);
            m.rod(c-Up*.043f,c-y*(s*.033f)-Up*.081f,.012f,.001f,Iron,10);
        }
        m.rod(Up*1.43f,Up*1.794f,.019f,.001f,Edge,12);
    }else{
        for(float f:{-1.f,1.f})for(float s:{-1.f,1.f}){
            V a=Up*1.42f,b=Up*1.53f+y*(s*.06f),c=Up*1.88f,d={f*.018f,0,1.53f};
            m.tri(a,b,d,Iron);m.tri(d,b,c,f*s>0?Steel:Silver);
            m.rod(b,c,.003f,.0008f,Edge,6);
        }
    }
}
inline void sica(Mesh& m){
    m.rod(Up*(-.145f),Up*.13f,.021f,.019f,Leather,18);
    m.rod(Up*(-.176f),Up*(-.14f),.032f,.024f,Gilt,20);
    m.rod({0,-.094f,.113f},{0,.094f,.113f},.014f,.014f,Gilt,12);
    auto shape=[](float t,float edge,float face){
        const float bow=cap((t-.42f)/.58f);
        const float width=.041f*(1-.98f*cap((t-.84f)/.16f));
        return V{face*width*.23f,.26f*bow*bow+edge*width,.12f+t*.82f};
    };
    for(int i=0;i<18;++i){
        float a=i/18.f,b=(i+1)/18.f;
        for(float s:{-1.f,1.f})for(float f:{-1.f,1.f})
            m.quad(shape(a,0,f),shape(a,s,0),shape(b,s,0),shape(b,0,f),s*f>0?Edge:Steel);
    }
}
inline void sling(Mesh& m){
    m.rod(Up*(-.18f),Up*.14f,.018f,.025f,Leather,16);
    for(float s:{-1.f,1.f}){
        V end={s*.04f,0,.63f};
        m.rod(Up*.12f,end,.005f,.004f,Linen,7);
        m.rod(end,Up*.72f,.022f,.014f,Leather,8);
    }
}
inline void towerShield(Mesh& m,bool heavy){
    const float h=heavy?.56f:.49f;
    const float w=heavy?.33f:.295f;
    auto point=[&](float x,float y){return V{h*x,w*y,.144f-.114f*y*y};};
    for(int j=0;j<16;++j){
        float a=-1+j*.125f,b=a+.125f;
        m.quad(point(-1,a),point(-1,b),point(1,b),point(1,a),heavy?Wine:0x16434b);
        for(float side:{-1.f,1.f})m.rod(point(side,a),point(side,b),.014f,.014f,Gilt,9);
    }
    for(float s:{-1.f,1.f}){
        m.rod(point(-1,s),point(1,s),.014f,.014f,Gilt,10);
        for(float t:{-1.f,1.f}){
            for(int i=0;i<5;++i){
                float u=.14f*i;
                m.rod(point(s*(.21f+u),t*(.12f+u))+Up*.005f,
                      point(s*(.35f+u),t*(.26f+u))+Up*.005f,.015f,.011f,Brass,8);
            }
        }
    }
    // The palm is at the local origin, 14 cm behind the central boss.
    constexpr V handle={0,1,0};
    m.rod(handle*(-.111f),handle*.111f,.015f,.015f,Leather,18);
    for(int j=-7;j<=7;j++){
        V p=handle*(.0098f*j);
        m.rod(p-handle*.005f,p+handle*.005f,.017f,.016f,0x72412a,14);
    }
    for(float s:{-1.f,1.f}){
        V p=handle*(.099f*s);
        m.rod(p-Up*.008f,p+Up*.137f,.012f,.016f,Iron,14);
        m.rod(p+Up*.118f,p+Up*.137f,.03f,.031f,Brass,16);
    }
    m.rod(Up*.133f,Up*.154f,.14f,.138f,Brass,36);
    m.rod(Up*.154f,Up*.212f,.112f,.042f,Steel,36);
}
// Forged, through-hafted hammer with a hardened striking face and tapered
// beak. The live edge rig follows the cross-head as well as its centre.
inline void fieldHammer(Mesh& m){
    const V x{1,0},y{0,1};
    ArenaForge::grip(m,Brass,false);
    ArenaForge::turn(m,20,{{-.185f,0,Brass},{-.18f,.036f,Steel},{-.164f,.042f,Brass},
        {-.14f,.032f,Iron},{-.126f,.021f,Leather},{.105f,.021f,Leather},
        {.123f,.025f,Brass},{.137f,.021f,Iron},{.613f,.022f,0x713822},
        {.624f,.026f,Brass},{.646f,.027f,Iron},{.756f,.030f,Steel},
        {.771f,.042f,Brass},{.897f,.038f,Iron},{.913f,.032f,Brass},{.922f,0,Steel}});
    const V c=Up*.84f;
    m.rod(c-y*.075f,c+y*.093f,.073f,.061f,Iron,8);
    for(float side:{-1.f,1.f}){
        const V u=c+y*(side*.053f);
        m.rod(u,u+y*(side*.012f),.074f,.072f,Brass,8);
        const V stud=c+x*(side*.065f);
        m.rod(stud,stud+x*(side*.009f),.034f,.031f,Brass,12);
        m.rod(stud+x*(side*.008f),stud+x*(side*.016f),.023f,.014f,Steel,8);
        for(int j=0;j<5;++j){
            V p=x*(.023f*side)+Up*(.66f+.024f*j);
            m.rod(p,p+x*side*.006f,.005f,.004f,Gold,8);
        }
    }
    m.rod(c+y*.076f,c+y*.122f,.056f,.041f,Steel,8);
    m.rod(c+y*.122f,c+y*.156f,.041f,.068f,Iron,8);
    m.rod(c+y*.156f,c+y*.173f,.068f,.065f,Silver,8);
    const V kink=c-y*.119f+Up*.003f;
    m.rod(c-y*.063f,kink,.057f,.036f,Steel,8);
    m.rod(kink,c-y*.203f-Up*.021f,.036f,.002f,Edge,8);
}
inline void primaryGear(Mesh& m,School school,bool mace,int gear=0){
    const int model=CampaignKit::read(gear).hand;
    if(model==2&&mace){fieldHammer(m);return;}
    if(model==2&&school==School::Hoplomachus){polearm(m,true);return;}
    if(model==1){
        const int index=school==School::Hoplomachus?2:mace?1:0;
        ArenaForge::primary(m,school,mace,ArenaKit::pack(ArenaKit::Minwoo,index,1));
        return;
    }
    switch(school){
        case School::Thraex:sica(m);break;
        case School::Retiarius:polearm(m,true);break;
        case School::Slinger:sling(m);break;
        default:ArenaForge::primary(m,school,mace,gear);break;
    }
}
inline void secondaryGear(Mesh& m,School school,int style,bool distant=false){
    if(school==School::Murmillo||school==School::Secutor)towerShield(m,school==School::Murmillo);
    else if(school==School::Retiarius)Cordage::cast(m,{0,0,.045f},{1,0,0},{0,1,0},.257f,.075f);
    else if(school==School::Slinger)m.rod(Up*.01f,Up*.12f,.067f,.045f,Leather,16);
    else{
        // R1 uses the same hand pivot and 35 cm rim as the old buckler.
        // Leave the hand grip intact when fitting a smaller parma.
        const int start=m.size;
        if(distant||!scutum(m,style))buckler(m,style<0||style>4?-1:style);
        if(school!=School::Open)for(int i=start;i<m.size;i++){
            auto& v=m.data[i];
            const float r=sqrtf(sq(v.p.x)+sq(v.p.y));
            if(r<=.135f)continue;
            constexpr float ratio=(.252f-.135f)/(.35f-.135f);
            const float scale=(.135f+ratio*(r-.135f))/r;
            const V radial={v.p.x/r,v.p.y/r,0};
            const V tangent=radial.right();
            v.p.x*=scale;v.p.y*=scale;
            v.n=(radial*(dot(v.n,radial)/ratio)+tangent*(dot(v.n,tangent)/scale)+Up*v.n.z).unit();
        }
    }
}
inline void flightGeometry(Mesh& m,const Game& g){
    m.size=0;
    const auto& shot=g.missile;
    if(shot.flying()){
        const float t=cap(shot.time/shot.flight);
        if(shot.type==Throw::CastNet){
            V n=shot.goal-shot.start;n.z=0;n=n.unit();
            const V across=n.right();
            const float spread=cap(t*2.1f);
            Cordage::cast(m,shot.p,across,Up,.18f+.88f*spread,.31f*(1-.47f*t));
        }else{
            V axis=dir(t*Tau);
            m.rod(shot.p-axis*.057f,shot.p,.017f,.056f,Stone,9);
            m.rod(shot.p,shot.p+axis*.048f,.056f,.024f,0x827261,9);
        }
    }
}
} // namespace Sand
