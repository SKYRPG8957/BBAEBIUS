#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

// A staged story scene as plain text: who stands where, which take they play,
// what the hands, spine and lens do, and when. No engine types, so the same
// scene can be checked without a renderer.
//
//   stage field            length 6.5
//   actor lead hero cape   prop urn urn
//   lead.at 0 0 0 0 | 4 260 0 0        smooth keys, "3!" cuts to that value
//   lead.play 0 walk 0 1 | 3 gather 0 .8 .5     take, start, rate, blend
namespace Sand {
struct Interlude {
    static constexpr int Width=6;
    struct Key { float t=0,v[Width]{}; int count=0; bool cut=false; std::string word[2]; };
    struct Track {
        std::string owner,channel;
        std::vector<Key> keys;
        // Monotone cubic: it eases into holds and never overshoots a key, so
        // a planted foot or a resting hand cannot drift past its mark.
        float at(float t,int axis,float base=0)const{
            if(keys.empty()||axis>=Width)return base;
            auto value=[&](size_t i){return axis<keys[i].count?keys[i].v[axis]:base;};
            if(t<=keys.front().t)return value(0);
            if(t>=keys.back().t)return value(keys.size()-1);
            size_t i=0;
            while(i+2<keys.size()&&t>=keys[i+1].t)++i;
            if(t>=keys[i+1].t)++i;
            if(i+1>=keys.size()||keys[i+1].cut)return value(i);
            const float span=keys[i+1].t-keys[i].t;
            if(span<=1e-5f)return value(i+1);
            auto slope=[&](size_t k){
                if(k==0||k+1>=keys.size()||keys[k].cut||keys[k+1].cut)return 0.f;
                const float a=(value(k)-value(k-1))/std::max(1e-5f,keys[k].t-keys[k-1].t);
                const float b=(value(k+1)-value(k))/std::max(1e-5f,keys[k+1].t-keys[k].t);
                return a*b<=0?0.f:2*a*b/(a+b);
            };
            const float u=(t-keys[i].t)/span,uu=u*u,uuu=uu*u;
            return (2*uuu-3*uu+1)*value(i)+(uuu-2*uu+u)*span*slope(i)+
                (3*uu-2*uuu)*value(i+1)+(uuu-uu)*span*slope(i+1);
        }
        // Latest event that has started.
        int event(float t)const{
            int found=-1;
            for(size_t i=0;i<keys.size();++i)if(keys[i].t<=t+1e-5f)found=int(i);
            return found;
        }
    };
    struct Part { std::string kind,name,look; std::vector<std::string> traits;
        bool is(const char* t)const{return std::find(traits.begin(),traits.end(),t)!=traits.end();} };
    std::string stage="field",problem;
    float length=0;
    std::vector<Part> parts;
    std::vector<Track> tracks;

    const Track* track(const std::string& owner,const char* channel)const{
        for(const auto& t:tracks)if(t.owner==owner&&t.channel==channel)return &t;
        return nullptr;
    }
    bool has(const std::string& owner,const char* channel)const{return track(owner,channel)!=nullptr;}
    float value(const std::string& owner,const char* channel,float t,int axis=0,float base=0)const{
        const auto* found=track(owner,channel);
        return found?found->at(t,axis,base):base;
    }
    bool ok()const{return problem.empty()&&length>0;}

