// Include after the field branch's performer and camera declarations.
#include "Laurel.h"
#include "Collar.h"
struct FFieldDress
{
    Sand::Mantle Cape;
    void Track(USkeletalMeshComponent* horse,const FHorseCoat& coat,bool riding){
        Cape.bow={};
        if(!riding||!horse||coat.Bind.Num()<4)return;
        FVector rest=(FVector::UpVector*191.6-coat.Front*39.5);
        FVector edge=FVector::ZeroVector;
        // Weights at the raised centre of the leather backrest.
        const double weights[]={0.,.5035,.4855,.011};
        for(int i=1;i<4;i++){
            FTransform pose=coat.Bind[i]*horse->GetSocketTransform(coat.Names[i],RTS_Component);
            edge+=pose.TransformPosition(rest)*weights[i];
        }
        FVector point=horse->GetComponentTransform().TransformPosition(edge)*.01;
        FVector forward=horse->GetComponentQuat().RotateVector(coat.Front).GetSafeNormal2D();
        Cape.bow={{float(point.X),float(point.Y),float(point.Z)},
                  {float(forward.X),float(forward.Y),0.f}};
    }
    struct Frame {
        Sand::V o,x,y,z;
        Sand::V at(float a,float b,float c)const{return o+x*a+y*b+z*c;}
    };
    void Draw(Sand::Mesh& mesh,USkeletalMeshComponent* body,float seconds,float wet,bool riding){
        using namespace Sand;
        auto bone=[body](const FName Name){
            const auto P=body->GetSocketLocation(Name)*.01;
            return V{float(P.X),float(P.Y),float(P.Z)};
        };
        V hips=bone("pelvis"),neck=bone("neck_01");
        V shoulders[2]={bone("upperarm_l"),bone("upperarm_r")};
        V side=shoulders[1]-shoulders[0];
        V up=(neck-hips).unit();
        V ahead=cross(side,up).unit();
        if(ahead.len()<.9f){
            auto Axis=body->GetForwardVector();
            ahead=V{float(Axis.X),float(Axis.Y),float(Axis.Z)};
        }
        Frame q{hips,ahead,cross(up,ahead).unit(),up};
        const Tint dye=shade(0x9e1625,1.f-.34f*wet),edge=shade(0xde9d50,1.f-.25f*wet);
        auto fold=[&](float a,float t){
            float crease=(.43f+.57f*t)*(.012f*sinf(a*13+t)+.006f*sinf(a*19-t)+.003f*sinf(a*32+2*t));
            float sn=sinf(a),cs=cosf(a);
            V pos=neck+q.x*((.107f+.142f*t+crease)*cs)
                +q.y*((.115f+.249f*t+crease)*sn)
                +q.z*(.079f-.066f*t-.144f*t*fabsf(cs)+.023f*cap(-cs)*sinf(t*3.14f)+.008f*sinf(a-.71f)+.021f*sinf(t*3.14f));
            // Lift the fold over the animated deltoid, including when guarding.
            V delta=pos-shoulders[sn>0?1:0];
            float u=dot(delta,q.x),v=dot(delta,q.y);
            float dist=sq(u/.169f)+sq(v/.175f);
            if(dist<1){
                float height=.134f*sqrtf(1-dist)-dot(delta,up);
                pos=pos+up*(cap(height,0,.17f)*cap((1.f-dist)*4.f));
            }
            return pos;
        };
        // Smooth the shoulder silhouette without flattening the raised trim.
        constexpr int Slices=128,Rows=24;
        V folds[Slices][Rows+1],normals[Slices][Rows+1];
        for(int i=0;i<Slices;i++)for(int j=0;j<=Rows;++j)
            folds[i][j]=fold(i*Tau/Slices,float(j)/Rows);
        for(int i=0;i<Slices;i++)for(int j=0;j<=Rows;++j){
            V acrossFold=folds[(i+1)%Slices][j]-folds[(i+Slices-1)%Slices][j];
            V downward=folds[i][j==Rows?j:j+1]-folds[i][j?j-1:j];
            normals[i][j]=cross(downward,acrossFold).unit();
        }
        for(int i=0;i<Slices;i++)for(int j=0;j<Rows;j++){
            auto put=[&](int u,int v){
                float a=Tau*u/Slices,t=float(v)/Rows;
                float rib=.92f+.085f*sinf(13*a+t)+.046f*sinf(19*a-t)+.03f*sinf(32*a+t*2);
                float ao=.68f+.32f*cap(t*4);
                float light=rib*ao*(.96f+.04f*cosf(v*2.6f+u*.2f));
                Tint fabric=shade(dye,light);
                if(j==Rows-2||j==Rows-3||j==Rows-6||j==2)fabric=shade(edge,light*(j==Rows-6?.77f:1.05f));
                else if(j==Rows-4||j==Rows-1||j<=1)fabric=shade(dye,light*.63f);
                mesh.put(folds[u][v],normals[u][v],fabric);
            };
            int next=(i+1)%Slices;
            put(i,j);put(i,j+1);put(next,j+1);
            put(i,j);put(next,j+1);put(next,j);
        }
        collar(mesh,folds,normals,edge,dye);
        V pin=fold(-.61f,.75f);
        V axis=(q.x-q.y*.47f+up*.51f).unit();
        mesh.rod(pin-axis*.01f,pin+axis*.014f,.056f,.054f,Brass,28,q.y);
        mesh.rod(pin+axis*.014f,pin+axis*.021f,.049f,.044f,Gold,28,q.y);
        mesh.rod(pin+axis*.021f,pin+axis*.026f,.034f,.031f,0x203447,24,q.y);
        V across=cross(axis,up).unit(),top=cross(across,axis).unit();
        V face=pin+axis*.026f;
        for(int i=0;i<12;i++){
            float a=Tau*i/12;
            V out=across*cosf(a)+top*sinf(a);
            V rib=face+out*.026f;
            mesh.rod(face+axis*.003f,rib,.0037f,.0008f,Gold,6,axis);
            V bead=face+out*.047f-axis*.007f;
            mesh.rod(bead,bead+axis*.004f,.0038f,.0027f,Gold,6,up);
        }
        mesh.rod(face,face+axis*.009f,.01f,.008f,Gold,16,up);
        // Keep the hem clear of the saddle. Preserve the free cloth state
        // across mounting to avoid a pop when stepping down.
        Cape.update(mesh,q,fold,dye,edge,seconds,riding);
        laurel(mesh,Cape,edge,wet);
    }
};
