#pragma once
#include <initializer_list>
#include <cmath>
#include "Scene.h"

namespace Sand {
struct ParadeLeaf {
    Mesh planks,bands,hinges,handle;
    V pivot,ring;
};
struct ParadeDoor { ParadeLeaf left,right; };

struct DoorSwing {
    V pivot;
    float c,s;
    V rotate(V v)const{return {c*v.x-s*v.y,s*v.x+c*v.y,v.z};}
    V point(V p)const{return pivot+rotate(p-pivot);}
    // Source is always the closed pose. Leave the fixed hinge pins untransformed.
    void append(Mesh& target,const Mesh& source)const{
        if(&target==&source)return;
        for(int i=0;i<source.size;++i){
            const Vertex& v=source.data[i];
            target.put(point(v.p),rotate(v.n),v.color);
        }
    }
};

inline DoorSwing paradeSwing(const ParadeLeaf& leaf,float opening){
    float t=std::isfinite(opening)?cap(opening):0;
    float theta=Tau*.25f*t*t*(3-2*t)*(leaf.pivot.y<0?1:-1);
    return {leaf.pivot,cosf(theta),sinf(theta)};
}

namespace Gatework {
// Thin rims and small fittings need unit normals even below V::unit's floor.
inline void tri(Mesh& m,V a,V b,V c,Tint color){
    V n=cross(b-a,c-a);
    n=n*(1.f/n.len());
    m.put(a,n,color);m.put(b,n,color);m.put(c,n,color);
}
inline void quad(Mesh& m,V a,V b,V c,V d,Tint color){
    tri(m,a,b,c,color);tri(m,a,c,d,color);
}
inline void post(Mesh& m,V a,V b,float base,float tip,Tint color,int sides=10){
    V w=(b-a).unit();
    V x=cross(w,fabsf(w.z)<.8f?Up:V{1,0,0}).unit(),y=cross(w,x);
    V prev=x;
    for(int j=1;j<=sides;++j){
        float t=Tau*j/sides;
        V next=j==sides?x:x*cosf(t)+y*sinf(t);
        V p=a+prev*base,q=a+next*base,u=b+next*tip,v=b+prev*tip;
        quad(m,p,q,u,v,color);
        tri(m,a,q,p,color);tri(m,b,v,u,color);
        prev=next;
    }
}
// A closed round wire in the plane spanned by orthonormal axes u,v.
inline void hoop(Mesh& m,V centre,V u,V v,float radius,float wire,Tint tint,int sides,int facets){
    V axis=cross(u,v);
    auto point=[&](int i,int j){
        float a=Tau*(i%sides)/sides,b=Tau*(j%facets)/facets;
        return centre+(u*cosf(a)+v*sinf(a))*(radius+wire*cosf(b))+axis*(wire*sinf(b));
    };
    for(int i=0;i<sides;++i)for(int j=0;j<facets;++j)
        quad(m,point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1),tint);
}

constexpr V X{1,0,0},Y{0,1,0};
constexpr Tint Oak=0x72351c,BlackIron=0x302827,Patina=0x486454;
inline void plank(Mesh& m,float centre,float half,Tint oak){
    // Eight-sided section: narrow chamfers catch light on both faces.
    float b=.012f;
    V corners[]={{.085f,centre-half+b,0},{.085f,centre+half-b,0},
        {.073f,centre+half,0},{-.073f,centre+half,0},
        {-.085f,centre+half-b,0},{-.085f,centre-half+b,0},
        {-.073f,centre-half,0},{.073f,centre-half,0}};
    V bottom=Up*.024f,top=Up*5.8f,axis=Y*centre;
    for(int i=0;i<8;++i){
        V p=corners[i],q=corners[(i+1)%8];
        quad(m,p+bottom,q+bottom,q+top,p+top,i%4?shade(oak,.72f):oak);
        tri(m,axis+bottom,q+bottom,p+bottom,Oak);
        tri(m,axis+top,p+top,q+top,Oak);
    }
}

inline void rosette(Mesh& m,float y,float z,float size){
    V c={.084f,y,z};
    post(m,c,c+X*.032f,size,size*.96f,BlackIron,32);
    hoop(m,c+X*.036f,Y,Up,size*.91f,.016f,Brass,32,6);
    post(m,c+X*.031f,c+X*.056f,size*.76f,size*.72f,Patina,32);
    for(int k=0;k<12;++k){
        float a=Tau*k/12;
        V d=Y*cosf(a)+Up*sinf(a),side=Y*(-sinf(a))+Up*cosf(a);
        V o=c+X*.054f;
        V p=o+d*(size*.12f),tip=o+d*(size*.81f);
        V mid=o+d*(size*.49f),w=side*(size*.103f);
        V ridge=mid+X*.039f;
        tri(m,p,mid-w,ridge,Gold);tri(m,mid-w,tip,ridge,Gold);
        tri(m,tip,mid+w,ridge,Brass);tri(m,mid+w,p,ridge,Brass);
    }
    post(m,c+X*.046f,c+X*.115f,size*.21f,size*.126f,Brass,20);
}

inline void forge(Mesh& m,float side){
    for(float z:{.18f,.72f,2.79f,5.10f,5.62f}){
        for(int face:{-1,1}){
            V centre={face*.099f,side*1.277f,z};
            m.box(centre,X*.017f,Y*1.265f,Up*.092f,BlackIron);
            for(int k:{-1,1})
                m.box(centre+Up*(k*.073f)+X*(face*.017f),X*.006f,Y*1.26f,Up*.008f,Brass);
            for(int i=0;i<9;++i){
                V p={face*.114f,side*(.127f+i*.286f),z};
                post(m,p,p+X*(face*.035f),.042f,.024f,Brass,8);
            }
        }
    }
    for(float y:{.090f,2.430f}){
        m.box({.092f,side*y,2.912f},X*.011f,Y*.074f,Up*2.88f,Iron);
        m.box({.103f,side*y,2.912f},X*.006f,Y*.009f,Up*2.88f,Brass);
    }
    // Rear diagonal braces, front recessed panels and chased corner studs.
    for(int row=0;row<2;++row){
        float low=row?2.93f:.86f,high=row?4.96f:2.65f;
        V a={-.111f,side*2.37f,low},b={-.111f,side*.172f,high};
        V v=(b-a)*.5f;
        m.box((a+b)*.5f,X*.033f,v,cross(X,v).unit()*.062f,Oak);
        for(int sign:{-1,1}){
            float y=side*(1.27f+sign*.994f);
            m.box({.098f,y,(low+high)*.5f},X*.018f,Y*.036f,Up*((high-low)*.5f),Oak);
            float z=sign>0?high:low;
            m.box({.098f,side*1.27f,z},X*.019f,Y*1.03f,Up*.036f,Oak);
            for(float h:{low,high}){
                V p={.114f,y,h};
                post(m,p,p+X*.03f,.052f,.022f,Brass,8);
            }
        }
    }
    rosette(m,side*1.27f,3.935f,.674f);
    // Narrow inlaid mouldings separate recessed fields from the oak frame.
    for(float y:{.314f,2.226f})
        m.box({.105f,side*y,2.90f},X*.008f,Y*.009f,Up*2.01f,Brass);
    for(float z:{.898f,2.612f,2.968f,4.922f})
        m.box({.105f,side*1.27f,z},X*.008f,Y*.951f,Up*.009f,Brass);
    // Short grain channels are broken up by the iron straps and the raised panels.
    for(int i=0;i<11;++i)for(int j=0;j<5;++j){
        float seed=17.f*i+5.f*j+side;
        float y=side*(.125f+.23045f*i+.052f*sinf(seed));
        float z=.24f+1.07f*j+.11f*cosf(seed);
        float len=.44f+.53f*fabsf(sinf(seed*1.7f));
        for(int k=0;k<5;++k){
            auto grain=[&](int n,float sign){
                float t=n/5.f;
                return V{.086f,y+.012f*sinf(t*4+seed)+sign*(.001f+.003f*sinf(t*Tau*.5f)),z+t*len};
            };
            quad(m,grain(k,-1),grain(k,1),grain(k+1,1),grain(k+1,-1),0x502511);
        }
    }
}

inline void build(ParadeLeaf& leaf,int side){
    leaf.planks.size=leaf.bands.size=leaf.handle.size=leaf.hinges.size=0;
    leaf.pivot={.147f,side*2.545f,0};
    constexpr Tint wood[]={0x70331b,0x853f23,0x79351a,0x864927,0x7e4022};
    constexpr float pitch=(2.545f-.010f)/11;
    for(int i=0;i<11;++i)
        plank(leaf.planks,side*(.010f+(i+.5f)*pitch),pitch*.5f,wood[(i*3+side+1)%5]);
    forge(leaf.bands,float(side));
    for(float z:{.72f,2.79f,5.10f}){
        V axis=leaf.pivot+Up*z;
        post(leaf.hinges,axis-Up*.256f,axis+Up*.256f,.032f,.032f,Iron,16);
        for(int sign:{-1,1}){
            V collar=axis+Up*(sign*.217f);
            post(leaf.hinges,collar-Up*.036f,collar+Up*.036f,.055f,.055f,Brass,16);
        }
        post(leaf.bands,axis-Up*.17f,axis+Up*.17f,.048f,.048f,BlackIron,16);
        leaf.bands.box(axis-Y*(side*.156f)-X*.024f,X*.024f,Y*.152f,Up*.13f,Iron);
    }
    float y=side*.58f;
    V p={.084f,y,1.66f};
    post(leaf.handle,p,p+X*.053f,.230f,.199f,BlackIron,20);
    hoop(leaf.handle,p+X*.053f,Y,Up,.19f,.014f,Brass,24,6);
    post(leaf.handle,p+X*.040f,p+X*.218f,.108f,.068f,Brass,16);
    leaf.ring=p+X*.171f-Up*.168f;
    hoop(leaf.handle,leaf.ring,Y,Up,.168f,.029f,Brass,32,8);
    for(int s:{-1,1}){
        V foot=leaf.ring+Y*(s*.061f)-Up*.156f;
        post(leaf.handle,foot-Y*.016f,foot+Y*.016f,.035f,.035f,Iron,10);
    }
}
} // namespace Gatework

// Closed geometry in metres. -Y left, +Y right, +X toward the arena.
inline void paradeDoor(ParadeDoor& door){
    Gatework::build(door.left,-1);
    Gatework::build(door.right,1);
}
} // namespace Sand
