#pragma once
#include "Arms.h"

namespace Sand {
// Open-faced variants for the five fighters. The steel vault, embossed
// brow, cheek hinges and flared rim use the portrait's head frame. Shapes
// are built in centimetres and stored in game units in the equipment mesh.
struct Galea {
    int style;
    Tint plate,trim,lining;
    explicit Galea(int i):style(i){
        constexpr Tint metals[]={Steel,Brass,Steel,Iron,Gilt};
        constexpr Tint borders[]={Brass,Gilt,Edge,Gilt,Edge};
        constexpr Tint fabric[]={0x673328,0x8b281f,0x273745,0x594232,0x64162b};
        plate=metals[i];trim=borders[i];lining=fabric[i];
    }
    template<class Surface>
    static void sheet(Mesh& m,int w,int h,const Surface& point,Tint color,bool flip=false){
        for(int i=0;i<w;i++)for(int j=0;j<h;j++){
            auto vertex=[&](int x,int y){
                float s=float(x)/w,t=float(y)/h;
                V du=point(s+.003f,t)-point(s-.003f,t);
                V dv=point(s,t+.003f)-point(s,t-.003f);
                if(du.len()<.00001f)du=point(s+.003f,t+.001f)-point(s-.003f,t+.001f);
                V n=cross(du*100.f,dv*100.f).unit();
                m.put(point(s,t)*.01f,flip?n*(-1.f):n,color);
            };
            auto tri=[&](int a,int b,int c,int d,int e,int f){
                if(a!=c&&b==d&&b==0&&(point(float(a)/w,0)-point(float(c)/w,0)).len()<.00001f)return;
                vertex(a,b);
                if(flip){vertex(e,f);vertex(c,d);}
                else {vertex(c,d);vertex(e,f);}
            };
            tri(i,j,i+1,j,i+1,j+1);tri(i,j,i+1,j+1,i,j+1);
        }
    }
    static void bead(Mesh& m,V a,V b,float r,float end,Tint tint,int sides=8){
        V axis=fabsf((b-a).unit().y)>.9f?Up:V{0,1,0};
        m.rod(a*.01f,b*.01f,r*.01f,end*.01f,tint,sides,axis);
    }
    static void stud(Mesh& m,V point,V axis,float radius,Tint tint){
        axis=axis.unit()*radius;
        bead(m,point-axis*.15f,point+axis*.19f,radius,radius,tint,12);
        bead(m,point+axis*.19f,point+axis*.67f,radius*.79f,radius*.5f,tint,10);
    }
    V brow(float a,float h,float offset=0)const{
        float flute=.068f*sinf(a*32.f+1.1f*h);
        return {(12.36f+offset+flute)*cosf(a)+.54f,
                (9.48f+offset+flute)*sinf(a),9.4f+h+.57f*cosf(a)-.42f*sq(sinf(a))};
    }
    void helmet(Mesh& m)const{
        auto dome=[&](float u,float t){
            float a=Tau*u,b=t*1.569f;
            V edge=brow(a,1.55f,-.22f);
            float groove=.115f*sq(cosf(a*(style==4?10.f:6.f)))*sinf(b*2.f);
            return V{ (edge.x+groove*cosf(a))*cosf(b)-.8f*sinf(b),
                     (edge.y+groove*sinf(a))*cosf(b),
                     edge.z+(18.58f-edge.z)*sinf(b) };
        };
        sheet(m,96,15,dome,plate);
        for(int l=0;l<5;l++){
            constexpr float heights[]={-.23f,.0f,.33f,1.45f,1.68f,1.86f};
            constexpr float offsets[]={-.33f,.35f,.33f,.025f,.33f,-.48f};
            sheet(m,96,1,[&](float u,float t){
                return brow(Tau*u,heights[l]+(heights[l+1]-heights[l])*t,
                    offsets[l]+(offsets[l+1]-offsets[l])*t);
            },l==2?plate:trim);
        }
        for(int i=0;i<36;i++){
            float a=(i+.5f)*Tau/36.f;
            V p=brow(a,.87f,.24f);
            if(i%3==1)stud(m,p,dir(a),.49f,trim);
            else {
                V end=brow(a+(i%3==2?.096f:-.096f),1.28f,.21f);
                bead(m,p-Up*.32f,end,.18f,.045f,trim,6);
            }
        }
        // Rounded brim. Sweep the rear down over the nape, then roll the rim.
        float extension=style==1?4.9f:style==3?3.7f:style==4?2.7f:1.35f;
        auto brim=[&](float u,float t){
            float a=u*Tau;
            float back=cap(-cosf(a));
            float flare=(extension+4.15f*back)*t;
            V p=brow(a,.04f,flare);
            p.z+=.51f*sinf(t*3.55f)-t*t*(.42f+2.31f*back);
            return p;
        };
        sheet(m,96,5,brim,plate,true);
        for(int i=0;i<72;i++)bead(m,brim(i/72.f,1),brim((i+1)/72.f,1),.205f,.205f,trim);
        auto nape=[&](float u,float t){
            float a=1.28f+(Tau-2.56f)*u;
            V p=brow(a,0,-.26f);
            p.x-=1.23f*t;p.y-=sinf(a)*.57f*t;
            p.z-=t*(13.5f+1.46f*sq(cosf(a)));
            return p;
        };
        sheet(m,55,6,nape,plate,true);
        for(int i=0;i<55;i++)bead(m,nape(i/55.f,1),nape((i+1)/55.f,1),.23f,.23f,trim);
        for(float side:{-1.f,1.f}){
            auto cheek=[&](float u,float t){
                // Recess at the eye and taper over the mandibular angle.
                float edge=7.96f+3.51f*sinf(t*1.91f)-3.53f*t*t-2.82f*expf(-sq((t-.25f)/.13f));
                float x=-2.62f+t*5.13f+edge*u;
                float z=9.14f-15.63f*t+.91f*sinf(u*Tau*.5f)*t*t+.28f*cosf(u*4.6f);
                float y=9.36f+.26f*sinf(t*4.f)-.0324f*sq(x-1.56f)-1.21f*t*t;
                return V{x,side*y,z};
            };
            sheet(m,18,28,cheek,plate,side<0);
            for(int i=0;i<28;i++){
                float t=i/28.f,b=(i+1)/28.f;
                for(float u:{0.f,1.f})bead(m,cheek(u,t),cheek(u,b),.21f,.21f,trim);
            }
            for(int i=0;i<18;i++)bead(m,cheek(i/18.f,1),cheek((i+1)/18.f,1),.25f,.25f,trim);
            V ear=cheek(.37f,.254f);
            V out={-.04f,side,0};
            bead(m,ear-out*.45f,ear+out*.71f,2.92f,2.74f,trim,36);
            bead(m,ear+out*.7f,ear+out*.94f,2.41f,2.34f,Dark,28);
            stud(m,ear+out*.93f,out,1.28f,trim);
            for(int i=0;i<10;i++){
                V ray=V{cosf(i*Tau/10),0,sinf(i*Tau/10)};
                stud(m,ear+ray*1.9f+out*.97f,out,.28f,trim);
            }
            for(int row=0;row<4;row++)for(int k=0;k<3;k++){
                auto mark=cheek(.22f+.24f*k+.09f*(row%2),.56f+.103f*row);
                auto axis=(out+V{(mark.x-1.56f)*.066f,0,-.14f}).unit();
                bead(m,mark-axis*.03f,mark+axis*.095f,.39f,.34f,trim,10);
                bead(m,mark+axis*.09f,mark+axis*.102f,.296f,.295f,Black,10);
            }
        }
        crest(m);
    }
    void crest(Mesh& m)const{
        const float size[]={1.7f,7.9f,4.5f,6.9f,9.75f};
        auto rail=[&](float u,float t){
            float a=-1.12f+u*2.52f;
            float arch=.17f+.83f*sinf(u*Tau*.5f);
            float length=size[style]*arch*t;
            return V{-.31f-(12.2f+length*.75f)*sinf(a)-length*.35f,0,
                10.91f+(7.11f+length)*cosf(a)+.48f*t};
        };
        for(float side:{-1.f,1.f}){
            auto web=[&](float s,float t){
                V p=rail(s,t);p.y=side*(.92f-.53f*t);return p;
            };
            sheet(m,40,5,web,style==4?Gilt:plate,side<0);
            for(int k=0;k<40;k++){
                float a=k/40.f,b=(k+1)/40.f;
                bead(m,web(a,1.f),web(b,1.f),.46f,.46f,trim);
                if(k%3==0)stud(m,web(a,.62f),{0,side,0},.32f,trim);
            }
        }
        if(style!=1&&style!=4)return;
        Dice noise{981u+unsigned(style)};
        for(int k=0;k<87;k++){
            float a=.036f+.945f*float(k)/87;
            V root=rail(a,.98f);
            for(int j=-2;j<=2;j++){
                float bend=1.16f+noise.roll()*.77f;
                V base=root+V{0,j*.154f,0};
                V tip=base+(root-rail(a,.06f))*bend+V{-4.65f-a*3.76f,.42f*j,(2.f-a*3.7f)*noise.roll()};
                V mid=mix(base,tip,.52f)+Up*(1.34f+.78f*a);
                Tint color=shade(style==4?Wine:0x413027,.57f+noise.roll()*.48f);
                bead(m,base,mid,.22f,.28f,color,4);
                bead(m,mid,tip,.28f,.019f,color,4);
            }
        }
    }

