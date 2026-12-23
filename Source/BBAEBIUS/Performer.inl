#include "CourtDress.h"
#include "ArenaForge.h"
#include "WoundSurface.h"
#include <type_traits>

namespace Sand {
// Release the combat-ready arm IK as the knees give way. Keep the underlying
// idle take, grip and ground clearance. Breath must not re-raise the board.
inline float cowerCarry(const CombatStep::Pose& pose,float ready){
    return pose.cower>0?ready*(1.f-pose.duck):ready;
}
// The existing Littoral41 takes have a loading pose and a planted finish.
// Keep the proxy on the fighter's motion clock even after immunity expires.
struct EvadeBlend {
    float elapsed=0,source=0,gaitRate=0;
    static float ease(float u){return u*u*(3-2*u);}
    static float phase(const Fighter& f){
        const float t=f.evadePhase();
        return t+(ease(t)-t)*(f.evade.roll?.40f:.28f);
    }
    void begin(float outgoing){elapsed=0;source=outgoing;}
    float step(float dt,bool entering,bool roll,bool fromGait,bool fromEvade,
               float span,float& outgoing){
        const float seconds=entering?(roll?.105f:.085f):(roll?.14f:.115f);
        elapsed=fminf(seconds,elapsed+fmaxf(dt,0));
        const float u=elapsed/seconds,alpha=ease(u);
        if(fromGait&&span>0){
            // Integrate the outgoing foot's fading cadence. A held launch
            // frame makes the trailing shoe slide along the sand.
            const float travel=elapsed*(1-u*u+.5f*u*u*u);
            const float cycle=source/span+gaitRate*travel;
            outgoing=(cycle-floorf(cycle))*span;
        }else if(fromEvade){
            outgoing=source+(span-source)*alpha;
        }
        return alpha;
    }
};
// The six combat portraits share the skull pins used for the king's speech.
// A combat collar is the last 32-sided neck_01 strip built in Armory.inl.
struct CastNeck {
    using Profile=Court::Throat;
    // Armory's top strip is a capped, tapered 32-gon. Seat the throat
    // inside that cap. Stretching it out to the 19.4 cm armour diameter
    // makes an upward-facing shelf with a strong grazing highlight.
    static constexpr float Seat=-.020f;
    static V collar(int i){
        const auto n=dir(Tau*i/Profile::Sides);
        return {.003f+.067f*n.x,.069f*n.y,Seat};
    }
    static V turn(V p,V axis){
        return axis*p.x+axis.right()*p.y+Up*p.z;
    }
    // Interpolating the endpoints in a straight line shortens the throat
    // on the inside of a turn. Untwist the rim, loft the skin, then restore
    // the yaw gradually along the neck. Keep both end rings pinned.
    struct Frame {
        V centre,undo,slice[Profile::Rows+1];
        Frame(V origin,float yaw):centre(origin),undo(dir(yaw)){
            for(int j=0;j<=Profile::Rows;++j)slice[j]=dir(-yaw*j/Profile::Rows);
        }
    };
    struct Pattern {
        V shape[Profile::Count]{},edge[Profile::Sides]{};
        Pattern(){
            for(int i=0;i<Profile::Sides;++i){
                const float a=Tau*i/Profile::Sides;
                edge[i]=collar(i);
                for(int j=0;j<=Profile::Rows;++j)
                    shape[Profile::offset(i,j)]=Profile::section({},{},dir(a),a,float(j)/Profile::Rows);
            }
        }
    };
    static const Pattern& pattern(){
        static const Pattern p;
        return p;
    }
    static V surface(int i,int row,V jaw,V straight,const Frame& frame){
        const float t=float(row)/Profile::Rows;
        const V local=mix(jaw,straight,t)+pattern().shape[Profile::offset(i,row)];
        return turn(local,frame.slice[row])+frame.centre*t;
    }
};

// Patterns for the Littoral41 rig. Measurements are local metres. Only
// attached clothing changes size. The rig, reach and physics asset do not.
struct RivalDress {
    static constexpr int Champion=32;
    static bool applies(int style,int gear,bool extra,bool ally){
        return style>=0&&style<10&&!(gear&8)&&!extra&&!ally;
    }
    School school;
    bool champion;
    float depth,chest,waist,hem;
    int left,right; // overlapping shoulder plates
    Tint cloth,edge,plate;
    static RivalDress cut(School school,int gear){
        if(ArenaKit::active(gear)){
            const auto dye=ArenaForge::colors(gear);
            RivalDress dress=cut(dye.helmet,0);
            dress.cloth=dye.cloth;dress.edge=dye.trim;dress.plate=dye.plate;
            const int type=ArenaKit::type(gear);
            if(type==4){dress.depth=1.07f;dress.chest=1.08f;dress.left=3;dress.right=1;}
            if(type==5){dress.depth=1.02f;dress.chest=1.01f;dress.hem=.91f;dress.left=1;dress.right=0;}
            return dress;
        }
        if(gear&Champion)return {school,true,1.14f,1.16f,1.09f,1.13f,4,4,0x64203d,Gold,0x4c6657};
        switch(school){
        case School::Murmillo:    return {school,false,1.09f,1.12f,1.05f,1.05f,2,3,0x77292a,Brass,Iron};
        case School::Thraex:      return {school,false,1.02f,1.01f,.96f,.89f,0,2,0x533c2a,Silver,0x556274};
        case School::Hoplomachus: return {school,false,1.04f,1.035f,.985f,.96f,1,1,0x293d42,Brass,0x4c6657};
        case School::Retiarius:   return {school,false,.99f,.96f,.947f,.83f,1,0,0x873e23,Brass,0x9d6737};
        case School::Secutor:     return {school,false,1.115f,1.06f,1.095f,1.01f,2,2,0x45222f,Gold,Brass};
        case School::Slinger:     return {school,false,1.01f,.98f,.965f,.90f,0,0,0x605031,Brass,Iron};
        default:                  return {school,false,1.04f,1.04f,1,1,0,1,0x572424,Brass,Iron};
        }
    }
    static float ease(float v){v=cap(v);return v*v*(3-2*v);}
    // Smooth normals at the cut edges, independent of tessellation. Sweep
    // from the top of the lining to its hem. Reverse the winding on
    // the return lip of a rolled edge.
    template<class Surface>
    static void panel(Mesh& m,int cols,int rows,Surface sample,Tint colour,bool reverse=false){
        std::vector<Vertex> prev(cols+1);
        for(int j=0;j<=rows;++j){
            Vertex a{},b{};
            for(int i=0;i<=cols;++i){
                const float u=float(i)/cols,v=float(j)/rows,duStep=.33f/cols,dvStep=.33f/rows;
                const V du=sample(u+duStep,v)-sample(u-duStep,v);
                const V dv=sample(u,v+dvStep)-sample(u,v-dvStep);
                const V n=cross(dv*1000,du*(reverse?-1000.f:1000.f)).unit();
                Vertex p{sample(u,v),n,colour};
                if(i&&j){
                    auto emit=[&](Vertex x){m.put(x.p,x.n,x.color);};
                    const Vertex x=reverse?prev[i]:b,y=reverse?b:prev[i];
                    emit(a);emit(x);emit(p);emit(a);emit(p);emit(y);
                }
                a=prev[i];prev[i]=b=p;
            }
        }
    }
    // Mesh::tri has a floor for almost-degenerate triangle normals. A
    // punched rivet head is intentionally narrower than that floor.
    void rivet(Mesh& m,V p,V n)const{
        const int first=m.size;
        m.rod(p-n*.0015f,p+n*.004f,.0054f,.0033f,edge,8);
        for(int i=first;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
    }
    template<class Surface>
    static void crown(Mesh& m,Surface top,Tint tint){
        const V centre=(top(0,0)+top(.5f,0))*.5f;
        for(int i=0;i<40;++i){
            m.put(centre,Up,tint);
            m.put(top(i/40.f,0),Up,tint);
            m.put(top((i+1)/40.f,0),Up,tint);
        }
    }
    // A low V at the breast rises over the trapezius at the back.
    // Subtle tension folds spread towards the two shoulder seams.
    V yoke(float a,float t)const{
        const float c=cosf(a),s=sinf(a),front=fmaxf(c,0.f),back=fmaxf(-c,0.f);
        const float ridge=.004f*sinf(18*a+3*t+.42f*sinf(7*a))+.002f*sinf(33*a-1.2f*t);
        const float pleat=ridge*(.25f+.75f*t);
        const float notch=.046f*powf(front,6.f)+.027f*front;
        const float fall=sinf(t*Tau*.25f),slope=1-cosf(t*Tau*.25f);
        const float x=.084f+.067f*fall+.026f*fabsf(s)*fall+pleat;
        const float y=.087f+(.174f+.018f*(chest-1))*fall+pleat;
        const float z=.077f-notch+.004f*back-
            (.160f-.041f*front-.055f*s*s)*slope-(.011f+.013f*back)*fall+pleat;
        return {c*x+back*(.014f*fall-.007f),s*y,z};
    }
    // The inner facing rides the neck. The outer collar below rides the
    // breastplate. They overlap under the rolling edge, including when a
    // stride raises the throat relative to the shoulder line.
    void facing(Mesh& m)const{
        panel(m,48,7,[&](float u,float t){
            const float a=Tau*u,c=cosf(a),s=sinf(a);
            const float front=fmaxf(c,0.f);
            const float f=.0018f*sinf(9*a+2*t)*sinf(t*Tau*.5f);
            const float z=.055f-.033f*sq(front)-.096f*t+.003f*sinf(a*3);
            const float r=.057f+.068f*t+f;
            return V{.003f+c*r,s*(r+.008f),z};
        },cloth);
    }
    void mantle(Mesh& m)const{
        panel(m,72,13,[&](float u,float v){return yoke(Tau*u,v);},cloth);
        // Turn the inner edge into the throat so looking down the opening
        // never reveals a paper-thin front or an exposed flat metal cap.
        panel(m,72,3,[&](float u,float t){
            const V p=yoke(Tau*u,0);
            return p*(1-.31f*t)-Up*(.043f*t);
        },0x382121,true);
        for(int line=0;line<2;++line){
            panel(m,72,4,[&](float u,float v){
                const float a=Tau*u,t=line?.115f+v*.023f:v*.069f;
                return yoke(a,t)+(dir(a)*.47f+Up)*(.0006f+.0027f*sinf(Tau*.5f*v));
            },line?(champion?Gold:0x997148):0x492b20);
        }
        // A sewn leather reinforcement runs across each shoulder. Its
        // curved edge follows the cloth instead of spanning open air.
        for(float sign:{-1.f,1.f}){
            auto tab=[&](float u,float v){
                const float a=Tau*(.25f*sign+.175f*(2*u-1));
                const float t=.306f+.222f*v+.124f*(1-fabsf(sinf(a)));
                return yoke(a,t)+(dir(a)*.55f+Up)*(.004f+.003f*sinf(v*Tau*.5f));
            };
            panel(m,28,5,tab,Leather);
            for(float v:{.06f,.87f})panel(m,28,2,[&](float u,float h){
                return tab(u,v+.066f*h)+Up*.001f;
            },champion?Gold:0xb0804f);
            for(float u:{.135f,.23f,.77f,.865f}){
                V p=tab(u,.5f),n=(dir(Tau*(.25f*sign+.175f*(2*u-1)))+Up).unit();
                rivet(m,p,n);
            }
        }
    }
    // Outer sleeve in upperarm space. The cap remains seated when that
    // arm is lifted above horizontal, or detached by Separate().
    float radius(int layers)const{
        return .125f+.006f*layers+(champion?.008f:school==School::Murmillo?.008f:0);
    }
    V dome(float sign,float a,float angle,float width)const{
        const float c=cosf(a),s=sinf(a),o=s*sign;
        const float r=width*sinf(angle);
        const float top=cosf(angle);
        return {c*r+.007f*top,
            s*r+sign*(.008f-.019f*top),
            top*(width+.014f)-.002f+.014f*o*sinf(angle)};
    }
    void shoulder(Mesh& m,float sign)const{
        const int layers=sign<0?left:right;
        const float width=radius(layers);
        const bool high=sign<0&&school==School::Retiarius&&!champion;
        const bool shortSleeve=!champion&&(school==School::Thraex||school==School::Retiarius);
        const float length=sign>0?(shortSleeve?1.83f:2.01f):shortSleeve?1.92f:layers==0?2.36f:2.27f;
        auto sleeve=[&](float u,float t){
            const float a=Tau*u;
            const float p=.067f+(length-.067f)*t;
            const float folds=sinf(p)*(.0021f*sinf(12*a+t*4)+.0013f*sinf(16*a-3*t));
            V pos=dome(sign,a,p,.113f+folds+.012f*ease((t-.73f)*4));
            if(t>.64f)pos.z-=.012f*ease((t-.64f)*3);
            // The manica is centred along the 3.7 / 8.2 / 29.7 cm
            // upper-arm axis. Keep a full cuff around its 12.1 cm rim.
            if(sign>0){
                V cuff=dir(a)*(.132f+folds)+V{pos.z*.125f,-pos.z*.276f,pos.z};
                pos=mix(pos,cuff,ease((t-.39f)*3.6f));
            }
            return pos;
        };
        crown(m,sleeve,cloth);
        panel(m,40,16,sleeve,cloth);
        for(int k=0;k<2;++k)panel(m,40,3,[&](float u,float v){
            return sleeve(u,(k?.965f:.906f)+.035f*v)+dir(Tau*u)*(.001f+.003f*sinf(v*Tau*.5f));
        },k?0x45221b:0xbb8c54);
        if(!layers)return;
        // Shingled scales. Shorten the inner edge by the armpit. A
        // flared, asymmetric galerus protects the net fighter's left side.
        for(int k=0;k<layers;++k){
            const float low=k?.76f+.30f*(k-1):.047f;
            const float span=k?.44f:layers==1?1.38f:.88f;
            auto scale=[&](float u,float t,float offset){
                const float a=Tau*u,lateral=sign*sinf(a);
                const float outer=ease((lateral+.4f)/1.2f);
                const float p=(low+span*t)*(.82f+.29f*outer);
                V q=dome(sign,a,p,width+(layers-k)*.003f+.004f*t*t+offset);
                const float roll=school==School::Murmillo?.015f:school==School::Secutor?.006f:0;
                q.y+=sign*roll*outer*sinf(p);
                if(high){
                    const float lift=outer*ease((p-.36f)*1.7f);
                    q.z+=.112f*lift;
                    q.y+=.028f*lift*sign;
                }
                return q;
            };
            if(!k)crown(m,[&](float u,float t){return scale(u,t,0);},plate);
            panel(m,40,k?5:10,[&](float u,float t){return scale(u,t,0);},plate);
            panel(m,40,1,[&](float u,float v){return scale(u,1,-.009f*v);},0x39241d);
            panel(m,40,4,[&](float u,float v){
                return scale(u,1-(1-v)*(k?.115f:.065f),.001f+.0025f*sinf(v*Tau*.5f));
            },edge);
            for(int i=0;i<12;i++){
                const float u=(i+.5f)/12;
                if(sign*sinf(Tau*u)<-.64f)continue;
                const float t=k?.63f:.82f;
                const V p=scale(u,t,0),n=(p-V{0,.004f*sign,0}).unit();
                rivet(m,p,n);
            }
        }
    }
    // A folded sash is seated under the belt and extends under the
    // cuirass. A torso recoil can otherwise expose the dark interior of
    // the shell for several frames while the hips stay planted.
    void sash(Mesh& m)const{
        panel(m,56,12,[&](float u,float t){
            const float a=Tau*u,c=cosf(a),s=sinf(a);
            const float fold=.0037f*sinf(22*t+2*s+.75f*cosf(3*a));
            const float r=.171f+.016f*t+fold;
            return V{.034f+c*r,s*(.225f+.036f*t+fold),.209f-.168f*t};
        },cloth);
    }
    // Overlaid phalera at CampaignBelt's actual buckle (3.4 cm forward,
    // 3.5 cm above pelvis, 20.2 cm belt depth). Nothing hangs from the
    // pelvis across a moving leg. Its width follows the cut of the belt.
    void buckle(Mesh& m)const{
        const int lobes=champion?12:school==School::Thraex?4:school==School::Murmillo?8:
            school==School::Retiarius?3:school==School::Secutor?6:5;
        const float w=champion?.084f:school==School::Retiarius?.049f:.060f;
        const float h=champion?.061f:school==School::Secutor?.043f:school==School::Hoplomachus?.047f:.037f;
        auto stamp=[&](float u,float r,float lift){
            const float a=Tau*u;
            const float flute=cosf(lobes*(a-Tau*.25f));
            const float relief=.007f*sq(1-r)+.003f*r*(1-r)*flute;
            const float radius=r*(1+.115f*r*flute);
            return V{.262f+relief+lift-.008f*r*r,w*radius*cosf(a),.035f+h*radius*sinf(a)};
        };
        panel(m,48,6,[&](float u,float v){return stamp(u,.09f+.91f*v,0);},champion?0x4c6657:plate);
        panel(m,48,2,[&](float u,float v){return stamp(u,1,-.024f*v);},Leather);
        for(float r:{.37f,.87f})panel(m,48,4,[&](float u,float t){
            return stamp(u,r+.114f*t,.0005f+.0035f*sinf(t*Tau*.5f));
        },edge);
        for(int k=0;k<lobes;++k){
            const float u=.25f+float(k)/lobes;
            rivet(m,stamp(u,.675f,0),{1,0,0});
        }
        const int first=m.size;
        m.rod({.265f,0,.035f},{.276f,0,.035f},.013f,.009f,edge,16);
        for(int i=first;i<m.size;++i)m.data[i].n=m.data[i].n.unit();
    }
    // The quilted lining follows the occiput and turns along the jaw.
    // The front is open from the temples down. Keep the portrait and its
    // throat seam visible while closing the space inside each cheek piece.
    void coif(Mesh& m)const{
        auto hood=[&](float u,float v,float lift=0.f){
            const float e=(2*u-1),a=Tau*.5f+e*(1.99f-.22f*v+.08f*sinf(v*4));
            const float s=sinf(a),c=cosf(a),q=1-e*e;
            const float fall=.148f+.039f*q+(champion?.016f:0);
            const float z=.124f-fall*v+.009f*sq(v)*cosf(12*a);
            const float fold=.0014f*cosf(14*u*Tau+v)+lift;
            const float radius=.096f+.003f*sinf(v*4)-.015f*ease((v-.61f)*2.6f);
            return V{c*(radius+.016f+fold)-.004f,s*(radius+fold),z};
        };
        panel(m,56,14,[&](float u,float v){return hood(u,v);},cloth);
        panel(m,56,3,[&](float u,float v){return hood(u,.943f+.057f*v,.001f+.002f*sinf(v*Tau*.5f));},Leather);
        for(float edgeU:{0.f,.973f})panel(m,4,16,[&](float u,float v){
            return hood(edgeU+.027f*u,v,.001f+.002f*sinf(u*Tau*.5f));
        },0x744328);
        // Draw the rear panels together at the nape. The laces follow the
        // same surface as the lining, including the pleats under the rim.
        for(float side:{-1.f,1.f}){
            panel(m,4,12,[&](float u,float t){
                const float centre=.5f+side*(.047f-.012f*t);
                return hood(centre+.034f*(u-.5f),.041f+.829f*t,.002f+.002f*sinf(Tau*.5f*u));
            },Leather);
            const int rows=champion?5:4;
            for(int i=0;i<rows;++i)panel(m,8,3,[&](float u,float t){
                const float v=.12f+.56f*(i+t*.146f+.87f*u)/rows;
                const float x=(u-.5f)*side*(.107f-v*.025f);
                return hood(.5f+x,v,.004f+.0016f*sinf(t*Tau*.5f)+.0012f*side*sinf(u*Tau*.5f));
            },champion?Gold:0xc19058,side<0);
        }
    }
};

// Harness::cuirass leaves a real opening in the plate. The detached
// sleeve carries the original cut plane. The remaining socket must sit
// outside the collapsed upper arm and follow the plate on spine_01.
struct ArmOpening {
    struct Frame { V point,normal,tangent; };
    V rim[4]{}; // back, front, underarm, top in the forged section
    bool filled=false;
    static bool accepts(int slot,bool separated,bool extra,bool plated,int bones,int lod){
        return slot==Arm&&separated&&!extra&&plated&&bones==65&&lod==0;
    }
    void sample(V p){
        // Search the two meridians through the centre of the unscaled
        // left aperture. Ignore the opposite side and the chest relief.
        if(!(p.y<-.145f&&p.y>-.34f&&p.z>.06f&&p.z<.37f&&fabsf(p.x)<.15f))return;
        constexpr V centre{.016f,0,.212f};
        const V d=p-centre;
        const bool side=fabsf(d.x)>fabsf(d.z);
        if(d.x*d.x+d.z*d.z<.056f*.056f)filled=true;
        if(fabsf(side?d.z:d.x)>.010f)return;
        const int i=side?(d.x>0?1:0):(d.z>0?3:2);
        const V old=rim[i]-centre;
        if(!rim[i].y||fabsf(side?d.x:d.z)<fabsf(side?old.x:old.z))rim[i]=p;
    }
    bool fit(V scale,V offset,V shoulder,V outward,V along,Frame& frame)const{
        const float r=WoundSurface::radius(Arm);
        if(filled||!(scale.x>.8f&&scale.y>.8f&&scale.z>.8f&&scale.x<1.3f&&scale.y<1.3f&&scale.z<1.3f&&
            offset.len()<.06f&&shoulder.y<-.20f&&shoulder.y>-.275f&&std::isfinite(shoulder.len())&&
            fabsf(outward.len()-1)<.001f&&fabsf(along.len()-1)<.001f&&fabsf(dot(outward,along))<.001f))return false;
        V p[4];
        for(int i=0;i<4;++i){
            if(!(rim[i].y<-.145f))return false;
            p[i]=offset+V{rim[i].x*scale.x,rim[i].y*scale.y,rim[i].z*scale.z};
        }
        const float x=(p[0].x+p[1].x)*.5f,z=(p[2].z+p[3].z)*.5f;
        const float side=(p[2].y+p[3].y)*.5f;
        if(!(p[1].x-p[0].x>2.6f*r&&p[3].z-p[2].z>2.6f*r&&
            fabsf(x-shoulder.x)<r&&fabsf(z-shoulder.z)<2*r&&fabsf(side-shoulder.y)<1.5f*r))return false;
        // Bias the centre toward the bind joint without clipping the top
        // lip. Keep the recessed face clear of the shoulder and seat the
        // existing 1.06r backing in the torso even on the widest harness.
        const V centre{x+cap(shoulder.x-x,-.2f*r,.2f*r),
            cap(side,shoulder.y-.44f*r,shoulder.y-.24f*r),z+cap(shoulder.z-z,-.3f*r,.3f*r)};
        const V normal=(V{0,-1,0}*.76f+outward*.24f).unit();
        V tangent=along-normal*dot(normal,along);
        if(tangent.len()<.1f)tangent=cross(Up,normal);
        frame={centre,normal,tangent.unit()};
        return true;
    }
};

// Detached surfaces are rigid in the piece's own frame. Only their
// colour ages. Rebuild on a visible change in wetness, not every tick.
struct LooseCut {
    enum class Change { Reuse, Upload, Fallback };
    float painted=-1;
    static float wet(float t){return 1.f/(1.f+.48f*t);}
    Change prepare(Mesh& scratch,bool attached,V p,V n,V x,int zone,float age,bool ankle,float section=0)const{
        if(!(age>=0&&std::isfinite(age)))return Change::Fallback;
        if(attached&&painted>=0&&age>=painted&&wet(painted)-wet(age)<1.f/96.f&&
           !(age>=30&&painted<30))return Change::Reuse;
        scratch.size=0;
        return WoundSurface::append(scratch,p,n,x,zone,age,ankle,WoundSurface::radius(zone,ankle),true,true,section)
            ?Change::Upload:Change::Fallback;
    }
};

// Armory.inl::Separate stores left arm, head and left leg in their Zone
// slots, and the right thigh or ankle in slot 4. A right forearm hit
// cannot borrow the shield arm's cut, even when that cut already exists.
struct ImpactSite {
    static constexpr int RightLeg=4,RightArm=5,Count=6;
    const char* bone;
    int slot;
    static constexpr ImpactSite select(int zone,bool right){
        if(zone==Arm)return right?ImpactSite{"lowerarm_r",RightArm}:ImpactSite{"lowerarm_l",Arm};
        if(zone==Leg)return right?ImpactSite{"calf_r",RightLeg}:ImpactSite{"calf_l",Leg};
        if(zone==Head)return {"head",Head};
        return {nullptr,-1};
    }
    template<typename Source> const Source* cut(const Source (&sites)[Count])const{
        return slot>=0&&slot<Count&&!sites[slot].Parent.IsNone()?&sites[slot]:nullptr;
    }
};
} // namespace Sand

#if !defined(BBAEBIUS_NECK_GEOMETRY_ONLY) && !defined(BBAEBIUS_IMPACT_ORIGIN_ONLY) && !defined(BBAEBIUS_EVADE_ONLY)
#include "CastMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "Impact.inl"
#include "ArenaWear.h"
#include "FieldCuirass.h"

static UMaterialInterface* ArenaFinish(const TCHAR* Name);

static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source);

