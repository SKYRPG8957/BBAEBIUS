#include "GladiatorGear.h"
#include "Caliga.h"
#include "Footing.h"

namespace Sand {
// Millimetres in the Littoral41 foot socket, X forward and +Y outboard
// for the right foot. Keep the moving sole, stirrup and ankle bind intact.
struct ArenaCaliga {
    Mesh& m;
    struct Point { V p,n; };
    static constexpr Tint Oak=0x542c20,Ox=0x653322,Umber=0x381d18,
        Back=0x291917,EdgeHide=0x935639,Wear=0xa76b43,Bed=0x79452a;
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    static V unit(V x){return x*(1.f/fmaxf(1.e-10f,x.len()));}
    static V blend(V a,V b,float t){return a*(1-t)+b*t;}
    static V spline(V a,V b,V c,V d,float t){
        return b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*t)*t)*(.5f*t);
    }
    template<int N> static V path(const V (&p)[N],float u){
        int i=int(u);
        if(i<0)i=0;
        if(i>=N-1)i=N-2;
        V a=i?p[i-1]:p[0]*2-p[1],d=i+2<N?p[i+2]:p[i+1]*2-p[i];
        return spline(a,p[i],p[i+1],d,u-i);
    }
    void vertex(Point a,Tint c){m.put(a.p*.001f,a.n,c);}
    void tri(Point a,Point b,Point c,Tint col){
        const V n=cross(b.p-a.p,c.p-a.p);
        if(dot(n,a.n+b.n+c.n)<0){const Point t=b;b=c;c=t;}
        vertex(a,col);vertex(b,col);vertex(c,col);
    }
    void quad(Point a,Point b,Point c,Point d,Tint col){
        tri(a,b,c,col);tri(a,c,d,col);
    }
    void flat(V a,V b,V c,V d,Tint col){
        const V n=unit(cross(c-a,d-b));
        quad({a,n},{b,n},{c,n},{d,n},col);
    }
    // Two skins and rolled shoulders on a strip. Varying width and bank
    // follow the last continuously, including on the cut, inside surface.
    template<class Patch> void strap(int segments,Patch surface,float thickness,Tint col,float facing=1.f){
        constexpr float widths[]={-.86f,0,.86f,.97f,1,1,.94f,-.94f,-1,-1,-.97f};
        constexpr float heights[]={1,1.065f,1,.89f,.68f,.16f,0,0,.16f,.68f,.89f};
        constexpr float sides[]={0,0,0,.46f,1,1,0,0,-1,-1,-.46f};
        constexpr float tops[]={1,1,1,.88f,.18f,-.14f,-1,-1,-.14f,.18f,.88f};
        constexpr int count=sizeof(widths)/sizeof(float);
        Point prev[count],row[count];
        for(int i=0;i<=segments;++i){
            float u=float(i)/segments;
            for(int k=0;k<count;++k){
                const float w=widths[k];
                const V p=surface(u,w);
                const V a=unit(surface(cap(u+.003f),w)-surface(cap(u-.003f),w));
                const V b=unit(surface(u,w+.01f)-surface(u,w-.01f));
                const V n=unit(cross(a,b))*facing;
                const V side=unit(b-a*dot(b,a));
                row[k]={p+n*(heights[k]*thickness),unit(n*tops[k]+side*sides[k])};
            }
            for(int k=0;k<count;++k){
                const int j=(k+1)%count;
                if(i)quad(prev[k],row[k],row[j],prev[j],
                    k<=1?col:k==6?Back:k==4||k==8?Umber:k==2||k==10?EdgeHide:Oak);
            }
            if(!i||i==segments){
                const V mid=blend(row[1].p,blend(row[6].p,row[7].p,.5f),.5f);
                const V n=unit(surface(u,0)-surface(i?.996f:.004f,0));
                for(int k=0;k<count;++k)tri({mid,n},{row[k].p,n},{row[(k+1)%count].p,n},Umber);
            }
            for(int k=0;k<count;++k)prev[k]=row[k];
        }
    }
    // Match the deformable tread's edges. The welt stops above its
    // maximum dent; there is no second rigid outsole under the toes.
    using Tread=Footing::Sole;
    static V ledge(int row,int side){
        const float x=Tread::x(row);
        const float y=Tread::y(row,side>0?Tread::Cols-1:0,1);
        return {10*x,10*y,-110+10*Tread::curve(x)};
    }
    static V outline(int j){
        constexpr int count=Tread::Rows*2;
        j=(j+count)%count;
        return j<Tread::Rows?ledge(j,-1):ledge(count-1-j,1);
    }
    static V rim(int j,int k){
        constexpr float out[]={.25f,.87f,1.14f,1.12f,.72f,1.08f,1.06f,.52f,-.90f};
        constexpr float rise[]={-3.6f,-3.24f,-2.73f,-1.89f,-1.38f,-.82f,1.18f,1.95f,2.26f};
        const V t=outline(j+1)-outline(j-1);
        const V lateral=unit({t.y,-t.x,0});
        return outline(j)+lateral*out[k]+Up*rise[k];
    }
    void welt(){
        constexpr Tint edge[]={Back,Umber,Oak,Wear,Umber,Ox,EdgeHide,Oak};
        constexpr int count=Tread::Rows*2;
        for(int j=0;j<count;++j){
            for(int k=0;k<8;++k){
                const V a=rim(j,k),b=rim(j+1,k),c=rim(j+1,k+1),d=rim(j,k+1);
                auto normal=[&](int i){
                    const V u=rim(i+1,k)-rim(i-1,k);
                    return unit(cross(u,rim(i,k+1)-rim(i,k)));
                };
                const V n=normal(j),o=normal(j+1);
                quad({a,n},{b,o},{c,o},{d,n},edge[k]);
            }
        }
        for(int j=0;j<Tread::Rows-1;++j){
            flat(rim(j,8),rim(j+1,8),rim(count-2-j,8),rim(count-1-j,8),Bed);
            flat(rim(j,0),rim(count-1-j,0),rim(count-2-j,0),rim(j+1,0),Back);
        }
    }
    // Curves run from the medial edge over the instep to the little toe.
    // The outboard side of this rig lies well outside an ankle-centred oval.
    static V arch(float row,float t){
        constexpr V last[][11]={
            {{8,-40,-109.5f},{8,-34.5f,-76},{21.5f,-35,-47.5f},{38.5f,-29.5f,-27},{57.5f,-18.5f,-17},{70,3,-17.5f},
             {60,25,-17.5f},{40.5f,39.5f,-26.5f},{23.5f,46,-47},{12,45,-77},{8,42.5f,-109}},
            {{53,-28,-109},{54,-21.5f,-75.5f},{61,-24.5f,-60},{71,-20,-47},{79,-11.5f,-37.5f},{85.5f,4,-37},
             {80,23.5f,-40.5f},{74.5f,37.5f,-51.5f},{64.5f,55.5f,-65},{57,63.5f,-84.5f},{52,64,-109}},
            {{94,-32,-109.5f},{95,-29,-85.5f},{96,-26.5f,-70.5f},{98.5f,-19.5f,-57.5f},{102,-9.5f,-50.5f},{104.5f,7,-53.5f},
             {104.5f,26.5f,-60.5f},{102.5f,48,-67.5f},{100.5f,64.5f,-73},{96.5f,69,-87},{94,70,-109.5f}},
            {{129,-28,-109.5f},{131,-20.5f,-87.5f},{131,-20,-78},{131,-16,-70},{132,-8,-65.5f},{133,2.5f,-66},
             {133,19,-68.5f},{131,35.5f,-76.5f},{129,51,-82},{130,64,-92},{129,70,-109.5f}}
        };
        const V crossSections[]={path(last[0],t),path(last[1],t),path(last[2],t),path(last[3],t)};
        return path(crossSections,row);
    }
    static V dock(float a){
        // Intersect an ankle ray with the welt and bury the stay end inside it.
        const V axis={-cosf(a),sinf(a),0},root={2,0,0};
        for(int j=0;j<2*Tread::Rows;++j){
            const V p=outline(j),q=outline(j+1),edge=q-p;
            const float w=cross(axis,edge).z;
            if(fabsf(w)<.00001f)continue;
            const float u=cross(p-root,axis).z/w;
            if(u>=-.001f&&u<=1.001f&&cross(p-root,edge).z/w>0)
                return blend(p,q,cap(u))-axis*3.65f;
        }
        return {-54,0,-109};
    }
    static V quarter(float a,float z){
        const float c=cosf(a),s=sinf(a);
        const float low=ease((-z-25)/44),side=ease((fabsf(a)-.80f)/.85f);
        const float back=expf(-sq((a+.145f)*2.35f));
        const float outer=ease((a-.8f)/.66f);
        const float heel=39.9f+low*1.7f+back*(11.f+low*2.1f);
        const float reach=44.3f+outer*.35f-low*(7.3f-8.f*outer);
        const float r=heel*(1-side)+reach*side;
        V p={2-r*c,r*s,z};
        if(z< -85){
            const V start=dock(a);
            const float weight=ease((-z-85)/22);
            p=blend(p,{start.x,start.y,z+(start.z+107.f)},weight);
        }
        return p;
    }
    void counter(){
        // Two curved heel stays joined by tapered ribs, with real openings.
        auto hem=[&](float u,float w){
            const float a=(u-.5f)*3.66f;
            return quarter(a,-21-7.2f*(1-cosf(a))+7*w);
        };
        strap(38,hem,3.f,Ox,-1);
        strap(38,[](float u,float w){
            const float a=(u-.5f)*3.66f;
            return quarter(a,-91.f+6*cosf(a)+11*w);
        },3.25f,Oak,-1);
        for(int i=-3;i<=3;++i){
            strap(10,[i](float u,float w){
                const float a=i*(.525f+.029f*u)+w*(i==0?.162f:.115f+.027f*u);
                const float end=-21-7.2f*(1-cosf(a));
                return quarter(a,-107.f*(1-u)+end*u)+V{-cosf(a),sinf(a),0}*1.8f;
            },3.2f,i==0?Ox:Oak);
        }
    }
    void straps(){
        for(int i=0;i<4;++i){
            strap(38,[i](float u,float w){
                const float v=u*10;
                const float width=(i==0?.215f:i==3?.19f:.17f)*(1+.24f*sinf(u*Tau*.5f));
                return arch(i+width*w,v);
            },2.8f,i==0||i==3?Ox:Oak,-1);
        }
    }
    // Each lace emerges through a brass eye, crosses the bridge, and
    // tucks behind the other run. Offsets follow the local leather normal.
    static Point bridge(float r,float t){
        const V s=arch(r+.01f,t)-arch(r-.01f,t);
        const V b=arch(r,t+.01f)-arch(r,t-.01f);
        return {arch(r,t),unit(cross(s,b))};
    }
    template<class Curve>
    void cord(int count,float radius,Tint color,Curve fn){
        constexpr int sides=6;
        Point last[sides],row[sides];
        for(int i=0;i<=count;++i){
            const float t=float(i)/count;
            const Point o=fn(t);
            const V d=unit(fn(cap(t+.006f)).p-fn(cap(t-.006f)).p);
            const V l=unit(cross(o.n,d)),u=unit(cross(d,l));
            for(int j=0;j<sides;++j){
                const float a=Tau*j/sides;
                const V n=l*cosf(a)+u*sinf(a);
                row[j]={o.p+n*radius,n};
            }
            for(int j=0;j<sides;++j){
                const int k=(j+1)%sides;
                if(i)quad(last[j],last[k],row[k],row[j],j<3?color:shade(color,.79f));
                if(!i||i==count){
                    const V n=d*(i?1.f:-1.f);
                    tri({o.p,n},{row[j].p,n},{row[k].p,n},Umber);
                }
            }
            for(int j=0;j<sides;++j)last[j]=row[j];
        }
    }
    void fitting(Point o,float size,bool eye=false){
        const V u=unit(cross(o.n,fabsf(o.n.z)<.82f?Up:V{1,0,0})),v=cross(o.n,u);
        auto ring=[&](int i,int k){
            const float a=Tau*i/10.f;
            const V r=u*cosf(a)+v*sinf(a);
            constexpr float radius[]={.79f,1.f,.84f,.53f,.43f};
            constexpr float height[]={-.18f,.07f,.31f,.39f,-.02f};
            return o.p+r*(size*radius[k])+o.n*(size*height[k]);
        };
        for(int i=0;i<10;++i){
            const int end=eye?4:3;
            for(int k=0;k<end;++k)flat(ring(i,k),ring(i+1,k),ring(i+1,k+1),ring(i,k+1),k==2?Gilt:k==1?Brass:Iron);
            tri({ring(i,end),o.n},{ring(i+1,end),o.n},
                {o.p+o.n*(eye?0:.42f*size),o.n},eye?Back:Brass);
        }
    }
    void ties(){
        for(int i=0;i<=3;++i)for(int s:{-1,1}){
            Point a=bridge(float(i),5+1.55f*s);
            a.p=a.p+a.n*2.9f;
            fitting(a,3.42f,true);
        }
        for(int i=0;i<3;++i)for(int s:{-1,1}){
            cord(15,1.56f,s==1?0xa36038:0x81442a,[i,s](float f){
                const float u=ease(f);
                const float t=5+s*1.55f*(1-2*f);
                Point q=bridge(i+u,t);
                const float crossing=4*f*(1-f);
                const float rise=2.42f+2.22f*ease(12*f*(1-f))+
                    (s==1?2.92f:-.42f)*sq(crossing);
                q.p=q.p+q.n*rise;return q;
            });
        }
    }
    // Tie the cut ends of the cuff into the highest instep strap.
    static V link(float s,float u,float w){
        const float a=s*1.735f;
        const Point tip=bridge(0,5+s*2.48f);
        const V base=quarter(a,-29.9f)+V{-cosf(a),sinf(a),0}*1.9f;
        const V out={0,s*3.65f,0};
        return blend(base,tip.p+tip.n*1.92f,u)+out*(4*u*(1-u))+Up*(4.8f*w);
    }
    void studs(){
        for(float s:{-1.f,1.f}){
            strap(8,[s](float u,float w){return link(s,u,w);},2.5f,Ox,-s);
            const V along=link(s,1,0)-link(s,.97f,0);
            const V n=unit(cross(along,Up))*(-s);
            fitting({link(s,.89f,0)+n*2.50f,n},2.48f);
        }
        for(int i=-3;i<=3;++i){
            const float a=i*.552f;
            const float z=-23.8f-7.2f*(1-cosf(a));
            const V n=unit(cross(Up,quarter(a+.01f,z)-quarter(a-.01f,z)));
            fitting({quarter(a,z)+V{-cosf(a),sinf(a),0}*1.8f+n*3.34f,n},i?2.4f:3.f);
        }
    }
    static void make(Mesh& mesh,bool left){
        const int first=mesh.size;
        ArenaCaliga shoe{mesh};
        shoe.welt();shoe.counter();shoe.straps();shoe.ties();shoe.studs();
        if(left)for(int i=first;i<mesh.size;i+=3){
            for(int j=0;j<3;++j){
                auto& v=mesh.data[i+j];v.p.y*=-1;v.n.y*=-1;
            }
            const Vertex t=mesh.data[i+1];mesh.data[i+1]=mesh.data[i+2];mesh.data[i+2]=t;
        }
    }
};
} // namespace Sand