    // Soft backing around the neck. The inner fold rolls in under the
    // jaw and the lower fold spans the entire shoulder opening.
    void focale(Mesh& m)const{
        auto fold=[](float u,float t){
            float a=Tau*u;
            float forward=cosf(a),side=sinf(a);
            float c=sinf(t*24.6f+1.14f*sinf(2*a)+.46f*cosf(3*a+t*2.8f));
            float twist=.41f*sinf(a*13+t*1.9f)+.21f*cosf(a*26+t*1.8f);
            float pleat=c*.49f+(.34f+t*.66f)*twist;
            float x=6.93f+14.34f*t+pleat;
            float y=7.86f+20.35f*t+pleat;
            float h=8.43f-6.82f*t-13.f*t*t*sq(forward)+1.05f*sinf(a-1.38f)-.94f*sinf(t*Tau)+.21f*c;
            return V{(x-.48f)*forward-.69f,side*y,h};
        };
        auto inside=[&](float u,float t){
            V top=fold(u,0);
            return mix(V{-1.4f,0,8.71f},top,t)+Up*(.42f*sinf(Tau*t*.5f));
        };
        sheet(m,96,7,inside,shade(lining,.76f),true);
        sheet(m,128,42,fold,lining,true);
        for(float t:{.027f,.745f,.833f,.957f}){
            for(int k=0;k<112;k++){
                V a=fold(k/112.f,t),b=fold((k+1)/112.f,t);
                float r=t>.9f?.33f:.145f;
                bead(m,a,b,r,r,t>.9f?Leather:trim);
            }
        }
        float u=.897f;
        V p=fold(u,.62f),axis={.61f,-.52f,.84f};
        axis=axis.unit();
        stud(m,p,axis,2.69f,trim);
        stud(m,p+axis*1.69f,axis,1.29f,plate);
    }
};
}