template<class T> static T* Island(const FString& Name){
    FString Base,Leaf;
    Name.Split(TEXT("/"),&Base,&Leaf,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
    auto* Item=LoadObject<T>(nullptr,*(FString(TEXT("/Game/Headland/"))+Name+TEXT(".")+Leaf));
    checkf(Item,TEXT("Required cast dependency %s missing. Run StageCast.py before cooking."),*Name);
    return Item;
}

#include "ShieldBody.inl"
#include "ShieldBreakView.inl"
#include "WeaponBreakView.inl"
// The head bone is hidden by Equip, but CastHead retains absolute scale.
// ProjectedJaw runs after the skeletal refresh on some frames. Sample once
// both updates have finished, before the world's render updates are sent.
// A weak delegate and weak component handles survive neither a wardrobe
// change nor a detached head. Never capture a reusable FPerformer.
struct FCombatThroat {
    using Join=Sand::CastNeck;
    using Profile=Join::Profile;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Portrait;
    FDelegateHandle Handle;
    ~FCombatThroat(){
        if(Handle.IsValid())FWorldDelegates::OnWorldPostActorTick.Remove(Handle);
    }
    Profile Pins;
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Triangles;
    static Sand::V Metres(const FVector& P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }
    bool Bind(UProceduralMeshComponent* Face){
        const auto* S=Face->GetProcMeshSection(0);
        if(!S||S->ProcVertexBuffer.Num()<478)return false;
        if(!Pins.fit(S->ProcIndexBuffer.Num(),
            [S](int I){return Metres(S->ProcVertexBuffer[I].Position);},
            [S](int I){return int(S->ProcIndexBuffer[I]);}))return false;
        Points.SetNumUninitialized(Profile::Count);
        Normals.SetNumUninitialized(Profile::Count);
        UV.SetNumUninitialized(Profile::Count);
        Triangles.Reserve(Profile::Sides*Profile::Rows*6);
        const FVector2D Cheek=S->ProcVertexBuffer[123].UV0;
        for(int I=0;I<Profile::Sides;++I){
            const auto Axis=Sand::dir(Sand::Tau*I/Profile::Sides);
            for(int J=0;J<=Profile::Rows;++J){
                const int A=Profile::offset(I,J);
                UV[A]=Cheek+FVector2D(.007*Axis.y,.010*(double(J)/Profile::Rows-.5));
                if(J==Profile::Rows)continue;
                const int B=Profile::offset(I+1,J),C=A+Profile::Sides,D=B+Profile::Sides;
                Triangles.Append({A,B,C,B,D,C});
            }
        }
        return true;
    }
    void Refresh(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Face){
        if(Face->GetAttachParent()!=Skin)return;
        const auto* S=Face->GetProcMeshSection(0);
        if(!S||S->ProcVertexBuffer.IsEmpty())return;
        const auto Neck=Skin->GetSocketTransform(TEXT("neck_01"));
        const auto Skull=Skin->GetSocketTransform(TEXT("head"));
        const auto Relative=Skull.GetRotation().Inverse()*Neck.GetRotation();
        const auto Forward=Relative.UnrotateVector(FVector::ForwardVector);
        const auto Local=[&](Sand::V V){
            return Metres(Skull.InverseTransformPositionNoScale(
                Neck.TransformPositionNoScale(WorldPoint(V))));
        };
        const Join::Frame Frame(Local(Sand::Up*Join::Seat),float(FMath::Atan2(Forward.Y,Forward.X)));
        const auto Vertex=[S](int I){return Metres(S->ProcVertexBuffer[I].Position);};
        for(int I=0;I<Profile::Sides;++I){
            const auto Jaw=Pins.ring[I].sample(Vertex);
            const auto Straight=Join::turn(Local(Join::pattern().edge[I])-Frame.centre,Frame.undo);
            for(int J=0;J<=Profile::Rows;++J)
                Points[Profile::offset(I,J)]=WorldPoint(Join::surface(I,J,Jaw,Straight,Frame));
        }
        for(int I=0;I<Profile::Sides;++I)for(int J=0;J<=Profile::Rows;++J){
            const auto Across=Points[Profile::offset(I+1,J)]-Points[Profile::offset(I-1,J)];
            const auto Vertical=Points[Profile::offset(I,FMath::Max(J-1,0))]-
                Points[Profile::offset(I,FMath::Min(J+1,Profile::Rows))];
            Normals[Profile::offset(I,J)]=(Across^Vertical).GetSafeNormal();
        }
        if(!Face->GetProcMeshSection(1)){
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,Points,Triangles,Normals,UV,
                TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        }else Face->UpdateMeshSection(1,Points,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>());
    }
    void EndPose(UWorld* W,ELevelTick,float){
        auto* Skin=Body.Get();
        auto* Face=Portrait.Get();
        if(Skin&&Face&&Skin->GetWorld()==W&&Skin->IsRegistered()&&Face->IsRegistered())
            Refresh(Skin,Face);
    }
    static TSharedPtr<FCombatThroat> Attach(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Face){
        auto Fit=MakeShared<FCombatThroat>();
        if(!Fit->Bind(Face)){
            UE_LOG(LogTemp,Warning,TEXT("Combat neck cannot bind the current portrait"));
            return nullptr;
        }
        Fit->Body=Skin;
        Fit->Portrait=Face;
        Fit->Refresh(Skin,Face);
        Fit->Handle=FWorldDelegates::OnWorldPostActorTick.AddSP(Fit,&FCombatThroat::EndPose);
        return Fit;
    }
};

struct FPerformer {
    TSharedPtr<FCombatThroat> CombatNeck;
    FShieldBody GroundShield;
    FShieldBreakView ShieldView;
    FWeaponBreakView WeaponView;
    // Run on the game thread before replacing the rig or closing the bout.
    // The same mesh may still own the hand while the worker finishes.
    void ResetGearView(){
        ShieldView.Reset(GroundShield);
        WeaponView.Reset();
    }
    void CollectGear(FLooseGuards& Free)const{
        Free.Add(GroundShield,Shield);
        ShieldView.Collect(Free);
    }
    FGearFeet Contacts;
    USkeletalMeshComponent* Skin=nullptr;
    UGroomComponent* Hair=nullptr;
    UMaterialInstanceDynamic* Locks=nullptr;
    bool Strands=false,HairSet=false,CardHair=false;
    // A severed head keeps its groom. Hide strands only while they are still
    // attached to the neck of a body that has lost its head.
    bool HairShown()const{return Strands&&Hair&&(!Head||Hair->GetAttachParent()!=Skin);}
    int LowLOD=0;
    UCastMotion* Pose=nullptr;
    // Keep the cut in both moving frames. Skin can be ragdolled and the
    // detached body may have a different rotation after one physics step.
    struct FSource {
        FName Parent;
        FVector Offset=FVector::ZeroVector,Normal=FVector::ZeroVector,Along=FVector::ZeroVector;
        TWeakObjectPtr<USceneComponent> Loose;
        FVector Part=FVector::ZeroVector,PartNormal=FVector::ZeroVector,PartAlong=FVector::ZeroVector;
        float Seconds=0,Width=0;
        bool Ankle=false;
        TWeakObjectPtr<UProceduralMeshComponent> Surface,Backing[2];
        Sand::LooseCut Colour;
        void Retire(){
            if(auto* Node=Surface.Get())Node->DestroyComponent();
            Surface.Reset();Colour={};
        }
        void Hide(){
            if(auto* Node=Surface.Get())if(Node->IsVisible())Node->SetVisibility(false);
            for(auto& Cap:Backing)if(auto* Rim=Cap.Get())if(Rim->IsVisible())Rim->SetVisibility(false);
        }
        // DuringPhysics can sample before Chaos publishes its final pose.
        // The attached mesh follows that pose through the last turn just
        // after the spear lets go.
        template<class Uploader>
        bool Paint(int Zone,UMaterialInterface* Material,Sand::Mesh& Scratch,Uploader& Renderer){
            auto* Body=Loose.Get();
            if(!Body||!Body->IsRegistered()||!IsValid(Body->GetOwner())||!IsValid(Material)){
                Retire();return false;
            }
            auto* Node=Surface.Get();
            if(Node&&(!Node->IsRegistered()||Node->GetAttachParent()!=Body)){
                Retire();Node=nullptr;
            }
            const auto Metres=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
            const auto Change=Colour.prepare(Scratch,Node!=nullptr,Metres(Part),
                Metres(PartNormal*100.),Metres(PartAlong*100.),Zone,Seconds,Ankle,Width);
            if(Change==Sand::LooseCut::Change::Fallback){Retire();return false;}
            if(Change==Sand::LooseCut::Change::Upload){
                const bool Created=!Node;
                if(Created){
                    Node=NewObject<UProceduralMeshComponent>(Body->GetOwner());
                    Surface=Node;
                    Node->SetupAttachment(Body);
                    Node->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Node->SetCanEverAffectNavigation(false);
                    Node->SetCastShadow(false);
                    Node->SetMaterial(0,Material);
                    Node->RegisterComponent();
                    if(!Node->IsRegistered()||Node->GetAttachParent()!=Body){Retire();return false;}
                    Node->SetComponentTickEnabled(false);
                }
                Renderer.Upload(Node,0,Scratch);
                const auto* Section=Node->GetProcMeshSection(0);
                if(!Section||Section->ProcVertexBuffer.Num()!=Scratch.size){Retire();return false;}
                Colour.painted=Seconds;
#if !UE_BUILD_SHIPPING
                if(Created)UE_LOG(LogTemp,Display,TEXT("LOOSE_PATCH part=%u zone=%d ankle=%d vertices=%d attached=%d collision=%d"),
                    Body->GetUniqueID(),Zone,int(Ankle),Scratch.size,int(Node->GetAttachParent()==Body),
                    int(Node->GetCollisionEnabled()!=ECollisionEnabled::NoCollision));
#endif
            }
            if(!Node->IsVisible())Node->SetVisibility(true);
            return true;
        }
        void Bind(const FTransform& Body,const FTransform& PieceFrame,USceneComponent* PieceBody,
                  const FVector& Joint,FVector Away,bool IsAnkle){
            Retire();
            for(auto& Cap:Backing){
                if(auto* Previous=Cap.Get())Previous->DestroyComponent();
                Cap.Reset();
            }
            if(!Away.Normalize())Away=PieceFrame.GetUnitAxis(EAxis::Z);
            const FVector Across=FRotationMatrix::MakeFromZ(Away).GetUnitAxis(EAxis::X);
            Offset=Body.InverseTransformPosition(Joint);
            Normal=Body.InverseTransformVectorNoScale(Away);
            Along=Body.InverseTransformVectorNoScale(Across);
            Part=PieceFrame.InverseTransformPosition(Joint);
            PartNormal=PieceFrame.InverseTransformVectorNoScale(-Away);
            PartAlong=PieceFrame.InverseTransformVectorNoScale(Across);
            Loose=PieceBody;Ankle=IsAnkle;Seconds=0;
        }
    };
    FSource Wounds[Sand::ImpactSite::Count]{};
    // Called once, after Separate has bound the loose sleeve and before
    // HideBoneByName collapses the upper arm. VisitCuts and ImpactLocation
    // read the same surviving frame. Part, PartNormal and PartAlong stay put.
    void FitArmOpening(bool Right=false){
        auto& Cut=Wounds[Right?Sand::ImpactSite::RightArm:int(Sand::Arm)];
        const bool Plate=Style<0?(Equipment&2)!=0:Kit!=Sand::School::Retiarius&&Kit!=Sand::School::Slinger;
        if(!Sand::ArmOpening::accepts(Sand::Arm,Right?OtherArm:Arm,Extra,Plate,Skin->GetNumBones(),Skin->GetPredictedLODLevel())||
           !Cut.Loose.IsValid()||Cut.Parent!=(Right?TEXT("clavicle_r"):TEXT("clavicle_l")))return;
        const FName Spine(TEXT("spine_01"));
        const int32 Root=Skin->GetBoneIndex(Spine),Upper=Skin->GetBoneIndex(Right?TEXT("upperarm_r"):TEXT("upperarm_l"));
        const auto* Model=Skin->GetSkeletalMeshAsset();
        if(!Model||Root==INDEX_NONE||Upper==INDEX_NONE)return;
        const FTransform BindRoot(Model->GetComposedRefPoseMatrix(Root));
        const FTransform BindArm(Model->GetComposedRefPoseMatrix(Upper));
        const auto Joint=BindRoot.InverseTransformPosition(BindArm.GetLocation());
        const auto From=Skin->GetSocketTransform(Cut.Parent),To=Skin->GetSocketTransform(Spine);
        // Sample the actual opening on the requested side. Mirror into
        // the aperture solver's left-handed frame and back, once.
        auto Vector=[Right](FVector A){return Sand::V{float(A.X),float(Right?-A.Y:A.Y),float(A.Z)};};
        auto Axis=[&](FVector A){return Vector(To.InverseTransformVectorNoScale(From.TransformVectorNoScale(A)));};
        for(auto Child:Skin->GetAttachChildren()){
            auto* Part=Cast<UProceduralMeshComponent>(Child);
            if(!Part||!Part->IsVisible()||Part->GetAttachSocketName()!=Spine)continue;
            const auto& Local=Part->GetRelativeTransform();
            if(Local.GetLocation().Size()>6||!Local.GetRotation().Equals(FQuat::Identity,.0001))continue;
            // A broken field cuirass keeps the torn lining in the last
            // section. Fit the stump to the currently visible surface.
            const bool Lining=FieldPlate&&Part==Worn[Sand::ArenaWear::Breast].Get()&&
                Part->GetNumSections()==Sand::FieldCuirass::Count&&WornStage[Sand::ArenaWear::Breast]==3;
            const auto* Section=Part->GetProcMeshSection(Lining?Sand::FieldCuirass::Broken:0);
            if(!Section||!Section->bSectionVisible||Section->bEnableCollision)continue;
            const int32 Count=Section->ProcVertexBuffer.Num();
            if(Count<=0||Count>160000||Count%3)continue;
            Sand::ArmOpening Hole;
            for(const auto& Vertex:Section->ProcVertexBuffer)Hole.sample(Vector(Vertex.Position)*.01f);
            Sand::ArmOpening::Frame Seat;
            auto Scale=Vector(Local.GetScale3D());
            Scale.y=fabsf(Scale.y);
            if(!Hole.fit(Scale,Vector(Local.GetLocation())*.01f,Vector(Joint)*.01f,
                         Axis(Cut.Normal),Axis(Cut.Along),Seat))continue;
            if(Right){Seat.point.y*=-1;Seat.normal.y*=-1;Seat.tangent.y*=-1;}
            Cut.Parent=Spine;Cut.Offset=WorldPoint(Seat.point);
            Cut.Normal=WorldPoint(Seat.normal)*.01;Cut.Along=WorldPoint(Seat.tangent)*.01;
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("ARM_OPENING style=%d slot=%d parent=spine_01 centre_cm=%s normal=%s"),
                Style,Right?Sand::ImpactSite::RightArm:int(Sand::Arm),*Cut.Offset.ToString(),*Cut.Normal.ToString());
#endif
            return;
        }
    }
    template<class Emit>
    void VisitCuts(float Dt,Emit&& Write){
        if(!Skin||!Skin->IsVisible()){
            for(auto& Edge:Wounds)Edge.Hide();
            return;
        }
        for(int I=0;I<Sand::ImpactSite::Count;++I){
            auto& Edge=Wounds[I];
            if(Edge.Parent.IsNone()||Edge.Normal.IsNearlyZero()){Edge.Hide();continue;}
            const int Zone=I==Sand::ImpactSite::RightLeg?int(Sand::Leg):
                I==Sand::ImpactSite::RightArm?int(Sand::Arm):I;
            for(auto& Cap:Edge.Backing)if(auto* Rim=Cap.Get())if(!Rim->IsVisible())Rim->SetVisibility(true);
            const auto Base=Skin->GetSocketTransform(Edge.Parent);
            const auto AtBody=Base.TransformPosition(Edge.Offset);
            const auto AxisBody=Base.TransformVectorNoScale(Edge.Normal);
            const auto AcrossBody=Base.TransformVectorNoScale(Edge.Along);
            constexpr bool Scaled=std::is_invocable_v<Emit&,FVector,FVector,FVector,int,float,bool,bool,FSource*,float>;
            if constexpr(Scaled)Write(AtBody,AxisBody,AcrossBody,Zone,Edge.Seconds,Edge.Ankle,false,nullptr,Edge.Width);
            else Write(AtBody,AxisBody,AcrossBody,Zone,Edge.Seconds,Edge.Ankle,false);
            if(const auto* PartBody=Edge.Loose.Get()){
                const auto& PieceFrame=PartBody->GetComponentTransform();
                const auto At=PieceFrame.TransformPosition(Edge.Part);
                const auto Out=PieceFrame.TransformVectorNoScale(Edge.PartNormal);
                const auto Axis=PieceFrame.TransformVectorNoScale(Edge.PartAlong);
                if constexpr(Scaled)Write(At,Out,Axis,Zone,Edge.Seconds,Edge.Ankle,true,&Edge,Edge.Width);
                else if constexpr(std::is_invocable_v<Emit&,FVector,FVector,FVector,int,float,bool,bool,FSource*>)
                    Write(At,Out,Axis,Zone,Edge.Seconds,Edge.Ankle,true,&Edge);
                else{
                    Edge.Hide();
                    Write(At,Out,Axis,Zone,Edge.Seconds,Edge.Ankle,true);
                }
            }else if(Edge.Surface.IsValid())Edge.Retire();
            if(Dt>0)Edge.Seconds=FMath::Min(30.f,Edge.Seconds+Dt);
        }
    }
    FVector ImpactLocation(int Zone,const Sand::Fighter& F,bool Right=false) const {
        if(Zone==Sand::Chest&&WaistSplit){
            const auto& Cut=Wounds[Sand::Chest];
            return Skin->GetSocketTransform(Cut.Parent).TransformPosition(Cut.Offset);
        }
        const auto Site=Sand::ImpactSite::select(Zone,Right);
        if(const auto* Cut=Site.cut(Wounds))
            return Skin->GetSocketTransform(Cut->Parent).TransformPosition(Cut->Offset);
        if(Site.bone){
            const FVector Pivot=Skin->GetSocketLocation(FName(Site.bone));
            return Zone==Sand::Head?Pivot+WorldPoint(F.face)*.085:Pivot;
        }
        return FMath::Lerp(Skin->GetSocketLocation(TEXT("spine_01")),Skin->GetSocketLocation(TEXT("neck_01")),.57)+
            WorldPoint(F.face)*.155;
    }
    bool Extra=false,Foot=false;
    float Saddle=0;
    bool Fallen=false,Arm=false,OtherArm=false,Leg=false,OtherLeg=false,Head=false;
    int32 Style=-1,Equipment=0;
    Sand::School Kit=Sand::School::Open;
    bool Ally=false;
    float Pain=0,LastFlash=0,Cycle=0;
    Sand::FootCadence Cadence;
    Sand::EvadeBlend Evasion;
    enum EAct { Idle,Walk,Jog,Run,Cut,Lunge,Heavy,Block,Roll,Hurt,Dash,
        AirStep,Chest,Chop,Fall,Gather,Leap,Land,Wake };
    // Alternate performances share the slot, clock and contact of the act they
    // replace, so timing, reach and damage never depend on which one plays.
    UAnimSequence* Usual[11]={};
    float Touchdown=0,Joy=0; // Joy counts the seconds of a won bout.
    int Cuts=0;
    void Recast(int Slot,int Alternate){
        auto& Take=Pose->Takes[Slot];
        if(!Usual[Slot])Usual[Slot]=Take;
        Take=Alternate>=0?Pose->Takes[Alternate].Get():Usual[Slot];
    }
    void FitHair(bool Low){
        // Reuse the skinned hair cards whenever strand rendering is unavailable.
        // Do not rebuild the fighter (or its damage state) on a graphics change.
        const bool Bare=Style==-1&&(!Sand::ArenaKit::active(Equipment)||Sand::ArenaKit::protagonist(Equipment))&&!(Equipment&4);
        const bool Want=Bare&&!Low&&GMaxRHIFeatureLevel>=ERHIFeatureLevel::SM6;
        // Once the head has left, its hair belongs to the detached piece.
        if(HairSet&&(Head||Want==Strands))return;
        HairSet=true;
        Strands=Want;
        auto* Model=Skin->GetSkeletalMeshAsset();
        if(Strands&&!Hair){
            AActor* Owner=Skin->GetOwner();
            Hair=NewObject<UGroomComponent>(Owner);
            Hair->SetupAttachment(Skin,TEXT("head"));
            const FMatrix Ref=Model->GetComposedRefPoseMatrix(Skin->GetBoneIndex(TEXT("head")));
            Hair->SetRelativeTransform(FTransform(Ref).Inverse());
            Hair->AttachmentName=TEXT("head");
            Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Hair->SimulationSettings.bOverrideSettings=true;
            Hair->SimulationSettings.SolverSettings.bEnableSimulation=false;
            Hair->SetGroomAsset(Island<UGroomAsset>(TEXT("Cast/G_Portrait29")));
            Hair->SetScatterSceneLighting(false);
            // Few strands grow above the right ear, so at play distance the
            // bare scalp showed through. Cover it with wider roots and keep
            // the tips fine. The silhouette and the strand count are unchanged.
            for(auto& Fibres:Hair->GroomGroupsDesc){
                Fibres.HairTipScale=.55f;
                Fibres.HairTipScale_Override=true;
            }
            Hair->SetHairRootScale(1.15f);
            Hair->SetHairWidth(.046f);
            if(auto* Fiber=ArenaFinish(TEXT("M_ArenaLocks"))){
                Locks=UMaterialInstanceDynamic::Create(Fiber,Hair);
                const int Slots=FMath::Max(1,Hair->GetNumMaterials());
                for(int I=0;I<Slots;++I)Hair->SetMaterial(I,Locks);
                UE_LOG(LogTemp,Display,TEXT("ARENA_GROOM strands=1 materials=%d"),Slots);
            }
            Hair->RegisterComponent();
            Hair->AddTickPrerequisiteComponent(Skin);
        }
        if(Hair)Hair->SetVisibility(HairShown(),false);
        const int Cards=Skin->GetMaterialIndex(TEXT("Locks"));
        const bool Show=(Bare&&!Strands)||(Style==-2&&Sand::ArenaKit::protagonist(Equipment));
        CardHair=Show;
        if(Cards>=0)for(int L=0;L<Model->GetLODNum();++L)Skin->ShowMaterialSection(Cards,Cards,Show,L);
    }
    void Init(UWorld* W,int32 Outfit,USkeletalMesh* AlternateBody=nullptr,bool Low=false){
        Style=Outfit;
        AActor* Owner=W->SpawnActor<AActor>();
        Skin=NewObject<USkeletalMeshComponent>(Owner);
        Owner->SetRootComponent(Skin);
        // The shipped field mesh shares the close-up skeleton, materials and
        // LOD0. Only lower the number of skinned vertices, never the pose rate.
        auto* Model=(Extra||(Low&&!AlternateBody))?LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/BBAEBIUS/Generated/SK_Levy.SK_Levy")):AlternateBody;
        if(!Model)Model=Island<USkeletalMesh>(TEXT("Cast/Littoral41/SK_Minwoo"));
        Skin->SetSkeletalMeshAsset(Model);
        Skin->SetCollisionProfileName(TEXT("Ragdoll"));
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(!Extra)Skin->SetPhysicsAsset(MakeImpactRig(Model,Skin),true);
        else Skin->SetForcedLOD(Model->GetLODNum());
        Skin->SetAnimInstanceClass(UCastMotion::StaticClass());
        Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Skin->SetBoundsScale(1.4f);
        Skin->RegisterComponent();
        Pose=CastChecked<UCastMotion>(Skin->GetAnimInstance());
        // One body mesh, many builds. The player, the king, actors on set and
        // spectators keep the authored figure.
        if(!Extra&&Style>=0&&Style<10&&!(Equipment&8)){
            Pose->Figure=Sand::Physique::of(Kit,(Equipment&32)!=0,Style);
            Skin->SetWorldScale3D(FVector(Pose->Figure.stature));
        }
        for(const TCHAR* Name:{TEXT("idle"),TEXT("walk"),TEXT("jog"),TEXT("run"),TEXT("attack"),TEXT("attack2"),
            TEXT("attack3"),TEXT("guard"),TEXT("roll"),TEXT("hurt"),TEXT("dash"),
            TEXT("airStep"),TEXT("chest"),TEXT("chop"),TEXT("fall"),TEXT("gather"),TEXT("jump"),TEXT("land"),TEXT("wake")}){
            FString Root=Pose->Takes.Num()<4?TEXT("Cast/Portrait24/"):TEXT("Cast/Littoral41/");
            Pose->Takes.Add(Island<UAnimSequence>(Root+TEXT("A_Minwoo_")+Name));
        }
        FitHair(Low);
        static bool First=true;
        if(First){
            First=false;
            for(int I=0;I<19;I++){
                auto T=FTransform(Model->GetComposedRefPoseMatrix(I));
                UE_LOG(LogTemp,Display,TEXT("RIG %d %s %s %s"),I,*Skin->GetBoneName(I).ToString(),*T.GetLocation().ToString(),*T.Rotator().ToString());
            }
            for(auto N:Skin->GetMaterialSlotNames())UE_LOG(LogTemp,Display,TEXT("CAST SLOT %s"),*N.ToString());
        }
        {
            auto Dye=[this](const TCHAR* Slot,const TCHAR* Path,FLinearColor Tint){
                int32 Part=Skin->GetMaterialIndex(Slot);
                if(Part==INDEX_NONE)return;
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,Path);
                if(Surface)if(auto* MI=Skin->CreateDynamicMaterialInstance(Part,Surface))
                    MI->SetVectorParameterValue("Variation",Tint);
            };
            int Portrait=Style>=10?(5*(Style-10)+3)%6:FMath::Max(0,Style)%6;
            FLinearColor Complexion[]={{.91f,.76f,.66f},{.74f,.54f,.47f},{.24f,.16f,.15f},
                {.64f,.43f,.37f},{.49f,.32f,.27f},{.52f,.39f,.31f}};
            FLinearColor Cloth[]={{.46f,.17f,.115f},{.86f,.65f,.38f},{.27f,.33f,.42f},
                {.61f,.53f,.38f},{.31f,.13f,.145f},{.24f,.31f,.24f},{.93f,.91f,.79f}};
            if(Style>=0){
                const TCHAR* BodySurface=TEXT("/Game/BBAEBIUS/Generated/M_SkinShade.M_SkinShade");
                Dye(TEXT("Skin"),BodySurface,Complexion[Portrait]);
                // Face includes the trapezius above the straps. Hiding the material
                // removes the shoulder too. Keep those vertices and match the body.
                if(Style<10&&!Extra&&!(Equipment&8))Dye(TEXT("Face"),BodySurface,Complexion[Portrait]);
            }
            const TCHAR* Linen=TEXT("/Game/BBAEBIUS/Generated/M_ClothShade.M_ClothShade");
            Dye(TEXT("Weave"),Linen,(Equipment&8)?FLinearColor(.123f,.012f,.046f):Style<0?FLinearColor(.28f,.043f,.024f):Cloth[Style%7]);
            if(!Extra){
                Dye(TEXT("Shorts"),Linen,Style<0?FLinearColor(.205f,.042f,.022f):FLinearColor(.102f,.066f,.039f));
                Dye(TEXT("Sash"),Linen,Style<0?FLinearColor(.38f,.075f,.028f):FLinearColor(.21f,.085f,.035f));
            }
        }
        if(Style<10){Equip();DressRival();}
        // The king has his own tunic opening and speech fit in FCourtPerformance.
        if(CastHead&&!Extra&&!(Equipment&8))CombatNeck=FCombatThroat::Attach(Skin,CastHead);
    }
    // Equip has already fitted weapons, the portrait and harness. Restrict
    // this pass to garment sockets. Retire the CP03 collar only when
    // its socket and all six capped strips match the issued component.
    void DressRival(){
        using namespace Sand;
        const bool Issued=ArenaKit::active(Equipment)&&!Extra;
        if(!Issued&&(!RivalDress::applies(Style,Equipment,Extra,Ally)||!CastHead))return;
        auto* Model=Skin->GetSkeletalMeshAsset();
        const int32 Weave=Skin->GetMaterialIndex(TEXT("Weave"));
        if(Weave==INDEX_NONE||Model->GetRefSkeleton().GetNum()!=65)return;
        const RivalDress Cut=RivalDress::cut(Kit,Equipment);
        for(auto Child:Skin->GetAttachChildren()){
            auto* Part=Cast<UProceduralMeshComponent>(Child);
            if(!Part)continue;
            const FName Bone=Part->GetAttachSocketName();
            if(Bone==TEXT("neck_01")){
                const auto* Section=Part->GetProcMeshSection(0);
                if(Section&&Section->ProcVertexBuffer.Num()==6*32*12)Part->ClearMeshSection(0);
            }else if(Bone==TEXT("spine_01")){
                const bool Light=Kit==School::Retiarius||Kit==School::Slinger;
                const float Rise=Light?.034f:.098f;
                Part->SetRelativeScale3D({Cut.depth,Cut.chest,1+Rise});
                Part->SetRelativeLocation(FVector(0,0,12.35*Rise));
            }else if(Bone==TEXT("pelvis")){
                Part->SetRelativeScale3D({Cut.waist,Cut.waist,1});
            }else if(Bone==TEXT("thigh_l")||Bone==TEXT("thigh_r")){
                Part->SetRelativeScale3D({Cut.waist,1,Cut.hem});
            }
        }
        // Weave is the sleeveless vest only. Face includes the trapezius,
        // and Skin includes the chest beneath the vest. Keep both.
        for(int32 L=0;L<Model->GetLODNum();++L)Skin->ShowMaterialSection(Weave,Weave,false,L);
        Sand::Mesh Cloth;
        Cut.facing(Cloth);
        ForgePiece(Skin,TEXT("neck_01"),Cloth);
        Cloth.size=0;Cut.mantle(Cloth);
        // Keep the cloth edge and the metal opening in one moving frame.
        // The original neck still twists freely inside the padded opening.
        ForgePiece(Skin,TEXT("spine_01"),Cloth)->SetRelativeLocation(FVector(0,0,35.6));
        for(bool Right:{false,true}){
            Cloth.size=0;Cut.shoulder(Cloth,Right?1.f:-1.f);
            ForgePiece(Skin,Right?TEXT("upperarm_r"):TEXT("upperarm_l"),Cloth);
        }
        Cloth.size=0;Cut.sash(Cloth);Cut.buckle(Cloth);
        ForgePiece(Skin,TEXT("pelvis"),Cloth)->SetRelativeScale3D({Cut.waist,Cut.waist,1});
        // The local head remains skinned. Its helmet is hidden in the eye
        // camera, so a separate head-bound coif must not enter that camera.
        if(!CastHead)return;
        Cloth.size=0;Cut.coif(Cloth);
        ForgePiece(Skin,TEXT("head"),Cloth)->SetAbsolute(false,false,true);
    }
    void Equip();
    // Only component handles and stage counters survive the equipment pass.
    // A severed limb is no longer a permissible target for a mesh refresh.
    TWeakObjectPtr<UProceduralMeshComponent> Worn[Sand::ArenaWear::Count];
    TWeakObjectPtr<UProceduralMeshComponent> UpperGuard;
    int32 WornStage[Sand::ArenaWear::Count]{};
    bool FieldPlate=false;
    int32 FringeStart=-1;
    void RefreshArmor(const Sand::Fighter& F);
    bool WaistSplit=false;
    FName Missing[4]{};
    bool Divide(const Sand::Fighter& F,int Id);
    void Separate(FName Bone,Sand::V Push);
    int Pieces=0;
    void Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& ShieldDrop);
    UProceduralMeshComponent *CastHead=nullptr,*Sword=nullptr,*Shield=nullptr,*Helm=nullptr;
    void Update(UWorld* W,const Sand::Fighter& F,int Costume,float Time,float Dt,bool Title,int Gear,
                const Sand::RideDrive& Balance={},USkeletalMesh* AlternateBody=nullptr,bool WarmChest=false,bool Low=false){
#if !UE_BUILD_SHIPPING
        static const bool Reforge=FParse::Param(FCommandLine::Get(),TEXT("RoomReforge"));
        if(Reforge)WarmChest=false;
#endif
        if(!Skin || WarmChest!=FieldPlate || Costume!=Style || Gear!=Equipment || Kit!=F.school || Ally!=(F.slot>=5) || (F.hp>0 && (Fallen || WaistSplit || (Pose&&Pose->Collapse.span>0) || (Foot&&!F.ankle) || (Arm&&!F.severed)||(OtherArm&&!F.rightArmLost)||
            (Leg&&!F.lostLeg(false))||(OtherLeg&&!F.lostLeg(true))))){
            if(Skin){
                ResetGearView();
                Skin->GetOwner()->Destroy();
            }
            bool InCrowd=Extra;float Height=Saddle;
            *this=FPerformer();Extra=InCrowd;Saddle=Height;
            Equipment=Gear;Kit=F.school;Ally=F.slot>=5;FieldPlate=WarmChest;
            Init(W,Costume,AlternateBody,Low);
        }
        if(!Extra&&(Low||LowLOD)){
            // The reduced field LOD drops the nape beneath the player's
            // hair cards. Keep the camera-side mesh at portrait detail.
            const bool Near=Title||Style==-1;
            const int Level=Low?FMath::Min(Near?2:4,Skin->GetSkeletalMeshAsset()->GetLODNum()):0;
            if(Level!=LowLOD){
                LowLOD=Level;
                Skin->SetForcedLOD(Level);
                UE_LOG(LogTemp,Display,TEXT("ARENA_LOD actor=%d model=%s level=%d"),Style,*Skin->GetSkeletalMeshAsset()->GetName(),Level);
            }
        }
        FitHair(Low);
        if(Fallen)return;
        if(!Extra&&!(Equipment&8))RefreshArmor(F);
        using namespace Sand;
        auto Face=WorldPoint(F.face).Rotation();
        // Leave the mounted root in place for the first frame of ragdoll.
        // A forced dismount must not teleport a dying rider to the ground.
        const bool OffHorse=F.hp<=0&&Pose->Seat>.5f;
        if(!OffHorse){
            // Lift only the visual root. The fall and its horizontal
            // displacement already come from the combat substeps.
            float Height=Saddle+100.f*F.launchHeight();
            if(Joy>0&&Pose->Current==Leap){
                const float Hopped=Joy/Pose->Takes[Leap]->GetPlayLength(),Air=(Hopped-floorf(Hopped))/.68f;
                if(Hopped<2&&Air<1)Height+=118.f*Air*(1-Air);
            }
            Skin->SetWorldLocationAndRotation(WorldPoint(F.p)+FVector(0,0,Height),Face);
        }
        Pose->Crawl=F.trauma.low;
        Pose->Tilt=F.prone()?0:F.trauma.orientation==2?3.14159f:F.trauma.orientation==3?1.5708f:F.trauma.orientation==4?-1.5708f:0;
        Pose->Relay=Title?Sand::GripRelay{}:Sand::GripRelay::read(F);
        Pose->Labor=F.trauma.fatigue+.65f*(1-F.breath*.01f);
        Pose->Flinch=F.trauma.dizzy;
        if(!Pose->Figure.plain){
            const bool Busy=F.swing>0||F.held||F.block||F.stun>0||F.broken>0||F.dodge>0||F.mounted||F.prone()||
                F.posture.busy()||F.trauma.falling()||F.hp<=0;
            Pose->Manner=FMath::FInterpTo(Pose->Manner,Busy?0.f:1.f,Dt,Busy?11.f:2.6f);
            Pose->Pace=FMath::Fmod(Pose->Pace+Dt*(1.35f+3.1f*Sand::cap(F.speed/2.4f)),2.f*UE_PI);
            const float Tall=F.mounted?1.f:Pose->Figure.stature;
            const float Now=float(Skin->GetComponentScale().Z);
            if(!Fallen&&FMath::Abs(Now-Tall)>.0005f)Skin->SetWorldScale3D(FVector(FMath::FInterpTo(Now,Tall,Dt,6.f)));
        }
        Pose->Crawl=Pose->Crawl*Pose->Crawl*(3-2*Pose->Crawl);
        Pose->Drag=sinf(Time*6.2f);
        const bool Seated=F.mounted&&F.hp>0&&!F.legLost&&!F.bothLegsLost&&!F.ankle;
        Pose->Seat=Seated?1.f:0.f;
        Pose->Drive=Seated?Balance:Sand::RideDrive{};
        Pose->Lean=Sand::cap(F.speed/15);
        auto Lose=[&](bool New,bool& Old,FName Bone,int Id=-1){
            if(New&&!Old){
                Old=true;
                if(Id>=0){
                    if(Divide(F,Id)){
                        const auto& Plane=F.cuts[Id];
                        const int Last=CutPlane::start(Id)+2;
                        Missing[Id]=Skin->GetBoneName(FMath::Min(Last,Plane.bone+int(Plane.along>.46f)));
                        return;
                    }
                    Missing[Id]=Bone;
                }
                Separate(Bone,F.push);
                if(Bone==TEXT("upperarm_l")||Bone==TEXT("upperarm_r"))FitArmOpening(Bone==TEXT("upperarm_r"));
                Skin->HideBoneByName(Bone,PBO_None);
            }
        };
        Lose(F.ankle,Foot,F.rightFoot?"foot_r":"foot_l",CutPlane::slot(Sand::Leg,F.rightFoot));
        Lose(F.severed,Arm,"upperarm_l",CutPlane::LeftArm);
        Lose(F.rightArmLost,OtherArm,"upperarm_r",CutPlane::RightArm);
        Lose(F.lostLeg(false),Leg,"thigh_l",CutPlane::LeftLeg);
        Lose(F.lostLeg(true),OtherLeg,"thigh_r",CutPlane::RightLeg);
        if(!WaistSplit&&F.hp<=0&&F.cuts[CutPlane::Waist].bone)WaistSplit=Divide(F,CutPlane::Waist);
        if(F.headLost&&!Head&&CombatNeck){
            CombatNeck.Reset();
            if(CastHead)CastHead->ClearMeshSection(1);
        }
        Lose(F.headLost,Head,"head");
        if(F.hp<=0){
            auto& Collapse=Pose->Collapse;
            if(!Title&&Collapse.step(F,Dt,OffHorse)){
                if(Pose->Current!=Hurt){
                    Pose->Previous=Pose->Current;Pose->From=Pose->At;Pose->Current=Hurt;
                }
                Pose->At=Pose->Takes[Hurt]->GetPlayLength()*(.03f+.62f*cap(Collapse.age/Collapse.span));
                Pose->Mix=Collapse.weight;Pose->Cue={};Pose->Body={};Pose->Relay={};
                Pose->Crawl=Pose->Tilt=0;
                Pose->Stride=Pose->Flinch=Pose->Weight=Pose->GuardLift=Pose->Down=0;
                return;
            }
            Fallen=true;
            Pose->Body={};Pose->Cue={};
            Pose->Weight=Pose->Stride=Pose->Flinch=0;
            const auto LastPlant=Pose->GroundResult.Support;
            if(!Extra&&Collapse.span>0&&LastPlant.depth>0)
                Skin->SetPhysicsAsset(MakeImpactRig(Skin->GetSkeletalMeshAsset(),Skin,Skin),true);
            Skin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Skin->SetAllBodiesSimulatePhysics(true);
            Skin->SetSimulatePhysics(true);
            Skin->SetAllBodiesPhysicsBlendWeight(1.f);
            if(Head)Skin->SetAllBodiesBelowPhysicsDisabled("head",true);
            for(auto Absent:Missing)if(!Absent.IsNone())Skin->SetAllBodiesBelowPhysicsDisabled(Absent,true);
            if(WaistSplit){
                Skin->SetAllBodiesBelowPhysicsDisabled("thigh_l",true);
                Skin->SetAllBodiesBelowPhysicsDisabled("thigh_r",true);
            }
            Skin->WakeAllRigidBodies();
            const FVector Push=WorldPoint(F.push.len()>.1f?F.push:F.face*(-1));
            const double Drive=F.trauma.kick;
            FVector Carry=WorldPoint(F.trauma.arrival).GetClampedToMaxSize(540.);
            const bool Planted=Collapse.span>0;
            // After a supported buckle the impact is already in the pose.
            // Don't apply it a second time, or launch a resting body uphill.
            const FVector Residual=(Push*(.39*Drive)+Carry*.24).GetClampedToMaxSize(81.);
            Skin->SetAllPhysicsLinearVelocity(Planted?
                FVector(Residual.X,Residual.Y,-61.):Push*(1.65*Drive)+Carry*.65+FVector(0,0,5));
            FName Bone=F.lastZone==Sand::Head&&!Head?"head":F.lastZone==Sand::Leg&&!OtherLeg?"thigh_r":"spine_01";
            if(Planted){
                Skin->AddImpulse(FVector(0,0,-48),TEXT("pelvis"),true);
                Skin->AddImpulse((Push*Drive*.35).GetClampedToMaxSize(42.),Bone,true);
            }else Skin->AddImpulse(Push*(1.85*Drive),Bone,true);
            if(F.headLost||F.bothLegsLost){
                // The pelvis drops first. Preserve momentum without driving missing joints.
                Skin->AddImpulse(FVector(0,0,-145),TEXT("pelvis"),true);
                if(!Leg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_l"),true);
                if(!OtherLeg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_r"),true);
            }
            UE_LOG(LogTemp,Display,TEXT("ARENA_COLLAPSE zone=%d duration=%.3f drop=%.1f side=%.1f low=%.1f"),
                F.lastZone,Collapse.span,LastPlant.travel(Collapse.drop),Collapse.side,LastPlant.depth);
            UE_LOG(LogTemp,Display,TEXT("IMPACT bodies=%d sim=%d hip=%.2f"),Skin->Bodies.Num(),Skin->IsSimulatingPhysics("pelvis"),Skin->GetSocketLocation("pelvis").Z);
            return;
        }
        if(F.flash>LastFlash)Pain=.36f;
        LastFlash=F.flash;Pain=FMath::Max(0.f,Pain-Dt);
        if(!Extra)Pose->Body=Sand::BodyReaction::derive(F,Time,Pain);
        float T=Time+(Style>=0?1.32f:0);
        auto ShieldStep=Pose->Cue.guard;
        const bool GuardRig=!Title&&(F.block||ShieldStep.weight>0)&&
            Skin->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()==65;
        ShieldStep.update(F,Dt,Pose->Takes[Block]->GetPlayLength(),Block,GuardRig,Pain);
        int Act=Idle;
        float U=-1;
        if(F.evading()){Act=F.evade.roll?Roll:Dash;U=EvadeBlend::phase(F);}
        else if(F.swing||F.charging){
            Act=F.move==Thrust||F.move==Bash?Lunge:(F.force>.48f||F.weapon||F.move==Smash)?Heavy:Cut;
            float Contact=Act==Heavy?11.f/24:8.f/17;
            U=F.swing?(F.swing>.38f?Contact*cap(1-(F.swing-.38f)/F.wind):Contact+(1-Contact)*cap(1-F.swing/.38f)):F.charging*.22f;
        }else if(Pain>0||F.stun||F.knock||F.broken){
            Act=Hurt;U=Pain>0?1-Pain/.36f:.55f+.07f*sinf(T*7);
        }else if((F.block&&!ShieldStep.moving)||F.recoil)Act=Block;
        else if(!F.mounted && F.speed>.12f)Act=F.speed<1.6f?Walk:F.speed<3.6f?Jog:Run;
        const bool Whole=!Extra&&!F.mounted&&!F.legLost&&!F.ankle&&!F.prone();
        const bool Hop=Whole&&F.evading()&&!F.evade.roll&&dot(F.face,F.dashDir)<-.55f;
        if(Hop)Touchdown=.24f;
        else if(Touchdown>0){
            // A back step ends on both feet before the guard comes up again.
            if(Act==Idle&&Whole){Act=Land;U=1-Touchdown/.24f;}
            Touchdown=Act==Land?FMath::Max(0.f,Touchdown-Dt):0;
        }
        if(Joy>0&&Act==Idle&&Whole&&!Title){
            const float Length=Pose->Takes[Leap]->GetPlayLength(),Hopped=Joy/Length;
            if(Hopped<2){Act=Leap;U=Hopped-floorf(Hopped);}
        }
        if(Pose->Current!=Act&&!Title){
            if(Act==Dash)Recast(Dash,Hop?AirStep:-1);
            // A short forehand from the woodpile breaks up repeated cuts.
            if(Act==Cut)Recast(Cut,Whole&&!F.weapon&&++Cuts%3==0?Chop:-1);
            if(Act==Hurt)Recast(Hurt,Whole&&F.trauma.descending()?Fall:-1);
        }
        const float Span=Pose->Takes[Act]->GetPlayLength();
        const bool Evading=Act==Roll||Act==Dash;
        const bool Repeat=Evading&&Pose->Current==Act&&Pose->At>U*Span+.001f;
        if(Pose->Current!=Act||Repeat){
            Pose->From=Pose->At;Pose->Previous=Pose->Current;
            Pose->Current=Act;Pose->Mix=0;
            Evasion.begin(Pose->From);
            if(Act>Run||Pose->Previous>Run)Cycle=0;
        }
        const bool Leaving=Pose->Previous==Roll||Pose->Previous==Dash;
        if(Pose->Mix<1&&(Evading||(Leaving&&Act<=Run))){
            const bool WasMoving=Pose->Previous>=Walk&&Pose->Previous<=Run;
            Pose->Mix=Evasion.step(Dt,Evading,(Evading?Act:Pose->Previous)==Roll,WasMoving,
                Leaving,Pose->Takes[Pose->Previous]->GetPlayLength(),Pose->From);
        }else Pose->Mix=cap(Pose->Mix+Dt*(Act>=Cut?16:8));
        const bool Moving=Act>=Walk&&Act<=Run;
        const float Rate=Cadence.rate(F,Dt,Span,Moving);
        if(Moving)Evasion.gaitRate=dot(F.face,F.stride)<-.2f?-Rate:Rate;
        if(U<0){
            Cycle=FootCadence::advance(Cycle,Dt*Rate,F,Moving);U=Cycle;
            // Both sides of a gait transition keep stepping. Freezing the
            // outgoing foot for a whole blend used to stall each acceleration.
            if(Moving&&Pose->Mix<1&&Pose->Previous>=Walk&&Pose->Previous<=Run)
                Pose->From=Cycle*Pose->Takes[Pose->Previous]->GetPlayLength();
        }
        Pose->At=Act==Block&&ShieldStep.take==Block?ShieldStep.at:cap(U)*Span;
        Pose->Cue=Title?Sand::PerformanceCue{}:Sand::PerformanceCue::actor(F,Style<0?0:Style,
            F.speed>.12f&&Moving,Cycle);
        Pose->Cue.guard=ShieldStep;
        // Keep the weapon-side hand active after losing the shield arm.
        // The shield-side solve independently checks the missing limb.
        const float Ready=(!Title&&Act<=Run&&!F.block&&!F.legLost&&!F.prone()&&(!Extra||!Arm))?
            (Act==Idle?.85f:Act==Walk?.61f:Act==Jog?.54f:.48f):0;
        const float CarryReady=F.mounted&&Act==Idle?1.f:Sand::cowerCarry(F.posture.pose,Ready);
        Pose->Stride=FMath::FInterpConstantTo(Pose->Stride,CarryReady,Dt,Act>=Cut||ShieldStep.moving?15:5);
        const bool Brace=!Arm && (F.block || F.recoil>.02f || (F.move==Bash && F.swing>.27f));
        const float LiftTarget=F.block?(F.guardZone==Sand::Head?19.f:F.guardZone==Sand::Leg?-44.f:0.f):0.f;
        Pose->GuardLift=FMath::FInterpConstantTo(Pose->GuardLift,LiftTarget,Dt,210.f);
        Pose->Weight=FMath::FInterpConstantTo(Pose->Weight,Brace?1.f-.24f*F.trauma.grip:0.f,Dt,Brace?18:6);
        Pose->Down=F.prone()?0:F.legLost?.43f:.23f*F.trauma.limp*(.5f+.5f*sinf(F.step));
        if(Arm)Pose->Weight=0;
        if(Pose->Body.oneLeg||Seated)Pose->Down=0;
        if(Extra)return;
        Skin->SetMorphTarget("Winter",Style<0?0:.84f);
        for(FName N:{FName("FoldL"),FName("FoldR")})Skin->SetMorphTarget(N,.88f);
    }
};
#endif // UE performer
