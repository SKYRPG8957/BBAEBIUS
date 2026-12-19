#pragma once
#include "Scene.h"
#include "FallingBlade.h"

namespace Sand {
// The prop is fixed to the yard. The joints below are its actual bales,
// measured in metres from the foot of the post, facing down the -X axis.
struct Pell {
    static constexpr V X{1,0,0},Y{0,1,0};
    static constexpr float Shoulder=1.365f,Hub=.786f,Length=1.32f;
    static constexpr Tint Oak=0x754120,Pitch=0x3d2214,Hemp=0x916036,
        Reed=0xc08f4a,Strap=0x543120,Ochre=0x872716;
    static void collect(FallingBlade::Frame& f,V origin){
        f.count=0;
        auto part=[&](int joint,int zone,V a,V b,float r,bool right=false){
            f.body[f.count++]={{origin+a,origin+b,r},joint,zone,right,false,false};
        };
        part(1,Leg,Up*.23f,Up*.88f,.096f);
        part(2,Chest,Up*.96f,Up*1.31f,.197f);
        part(3,Chest,Up*1.23f-Y*.089f,Up*1.23f+Y*.089f,.164f);
        part(4,Head,Up*1.627f,Up*1.766f,.133f);
        for(int sign:{-1,1})
            part(sign<0?6:13,Arm,Up*Shoulder+Y*(sign*.228f),Up*Shoulder+Y*(sign*.444f),.092f,sign<0);
    }
    static void loop(Mesh& m,V center,V tangent,V second,float r,float w,Tint shade,int steps=36){
        const V normal=cross(tangent,second).unit();
        auto p=[&](int i,int j){
            const float a=i*Tau/steps,b=j*Tau/6;
            return center+(tangent*cosf(a)+second*sinf(a))*(r+w*cosf(b))+normal*(w*sinf(b));
        };
        for(int i=0;i<steps;++i)for(int j=0;j<6;++j)
            m.quad(p(i,j),p(i+1,j),p(i+1,j+1),p(i,j+1),shade);
    }
    static void cord(Mesh& m,V center,V along,V across,float radius,int turns){
        const V n=cross(along,across).unit();
        for(int j=0;j<turns;++j)
            loop(m,center+n*((j-.5f*(turns-1))*.0145f),along,across,radius,.0084f,
                 j&1?0x825430:0xa77846,26);
        // Knotted strand and two separate ends.
        const V knot=center-along*(radius+.008f);
        m.rod(knot-n*.012f,knot+n*.013f,.016f,.012f,Hemp,7);
        m.rod(knot,knot-Up*.058f-along*.016f,.006f,.004f,Hemp,6);
        m.rod(knot,knot-Up*.033f+across*.035f,.0055f,.004f,0xa47135,6);
    }
    static void base(Mesh& m){
        for(int i=0;i<4;++i){
            const V d=dir(Tau*(i+.5f)*.25f),s=d.right();
            const V at=d*.27f+Up*.058f;
            m.box(at,d*.214f,s*.057f,Up*.052f,Oak);
            m.box(at+d*.136f,d*.026f,s*.058f,Up*.056f,Iron);
            m.rod(at+d*.136f,at+d*.136f+Up*.065f,.012f,.012f,Brass,7);
            const V start=d*.357f+Up*.088f,finish=d*.074f+Up*.39f;
            m.box((start+finish)*.5f,(finish-start)*.50f,s*.032f,cross((finish-start).unit(),s)*.032f,Pitch);
            m.rod(start+s*.036f,start-s*.036f,.012f,.012f,Iron,10);
        }
        m.rod({},Up*.91f,.105f,.081f,Oak,14);
        for(int i=0;i<19;++i){
            const auto at=dir(i*Tau/19);
            m.rod(at*.093f+Up*.385f,at*.084f+Up*.735f,.0048f,.0053f,i%3?0x61311e:0x855331,4);
        }
        for(float z:{.15f,.36f,.735f,.867f})
            m.rod(Up*(z-.024f),Up*(z+.024f),.111f,.109f,Iron,22);
        cord(m,Up*.494f,X,Y,.094f,4);
        cord(m,Up*.673f,X,Y,.09f,3);
    }
    // Open, uneven ends and straight cut stems keep the silhouette fibrous.
    // Skip hidden caps between the bound layers.
    static void bundle(Mesh& m,V root,V axis,V along,V across,float span,float radius,int count,Dice& rand){
        m.rod(root,root+axis*span,radius*.92f,radius*.923f,0x97632e,28,along);
        for(int i=0;i<count;++i){
            float angle=(i+rand.roll()*.65f)*Tau/count;
            const V out=along*cosf(angle)+across*sinf(angle);
            const V side=across*cosf(angle)-along*sinf(angle);
            const float extend=.007f+rand.roll()*.050f;
            const float wide=radius*(2.36f+rand.roll()*2.14f)/count;
            const V drift=side*(.013f*(rand.roll()-.5f)),edge=out*(radius*(.923f+.083f*rand.roll()));
            const V p=root+edge-axis*(.006f+rand.roll()*.028f),q=root+edge+axis*(span*.52f)+out*.008f;
            const V r=root+edge+axis*span+drift,end=r+axis*extend+out*(.008f+rand.roll()*.025f)+drift;
            const auto color=shade(Reed,.6f+.60f*rand.roll());
            // Straws have a central ridge and a second side at the frayed tip.
            const V d=side*wide;
            m.quad(p-d,p+d,q+d,q-d,color);
            m.quad(q-d,q+d,r+d,r-d,color);
            m.tri(r-d,r+d,end,shade(color,1.15f));
            m.tri(r+d,r-d,end,color);
            if(i%3==0)m.rod(q+out*.002f,end,.0032f,.0015f,shade(color,1.2f),4);
        }
    }
    static void bull(Mesh& m,V center,float r){
        // Pigmented leather stitched to the front of the straw.
        const V u=Y*-1;
        m.rod(center+X*.041f,center,r*.984f,r,0x5b3625,40);
        loop(m,center,u,Up,r*.98f,.007f,Pitch);
        for(int row=0;row<4;++row){
            const float inner=.001f+r*row*.236f,outer=.001f+r*(row+1)*.236f;
            for(int i=0;i<42;++i){
                auto at=[&](int j,float d){
                    const float a=j*Tau/42;
                    return center+(u*cosf(a)+Up*sinf(a))*(d*(1+.012f*sinf(7*a)))-X*(.003f+.010f*(1-sq(d/r)));
                };
                const auto dye=shade(row%2?0xe2be83:Ochre,.94f+.054f*cosf(i*2.35f));
                m.quad(at(i,inner),at(i,outer),at(i+1,outer),at(i+1,inner),dye);
                if(row==3&&i%2==0)m.rod(at(i,outer)-X*.002f,at(i+1,outer)-X*.002f,.0027f,.0027f,0xc29c6e,4);
            }
        }
        m.rod(center-X*.008f,center-X*.016f,.006f,.004f,Pitch,8);
    }
    static void figure(Mesh& m){
        Dice rand{32210};
        m.rod(Up*.80f,Up*1.837f,.066f,.053f,Oak,14);
        m.rod(Up*Shoulder-Y*.525f,Up*Shoulder+Y*.525f,.042f,.042f,Oak,12);
        bundle(m,Up*1.405f,Up*-1,X,Y*-1,.502f,.195f,191,rand);
        for(float h:{.924f,1.005f,1.386f})cord(m,Up*h,X,Y,.198f,h<1?4:2);
        bundle(m,Up*1.573f,Up,X,Y,.264f,.128f,132,rand);
        cord(m,Up*1.576f,X,Y,.127f,3);
        cord(m,Up*1.80f,X,Y,.13f,2);
        // A cloth band, with crossed seams over the "face".
        m.rod(Up*1.654f,Up*1.740f,.14f,.138f,Ochre,36);
        for(int side:{-1,1}){
            const V p=Up*1.697f-X*.141f;
            m.rod(p-Y*.027f-Up*(side*.029f),p+Y*.027f+Up*(side*.029f),.004f,.004f,Linen,6);
            const V arm=Up*Shoulder,d=Y*float(side);
            bundle(m,arm+d*.135f,d,X,Up*float(-side),.341f,.088f,83,rand);
            for(float offset:{.238f,.431f})cord(m,arm+d*offset,X,Up,.088f,3);
            // Worn leather bracing over the horizontal rail.
            const V a=Up*.987f+Y*(side*.099f)-X*.174f,b=Up*1.424f+Y*(side*.185f)-X*.096f;
            m.rod(a,b,.018f,.019f,Strap,9);
            m.rod(b-X*.01f,b-X*.031f,.009f,.011f,Brass,8);
        }
        bull(m,Up*1.202f-X*.211f,.154f);
    }
    static void rotor(Mesh& m){
        m.rod(Up*(Hub-.030f),Up*(Hub+.034f),.123f,.123f,Brass,24);
        const V p=Up*Hub;
        m.rod(p+X*.41f,p-X*Length,.048f,.044f,Oak,14);
        m.rod(p+X*.34f,p+X*.52f,.098f,.101f,Iron,18);
        for(float d:{.35f,.49f})m.band(p,p+X,d,.108f,Brass);
        // A padded, upright striker. Its middle reaches chest level.
        const V end=p-X*Length;
        m.rod(end-Up*.062f,end+Up*.497f,.07f,.065f,Oak,14);
        Dice rand{7132};
        bundle(m,end+Up*.113f,Up,X,Y,.367f,.101f,96,rand);
        for(float h:{.137f,.451f})cord(m,end+Up*h,X,Y,.10f,2);
        m.rod(end+Up*.242f,end+Up*.344f,.111f,.112f,Ochre,24);
        for(float h:{.241f,.344f})m.band(end,end+Up,h,.114f,0xe4b878,.009f);
        m.band(p,p-X,.985f,.061f,Iron,.084f);
    }
    // A wind-up visible from either shoulder, then the pad reaches the
    // trainee exactly on the bash's contact tick (0.38 s remaining).
    static float angle(float left,float wind){
        if(!(wind>0))return 1.39f;
        if(left<=0)return -1.39f;
        if(left>.38f){
            const float t=cap(1-(left-.38f)/wind);
            return t<.30f?1.39f+.34f*sinf(t*.5f*Tau/.30f):
                1.39f*(1-sq((t-.30f)/.70f));
        }
        const float t=1-left/.38f;
        return -1.39f*(1-sq(1-t));
    }
};
} // namespace Sand
