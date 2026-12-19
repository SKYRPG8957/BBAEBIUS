#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
namespace Cuirass {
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

// Sweep a raised, bevelled bead along a surface. The wings sink into the backing.
template<class Point,class Normal>
inline void bead(Mesh& m,int count,Point point,Normal normal,float width,float height,Tint tint){
    V prev[3]{};
    for(int j=0;j<=count;++j){
        float u=float(j)/count;
        V p=point(u),n=normal(u).unit();
        V axis=point(fminf(1,u+1.f/count))-point(fmaxf(0,u-1.f/count));
        V across=cross(n,axis).unit()*width;
        V next[]={p-across-n*.0006f,p+n*height,p+across-n*.0006f};
        for(int k=0;k<2;++k){
            if(j)quad(m,prev[k],next[k],next[k+1],prev[k+1],tint);
            prev[k]=next[k];
        }
        prev[2]=next[2];
    }
}

constexpr int Around=104,Side=Around/4,Top=51;
constexpr Tint Pewter=0x86939c,Bronze=0xcf9858,Russet=0x692e22;
struct Finish {Tint plate,rim,relief,inlay;float spread;};
constexpr Finish Finishes[]={
    {Iron,Brass,Gold,0x8b1221,.986f},{Pewter,Silver,Brass,0x174146,1.017f},
    {0x4c6657,Brass,Gold,0x4d2022,.967f},{Pewter,Brass,Iron,0x443050,1.034f},
    {Brass,Gold,Silver,0x6a1618,1.012f},{Iron,Bronze,Gold,0x801627,1.f}
};
inline float ease(float t){t=cap(t);return t*t*(3-2*t);}
inline float bell(float t){return expf(-t*t);}
inline int wrap(int i){return (i+Around)%Around;}
inline bool fabric(int i,int j){
    int k=wrap(i)%(2*Side);
    return j>=0&&j<Top&&!(j>=23&&j<43&&k>=Side-9&&k<Side+9);
}

// The chest and back are formed in a single blank. Distort its grid locally
// before removing the arm apertures so both rims have round corners.
inline V sample(float i,float j,int style){
    float lateral=(floorf(i/(Side*2))*2+1)*Side;
    float u=(i-lateral)/9,v=(j-33)/10;
    float corner=ease((1.72f-fabsf(u))/.72f)*ease((1.67f-fabsf(v))/.67f);
    i-=9*u*.28f*sq(cap(fabsf(v)))*corner;
    j-=10*v*.27f*sq(cap(fabsf(u)))*corner;
    float a=i*Tau/Around,c=cosf(a),s=sinf(a);
    float z=-.09f+.008f*j-.008f*ease((j-45)/6);
    float width=.194f+.068f*ease((z+.035f)/.22f)+.011f*bell((z+.09f)/.019f);
    float front=.149f+.035f*ease((z+.06f)/.205f)+.011f*bell((z+.09f)/.017f);
    float back=.146f+.045f*ease((z+.035f)/.224f);
    width-=.014f*bell((z-.196f)/.046f)*sq(s);
    float collar=sq(cap((j-41)/10));
    width+=(.126f-width)*collar;
    front+=(.105f-front)*collar;
    back+=(.102f-back)*collar;
    float y=width*s*Finishes[style].spread,lat=fabsf(y);
    float x=(c>0?front:back)*c;
    if(c>0){
        float sternum=1-.74f*bell(y/.020f);
        float under=.118f+.048f*sq((lat-.083f)/.14f);
        float pec=bell(sq((lat-.100f)/.109f))*ease((z-under+.004f)/.042f)*ease((.27f-z)/.068f);
        float chest=.027f*pec*sternum-.004f*bell((z-under)/.014f)*bell((lat-.104f)/.096f);
        float core=0;
        for(int k=0;k<3;++k){
            float centre=.088f-k*.052f-.017f*sq(lat/.084f);
            float stripe=bell(sq((lat-.046f)/.045f))*bell((z-centre)/.025f);
            core+=.020f*stripe*sternum;
        }
        float iliac=.038f+.46f*(lat-.112f);
        float oblique=bell((lat-.129f)/.036f)*bell((z-.035f)/.080f);
        float ribs=oblique*(.013f+.005f*cosf((z-iliac)*138));
        x+=(chest+core+ribs)*c*(1-collar);
    }else{
        float scapula=.020f*bell((lat-.103f)/.072f)*bell((z-.167f)/.065f);
        x+=c*(scapula-.010f*bell(y/.022f)*bell((z-.121f)/.110f));
    }
    // Lower at the throat and belly, raised over the iliac crest.
    z+=(.027f*s*s+.007f*cap(-c))*ease((10-j)/10);
    z-=(c>0?.048f:.014f)*c*c*ease((j-37)/14);
    return {x,y,z};
}

struct Node {V outer,inner,normal;};
// The inner lining is behind the same full-resolution relief and folded
// edges in the private room. Join its 2 x 2 cells and stitch to the fine
// grid around each armhole, the neck and the waist without a T-junction.
inline bool lined(int i,int j){
    return fabric(i,j)&&fabric(i+1,j)&&fabric(i,j+1)&&fabric(i+1,j+1);
}
inline void liningTile(Mesh& m,const Node grid[][Around],int i,int j){
    auto p=[&](int x,int y){return grid[j+y][wrap(i+x)].inner;};
    const V corner[]={p(0,0),p(0,2),p(2,2),p(2,0)};
    const bool pair[]={lined(i-2,j),lined(i,j+2),lined(i+2,j),lined(i,j-2)};
    constexpr Tint lining=0x39211c;
    if(pair[0]&&pair[1]&&pair[2]&&pair[3]){
        quad(m,corner[0],corner[1],corner[2],corner[3],lining);
        return;
    }
    const V centre=p(1,1),mid[]={p(0,1),p(1,2),p(2,1),p(1,0)};
    for(int k=0;k<4;++k){
        const V a=corner[k],b=corner[(k+1)%4];
        if(pair[k])tri(m,a,b,centre,lining);
        else {tri(m,a,mid[k],centre,lining);tri(m,mid[k],b,centre,lining);}
    }
}
inline void shell(Mesh& m,int style,bool field=false){
    Finish f=Finishes[style];
    Node grid[Top+1][Around]{};
    for(int j=0;j<=Top;++j)for(int i=0;i<Around;++i){
        Node& v=grid[j][i];
        v.outer=sample(float(i),float(j),style);
        float roof=ease((j-42)*.25f);
        v.inner=v.outer-V{v.outer.x,v.outer.y,0}.unit()*.006f-Up*(.004f*roof);
    }
    for(int pass=0;pass<2;++pass){
        for(int j=0;j<Top;++j)for(int i=0;i<Around;++i){
            if(!fabric(i,j))continue;
            Node& a=grid[j][i];Node& b=grid[j][wrap(i+1)];
            Node& c=grid[j+1][wrap(i+1)];Node& d=grid[j+1][i];
            Tint color=j==0||j==Top-1?f.rim:j==1||j==Top-2?f.inlay:f.plate;
            const bool tile=field&&lined(i&~1,j&~1);
            auto skin=[&](Node& p,Node& q,Node& r){
                if(!pass){
                    V n=cross(q.outer-p.outer,r.outer-p.outer);
                    n=n*(1.f/n.len());
                    auto add=[&](Node& v,V left,V right){
                        float angle=atan2f(cross(left,right).len(),dot(left,right));
                        v.normal=v.normal+n*angle;
                    };
                    add(p,q.outer-p.outer,r.outer-p.outer);
                    add(q,r.outer-q.outer,p.outer-q.outer);
                    add(r,p.outer-r.outer,q.outer-r.outer);
                    return;
                }
                for(Node* pt:{&p,&q,&r}){
                    V n=pt->normal;
                    // Cancel the diagonal bias on the two mirror meridians.
                    if(fabsf(pt->outer.y)<1.e-6f)n.y=0;
                    m.put(pt->outer,n.unit(),color);
                }
                if(!tile)tri(m,r.inner,q.inner,p.inner,0x39211c);
            };
            skin(a,b,c);skin(a,c,d);
            if(pass){
                if(tile&&!(i&1)&&!(j&1))liningTile(m,grid,i,j);
                auto hem=[&](Node& p,Node& q){
                    quad(m,q.outer,p.outer,p.inner,q.inner,f.rim);
                    if(j>1&&j<Top-1)post(m,p.outer,q.outer,.0044f,.0044f,f.rim,7);
                };
                if(!fabric(i,j-1))hem(a,b);
                if(!fabric(i+1,j))hem(b,c);
                if(!fabric(i,j+1))hem(c,d);
                if(!fabric(i-1,j))hem(d,a);
            }
        }
    }
}

inline void harness(Mesh& m,int style){
    const Finish f=Finishes[style];
    for(int side:{-1,1})for(int row:{8,17}){
        auto strap=[&](float k,float j,float h){
            float i=side*Side+k;
            return sample(i,row+j,style)+dir(Tau*i/Around)*h;
        };
        for(int i=-9;i<9;++i){
            auto edge=[&](int k){return 2.f-.7f*ease((fabsf(float(k))-7)/2);};
            for(int s:{-1,1}){
                V a=strap(i,0,.006f),b=strap(i+1,0,.006f);
                float l=edge(i)*s,r=edge(i+1)*s;
                V c=strap(i+1,r,.005f),d=strap(i,l,.005f);
                V e=strap(i,l,-.001f),g=strap(i+1,r,-.001f);
                if(s>0){quad(m,a,b,c,d,Russet);quad(m,d,c,g,e,Leather);}
                else{quad(m,d,c,b,a,Russet);quad(m,e,g,c,d,Leather);}
                if(i==-9||i==8){
                    int k=i==-9?i:i+1;
                    V p=strap(k,0,.006f),q=strap(k,edge(k)*s,.005f);
                    V t=strap(k,edge(k)*s,-.001f),w=strap(k,0,-.001f);
                    if(k*s>0)quad(m,p,w,t,q,Leather);
                    else quad(m,p,q,t,w,Leather);
                }
            }
        }
        for(int sign:{-1,1}){
            auto corner=[&](int x,int z){return strap(x*1.6f,z*2.f,.010f);};
            post(m,corner(sign,-1),corner(sign,1),.0045f,.0045f,f.rim,8);
            post(m,corner(-1,sign),corner(1,sign),.0045f,.0045f,f.rim,8);
            for(int i:{3,7}){
                V a=strap(sign*i,0,.005f);
                post(m,a,strap(sign*i,0,.012f),.0063f,.0038f,f.relief,8);
            }
            for(int i=-8;i<8;++i){
                float k=i+.18f,z=sign*1.39f;
                post(m,strap(k,z,.0055f),strap(k+.55f,z,.0055f),.00095f,.00095f,0xbe8759,4);
            }
        }
        post(m,strap(-1.65f,0,.010f),strap(1.87f,0,.014f),.0034f,.0026f,f.relief,9);
    }
}
// Project the die onto the same two triangles as each cell of the armour.
// Coordinates on the drawing are millimetres across and up, before forming.
struct Die {
    Mesh& m;
    int style;
    Finish f;
    V face(V mark,float relief)const{
        float i=asinf(mark.x/268.f)*Around/Tau,j=(mark.y+90)/8;
        float x=floorf(i),y=floorf(j),u=i-x,v=j-y;
        V a=sample(x,y,style),c=sample(x+1,y+1,style);
        V surface=u>v?a*(1-u)+sample(x+1,y,style)*(u-v)+c*v:
                      a*(1-v)+sample(x,y+1,style)*(v-u)+c*u;
        return surface+V{.001f*relief,0,0};
    }
    void stud(V mark,float r,float h,Tint metal)const{
        post(m,face(mark,-1),face(mark,h),.001f*r,.00070f*r,metal,12);
    }
    // Chased relief. Each tapered stroke is a bent central ridge and two flanks.
    void plume(V root,V knee,V tip,float width,Tint left,Tint right,float h=5,int n=8)const{
        V last[3]{};
        for(int j=0;j<=n;++j){
            float t=float(j)/n;
            V p=mix(root,knee,t),q=mix(knee,tip,t);
            V center=mix(p,q,t),axis=(q-p).right().unit();
            float scale=sinf(Tau*.5f*t);
            V w=axis*(width*(.055f+.945f*scale));
            V next[]={face(center-w,-1),face(center,h*(.20f+.80f*scale)),face(center+w,-1)};
            if(j){
                quad(m,last[0],next[0],next[1],last[1],left);
                quad(m,last[1],next[1],next[2],last[2],right);
            }
            for(int k=0;k<3;++k)last[k]=next[k];
        }
    }
    void vines()const{
        // The bottom palmette terminates in two rows of incised laurel.
        for(float s:{-1.f,1.f}){
            plume({s*8,-56,0},{s*130,-63,0},{s*189,76,0},4.1f,f.rim,Brass,3.7f,30);
            for(int k=0;k<9;++k){
                float t=(k+1)*.096f;
                V a={s*8,-56,0},b={s*130,-63,0},c={s*189,76,0};
                V l=mix(a,b,t),r=mix(b,c,t);
                V p=mix(l,r,t),d=(r-l).unit();
                for(float side:{-1.f,1.f}){
                    V w=d.right()*(side*8.f);
                    plume(p,p+d*14+w*1.45f,p+d*31+w*1.68f,5.5f,f.rim,f.relief,3.5f,5);
                }
            }
            plume({s*2,-57,0},{s*12,-28,0},{s*34,-32,0},6,Brass,f.relief,4);
        }
        plume({0,-61,0},{0,-39,0},{0,-16,0},7.6f,f.rim,f.relief,6);
    }
    void eagle()const{
        for(float s:{-1.f,1.f}){
            // The primary feathers fan out from the wrist. Overlapping coverts
            // turn back towards the body under the polished leading edge.
            for(int k=0;k<10;++k){
                float a=k/9.f;
                V root={s*(24+64*a),171+34*a,0};
                V tip={s*(51+157*a),113+134*a,0};
                V knee={s*(35+137*a),126+70*a,0};
                plume(root,knee,tip,11.5f,k%2?Bronze:Gold,Brass,5.1f,10);
            }
            for(int k=0;k<7;++k){
                float a=k/6.f;
                plume({s*(10+86*a),187+29*a,0},{s*(30+70*a),163+40*a,0},
                      {s*(44+102*a),147+54*a,0},9.f,Silver,Bronze,6.5f);
            }
            plume({s*5,173,0},{s*51,225,0},{s*121,215,0},12,Brass,Gold,7.3f,12);
            plume({s*56,205,0},{s*162,212,0},{s*211,252,0},9,Bronze,Gold,6.1f,14);
            for(int k=0;k<4;++k){
                float y=s*(7+8*k);
                plume({s*2,141,0},{y*.47f,117,0},{y,88.f+5*k,0},6.4f,Brass,Gold,5);
            }
            plume({s*14,151,0},{s*20,127,0},{s*40,124,0},5,Gold,Brass,5);
        }
        plume({0,205,0},{0,166,0},{0,118,0},26,Gold,Bronze,8,12);
        for(int k=0;k<3;++k)for(float s:{-1.f,1.f})
            plume({s*(20-k*2),185.f-14*k,0},{s*12,175.f-14*k,0},
                  {0,166.f-14*k,0},5.8f,Silver,Gold,9,5);
        // Curved neck, brow, hooked bill and dark inset eye.
        plume({-4,180,0},{8,204,0},{17,213,0},15,Gold,Bronze,8.5f);
        plume({-10,178,0},{-21,217,0},{14,213,0},16,Silver,Bronze,10,10);
        plume({-17,205,0},{8,231,0},{23,207,0},9,Silver,Gold,9,9);
        plume({10,211,0},{33,213,0},{29,195,0},6.4f,Brass,Gold,11);
        stud({7,212,0},3.6f,11,Iron);
    }

