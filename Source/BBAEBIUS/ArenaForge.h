#pragma once
#include "ArenaKit.h"
#include "Scutum.h"

namespace Sand {
// All fittings are in hand-local metres. Pigments used for bare metal are
// also material keys in M_Patina, the weapon fracture and the board fracture.
struct ArenaForge {
    struct Livery {
        School helmet;
        Tint plate,trim,cloth,board;
        int crest;
    };
    static constexpr Livery liveries[ArenaKit::Count]={
        {School::Murmillo,Brass,Gold,0x7d231c,0x661a16,0},
        {School::Thraex,0x9d6737,Silver,0x473051,0x421832,1},
        {School::Hoplomachus,0x4c6657,Brass,0x155355,0x153635,2},
        {School::Secutor,Iron,Steel,0x3a3646,0x181a20,3},
        {School::Open,Steel,Gold,0x8a3925,0x513516,4},
        {School::Open,0x556274,Silver,0x25658b,0x132738,5},
        {School::Open,0x81412a,Gold,0x8c2115,0x71160e,0}
    };
    static constexpr Livery colors(int gear){
        return ArenaKit::active(gear)?liveries[ArenaKit::type(gear)]:
            Livery{School::Open,Iron,Gilt,Wine,0x661a16,0};
    }
    struct Ring {float h,r;Tint color;};
    // Sweep a turning profile once. Adjacent courses share a rim, so the
    // polished bevels cost no hidden end caps and have no overlaid faces.
    static void turn(Mesh& m,int count,std::initializer_list<Ring> nodes){
        auto a=nodes.begin();
        for(auto b=a+1;b!=nodes.end();++a,++b){
            const float rise=b->h-a->h,flare=b->r-a->r;
            const float scale=1.f/sqrtf(rise*rise+flare*flare);
            for(int i=0;i<count;++i){
                const V left=dir(Tau*i/count),right=dir(Tau*((i+1)%count)/count);
                const V p=Up*a->h+left*a->r,q=Up*a->h+right*a->r;
                const V u=Up*b->h+right*b->r,v=Up*b->h+left*b->r;
                const V n=(left*rise-Up*flare)*scale,t=(right*rise-Up*flare)*scale;
                if(a->r>0){m.put(p,n,a->color);m.put(q,t,a->color);m.put(u,t,a->color);}
                if(b->r>0){m.put(p,n,a->color);m.put(u,t,a->color);m.put(v,n,a->color);}
            }
        }
    }
    static void grip(Mesh& m,Tint trim,bool pole){
        const float start=pole?-.145f:-.109f,span=pole?.289f:.191f;
        const int turns=pole?13:9;
        turn(m,16,{{start,0,Leather},{start,.0183f,Leather},{start+span,.0183f,Leather},{start+span,0,Leather}});
        // A raised, bevelled leather ribbon spirals continuously up the tang.
        auto wrap=[&](float t,float edge){
            const float z=start+.001f+(span-.022f)*t;
            return dir(Tau*turns*t)*(.01825f+.0019f*(1-fabsf(edge)))+Up*(z+.0105f*(edge+1));
        };
        for(int i=0;i<turns*12;++i){
            const float a=float(i)/(turns*12),b=float(i+1)/(turns*12);
            for(int k=-1;k<1;++k)
                Shieldwork::quad(m,wrap(a,float(k)),wrap(b,float(k)),wrap(b,k+1.f),wrap(a,k+1.f),
                                 k<0?0x864732:0x482419);
        }
        for(int i=0;i<2;++i){
            const float z=start+i*(span-.013f);
            turn(m,16,{{z,.0179f,Iron},{z+.002f,.022f,trim},{z+.005f,.022f,Dark},
                       {z+.009f,.021f,trim},{z+.012f,.022f,Steel},{z+.014f,.0179f,Iron}});
        }
    }
    // Cross sections are mirrored about the spine and the cutting plane.
    // The fuller ends before the point, leaving an unbroken diamond there.
    struct Blank {float height,width,spine,fuller;};
    static void bladeBlank(Mesh& m,std::initializer_list<Blank> rows){
        auto a=rows.begin();
        for(auto b=a+1;b!=rows.end();++a,++b)for(float face:{-1.f,1.f})for(float edge:{-1.f,1.f}){
            const auto point=[&](const Blank& station,int k){
                const float f=station.fuller;
                const float side[]={0,.17f,.28f,.80f,1.f};
                const float relief[]={1.f-.50f*f,.84f-.36f*f,.74f+.26f*f,.26f,0};
                return V{face*station.spine*relief[k],edge*station.width*side[k],station.height};
            };
            const Tint alloy[]={a->fuller>.22f?Iron:Steel,0x556274,Steel,Edge};
            for(int j=0;j<4;++j){
                V u=point(*a,j),v=point(*a,j+1),w=point(*b,j+1),x=point(*b,j);
                if(face*edge<0){const V t=u;u=v;v=t;const V q=w;w=x;x=q;}
                Shieldwork::tri(m,u,v,w,alloy[j]);
                if(b->width>0)Shieldwork::tri(m,u,w,x,alloy[j]);
            }
        }
    }
    static void guard(Mesh& m,const Livery& l,bool leaf){
        // A lenticular metal guard widens into two swept quillons. The
        // escutcheons and studs close into the bronze on both faces.
        turn(m,20,{{.073f,.016f,Iron},{.080f,.027f,l.trim},{.093f,.032f,l.plate},
                   {.109f,.036f,l.trim},{.126f,.032f,Steel},{.128f,0,Iron}});
        auto rail=[&](float t,float angle){
            const float u=fabsf(t),h=.106f+(leaf?.021f:-.023f)*u*u;
            const float flare=.011f*sq(cap((u-.75f)*4));
            return V{cosf(angle)*(.028f-.019f*u+flare),.123f*t,h+sinf(angle)*(.026f-.015f*u+flare)};
        };
        for(int i=0;i<20;++i){
            float x=(i-10)*.10f,y=(i-9)*.10f;
            for(int k=0;k<10;++k){
                const float a=Tau*k/10,b=Tau*((k+1)%10)/10;
                const Tint color=i==0||i==19||i==3||i==16?l.trim:(k==2?Silver:l.plate);
                Shieldwork::quad(m,rail(x,a),rail(y,a),rail(y,b),rail(x,b),color);
                if(!i||i==19){
                    const float side=!i?-1.f:1.f;
                    const V capPoint={0,side*.129f,leaf?.127f:.083f};
                    Shieldwork::tri(m,rail(side,!i?a:b),rail(side,!i?b:a),capPoint,l.trim);
                }
            }
        }
        for(float side:{-1.f,1.f}){
            V p={side*.029f,0,.105f},axis={side,0,0};
            Shieldwork::post(m,p,p+axis*.009f,.025f,.021f,l.trim,12);
            Shieldwork::post(m,p+axis*.008f,p+axis*.013f,.016f,.013f,l.cloth,12);
            Shieldwork::post(m,p+axis*.013f,p+axis*.016f,.008f,.003f,Gold,10);
        }
    }
    static void straight(Mesh& m,bool gild){
        const std::initializer_list<Blank> rows={{.112f,.030f,.010f,0},{.139f,.038f,.009f,0},
            {.185f,.040f,.009f,.8f},{.295f,.036f,.009f,1},{.545f,.034f,.008f,1},
            {.834f,.035f,.007f,.87f},{.921f,.034f,.007f,.21f},{.984f,.029f,.006f,0},{1.14f,0,0,0}};
        if(!gild){bladeBlank(m,rows);return;}
        // The central channel is not a constant depth. Interpolate the
        // same two vertices as the actual centre and shoulder of its floor.
        // Each side of the gold bead ends 0.18 mm inside the bevel.
        auto a=rows.begin();
        for(auto b=a+1;b!=rows.end();++a,++b){
            const float lo=fmaxf(a->height,.151f),hi=fminf(b->height,.766f);
            if(lo>=hi)continue;
            for(float face:{-1.f,1.f}){
                auto rail=[&](const Blank& p,int k){
                    const float x=p.spine*(1-.50f*p.fuller);
                    const float y=p.spine*(.84f-.36f*p.fuller);
                    return V{face*(k?.64f*x+.36f*y-.00018f:x+.00085f),
                        face*k*.36f*.17f*p.width,p.height};
                };
                auto at=[&](float z,int k){
                    const float f=(z-a->height)/(b->height-a->height);
                    return rail(*a,k)*(1-f)+rail(*b,k)*f;
                };
                for(int j=-1;j<1;++j)
                    Shieldwork::quad(m,at(lo,j),at(lo,j+1),at(hi,j+1),at(hi,j),j?Gilt:Gold);
                if(lo==.151f)Shieldwork::tri(m,at(lo,-1),at(lo,0),at(lo,1),Gilt);
                if(hi==.766f)Shieldwork::tri(m,at(hi,1),at(hi,0),at(hi,-1),Gilt);
            }
        }
    }
    static void sword(Mesh& m,const Livery& l,bool leaf){
        guard(m,l,leaf);
        if(leaf)bladeBlank(m,{{.111f,.028f,.010f,0},{.14f,.036f,.010f,.45f},{.27f,.032f,.009f,.75f},
            {.36f,.027f,.008f,.8f},{.63f,.036f,.008f,.72f},{.79f,.046f,.007f,.46f},
            {.89f,.043f,.006f,.20f},{.99f,.033f,.005f,0},{1.14f,0,0,0}});
        else straight(m,false);
    }
    static void mace(Mesh& m,const Livery& l,bool star){
        turn(m,16,{{.072f,.017f,l.trim},{.093f,.028f,Iron},{.105f,.028f,l.trim},{.116f,.021f,Iron},
            {.191f,.020f,l.trim},{.204f,.023f,Iron},{.646f,.025f,l.trim},{.654f,.033f,Iron},
            {.665f,.033f,l.trim},{.678f,.04f,Iron},{.70f,.041f,Iron},{.70f,0,Iron}});
        turn(m,24,{{.686f,.036f,Steel},{.70f,.046f,l.trim},{.712f,.048f,l.plate},
            {.742f,star?.064f:.040f,l.plate},{.8f,star?.079f:.037f,l.trim},
            {.817f,star?.079f:.037f,l.plate},{.870f,star?.064f:.040f,l.plate},
            {.904f,.046f,l.trim},{.918f,.045f,Steel},{.942f,.026f,l.trim},{.95f,0,Iron}});
        if(star){
            // Each stud has a seated collar and a short forged pyramid.
            for(int row=-1;row<=1;++row)for(int i=0;i<8;++i){
                const V radial=dir(Tau*(i+(row?.5f:0.f))/8);
                const V p=Up*(.808f+.048f*row)+radial*(row?.065f:.076f);
                const V axis=(radial+Up*(row*.47f)).unit();
                const V x=radial.right(),y=cross(axis,x);
                const V base=p-axis*.006f,collar=p+axis*.006f,tip=p+axis*.034f;
                auto radialAt=[&](int j){const float t=Tau*(j%8)/8;return x*cosf(t)+y*sinf(t);};
                for(int j=0;j<8;++j){
                    const V u=radialAt(j),v=radialAt(j+1);
                    Shieldwork::quad(m,base+u*.020f,base+v*.020f,collar+v*.017f,collar+u*.017f,l.trim);
                    Shieldwork::tri(m,collar+u*.017f,collar+v*.017f,tip,Silver);
                }
            }
        }else{
            for(int i=0;i<8;++i){
                const V r=dir(Tau*i/8),s=r.right();
                struct Rib {float h,span,thick;};
                constexpr Rib profile[]={{.701f,.047f,.009f},{.745f,.084f,.010f},
                    {.790f,.108f,.009f},{.859f,.099f,.008f},{.913f,.045f,.006f}};
                auto lip=[&](int k,float sign,bool outer){
                    auto t=profile[k];
                    return Up*t.h+r*(outer?t.span:.033f)+s*(sign*t.thick*(outer?.46f:1.f));
                };
                for(int j=0;j<4;++j){
                    for(int sign:{-1,1}){
                        V a=lip(j,float(sign),false),b=lip(j+1,float(sign),false);
                        V c=lip(j+1,float(sign),true),d=lip(j,float(sign),true);
                        if(sign>0)Shieldwork::quad(m,a,b,c,d,Steel);
                        else Shieldwork::quad(m,a,d,c,b,0x556274);
                    }
                    Shieldwork::quad(m,lip(j,-1,true),lip(j,1,true),
                                      lip(j+1,1,true),lip(j+1,-1,true),Edge);
                }
                for(int j:{0,4}){
                    float d=j?1.f:-1.f;
                    Shieldwork::quad(m,lip(j,-d,false),lip(j,-d,true),lip(j,d,true),lip(j,d,false),l.trim);
                }
            }
        }
    }
    static void spear(Mesh& m,const Livery& l,bool bodkin){
        turn(m,16,{{-.590f,0,Steel},{-.526f,.023f,Iron},{-.491f,.023f,l.trim},
                   {-.480f,.019f,0x764626},{-.157f,.018f,l.trim},{-.141f,.017f,0x754425},
                   {.14f,.017f,l.trim},{.161f,.020f,0x754425},{1.238f,.016f,l.trim},
                   {1.258f,.020f,0x663c26},{1.320f,.018f,Iron},{1.341f,.027f,l.trim},
                   {1.353f,.027f,l.plate},{1.433f,.021f,l.trim},{1.446f,.022f,Iron},{1.453f,0,Iron}});
        for(int i=0;i<8;++i){
            V r=dir(Tau*i/8),s=r.right();
            const V top=r*.023f+Up*1.426f,tip=r*.032f+Up*1.362f;
            Shieldwork::tri(m,top,tip,r*.024f+s*.008f+Up*1.354f,l.trim);
            Shieldwork::tri(m,top,r*.024f-s*.008f+Up*1.354f,tip,Silver);
        }
        if(bodkin)bladeBlank(m,{{1.42f,.016f,.016f,0},{1.485f,.026f,.018f,0},
            {1.532f,.024f,.019f,0},{1.674f,.018f,.015f,0},{1.88f,0,0,0}});
        else bladeBlank(m,{{1.422f,.016f,.013f,.10f},{1.487f,.043f,.014f,.4f},
            {1.541f,.053f,.013f,.42f},{1.607f,.044f,.011f,.4f},
            {1.750f,.022f,.008f,.10f},{1.88f,0,0,0}});
    }
    static void primary(Mesh& m,School kit,bool blunt,int gear){
        auto l=colors(gear);
        const bool pole=kit==School::Hoplomachus,alt=ArenaKit::variant(gear)!=0;
        if(!pole&&!blunt&&(gear&1)){l.plate=Gilt;l.trim=Gold;}
        grip(m,l.trim,pole);
        if(pole){spear(m,l,alt);return;}
        turn(m,18,{{-.18f,0,l.trim},{-.174f,.018f,Iron},{-.166f,.020f,l.trim},
                   {-.161f,.034f,l.plate},{-.145f,.043f,l.trim},{-.135f,.043f,l.plate},
                   {-.118f,.031f,Iron},{-.114f,.023f,l.trim},{-.10f,.017f,Iron}});
        if(blunt&&kit==School::Open)mace(m,l,alt);
        else sword(m,l,alt);
    }
    // Respect the existing 35 cm guard or 25.2 cm parma contact envelope.
    // The shield grip and central boss are never narrowed with the rim.
    static float outline(int type,float angle){
        switch(type){
        case 0:return 1-.078f*sq(cosf(2*angle));              // broad corners
        case 1:return 1-.051f*sq(cosf(4*angle));              // eight facets
        case 3:return 1-.088f*sq(sinf(angle));                // long oval
        case 4:return 1-.068f*sq(sinf(3*angle));              // six petals
        case ArenaKit::Minwoo:return 1-.041f*sq(sinf(2*angle));
        case 5:return 1-.084f*sq(sinf(angle))*(.58f-.42f*cosf(angle));
        default:return 1;
        }
    }
    static void board(Mesh& m,School kit,int gear,bool ally){
        const int first=m.size,type=ArenaKit::type(gear);
        const auto l=colors(gear);
        const Tint wood=ally?0x132738:l.board;
        // Scutum's grip and chased devices share the same crown curve.
        // Turn the laminated core and rolled edging as one profile.
        Shieldwork::turn(m,{{0,.132f,wood},{.121f,.12468f,wood},{.181f,.11562f,wood},
            {.236f,.10415f,wood},{.281f,.09252f,wood},{.320f,.08080f,l.trim},
            {.324f,.085f,Steel},{.344f,.079f,Edge},{.350f,.074f,l.plate},
            {.350f,.053f,l.trim},{.344f,.050f,Iron},{.319f,.058f,0x78452b},
            {.281f,.07452f,0x64361f},{.236f,.08615f,0x78452b},{.181f,.09762f,0x64361f},
            {.121f,.10668f,0x78452b},{0,.114f,Iron}});
        Shieldwork::turn(m,{{0,.193f,l.trim},{.016f,.193f,Steel},{.052f,.184f,l.plate},
            {.091f,.152f,l.trim},{.104f,.138f,Iron},{.118f,.135f,l.trim},
            {.124f,.130f,Steel},{.124f,.123f,Iron},{0,.121f,Iron}});
        for(int i=0;i<24;++i){
            const V d=dir(Tau*i/24),p=d*.333f+Up*.081f;
            Shieldwork::post(m,p,p+Up*.007f,.006f,.0036f,l.trim,6);
            if(i%3==0){
                const V bolt=d*.111f+Up*.135f;
                Shieldwork::post(m,bolt,bolt+Up*.007f,.0058f,.004f,Silver,6);
            }
        }
        Shieldwork::grip(m,l.trim);
        Shieldwork::heraldry(m,l.crest,l.trim);
        const float radius=kit==School::Open?.35f:.252f;
        for(int i=first;i<m.size;++i){
            auto& v=m.data[i];
            const float r=sqrtf(sq(v.p.x)+sq(v.p.y));
            if(r<=.135f)continue;
            const float angle=atan2f(v.p.y,v.p.x);
            const float target=radius*outline(type,angle);
            const float slope=(target-.135f)/.215f;
            const float width=.135f+(r-.135f)*slope;
            const float da=radius*(outline(type,angle+.001f)-outline(type,angle-.001f))*500;
            const V radial={v.p.x/r,v.p.y/r,0},tangent=radial.right();
            const float nr=dot(v.n,radial)/slope;
            const float nt=(r*dot(v.n,tangent)-nr*da*(r-.135f)/.215f)/width;
            v.p=radial*width+Up*v.p.z;
            v.n=(radial*nr+tangent*nt+Up*v.n.z).unit();
        }
    }
};
} // namespace Sand