#ifndef BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include "Harness.h"
#include "Serialization/MemoryReader.h"
#include "Portrait.inl"
#include "Components/BoxComponent.h"
static UProceduralMeshComponent* ForgePart(USceneComponent* Parent,FName Socket,const Sand::Mesh& Source){
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    const bool Shin=Socket==TEXT("calf_l")||Socket==TEXT("calf_r");
    for(int I=0;I<Source.size;I++){
        const auto& Vert=Source.data[I];
        P.Add(WorldPoint(Vert.p));N.Add(WorldPoint(Vert.n)*.01);
        FVector Normal=N.Last();
        FVector Axis=FMath::Abs(Normal.Z)>.71?FVector::UpVector:FMath::Abs(Normal.Y)>.71?FVector::RightVector:FVector::ForwardVector;
        FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
        FVector Y=Axis^X;
        UV.Emplace((P.Last()|X)/69.+.3,(P.Last()|Y)/69.+.2);
        Tangents.Emplace((X-Normal*(X|Normal)).GetSafeNormal(),(Normal|Axis)<0);
        unsigned C=Vert.color;
        auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
        // Q1 varies the bronze shade per facet. Only the straps and lining
        // have fixed leather colours across its five finishes.
        const bool PlatedShin=Shin&&C!=0x623322&&C!=0x663320&&C!=0x762d22&&C!=0x3c2220&&C!=0x44302a;
        Linear.A=PlatedShin?.68f:C==Sand::Leather||C==Sand::Wine?.05f:C==Sand::Dark?.42f:
            (C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||C==Sand::Edge||
             C==Sand::Gold||C==Sand::Silver||C==0x4c6657||C==0xdca14b||C==0xd9a65c||C==0x556274||C==0x9d6737)?.79f:.03f;
        Colors.Add(Linear.ToFColor(false));
        Index.Add(I%3==0?I:I%3==1?I+1:I-1);
    }
    Item->CreateMeshSection(0,P,Index,N,UV,Colors,Tangents,false);
    Item->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina")));
    Item->RegisterComponent();
    return Item;
}
static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source){
    return ForgePart(Parent,Socket,Source);
}
static UProceduralMeshComponent* ForumPiece(USceneComponent* Parent,const Sand::Mesh& Source){
    return ForgePart(Parent,NAME_None,Source);
}
void FPerformer::Equip(){
    Sand::Mesh M;
    if(Equipment&8){
        // At court the portrait and the royal garments own the costume.
        // No gladiator harness, collision hull or invisible weapon mesh.
        Sword=ForgePiece(Skin,"hand_r",M);
        Shield=ForgePiece(Skin,"hand_l",M);
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        return;
    }
    Sand::primaryGear(M,Kit,(Equipment&16)||Style==1||Style==4);
    if(Equipment&1){
        using namespace Sand;
        for(float Sign:{-1.f,1.f}){
            V X={Sign*.009f,0,0};
            M.rod(Up*.153f+X,Up*.77f+X,.003f,.001f,Gilt,8);
            M.rod(Up*.11f,Up*.07f+V{0,Sign*.133f,0},.017f,.006f,Gilt,12);
        }
    }
    Sword=ForgePiece(Skin,"hand_r",M);
    Sword->SetRelativeLocation({4,-2,-5});
    M.size=0;
    Sand::secondaryGear(M,Kit,Style,Extra);
    if(Ally){
        for(int I=0;I<M.size;++I){
            auto& Color=M.data[I].color;
            if(Color==Sand::Wine||Color==0x16434b)Color=0x175365;
        }
    }
    if(Sand::usesShield(Kit))GroundShield.Fit(M,Kit,Style,Extra);
    Shield=ForgePiece(Skin,"hand_l",M);
    // R1 is authored around the centre of the transverse hand grip.
    // Align it with the palm in the ClaspL/FoldL pose on the main cast.
    const bool RoundGrip=!Extra&&(Kit==Sand::School::Open||Kit==Sand::School::Thraex||
        Kit==Sand::School::Hoplomachus);
    Shield->SetRelativeLocation(RoundGrip?FVector(1.3,4.4,-7.3):FVector(4,0,-5));
    if(Equipment&4){
        M.size=0;
        using namespace Sand;
        V C={0,0,.083f};
        M.rod(C,C+Up*.024f,.156f,.155f,Leather,56,{1,0,0},.88f);
        for(float H:{.0f,.021f})M.rod(C+Up*H,C+Up*(H+.004f),.158f,.158f,Gilt,56,{1,0,0},.88f);
        Helm=ForgePiece(Skin,"head",M);
    }
    if(Style>=0 && !Extra){
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        M.size=0;
        using namespace Sand;
        for(int K=0;K<9;K++){
            float A=K*.17f,B=(K+1)*.17f;
            M.rod(Up*(.124f+.059f*sinf(A)),Up*(.124f+.059f*sinf(B)),.12f*cosf(A),.12f*cosf(B),Style==4?Gilt:Iron,44,{1,0,0},.864f);
        }
        M.rod(Up*.111f,Up*.126f,.122f,.122f,Gilt,48,{1,0,0},.87f);
        for(int J:{-1,1}){
            V P={.004f,.096f*J,.117f};
            M.rod(P,P+V{-.01f,.002f*J,-.142f},.043f,.029f,Iron,16,{1,0,0},.19f);
        }
        if(Kit==School::Murmillo||Kit==School::Secutor){
            const bool Crest=Kit==School::Murmillo;
            M.rod(Up*.111f,Up*.125f,.16f,.147f,Brass,54,{1,0,0},.88f);
            for(int I=0;I<13;++I){
                const float A=.135f*(I-6);
                V P={.129f*cosf(A),.116f*sinf(A),0};
                M.rod(P-Up*.04f,P+Up*.113f,I%3?.003f:.007f,.003f,Iron,6);
            }
            if(Crest){
                for(int I=0;I<25;I++){
                    const float U=I/24.f;
                    V P={.125f-.25f*U,0,.163f-.047f*sq(U*2-1)};
                    M.rod(P,P+V{.031f-.094f*U,0,.109f+.056f*sinf(Tau*.5f*U)},.013f,.009f,Ally?0x1e5961:Wine,8);
                }
            }
        }else if(Kit==School::Thraex){
            for(float S:{-1.f,1.f}){
                V A={.016f,.074f*S,.151f};
                M.rod(A,A+V{-.116f,.027f*S,.113f},.022f,.002f,Gilt,11);
            }
        }
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetAbsolute(false,false,true);
    }else if(Style>=0){
        M.size=0;Sand::helmet(M,Style);
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetRelativeLocation({-2,0,5.9});
        Helm->SetRelativeScale3D({1.23,1.17,1.18});
    }
    if(!Extra){
        for(int I=0;I<2;++I){
            M.size=0;
            if(Skin->GetNumBones()==65)Sand::ArenaCaliga::make(M,I==0);
            else Sand::Harness::boot(M,I==0);
            ForgePiece(Skin,I?"foot_r":"foot_l",M);
        }
    }
    if(Style>=0&&!Extra){
        using namespace Sand;
        M.size=0;
        for(int K=0;K<6;++K){
            float W=.175f-.014f*K;
            V P=Up*(-.074f+.019f*K);
            M.rod(P,P+Up*.026f,W,W-.008f,K==0?Gilt:K%2?Leather:Dark,32,{0,1,0},.85f);
        }
        ForgePiece(Skin,"neck_01",M);
    }
    const bool HeavyShell=Style>=0?(Kit!=Sand::School::Retiarius&&Kit!=Sand::School::Slinger):(Equipment&2)!=0;
    if(!Extra){
        M.size=0;Sand::Harness::cuirass(M,HeavyShell,Style);
        ForgePiece(Skin,"spine_01",M);
        if(!HeavyShell){
            M.size=0;Sand::Harness::crossbelt(M);
            ForgePiece(Skin,"spine_01",M);
        }
        Sand::Mesh LeftSkirt,RightSkirt;
        M.size=0;Sand::Harness::belt(M,LeftSkirt,RightSkirt,Style>=0);
        ForgePiece(Skin,"pelvis",M);
        ForgePiece(Skin,"thigh_l",LeftSkirt);
        ForgePiece(Skin,"thigh_r",RightSkirt);
        for(bool Right:{false,true}){
            M.size=0;Sand::Harness::greave(M,Right,Style,HeavyShell);
            ForgePiece(Skin,Right?"calf_r":"calf_l",M);
        }
        Sand::Mesh Lower;
        M.size=0;
        if(Sand::Harness::swordArm(M,Lower)){
            ForgePiece(Skin,"upperarm_r",M);
            ForgePiece(Skin,"lowerarm_r",Lower);
        }
        M.size=0;Sand::Harness::shieldArm(M,HeavyShell);
        ForgePiece(Skin,"lowerarm_l",M);
    }
    if(Kit!=Sand::School::Open){
        M.size=0;
        // Contrasting upper-arm bands keep allies identifiable after target changes.
        for(float H:{-.072f,-.046f}){
            M.rod(Sand::Up*H,Sand::Up*(H+.023f),.114f,.112f,Ally?0x237587:0x9a2523,26);
        }
        ForgePiece(Skin,"upperarm_r",M);
    }
    if(HeavyShell&&Extra){
        // The more distant squad wears a simpler set of overlapping lames.
        using namespace Sand;
        M.size=0;
        for(int J=-2;J<7;J++){
            float H=.046f*J,W=.25f+.018f*sinf(J*.49f)+(J<1?.018f:0);
            V P=Up*H+V{.021f,0,0};
            M.rod(P,P+Up*.051f,W+.006f,W,Style%2?Steel:Iron,48,{0,1,0},.764f);
            M.rod(P,P+Up*.006f,W+.008f,W+.008f,Gilt,48,{0,1,0},.764f);
            for(float Sign:{-1.f,1.f}){
                V Rivet=P+V{W*.64f,W*Sign*.544f,.025f};
                M.rod(Rivet,Rivet+V{.012f,.003f*Sign,0},.008f,.006f,Gilt,10);
            }
        }
        ForgePiece(Skin,"spine_01",M);
        for(int J:{0,1}){
            M.size=0;
            V End={.103f,J?.02f:-.02f,-.25f};
            M.rod(End*.26f,End,.067f,.051f,Iron,32);
            M.band(End*.26f,End,.08f,.071f,Gilt,.014f);
            M.band(End*.26f,End,.92f,.056f,Gilt,.014f);
            ForgePiece(Skin,J?"lowerarm_r":"lowerarm_l",M);
            M.size=0;
            for(int K=0;K<3;K++){
                V P={0,J?.028f:-.028f,-.045f*K};
                M.rod(P,P+Up*.064f,.106f,.082f,K%2?Iron:Gilt,32);
            }
            ForgePiece(Skin,J?"upperarm_r":"upperarm_l",M);
        }
    }
}
void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& Drop){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    const bool Pole=Kit==Sand::School::Retiarius||Kit==Sand::School::Hoplomachus;
    if(Kit==Sand::School::Retiarius&&!Drop.active)Shield->SetVisibility(F.throwWait<=0&&!F.severed);
    if(Sand::usesShield(Kit)&&(Fallen||Drop.active))GroundShield.Drop(Shield,F,Drop);
    if(Fallen){
        auto Release=[&](UProceduralMeshComponent* Gear,FVector Half,float Center,double Spin){
            if(Gear->GetAttachParent()!=Skin)return;
            auto* Shape=NewObject<UBoxComponent>(Skin->GetOwner());
            Shape->SetWorldTransform(FTransform(Gear->GetComponentQuat(),Gear->GetComponentLocation()+Gear->GetUpVector()*Center));
            Shape->InitBoxExtent(Half);
            Shape->SetCollisionProfileName("PhysicsActor");
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
            Shape->RegisterComponent();
            Gear->AttachToComponent(Shape,FAttachmentTransformRules::KeepWorldTransform);
            Shape->SetSimulatePhysics(true);
            Shape->SetAngularDamping(2.4f);
            Shape->SetPhysicsLinearVelocity(Front*48+Side*Spin*92+Up*30);
            Shape->SetPhysicsAngularVelocityInDegrees(Side*230*Spin+Up*115);
        };
        Release(Sword,Pole?FVector(5,10,126):FVector(4,7,65),Pole?64:47,1);
        const bool Large=Kit==Sand::School::Murmillo||Kit==Sand::School::Secutor;
        if(!GroundShield.Released&&Shield->IsVisible())Release(Shield,Large?FVector(56,34,11):FVector(32,32,9),10,-1);
        return;
    }
    if(!Drop.active&&!GroundShield.Released){
        FVector Dir=FMath::Lerp(Front*.49-Side,Front-Side*.15,double(Pose->Weight));
        if(Pose->Body.release>.001f)
            Dir=FMath::Lerp(Dir,Front*.10-Side-Up*(.48+.22*Pose->Body.sway),double(Pose->Body.release));
        if(F.block&&F.guardZone==Sand::Head)Dir+=Up*.24;
        if(F.block&&F.guardZone==Sand::Leg)Dir-=Up*.38;
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
        GroundShield.Hold(Shield);
    }
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(Pole)Axis=Front*.75+Side*.3+Up*.36;
    if(F.block)Axis=Up+Front*.22-Side*.3;
    if(F.charging)Axis=Front*(.8-F.charging)+Up*F.charging+Side*.54;
    if(F.swing){
        float T=F.swing>.38f?-(F.swing-.38f)/F.wind:1-F.swing/.38f;
        float H=F.target==Sand::Head?157:F.target==Sand::Leg?58:119;
        FVector Goal=WorldPoint(Enemy.p)+Up*H-Sword->GetComponentLocation();
        if((Goal|Front)<0)Goal=Front*150;
        FVector Hit=Goal.GetSafeNormal();
        if(fabsf(T)>.54f && F.move!=Sand::Thrust){
            float Return=Sand::cap((fabsf(T)-.54f)*2.175f);
            Hit=FMath::Lerp(Hit,Front+Up*.3,double(Return)).GetSafeNormal();
        }
        if(F.move==Sand::Thrust)Axis=Hit+Up*(T*T*.38);
        else if(F.weapon||F.force>.48f)Axis=Hit*cosf(T*1.62f)-Up*sinf(T*1.62f);
        else Axis=Hit*cosf(T*1.79f)-Side*sinf(T*1.79f)-Up*(T*.34);
    }
    if(F.throwing==Sand::Throw::Stone){
        const double Spin=F.progress()*UE_DOUBLE_PI*2;
        Axis=Front*FMath::Cos(Spin)+Up*FMath::Sin(Spin)+Side*.35;
    }
    if(F.trauma.falling()&&!F.swing){
        double U=F.trauma.low;
        Axis=FMath::Lerp(Axis,Front*.93+Side*(.82-U*1.28)-Up*.12,U);
    }
    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Side).Rotator());
}