    void crest()const{
        if(style==5){eagle();return;}
        V c={0,174,0};
        if(style==0){
            for(int k=0;k<16;++k){
                V d=dir(Tau*k/16);
                plume(c+d*23,c+d*47+d.right()*11,c+d*(k%2?63.f:78.f),9,Brass,Gold,5);
            }
        }else if(style==1){
            for(float s:{-1.f,1.f}){
                plume({0,122,0},{s*108,145,0},{s*64,234,0},19,Silver,Brass,6,14);
                plume({s*5,114,0},{s*79,128,0},{s*97,205,0},7,Brass,Bronze,4,11);
            }
            plume({0,104,0},{0,173,0},{0,248,0},14,Silver,Brass,6,16);
        }else if(style==2){
            for(float s:{-1.f,1.f}){
                plume({0,129,0},{s*48,200,0},{s*130,225,0},14,Gold,Brass,6,13);
                for(int k=0;k<6;++k){
                    float x=23.f+k*18;
                    plume({s*x,145.f+12*k,0},{s*(x+2),125.f+11*k,0},
                          {s*(x+26),99.f+12*k,0},10,Bronze,Gold,4.8f);
                }
            }
        }else if(style==3){
            for(float s:{-1.f,1.f}){
                V a={s*14,170,0},b={s*108,218,0},d={s*77,172,0},e={s*151,214,0};
                plume(a,mix(a,b,.5f),b,17,Iron,Brass,5);
                plume(b,mix(b,d,.5f),d,10,Gold,Iron,5);
                plume(d,mix(d,e,.5f),e,11,Iron,Gold,5);
                plume({s*5,152,0},{s*66,149,0},{s*130,111,0},9,Iron,Brass,4);
            }
        }else{
            for(float s:{-1.f,1.f})for(int k=0;k<9;++k){
                float t=.14f+.31f*k;
                V radial={s*sinf(t),-cosf(t),0},along={s*cosf(t),sinf(t),0};
                V p=c+radial*64;
                for(float a:{-1.f,1.f})
                    plume(p,p+along*23+radial*(a*13),p+along*37+radial*(a*11-10),7,
                          Silver,Gold,5,6);
            }
        }
        stud(c,28,5,f.rim);stud(c,21,8,f.inlay);stud(c,10,11,f.relief);
        for(int k=0;k<6+style;++k){
            V d=dir(k*Tau/(6+style));
            stud(c+d*21,2.6f,8,f.relief);
        }
    }
};

// Rolled upper and lower bands, then the two reinforced shoulder bridges.
inline void borders(Mesh& m,int style){
    const Finish f=Finishes[style];
    auto surface=[&](float i,float j){return sample(i,j,style);};
    auto normal=[&](float i,float j){
        V u=surface(i+.15f,j)-surface(i-.15f,j);
        V v=surface(i,j+.15f)-surface(i,j-.15f);
        V n=cross(u,v);
        return n*(1.f/n.len());
    };
    for(float level:{.52f,2.10f,48.95f,50.45f}){
        auto p=[&](float t){return surface(t*Around,level);};
        auto n=[&](float t){return normal(t*Around,level);};
        bead(m,Around,p,n,.00235f,.0022f,level<1||level>50?f.relief:f.rim);
    }
    for(int k=0;k<Around;k+=2){
        V p=surface(k,1.52f),n=normal(k,1.52f);
        post(m,p-n*.001f,p+n*.0025f,.0027f,.0018f,f.relief,6);
    }
    for(int sign:{1,-1}){
        auto bridge=[&](float t,float w,float h){
            float i=Side*sign+(t-.5f)*30;
            float j=41.8f+3.85f*ease(sinf(t*Tau*.5f))+w;
            return surface(i,j)+normal(i,j)*h;
        };
        for(int i=0;i<36;++i){
            float a=i/36.f,b=(i+1)/36.f;
            for(int band=-2;band<2;++band){
                auto part=[&](float t,int k){
                    return bridge(t,k*.61f,.0062f-.0009f*k*k);
                };
                quad(m,part(a,band),part(b,band),part(b,band+1),part(a,band+1),
                     band==0||band==-1?f.inlay:f.rim);
            }
            for(int s:{-1,1}){
                auto rim=[&](float t,float h){return bridge(t,s*1.22f,h);};
                V p=rim(a,.0026f),q=rim(b,.0026f),r=rim(b,-.002f),u=rim(a,-.002f);
                if(s>0)quad(m,p,q,r,u,Leather);
                else quad(m,u,r,q,p,Leather);
            }
        }
        for(float t:{0.f,1.f}){
            for(int k=-2;k<2;++k){
                auto join=[&](int w,bool top){
                    return bridge(t,.61f*w,top?.0062f-.0009f*w*w:-.001f);
                };
                V a=join(k,true),b=join(k+1,true),c=join(k+1,false),d=join(k,false);
                if(t==0)quad(m,a,b,c,d,Brass);
                else quad(m,d,c,b,a,Brass);
            }
        }
        for(int k=0;k<9;++k){
            float t=.035f+.93f*k/8;
            float radius=k==0||k==8?.008f:.004f;
            post(m,bridge(t,0,.003f),bridge(t,0,.009f),radius,radius*.65f,f.relief,9);
        }
    }
    // Chase the back seam down to the rolled hem; stop short of the collar.
    for(int side:{-1,1}){
        auto i=[&](float t){return 2*Side+side*(.95f+4*t*t*t);};
        auto p=[&](float t){return surface(i(t),2.3f+t*46.5f);};
        auto n=[&](float t){return normal(i(t),2.3f+t*46.5f);};
        bead(m,50,p,n,.0033f,.0027f,f.rim);
    }
    for(int j=5;j<47;j+=6){
        V p=surface(2*Side,j),n=normal(2*Side,j);
        post(m,p-n*.0015f,p+n*.0037f,.0044f,.0027f,f.relief,8);
    }
}

} // namespace Cuirass

// spine_01 in metres. Minwoo = -1, the five opponents = 0..4.
inline bool shellCorslet(Mesh& m,int style,bool field=false){
    if(style< -1||style>4)return false;
    int index=style<0?5:style;
    Cuirass::shell(m,index,field);
    Cuirass::harness(m,index);
    Cuirass::borders(m,index);
    Cuirass::Die die{m,index,Cuirass::Finishes[index]};
    die.crest();
    die.vines();
    return true;
}
} // namespace Sand
