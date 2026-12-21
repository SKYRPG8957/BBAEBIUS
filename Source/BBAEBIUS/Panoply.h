#pragma once
#include "Scene.h"
#include "Mantle.h"

namespace Sand {
// Armour plates are fitted in joint space. Local angles always turn from
// forward to anatomical right, independent of the fighter's facing.
struct Basis {
    V o,x,y,z;
    V at(float u,float v,float w)const{return o+x*u+y*v+z*w;}
    V radial(float theta,float rx=1,float ry=1)const{return x*(cosf(theta)*rx)+y*(sinf(theta)*ry);}
};
inline Basis axisFrame(V a,V b,V hint){
    V w=(b-a).unit(),v=cross(w,hint);
    if(v.len()<.01f)v=cross(w,fabsf(w.z)<.8f?Up:V{0,1,0});
    v=v.unit();
    return {a,cross(v,w),v,w};
}
struct KitPose {
    V joint[19],nose,crown;
    V handle[2]={};
    V toe[2]={{1,0,0},{1,0,0}},instep[2]={Up,Up};
    bool fitted=false;
    V palm(bool right)const{
        if(fitted)return handle[right?1:0];
        int j=right?8:15;
        return joint[j]+(joint[j]-joint[j-1])*.21f;
    }
};
struct Panoply {
    Mesh plate,leather,cloth;
    Mantle mantle;
    static constexpr Tint bronze=0xad7740,rim=0xe6b164,silver=0xdfe1d9,steel=0x56616a,
        blue=0x283339,ox=0x46261a,scarlet=0x91101c,ink=0x1e2227;
    Span Weapons[2][2]={};
    Span Visor[2]={};
    void reset(){
        plate.size=leather.size=cloth.size=0;
        Visor[0]=Visor[1]={};
        for(auto& row:Weapons)for(auto& segment:row)segment={};
    }
    struct Profile{float h,a,b,offset=0;};
    static void shell(Mesh& m,Basis q,Profile low,Profile high,Tint color,int n=32,float begin=0,float arc=Tau){
        auto point=[&](float t,Profile r){return q.at(r.offset,0,r.h)+q.radial(t,r.a,r.b);};
        auto normal=[&](float t){
            V d=q.radial(t+Tau*.25f,low.a,low.b);
            return cross(d,point(t,high)-point(t,low)).unit();
        };
        for(int i=0;i<n;++i){
            float a=begin+arc*i/n,b=begin+arc*(i+1)/n;
            V p=point(a,low),u=point(b,low),v=point(b,high),w=point(a,high);
            V x=normal(a),y=normal(b);
            // Unwrap consecutive rings in the same angular chart, including the brow and neck.
            float ua=1.f+a/Tau,ub=1.f+b/Tau;
            float va=.47f+low.h+.3f*low.a,vb=.47f+high.h+.3f*high.a;
            m.put(p,x,color,ua,va);m.put(u,y,color,ub,va);m.put(v,y,color,ub,vb);
            m.put(p,x,color,ua,va);m.put(v,y,color,ub,vb);m.put(w,x,color,ua,vb);
        }
    }
    static void strip(Mesh& m,Basis q,Profile profile,float height,Tint c,float start=0,float arc=Tau){
        auto end=profile;end.h+=height;
        shell(m,q,profile,end,c,44,start,arc);
    }
    static void stud(Mesh& m,V p,V out,float radius,Tint col){
        m.rod(p,p+out*(radius*.79f),radius,radius*.61f,col,8);
    }
    void casque(Basis q,int rank,float t){
        Tint alloy=rank>=5?bronze:rank==3?0x828786:steel;
        // Vault, raised brow and flared hammered neck guard.
        Profile last={-.03f,.149f,.144f};
        for(int i=1;i<=12;i++){
            float a=i*Tau/48;
            Profile next={.184f*sinf(a)-.03f,.149f*cosf(a),.144f*cosf(a)};
            shell(plate,q,last,next,alloy,48);
            last=next;
        }
        strip(plate,q,{-.035f,.156f,.15f},.031f,bronze);
        strip(plate,q,{-.038f,.16f,.153f},.006f,rim);
        strip(plate,q,{-.006f,.157f,.15f},.005f,rim);
        shell(plate,q,{-.153f,.21f,.169f,-.026f},{-.031f,.152f,.148f},alloy,36,1.22f,Tau-2.44f);
        strip(plate,q,{-.157f,.213f,.17f,-.026f},.008f,bronze,1.22f,Tau-2.44f);
        // A dark backing under the eye openings and cheek louvres.
        shell(plate,q,{-.171f,.173f,.13f,.006f},{-.035f,.17f,.145f},ink,32,-1.48f,2.96f);
        shell(plate,q,{-.18f,.19f,.124f},{-.078f,.19f,.154f},alloy,32,-1.57f,3.14f);
        shell(plate,q,{-.039f,.218f,.173f},{-.014f,.15f,.148f},bronze,32,-1.7f,3.4f);
        strip(plate,q,{-.042f,.219f,.174f},.006f,rim,-1.7f,3.4f);
        strip(plate,q,{-.181f,.193f,.127f},.009f,rim,-1.65f,3.3f);
        strip(plate,q,{-.084f,.195f,.155f},.008f,bronze,-1.48f,2.96f);
        for(int i=-6;i<=6;i++){
            float a=i*.209f;
            V p=q.o+q.radial(a,.191f,.159f)-q.z*.082f;
            plate.rod(p,p+q.z*.043f,.005f,.006f,bronze,7,q.x);
            for(int j=0;j<4;++j){
                float b=a+(j%2?.092f:0);
                V spot=q.o+q.radial(b,.192f,.153f-j*.006f)-q.z*(.097f+j*.021f);
                stud(plate,spot,q.radial(b),.007f,ink);
            }
        }
        plate.rod(q.at(.193f,0,-.15f),q.at(.183f,0,-.033f),.012f,.017f,rim,8,q.y);
        for(int i=0;i<32;i++){
            float a=Tau*i/32;
            stud(plate,q.at(0,0,-.016f)+q.radial(a,.156f,.151f),q.radial(a),.006f,rim);
        }
        for(int s:{-1,1}){
            V ear=q.at(0,.16f*s,-.049f);
            plate.rod(ear,ear+q.y*(.023f*s),.047f,.043f,bronze,24,q.z);
            stud(plate,ear+q.y*(.023f*s),q.y*s,.018f,rim);
        }
        // Swept crest. Split the outline into uneven locks rather than a solid fan.
        Dice r{791};
        for(int i=0;i<56;i++){
            float a=-.85f+i*.044f;
            V base=q.at(-.144f*sinf(a),0,.17f*cosf(a)-.017f);
            V end=base+q.at(-.072f-.098f*sinf(a),.009f*sinf(5*t+2*a),.118f*cosf(a))-q.o;
            plate.rod(base,base+(end-base)*.28f,.019f,.018f,bronze,7,q.y);
            for(int j=0;j<3;j++){
                V tip=end+q.y*((j-1)*.012f)+q.z*(r.roll()*.022f);
                V mid=mix(base,tip,.62f)+q.z*.028f;
                Tint hue=shade(rank==6?scarlet:rank%2?0x143336:0x63372a,.63f+.48f*r.roll());
                cloth.rod(base,mid,.009f,.011f,hue,5,q.y);
                cloth.rod(mid,tip,.011f,.0018f,hue,5,q.y);
            }
        }
    }
    void sandal(const KitPose& rig,int side,bool hero){
        int foot=side?18:11;
        float scale=hero?1.f:1.056f;
        V ankle=rig.joint[foot],knee=rig.joint[foot-1];
        Basis footFrame=axisFrame(ankle,ankle+rig.instep[side],rig.toe[side]);
        auto local=[&](float x,float y,float z){return footFrame.at(x*scale,y*scale,z*scale);};
        // Ankle, instep and toe straps share the foot's orientation during lift.
        auto edge=[&](float a,float height){
            float x=cosf(a),y=sinf(a);
            return local(.055f+.149f*x,(.066f+.012f*x)*y,height+.015f*cap(x*x*x));
        };
        for(int i=0;i<28;i++){
            float a=i*Tau/28,b=(i+1)*Tau/28;
            V p=edge(a,-.111f),q=edge(b,-.111f),s=edge(a,-.09f),r=edge(b,-.09f);
            leather.quad(p,q,r,s,0x573321);
            leather.tri(local(.055f,0,-.11f),q,p,ox);
            leather.tri(local(.055f,0,-.09f),s,r,0x86502e);
        }
        for(int i=0;i<5;i++){
            float t=i*.25f;
            auto lace=[&](float angle,float offset){
                return local(.025f+.124f*t+offset,.069f*cosf(angle),
                    -.092f+(.103f-.061f*t)*sinf(angle));
            };
            for(int j=0;j<12;j++){
                float a=j*Tau/24,b=(j+1)*Tau/24;
                leather.quad(lace(a,-.012f),lace(a,.012f),lace(b,.012f),lace(b,-.012f),0x824629);
            }
            stud(plate,lace(Tau/4,0),footFrame.z,.007f,rim);
        }
        for(int sign:{1,-1}){
            V back=local(-.071f,0,-.026f),front=local(.028f,sign*.066f,-.008f);
            leather.quad(back,local(-.061f,sign*.041f,-.099f),local(.039f,sign*.066f,-.094f),front,ox);
            leather.rod(back,front,.012f,.011f,0x85472a,7,footFrame.z);
        }
        for(int j=0;j<3;j++)leather.band(ankle,knee,.011f+j*.081f,.066f+.005f*j,0x874a29,.022f);
    }
    void body(const KitPose& rig,const Fighter& f,bool hero,float time){
        const V* p=rig.joint;
        V z=(p[3]-p[1]).unit(),side=(p[6]-p[13]).unit();
        Basis q=axisFrame(p[1],p[3],cross(side,z));
        Tint accent=hero?scarlet:0x11414a;
        Tint alloy=f.rank>=5?bronze:steel;
        if(!hero&&!f.headLost){
            Visor[0].begin=plate.size;Visor[1].begin=cloth.size;
            casque(axisFrame(p[4]+rig.crown*.113f,p[4]+rig.crown*.23f,rig.nose),f.rank,time);
            Visor[0].end=plate.size;Visor[1].end=cloth.size;
        }
        if(!hero||f.cuirass){
            // Smaller overlapping lower plates let the torso bend.
            for(int j=0;j<4;j++){
                float h=.097f+.062f*j,a=.227f-.005f*j,b=.257f+.007f*j;
                shell(plate,q,{h,a,b,.014f},{h+.073f,a-.015f,b-.009f,.015f},alloy);
                strip(plate,q,{h,a+.001f,b+.001f,.014f},.008f,bronze);
            }
            shell(plate,q,{.342f,.227f,.288f,.015f},{.454f,.219f,.287f,.021f},alloy);
            shell(plate,q,{.454f,.219f,.287f,.021f},{.526f,.198f,.313f,.017f},alloy);
            shell(plate,q,{.526f,.198f,.313f,.017f},{.575f,.14f,.167f,.021f},alloy);
            shell(plate,q,{.511f,.208f,.326f,.021f},{.558f,.176f,.247f,.021f},alloy);
            shell(plate,q,{.558f,.176f,.247f,.021f},{.58f,.135f,.166f,.021f},alloy);
            strip(plate,q,{.575f,.14f,.167f,.021f},.031f,bronze);
            strip(plate,q,{.606f,.145f,.17f,.021f},.008f,rim);
            strip(plate,q,{.342f,.229f,.29f,.015f},.009f,bronze);
            for(int s:{-1,1}){
                for(int j=0;j<14;++j){
                    float a=s*(j+.5f)*.084f;
                    V base=q.at(.019f,0,.375f+.064f*fabsf(a))+q.radial(a,.229f,.296f);
                    plate.rod(base,base+q.y*(s*.034f)+q.z*.038f,.008f,.001f,rim,6,q.x);
                }
            }
        }
        // Pleated scarf and diagonal baldric. The cloth goes over the back too.
        // Fit a curved mantle over the trapezius and drape it down the back.
        Basis neck=axisFrame(p[3],p[3]+q.z,q.x);
        if(hero){
            auto fold=[&](float a,float t){
                float crease=.008f*sinf(a*11+t*2)+.005f*sinf(a*19-t);
                float radius=.13f+.117f*t+crease;
                return neck.o+neck.radial(a,radius,.147f+.206f*t+crease)
                    +q.z*(.081f-.089f*t-.113f*t*fabsf(cosf(a))+.014f*sinf(a-.6f)+.027f*sinf(t*3.14f));
            };
            for(int k=0;k<64;++k){
                float a=k*Tau/64,b=(k+1)*Tau/64;
                for(int j=0;j<14;++j){
                    float low=j/14.f,high=(j+1)/14.f;
                    auto vertex=[&](float angle,float h){
                        V du=fold(angle+.02f,h)-fold(angle-.02f,h);
                        V dv=fold(angle,h+.01f)-fold(angle,h-.01f);
                        cloth.put(fold(angle,h),cross(dv,du).unit(),j==12?bronze:accent,angle*.63f,h*.71f);
                    };
                    vertex(a,low);vertex(a,high);vertex(b,high);
                    vertex(a,low);vertex(b,high);vertex(b,low);
                }
                leather.rod(fold(a,1),fold(b,1),.005f,.005f,bronze,5,q.z);
            }
            V pin=fold(-.51f,.75f);
            V direction=(q.x-q.y*.39f+q.z*.41f).unit();
            Basis clasp=axisFrame(pin,pin+direction,q.z);
            plate.rod(pin-direction*.016f,pin+direction*.009f,.064f,.06f,bronze,32,clasp.y);
            plate.rod(pin+direction*.009f,pin+direction*.015f,.052f,.046f,rim,32,clasp.y);
            plate.rod(pin+direction*.014f,pin+direction*.02f,.042f,.041f,blue,24,clasp.y);
            for(int i=0;i<10;i++){
                V bar=clasp.radial(i*Tau/10);
                plate.rod(pin+direction*.021f,pin+direction*.022f+bar*.038f,.006f,.001f,rim,6,direction);
            }
            stud(plate,pin+direction*.021f,direction,.012f,rim);
            mantle.update(cloth,q,fold,accent,bronze,time);
        }
        for(int sign:{-1,1}){
            if(hero&&sign<0)continue;
            V prev{},edge{};
            for(int i=0;i<=22;i++){
                float t=i/22.f;
                float x=(.148f+.092f*sinf(t*Tau*.5f)+(!hero||f.cuirass?.036f:0.f))*sign;
                V a=q.at(x+.013f,.16f-.331f*t,.056f+t*.469f);
                V b=a+q.y*.066f+q.z*.043f;
                if(i&&(!hero||i<17)){
                    leather.quad(prev,edge,b,a,0xa36b48);
                    plate.rod(prev,a,.003f,.003f,bronze,5,q.z);
                    plate.rod(edge,b,.003f,.003f,bronze,5,q.z);
                }
                if(i%3==1&&(!hero||i<15))stud(plate,mix(a,b,.5f),q.x*sign,.008f,rim);
                prev=a;edge=b;
            }
        }
        shell(leather,q,{.034f,.22f,.246f,.015f},{.05f,.207f,.222f,.015f},0x815438);
        strip(leather,q,{.038f,.22f,.246f,.015f},.092f,0x945738);
        shell(leather,q,{.127f,.22f,.246f,.015f},{.14f,.169f,.179f,.015f},0x815438);
        for(float h:{.033f,.123f})strip(plate,q,{h,.222f,.248f,.015f},.01f,bronze);
        for(int i=0;i<32;i++){
            float a=Tau*i/32;
            stud(plate,q.at(.015f,0,.079f)+q.radial(a,.22f,.247f),q.radial(a),.009f,rim);
        }
        plate.rod(q.at(.226f,0,.078f),q.at(.25f,0,.078f),.07f,.063f,bronze,20,q.y);
        if(!hero){
            for(int i=0;i<22;i++){
                float a=i*Tau/22;
                V top=q.at(.013f,0,.055f)+q.radial(a,.242f,.27f);
                V hem=top+q.radial(a,.074f,.081f)-q.z*(.255f+.031f*cosf(a*6));
                hem=hem+q.x*(.055f*sinf(f.step+a)*cap(f.speed));
                V width=q.radial(a+Tau*.25f)*.036f;
                leather.quad(top-width,top+width,hem+width,hem-width,0x895138);
                plate.rod(hem-width,hem+width,.009f,.009f,bronze,6,q.z);
                stud(plate,hem+q.z*.034f,q.radial(a),.012f,rim);
            }
        }
        for(int j:{0,1}){
            int a=j?13:6;
            if(!(j?f.legLost:f.rightLegLost)){
                sandal(rig,j,hero);
                if(!hero){
                    V knee=p[a+4],ankle=p[a+5];
                    plate.rod(knee,ankle,.12f,.077f,alloy,20,q.y);
                    for(int k=0;k<4;k++)plate.band(knee,ankle,.04f+k*.3f,.124f-k*.013f,bronze,.023f);
                }
            }
            if(j?f.severed:f.disarmed)continue;
            V arm=p[a+1]-p[a];
            const float sideSign=j?-1.f:1.f;
            V outer=q.y*sideSign;
            Basis pauldron=axisFrame(p[a],p[a+1],outer);
            if(j||!hero||f.cuirass){
                plate.rod(pauldron.at(0,0,-.106f),pauldron.at(0,0,-.05f),.061f,.147f,hero?bronze:alloy,24,pauldron.x);
                for(int k=0;k<4;k++){
                    float r=.168f-k*.011f,h=k*.048f-.085f;
                    shell(plate,pauldron,{h,r-.021f,r-.011f},{h+.064f,r,r},hero?bronze:alloy,24,-2.02f,4.04f);
                    strip(plate,pauldron,{h+.064f,r+.001f,r+.001f},.008f,rim,-2.02f,4.04f);
                    for(int s:{-1,1})
                        stud(plate,pauldron.o+pauldron.z*(h+.042f)+pauldron.radial(s*1.57f)*r,
                            pauldron.radial(s*1.57f),.009f,rim);
                }
            }
            V b=p[a+1],wrist=p[a+2];
            leather.rod(b+arm*.014f,wrist,.091f,.062f,0x895239,20,q.z);
            for(int k=0;k<8;k++){
                float t=k*.12f+.045f;
                plate.band(b,wrist,t,.093f-.029f*t,k==0||k==7?rim:bronze,k==0||k==7?.026f:.008f);
            }
        }
    }
    void arms(const KitPose& rig,const Fighter& f,bool hero,float time){
        Stance pose=f.stance(time);
        V y=pose.y;
        Tint dye=hero?scarlet:0x12434b;
        ShieldPose shield=pose.shield;
        if(f.severed)shield=f.dropped.pose();
        else{
            V normal=(pose.x-pose.y*(f.block?.14f:.91f)).unit();
            shield.normal=normal;
            shield.centre=rig.palm(false)+normal*.117f;
        }
        Basis disk=axisFrame(shield.centre,shield.centre+shield.normal,shield.top);
        V c=disk.o,n=disk.z;
        auto point=[&](float a,float r,float d){return c+disk.radial(a)*r+n*d;};
        float radius=hero?.338f:.381f;
        leather.rod(c-n*.061f,c-n*.024f,radius,radius,0x905c3f,56,disk.x);
        cloth.rod(c-n*.029f,c,radius*.96f,radius*.965f,dye,56,disk.x);
        strip(plate,disk,{-.063f,radius,radius},.068f,bronze);
        shell(plate,disk,{.004f,radius,radius},{.009f,radius-.023f,radius-.023f},rim,56);
        for(float r:{.132f,radius-.05f,radius-.031f})
            shell(plate,disk,{.002f,r,r},{.004f,r-.006f,r-.006f},bronze,56);
        for(int j=0;j<32;j++){
            float a=Tau*j/32;
            stud(plate,point(a,radius-.014f,.007f),n,.0085f,bronze);
            if(j%2==0){
                V base=point(a,.114f,.006f),tip=point(a,radius-(j%4?.112f:.071f),.007f);
                V ridge=mix(base,tip,.31f)+n*.012f;
                for(int sign:{1,-1}){
                    V edge=point(a+sign*.117f,.168f,.005f);
                    plate.tri(base,ridge,edge,bronze);
                    plate.tri(ridge,edge,tip,rim);
                }
            }
        }
        for(int k=0;k<7;k++){
            float a=k*Tau/28,b=(k+1)*Tau/28;
            auto ring=[](float t){return Profile{.008f+.089f*sinf(t),.114f*cosf(t),.114f*cosf(t)};};
            shell(plate,disk,ring(a),ring(b),k<1?rim:bronze);
        }
        for(int s:{-1,1}){
            V anchor=c+disk.x*(.098f*s);
            plate.rod(anchor-n*.056f,anchor-n*.119f,.026f,.021f,bronze,12,disk.x);
        }
        leather.rod(c-n*.117f-disk.x*.1f,c-n*.117f+disk.x*.1f,.022f,.022f,0x8b5333,12,n);
        if(f.disarmed)return;
        auto& Segments=Weapons[hero?0:1];
        Segments[0].begin=plate.size;
        Segments[1].begin=leather.size;
        sword(rig,f,pose,dye,y);
        Segments[0].end=plate.size;
        Segments[1].end=leather.size;
    }
    void sword(const KitPose& rig,const Fighter& f,const Stance& pose,Tint dye,V y){
        V hand=rig.palm(true);
        V blade=weaponPose(f,pose).blade;
        V wide=cross(blade,y).unit(),ridge=cross(wide,blade).unit();
        V tip=hand+blade*1.03f,start=hand+blade*.135f;
        leather.rod(hand-blade*.142f,start,.023f,.024f,0x865135,14,y);
        for(int j=0;j<11;j++)plate.band(hand-blade*.139f,start,.09f*j,.024f,bronze,.003f);
        plate.rod(hand-blade*.164f,hand-blade*.127f,.032f,.04f,bronze,14,y);
        if(f.weapon==Weapon::Spear){spearMesh(plate,hand,blade,y,dye);return;}
        if(f.weapon==Weapon::Mace){
            plate.rod(start,tip,.027f,.024f,steel,16,y);
            for(int i=0;i<10;i++){
                V axis=wide*cosf(Tau*i/10)+ridge*sinf(Tau*i/10);
                plate.box(tip-blade*.119f+axis*.055f,axis*.05f,cross(blade,axis)*.009f,blade*.118f,bronze);
            }
            plate.band(start,tip,.94f,.109f,rim,.019f);
            return;
        }
        plate.rod(start-wide*.123f,start+wide*.123f,.019f,.019f,bronze,14,blade);
        plate.rod(start-blade*.038f,start+blade*.021f,.049f,.054f,rim,16,y,.58f);
        for(int sign:{-1,1}){
            V r=ridge*(sign*.014f);
            for(int edge:{-1,1}){
                V h=wide*(edge*(f.bladeRank?.052f:.042f));
                V root=start+blade*.021f,pointA=start+blade*.687f;
                plate.quad(root+r,root+h*.83f,pointA+h*.59f,pointA+r*.8f,0xb3c1c8);
                plate.quad(root+h*.83f,root+h,pointA+h*.73f,pointA+h*.59f,silver);
                plate.tri(pointA+r*.8f,pointA+h*.73f,tip,silver);
            }
        }
    }
};
}