void FPerformer::Separate(FName Bone,Sand::V Push){
    const int32 Index=Skin->GetBoneIndex(Bone);
    if(Index!=4 && Index!=9 && Index!=13 && Index!=11 && Index!=18 && Index!=16)return;
    const bool Crown=Index==4,LeftArm=Index==13;
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(!Bones.IsValidIndex(Index))return;
    const FTransform Pivot=Skin->GetSocketTransform(Bone);
    // An unrelated injury must never move a previous stream to a different limb.
    const int Site=Crown?Sand::Head:LeftArm?Sand::Arm:(Index==9||Index==11)?4:Sand::Leg;
    auto& Source=Wounds[Site];
    Source.Parent=Skin->GetParentBone(Bone);
    Source.Offset=Skin->GetSocketTransform(Source.Parent).InverseTransformPosition(Pivot.GetLocation());
    const FName End=LeftArm?"hand_l":Index==9?"foot_r":"foot_l";
    FVector Link=Crown?Pivot.GetUnitAxis(EAxis::Z)*16:Skin->GetSocketLocation(End)-Pivot.GetLocation();
    if(Index==11||Index==18)Link=Pivot.GetUnitAxis(EAxis::X)*18;
    FVector Center=Pivot.GetLocation()+Link*.5;
    FTransform Frame(FRotationMatrix::MakeFromZ(Link).ToQuat(),Center);
    AActor* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    Shape->SetWorldTransform(Frame);
    float Radius=Crown?13:LeftArm?7:9;
    Shape->InitBoxExtent({Radius,Radius,Crown?14.:Link.Size()*.5+4});
    Shape->SetCollisionProfileName("PhysicsActor");
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionObjectType(ECC_PhysicsBody);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Shape->SetUseCCD(true);
    Shape->SetMaxDepenetrationVelocity(NAME_None,90.f);
    Shape->RegisterComponent();
    Shape->SetMassOverrideInKg(NAME_None,Crown?4.1f:LeftArm?3.8f:Link.Size()<23?1.25f:8.8f);

    auto* Piece=NewObject<USkeletalMeshComponent>(Owner);
    Piece->SetupAttachment(Shape);
    Piece->SetRelativeTransform(Pivot.GetRelativeTransform(Frame));
    Piece->SetSkeletalMeshAsset(Skin->GetSkeletalMeshAsset());
    // Preserve the same skin and cloth instances on both sides of a break.
    for(int32 Slot=0;Slot<Skin->GetNumMaterials();++Slot)
        Piece->SetMaterial(Slot,Skin->GetMaterial(Slot));
    Piece->SetAnimInstanceClass(UCastMotion::StaticClass());
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Frozen=CastChecked<UCastMotion>(Piece->GetAnimInstance());
    Frozen->Snapshot=MoveTemp(Bones);
    Frozen->Branch=Index;
    Piece->TickAnimation(.001f,false);
    Piece->RefreshBoneTransforms();
    Piece->bPauseAnims=true;
    const int Cards=Piece->GetMaterialIndex("Locks");
    if(Cards>=0)for(int L=0;L<Piece->GetSkeletalMeshAsset()->GetLODNum();L++)
        Piece->ShowMaterialSection(Cards,Cards,false,L);
    if(Crown&&CastHead)Piece->HideBoneByName("head",PBO_None);
    Piece->SetVisibility(true);
    TArray<USceneComponent*> Items;
    Skin->GetChildrenComponents(false,Items);
    for(auto* Item:Items){
        FName Socket=Item->GetAttachSocketName();
        if(Socket.IsNone()||Item==Sword||Item==Shield)continue;
        if(Socket==Bone || Skin->BoneIsChildOf(Socket,Bone)){
            Item->AttachToComponent(Piece,FAttachmentTransformRules::KeepRelativeTransform,Socket);
            if(Item==Hair){Item->RemoveTickPrerequisiteComponent(Skin);Item->AddTickPrerequisiteComponent(Piece);}
        }
    }
    FVector Fwd=WorldPoint(Push).GetSafeNormal(),Side=FVector::UpVector^Fwd;
    Shape->SetSimulatePhysics(true);
    Shape->SetAngularDamping(2.6f);
    Shape->SetPhysicsLinearVelocity(Fwd*(Crown?178:113)+Side*(Index==9?92:LeftArm?-33:-89)+FVector(0,0,69));
    Shape->SetPhysicsAngularVelocityInDegrees(Side*194+Fwd*76);
    ++Pieces;
    UE_LOG(LogTemp,Display,TEXT("SEPARATE bone=%s count=%d body=%d length=%.1f"),
        *Bone.ToString(),Pieces,Shape->IsSimulatingPhysics(),Link.Size());
}
#endif // BBAEBIUS_CALIGA_GEOMETRY_ONLY
