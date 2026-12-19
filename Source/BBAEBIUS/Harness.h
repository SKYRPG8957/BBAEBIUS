#pragma once
#include <initializer_list>
#include "Arms.h"
#include "ShinGuard.h"
#include "SwordSleeve.h"
#include "CampaignBelt.h"
#include "ShellCorslet.h"
#include "Caliga.h"

namespace Sand {
// Local bind-space fittings, in metres. Each articulated guard has its own
// socket. The shield, weapon and their combat reach remain independent.
namespace Harness {
constexpr Tint Saddle=0x61321e,DarkHide=0x36231a,Stitch=0xc79a66,Red=0x692328;

inline void stud(Mesh& m,V p,V normal,float radius){
    V d=normal.unit();
    m.rod(p,p+d*.0035f,radius,radius*.8f,Brass,10);
    m.rod(p+d*.0035f,p+d*.006f,radius*.8f,radius*.25f,Gilt,10);
}
// Clear the woven shoulders, especially the shoulder blades. The strap
// follows the same contour so its ends remain on the shell.
inline void easeShoulders(Mesh& m,int first){
    for(int i=first;i<m.size;++i){
        auto& v=m.data[i];
        const float amount=v.p.x<0?.19f:.042f;
        const float y=cap((fabsf(v.p.y)-.112f)/.064f);
        const float z=cap((v.p.z-.147f)/.116f);
        const float wy=y*y*(3-2*y),wz=z*z*(3-2*z);
        const float scale=1+amount*wy*wz;
        const float dy=amount*v.p.x*wz*6*y*(1-y)*copysignf(1,v.p.y)/.064f;
        const float dz=amount*v.p.x*wy*6*z*(1-z)/.116f;
        v.p.x*=scale;
        const float nx=v.n.x/scale;
        v.n=V{nx,v.n.y-nx*dy,v.n.z-nx*dz}.unit();
    }
}
inline V chest(float a,float t,float lift);
inline void crossbelt(Mesh& m){
    const int first=m.size;
    // The diagonal passes over the right clavicle, leaving the face and left arm unobstructed.
    constexpr V path[]={
        {.137f,-.188f,-.082f},{.188f,-.13f,-.036f},{.223f,-.056f,.049f},
        {.198f,.013f,.118f},{.211f,.092f,.176f},{.202f,.144f,.232f},
        {.167f,.174f,.294f},{.118f,.183f,.352f},{.061f,.186f,.389f},
        {-.022f,.18f,.412f},{-.096f,.174f,.395f},{-.146f,.169f,.344f},
        {-.167f,.143f,.29f},{-.169f,.067f,.221f},{-.148f,-.016f,.148f},
        {-.151f,-.103f,.06f},{-.131f,-.163f,-.029f},{-.072f,-.218f,-.069f},
        {0,-.237f,-.074f},{.081f,-.222f,-.078f}};
    constexpr int n=int(sizeof(path)/sizeof(path[0]));
    V side[n],normal[n];
    for(int i=0;i<n;++i){
        V along=(path[(i+1)%n]-path[(i+n-1)%n]).unit();
        V away=path[i];away.x-=.027f;
        away.y*=i>=5&&i<=12?.35f:.82f;
        away.z=cap((away.z-.296f)*2);
        side[i]=cross(away,along).unit();
        normal[i]=cross(along,side[i]).unit();
    }
    for(int i=0;i<n;++i){
        int j=(i+1)%n;
        auto at=[&](int k,float offset,float r=0.f){
            V p=path[k]+side[k]*offset;
            if(k>=11&&k<=16){
                // Lay both edges of the baldric on the fitted back. A single
                // normal offset leaves the lower edge suspended in midair.
                float phi=Tau*.5f-asinf(cap(p.y/.24f,-.94f,.94f));
                V q{};
                for(int pass=0;pass<5;++pass){
                    float t=cap((p.z+.126f)/(chest(phi,1,0).z+.126f));
                    q=chest(phi,t,0);
                    phi+=(q.y-p.y)/fmaxf(.065f,.24f*fabsf(cosf(phi)));
                }
                p.x=q.x-(p.z<.10f?.021f:.009f)-r;
                return p;
            }
            return p+normal[k]*(r+(k>=2&&k<=6?.019f:.008f));
        };
        for(float d:{-.007f,.003f})
            m.quad(at(i,-.036f,d),at(j,-.036f,d),at(j,.036f,d),at(i,.036f,d),d>0?Saddle:DarkHide);
        for(float s:{-1.f,1.f}){
            float x=.036f*s;
            m.quad(at(i,x,-.007f),at(j,x,-.007f),at(j,x,.003f),at(i,x,.003f),DarkHide);
            m.rod(at(i,.03f*s,.004f),at(j,.03f*s,.004f),.0022f,.0022f,Stitch,6);
            if(i%2==1)stud(m,at(i,.019f*s,.005f),normal[i],.004f);
        }
    }
    V p=path[4]+normal[4]*.023f;
    m.rod(p,p+normal[4]*.01f,.052f,.05f,Brass,32,Up);
    m.rod(p+normal[4]*.01f,p+normal[4]*.014f,.044f,.043f,Iron,32,Up);
    stud(m,p+normal[4]*.013f,normal[4],.023f);
    for(int i=0;i<10;++i){
        float a=i*Tau/10;
        V edge=side[4]*cosf(a)+cross(normal[4],side[4])*sinf(a);
        stud(m,p+edge*.035f+normal[4]*.014f,normal[4],.003f);
    }
    easeShoulders(m,first);
}
// SK_Minwoo's rest bones are aligned with the component axes. All positions
// are socket-local metres. Never rescale a bone, an IK target or a hit shape.
constexpr V UpperArm={-.037f,.082f,-.297f},Forearm={.122f,.022f,-.291f};
constexpr V Hip={-.004f,.143f,-.016f},Knee={.034f,.143f,-.395f};
constexpr V Waist={.034f,0,.035f};

// Fit a tapered cross-section and keep smooth normals perpendicular to it.
// dx and dy are derivatives of the new X and Y with respect to the old Z.
inline void section(Vertex& v,float x,float y,float z,float sx,float sy,float sz,float dx,float dy){
    const float nx=v.n.x/sx,ny=v.n.y/sy;
    v.n=V{nx,ny,(v.n.z-dx*nx-dy*ny)/sz}.unit();
    v.p={x,y,z};
}

// Q1. Keep the ankle reference fixed. The back straps need extra space over
// the gastrocnemius, while the patella and toe-side cutout stay forward.
inline void greave(Mesh& m,bool right,int style,bool heavy,bool broken=false){
    const int first=m.size;
    const auto fit=ShinGuard::build(m,right,style<0?(heavy?4:0):unsigned(style),broken);
    const float slope=fit.ankle.x/fit.ankle.z;
    for(int i=first;i<m.size;++i){
        auto& v=m.data[i];
        const V p=v.p;
        const float axis=p.z*slope;
        // Fit the two rear straps independently. They pass over the narrow
        // Achilles and the widest part of the calf respectively.
        const float t=cap((p.z+.276f)/.137f),dt=t>0&&t<1?1/.137f:0;
        const float u=cap((p.z+.128f)/.094f),du=u>0&&u<1?1/.094f:0;
        const float side=right?1.f:-1.f;
        // On a bent ankle the skinned outer calf moves with both the foot
        // and the shin. Leave extra clearance along that edge of the shell.
        const bool outer=p.y*side>0;
        const float sx=p.x<axis?1.022f+.294f*t:1.015f;
        const float sy=1.011f+.129f*t+.020f*u+(outer?.10f-.055f*t:.025f*t);
        // The ankle-to-knee axis runs in front of the calf centre. Curve
        // the flanks back toward the muscle without widening the straps.
        const float bias=2.55f*(1-u);
        const float dx=slope*(1-sx)+(p.x<axis?.294f*dt*(p.x-axis):0)+2.55f*du*sq(p.y);
        const float dy=p.y*((outer?.074f:.154f)*dt+.020f*du)-side*.003f*dt;
        v.n.y+=2*bias*p.y*v.n.x/sx;
        section(v,axis+(p.x-axis)*sx-bias*sq(p.y),p.y*sy+side*(.006f-.003f*t),p.z,sx,sy,1,dx,dy);
    }
}

// S2. The stock heel is set behind this ankle and the front strap was
// inside the instep. Preserve the welt, studs and contact surface exactly.
inline void boot(Mesh& m,bool left){
    const int first=m.size;
    caliga(m,left);
    for(int i=first;i<m.size;++i){
        auto& v=m.data[i];
        const V p=v.p;
        if(p.z<=-.070f)continue;
        const float a=cap((p.z+.070f)/.044f),da=a<1?1/.044f:0;
        const float b=cap((.145f-p.x)/.084f),db=b>0&&b<1?-1/.084f:0;
        const float c=cap((p.x+.008f)/.055f),dc=c>0&&c<1?1/.055f:0;
        const float slope=cap(-p.z,0,.03f),change=p.z<0&&p.z>-.03f?-1.f:0.f;
        const float shift=.015f+.54f*c*slope;
        const float sx=1+a*(db*shift+b*.54f*dc*slope),sy=1-.052f*a;
        const float dx=b*(da*shift+a*.54f*c*change);
        section(v,p.x+a*b*shift,p.y*sy,p.z,sx,sy,1,dx,-.052f*da*p.y);
    }
}

// Q2. Build the two pieces once in bind space. Pivoting them separately
// keeps the elbow at the real joint when a strike, guard or ragdoll plays.
inline bool swordArm(Mesh& upper,Mesh& lower,bool broken=false){
    const int a=upper.size,b=lower.size;
    if(!swordSleeve(upper,lower,{},UpperArm,Forearm,{1,0,0},false,0,broken))return false;
    // Keep both ends of the open elbow seam coincident. Away from that
    // seam only the radius changes, leaving the cuff at the wrist socket.
    auto tailor=[](Mesh& part,int first,V bone,V elbow,float endScale){
        const V axis=bone.unit();
        for(int i=first;i<part.size;++i){
            auto& v=part.data[i];
            const V relative=v.p-elbow;
            const float u=dot(axis,relative);
            const V radial=relative-axis*u;
            const float t=cap((u-.027f)/.105f);
            const float blend=t*t*(3-2*t),rate=6*t*(1-t)/.105f;
            const float scale=1.18f+(endScale-1.18f)*blend;
            const float slope=(endScale-1.18f)*rate;
            const float stretch=1+.18f*(1-blend-u*rate);
            v.p=v.p+radial*(scale-1)+axis*(.18f*(1-blend)*u);
            const float correction=(dot(axis,v.n)*(scale-stretch)-slope*dot(radial,v.n))/stretch;
            v.n=(v.n+axis*correction).unit();
        }
    };
    for(int i=b;i<lower.size;++i)lower.data[i].p=lower.data[i].p-UpperArm;
    tailor(upper,a,UpperArm*(-1),UpperArm,1.35f);
    tailor(lower,b,Forearm,{},1.14f);
    return true;
}
inline void shieldArm(Mesh& m,bool plated){
    const V v={Forearm.x,-Forearm.y,Forearm.z};
    m.rod(v*.36f,v*.87f,.074f,.057f,plated?Iron:DarkHide,26);
    for(float t:{.38f,.79f})m.rod(v*t,v*(t+.046f),.091f-.036f*t,.089f-.036f*t,plated?Gilt:Red,26);
}

// Sections of the torso shell on spine_01. The upper row follows the
// armpits and dips at the sternum. A flattened ellipse leaves room over
// the shoulder blades without putting a circular hoop through the arms.
inline V chest(float a,float t,float lift=0.f){
    float x=cosf(a),y=sinf(a),s=fabsf(y);
    float arch=.311f+.081f*sinf(2.36f*s)-.168f*powf(s,8.f);
    if(x<0)arch+=.027f*(1-s);
    const float h=t*(arch+.126f)-.126f;
    float upper=cap((h-.055f)*6.1f),neck=cap((h-.217f)*6.9f);
    float width=.235f+.024f*upper-.043f*neck;
    float front=.175f+.018f*upper-.049f*neck;
    float center=.042f-.024f*upper-.025f*neck;
    float pad=.011f*upper*(1-neck)*sinf(s*3.14f);
    float round=x*(1+(.15f+.21f*upper)*y*y);
    float flute=.0011f*sinf(26*a+h*7)+.0016f*sinf(13*a-h*12);
    return {center+round*(front+pad+lift+flute),y*(width+lift+flute),h};
}
inline void leather(Mesh& m,bool rival){
    constexpr int count=64;
    const Tint lining=rival?0x331f1a:0x51191a;
    const Tint rim=0x9e6938;
    const Tint surface=rival?0x573923:0x57271b;
    for(int k=0;k<count;++k){
        float a=Tau*k/count,b=Tau*(k+1)/count;
        for(int j=0;j<9;++j){
            const float low=j/9.f,high=(j+1)/9.f;
            const auto hue=shade(surface,.91f+.045f*sinf(7.f*a)+.059f*high);
            m.quad(chest(a,low),chest(b,low),chest(b,high),chest(a,high),hue);
        }
        for(float t:{.16f,.925f,.992f}){
            m.rod(chest(a,t,.002f),chest(b,t,.002f),.0034f,.0034f,t>.95f?rim:DarkHide,6);
        }
        // Separate overlapping leather courses ride above the fitted lining.
        for(int j=0;j<4;++j){
            const float h=j*.117f+.025f,u=h+.134f;
            const Tint plate=shade(Saddle,.79f+.067f*j);
            m.quad(chest(a,h,.015f),chest(b,h,.015f),chest(b,u,.004f),chest(a,u,.004f),plate);
            m.quad(chest(a,h,.005f),chest(b,h,.005f),chest(b,h,.015f),chest(a,h,.015f),lining);
            m.quad(chest(a,h,.0157f),chest(b,h,.0157f),chest(b,h+.011f,.0148f),chest(a,h+.011f,.0148f),j==3?rim:lining);
            if(k%8==3)stud(m,chest(a,h+.046f,.012f),dir(a),.0047f);
        }
        if(k%3==1)stud(m,chest(a,.964f,.003f),dir(a),.0039f);
    }
    // A leather yoke joins front and back over each clavicle. The lining
    // remains visible at the neck, instead of closing it with a metal lid.
    for(float side:{-1.f,1.f}){
        auto section=[&](float a,float w){
            return V{-.009f+cosf(a)*(.147f+.023f*sinf(a)),side*(.143f+w+.015f*cosf(a)),
                .295f+.124f*sinf(a)-.14f*w*side};
        };
        for(int i=0;i<18;++i){
            float a=-.276f+3.712f*i/18,b=-.276f+3.712f*(i+1)/18;
            m.quad(section(a,-.041f*side),section(a,.041f*side),section(b,.041f*side),section(b,-.041f*side),lining);
            for(float w:{-.039f,.039f}){
                m.rod(section(a,w),section(b,w),.0034f,.0034f,rim,6);
            }
            if(i%4==0)stud(m,section(a,0),{cosf(a),0,sinf(a)},.008f);
        }
        for(int j=0;j<11;++j){
            float a=(.96f+.017f*sinf(j*.37f))*side;
            float t=j*.043f+.48f;
            m.rod(chest(a,t,.004f),chest(a,t+.044f,.004f),.006f,.006f,DarkHide,7);
            if(j%2==0)stud(m,chest(a,t,.008f),dir(a),.0048f);
        }
        // Small, stepped bronze leaves debossed either side of the breast.
        for(int j=0;j<7;++j){
            const float a=.083f+j*.10f,b=a+.061f,h=.56f+.037f*j;
            auto leaf=[&](float x,float u,float d){return chest(x*side,u,d);};
            const V root=leaf(a,h,.004f),tip=leaf(b+.023f,h+.115f,.004f);
            const V edge=leaf(b,h+.022f,.005f),inner=leaf(a-.017f,h+.086f,.005f);
            const V rib=leaf(.5f*(a+b),h+.058f,.012f);
            const V p=side>0?edge:inner,q=side>0?inner:edge;
            m.tri(root,p,rib,Brass);m.tri(p,tip,rib,rim);
            m.tri(tip,q,rib,Brass);m.tri(q,root,rib,0x845432);
        }
    }
    stud(m,chest(0,.525f,.011f),{1,0,0},.015f);
}

// S1. The waist of the team shell sits farther back and higher than
// Minwoo's sash. Taper this adjustment away toward the shoulder openings.
inline void cuirass(Mesh& m,bool plated,int style,bool field=false){
    const int first=m.size;
    if(!plated||!shellCorslet(m,style,field)){
        leather(m,style>=0);
        easeShoulders(m,first);
        return;
    }
    for(int i=first;i<m.size;++i){
        auto& v=m.data[i];
        const V p=v.p;
        const float f=cap((.196f-p.z)*4.7f);
        const float slope=f>0&&f<1?-4.7f:0;
        const float sx=1.035f+.225f*f,sy=1.03f+.30f*f*f;
        section(v,.020f+.021f*f+sx*p.x,sy*p.y,1.25f*p.z-.004f-.007f*f,
            sx,sy,1.25f-.007f*slope,(.021f+.225f*p.x)*slope,.60f*p.y*f*slope);
    }
    easeShoulders(m,first);
}

// Underdress in two halves. A broad inner seam covers the cloth between
// the hips in the bind pose without welding the two moving thighs together.
inline void lining(Mesh& m,bool right,bool rival){
    const float s=right?1.f:-1.f;
    auto ring=[&](float a,float t){
        const float c=cosf(a),y=sinf(a);
        const float fold=.002f*(1+t)*cosf(11*a+1.5f*t);
        const float x=.036f+.010f*t;
        const float overlap=.81f*sq(sq(fminf(0,y)))*cap(1.4f-2*t);
        return V{x+c*(.160f-.012f*t+fold)*(1+.65f*y*y+overlap),
            s*(y*(.138f+.008f*t+fold)-.024f),.048f-.372f*t+.003f*sinf(8*a+.47f)*t};
    };
    const Tint dye=rival?0x63322a:0x8b2825;
    constexpr float t[]={0,.25f,.50f,.75f,.933f,.955f,1};
    for(int i=0;i<48;++i){
        float a=Tau*i/48,b=Tau*(i+1)/48;
        for(int j=0;j<6;++j){
            V p=ring(a,t[j]),q=ring(a,t[j+1]),r=ring(b,t[j+1]),u=ring(b,t[j]);
            const Tint c=j==4?0xb57c46:shade(dye,.91f+.08f*cosf(11*a));
            if(right)m.quad(p,q,r,u,c);
            else m.quad(p,u,r,q,c);
        }
    }
}

// R2. The belt stays on the pelvis. Split the issued panels at centre
// front and back, rebase each half onto its own hip and preserve all rivets.
// This also lets the existing limb separation path carry the right mesh.
inline void belt(Mesh& waist,Mesh& left,Mesh& right,bool rival){
    auto leg=[](float side){
        return CampaignBelt::Thigh{V{Hip.x,side*Hip.y,Hip.z}-Waist,
            V{Knee.x,side*Knee.y,Knee.z}-Waist,.124f};
    };
    const int first=waist.size;
    const auto fit=CampaignBelt::build(waist,leg(-1),leg(1),.272f,.202f);
    for(int i=first;i<fit.firstPanel;++i)waist.data[i].p=waist.data[i].p+Waist;
    // CampaignBelt emits the same number of vertices for each complete panel.
    const int perPanel=(waist.size-fit.firstPanel)/CampaignBelt::Count;
    for(int i=0;i<CampaignBelt::Count;++i){
        const auto& panel=fit.panels[i];
        const bool positive=panel.anchor.y>0;
        const V offset=leg(positive?1.f:-1.f).hip*(-1);
        auto& side=positive?right:left;
        // Once a strip is carried by the thigh, the original safety flare
        // for a pelvis-fixed strip is excessive. Hang it over the lining.
        V radial=V{panel.normal.x,panel.normal.y,0}.unit();
        float angle=-panel.angle-.078f*sq(radial.x);
        float c=cosf(angle),s=sinf(angle);
        auto turn=[&](V p){
            float r=dot(p,radial);
            return p+radial*((c-1)*r-s*p.z)+Up*(s*r+(c-1)*p.z);
        };
        for(int k=0;k<perPanel;++k){
            const auto& v=waist.data[fit.firstPanel+i*perPanel+k];
            side.put(turn(v.p-panel.anchor)+panel.anchor+offset,turn(v.n),v.color);
        }
    }
    waist.size=fit.firstPanel;
    // The original cloth is skinned to both pelvis and thigh. Overlap the
    // moving halves with a short pelvic lining for high steps and falls.
    auto hem=[](float a,float t){
        const float x=cosf(a),y=sinf(a);
        return V{.032f+x*(.163f+.011f*t)*(1+.44f*y*y),y*(.239f+.008f*t),
            .023f-t*(.186f-.033f*x)};
    };
    for(int i=0;i<48;++i){
        const float a=Tau*i/48,b=Tau*(i+1)/48;
        waist.quad(hem(a,0),hem(a,1),hem(b,1),hem(b,0),rival?0x592d24:0x762222);
    }
    lining(left,false,rival);
    lining(right,true,rival);
}
} // namespace Harness
} // namespace Sand