    static Interlude parse(const std::string& text){
        Interlude out;
        size_t from=0;int row=0;
        auto fail=[&](const std::string& why){if(out.problem.empty())out.problem="line "+std::to_string(row)+": "+why;};
        while(from<text.size()&&out.problem.empty()){
            size_t to=text.find('\n',from);
            if(to==std::string::npos)to=text.size();
            std::string line=text.substr(from,to-from);from=to+1;++row;
            const size_t note=line.find('#');
            if(note!=std::string::npos)line.resize(note);
            std::vector<std::string> words;
            std::string word;
            for(char c:line+" "){
                if(c==' '||c=='\t'||c=='\r'||c=='|'){
                    if(!word.empty())words.push_back(word);
                    word.clear();
                    if(c=='|')words.push_back("|");
                }else word+=c;
            }
            if(words.empty())continue;
            if(words[0]=="stage"&&words.size()==2){out.stage=words[1];continue;}
            if(words[0]=="length"&&words.size()==2){out.length=float(atof(words[1].c_str()));continue;}
            if(words[0]=="actor"||words[0]=="prop"||words[0]=="lamp"){
                if(words.size()<(words[0]=="lamp"?2u:3u)){fail("incomplete "+words[0]);break;}
                Part p;p.kind=words[0];p.name=words[1];p.look=words.size()>2?words[2]:"";
                for(size_t i=3;i<words.size();++i)p.traits.push_back(words[i]);
                out.parts.push_back(p);continue;
            }
            const size_t dot=words[0].find('.');
            if(dot==std::string::npos){fail("unknown word "+words[0]);break;}
            Track track;track.owner=words[0].substr(0,dot);track.channel=words[0].substr(dot+1);
            Key key;bool open=false;
            auto close=[&]{
                if(!open)return;
                if(!track.keys.empty()&&key.t<track.keys.back().t)fail("keys run backwards in "+words[0]);
                track.keys.push_back(key);key=Key{};open=false;
            };
            for(size_t i=1;i<words.size();++i){
                const auto& w=words[i];
                if(w=="|"){close();continue;}
                char* end=nullptr;
                const float number=strtof(w.c_str(),&end);
                const bool numeric=end!=w.c_str()&&(*end==0||(*end=='!'&&end[1]==0));
                if(!open){
                    if(!numeric){fail("expected a time in "+words[0]);break;}
                    key.t=number;key.cut=*end=='!';open=true;
                }else if(numeric){
                    if(key.count<Width)key.v[key.count++]=number;
                }else if(key.word[0].empty())key.word[0]=w;
                else if(key.word[1].empty())key.word[1]=w;
                else fail("too many names in "+words[0]);
            }
            close();
            if(track.keys.empty())fail("no keys in "+words[0]);
            if(out.has(track.owner,track.channel.c_str()))fail("repeated "+words[0]);
            out.tracks.push_back(track);
        }
        if(out.problem.empty()&&out.length<=0)out.problem="no length";
        return out;
    }
};

// Hanging wool on a shoulder line. World metres. Columns run across the back,
// rows fall to the hem. Bodies are capsules, the ground is a plane.
struct Mantle {
    static constexpr int Columns=17,Rows=22,Count=Columns*(Rows+1);
    struct Vec { float x=0,y=0,z=0;
        Vec operator+(Vec o)const{return {x+o.x,y+o.y,z+o.z};}
        Vec operator-(Vec o)const{return {x-o.x,y-o.y,z-o.z};}
        Vec operator*(float s)const{return {x*s,y*s,z*s};}
        float dot(Vec o)const{return x*o.x+y*o.y+z*o.z;}
        float len()const{return sqrtf(dot(*this));} };
    struct Bone { Vec a,b; float radius; };
    Vec p[Count],q[Count];
    float width=.92f,fall=1.16f,flare=1.42f,clock=0,left=0;
    float pile=0; // Height gained per column on the ground, so folded layers rest on each other.
    bool live=false;
    static int id(int i,int j){return j*Columns+i;}
    float span(int j)const{return width*(1+(flare-1)*j/float(Rows))/(Columns-1);}
    float drop()const{return fall/Rows;}
    // Wool sewn to a short collar fans out over the first rows. Asking for the
    // full width straight away would crumple it under the seam.
    float seam=0;
    float weft(int j)const{
        const float t=std::min(1.f,j/9.f),e=t*t*(3-2*t);
        return seam>0?std::min(seam,span(j))*(1-e)+span(j)*e:span(j);
    }
    // Two layers of a fold rest on each other instead of passing through.
    static constexpr float Thick=.042f;
    void part(){
        for(int a=Columns*3;a<Count;++a){
            const int i=a%Columns,j=a/Columns;
            for(int b=a+1;b<Count;++b){
                const Vec d=p[b]-p[a];
                if(fabsf(d.x)>=Thick||fabsf(d.y)>=Thick||fabsf(d.z)>=Thick)continue;
                if(b/Columns-j<=2&&abs(b%Columns-i)<=2)continue;
                const float length=d.len();
                if(length>=Thick||length<1e-6f)continue;
                const Vec e=d*((Thick-length)*.5f/length);
                p[a]=p[a]-e;p[b]=p[b]+e;
                // Layers in contact drag each other along.
                const Vec va=p[a]-q[a],vb=p[b]-q[b],mean=(va+vb)*.5f;
                q[a]=p[a]-(va*.7f+mean*.3f);q[b]=p[b]-(vb*.7f+mean*.3f);
            }
        }
    }
    void hang(const Vec* line,Vec back){
        for(int j=0;j<=Rows;++j)for(int i=0;i<Columns;++i){
            const float side=(i-(Columns-1)*.5f)*(span(j)-span(0));
            const Vec across=(line[Columns-1]-line[0])*(1.f/std::max(.01f,(line[Columns-1]-line[0]).len()));
            q[id(i,j)]=p[id(i,j)]=line[i]+back*(.02f+.05f*j/Rows)+across*side+Vec{0,0,-drop()*j};
        }
        live=true;
    }
    void tie(int a,int b,float rest,float give){
        Vec d=p[b]-p[a];
        const float length=d.len();
        if(length<1e-6f)return;
        const float ma=a<Columns?0.f:1.f,mb=b<Columns?0.f:1.f;
        if(ma+mb<=0)return;
        d=d*((length-rest)*give/(length*(ma+mb)));
        p[a]=p[a]+d*ma;p[b]=p[b]-d*mb;
    }
    // Wind is a velocity. Cloth facing it catches more, and gusts travel down
    // and across the weave instead of moving every thread together.
    void step(const Vec* line,Vec back,const std::vector<Bone>& body,Vec wind,float gust,float floor,float dt){
        if(!live||(line[Columns/2]-p[Columns/2]).len()>.8f)hang(line,back);
        constexpr float Tick=1.f/240;
        float run=0;
        for(int i=0;i+1<Columns;++i)run+=(line[i+1]-line[i]).len();
        seam=run/(Columns-1);
        Vec first[Columns];
        for(int i=0;i<Columns;++i)first[i]=p[i];
        left+=std::min(dt,.1f);
        const int n=int(left/Tick);
        left-=n*Tick;
        for(int s=1;s<=n;++s){
            clock+=Tick;
            for(int k=0;k<Count;++k){
                if(k<Columns){p[k]=first[k]+(line[k]-first[k])*(s/float(n));q[k]=p[k];continue;}
                const int i=k%Columns,j=k/Columns;
                const int l=id(std::max(0,i-1),j),r=id(std::min(Columns-1,i+1),j);
                const int u=id(i,j-1),d=id(i,std::min(Rows,j+1));
                const Vec x=p[r]-p[l],y=p[d]-p[u];
                Vec face{x.y*y.z-x.z*y.y,x.z*y.x-x.x*y.z,x.x*y.y-x.y*y.x};
                const float size=std::max(1e-6f,face.len());
                face=face*(1.f/size);
                const float wave=1+gust*(.62f*sinf(3.1f*clock-.36f*j+.23f*i)+.38f*sinf(7.7f*clock-.71f*j-.31f*i));
                const Vec speed=(p[k]-q[k])*(1.f/Tick);
                const Vec air=wind*wave-speed;
                const float push=2.35f*air.dot(face);
                const Vec force=face*push+air*.42f+Vec{0,0,-9.81f};
                const Vec next=p[k]+(p[k]-q[k])*.9965f+force*(Tick*Tick);
                q[k]=p[k];p[k]=next;
            }
            for(int pass=0;pass<7;++pass){
                if(pass==2||pass==5)part();
                for(int j=0;j<=Rows;++j)for(int i=0;i<Columns;++i){
                    if(i+1<Columns)tie(id(i,j),id(i+1,j),weft(j),j?.86f:0.f);
                    if(j&&i+2<Columns)tie(id(i,j),id(i+2,j),weft(j)*2,.07f);
                    if(j<Rows)tie(id(i,j),id(i,j+1),drop(),.95f);
                    if(j<Rows&&i+1<Columns){
                        const float across=.5f*(weft(j)+weft(j+1)),diagonal=sqrtf(across*across+drop()*drop());
                        tie(id(i,j),id(i+1,j+1),diagonal,.24f);tie(id(i+1,j),id(i,j+1),diagonal,.24f);
                    }
                    if(j+2<=Rows)tie(id(i,j),id(i,j+2),drop()*2,.09f);
                }
                for(int k=Columns;k<Count;++k){
                    for(const auto& b:body){
                        const Vec axis=b.b-b.a,off=p[k]-b.a;
                        const float along=std::min(1.f,std::max(0.f,off.dot(axis)/std::max(1e-6f,axis.dot(axis))));
                        const Vec away=off-axis*along;
                        const float distance=away.len();
                        if(distance<b.radius)p[k]=p[k]+(distance>1e-4f?away*((b.radius-distance)/distance):back*b.radius);
                    }
                    const float rest=floor+.012f+pile*(k%Columns);
                    if(p[k].z<rest){
                        p[k].z=rest;
                        q[k]=p[k]-(p[k]-q[k])*.35f;
                    }
                }
            }
        }
    }
    float stretch()const{
        float worst=0;
        for(int j=0;j<Rows;++j)for(int i=0;i<Columns;++i)
            worst=std::max(worst,(p[id(i,j+1)]-p[id(i,j)]).len()/drop());
        return worst;
    }
};
}
