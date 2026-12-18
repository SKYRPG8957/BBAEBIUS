#include "../Source/BBAEBIUS/SceneVoices.h"
#include "../Source/BBAEBIUS/StoryEpilogue.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using int16=int16_t;
using uint8=uint8_t;
using FString=std::wstring;
const wchar_t* operator*(const FString& text){return text.c_str();}
#define TEXT(x) L##x
template<class T> struct TArray:std::vector<T>{
    void Reset(){this->clear();}
    void SetNumUninitialized(int n){this->resize(n);}
    int Num()const{return int(this->size());}
    T* GetData(){return this->data();}
    const T* GetData()const{return this->data();}
};
struct FPaths{
    static FString Combine(const FString& root,const wchar_t* file){return root+L"/"+file;}
};
struct FMemory{static void Memcpy(void* a,const void* b,int n){std::memcpy(a,b,n);}};
struct FFileHelper{
    static bool LoadFileToArray(TArray<uint8>& raw,const wchar_t* path){
        std::wstring s=path;
        if(s.find(L"absent/")==0)return false;
        if(s.find(L"odd/")==0){raw.resize(101);return true;}
        if(s.find(L"long/")==0){raw.resize(720000);return true;}
        raw.resize(96000);
        int16 signal=s.find(L"Death.pcm")!=std::wstring::npos?13000:7000;
        for(int i=0;i<48000;i++)std::memcpy(raw.data()+2*i,&signal,2);
        return true;
    }
};
struct USoundWaveProcedural {
    std::vector<int16> data;
    int resets=0;
    void ResetAudio(){data.clear();resets++;}
    int GetAvailableAudioByteCount(){return int(data.size())*2;}
    void QueueAudio(const uint8* a,int bytes){
        auto n=data.size();data.resize(n+bytes/2);
        std::memcpy(data.data()+n,a,bytes);
    }
    bool quiet(){for(auto s:data)if(s)return false;return true;}
};
#include "../Source/BBAEBIUS/StoryEpilogueAudio.inl"
int main(){
    FStoryEpilogueAudio out;
    Sand::SceneVoices bus;
    assert(out.Load(L"odd")==0&&out.Load(L"long")==0);
    for(bool withVoice:{false,true})for(bool won:{true,false}){
        assert(out.Load(withVoice?L"bank":L"absent")==int(withVoice)*2);
        Sand::Game g;g.selectSeries(Sand::Series::Story);g.wait=1;g.level=18;
        g.phase=won?Sand::Champion:Sand::Defeat;
        Sand::StoryEpilogue film;assert(film.begin(g,false));
        USoundWaveProcedural wave;
        int voiceEdges=0,captionEdges=0;bool speaking=false,visible=false;int audible=0;
        for(int i=0;film.active();i++){
            assert(out.Pump(&wave,film,false,false,bus));
            int n=wave.GetAvailableAudioByteCount();
            assert(n>=6400&&n<=26624);
            assert(out.Pump(&wave,film,false,false,bus)&&n==wave.GetAvailableAudioByteCount());
            bool subtitle=film.subtitle()!=nullptr;
            captionEdges+=subtitle&&!visible;visible=subtitle;
            const auto& clip=won?out.Plea:out.Death;
            int16 expected[3200];
            film.render(expected,1600,i*1600,{clip.GetData(),clip.Num()},false,false);
            assert(!std::memcmp(expected,wave.data.data(),sizeof(expected)));
            for(int k=0;k<1600;k++){
                double t=(1600*i+k)/48000.;
                int a=wave.data[k*2];audible+=a!=0;
                if(t>=film.lineAt()&&t<film.lineEnd()){
                    if(!withVoice)assert(a==0);
                    bool now=a!=0;
                    voiceEdges+=now&&!speaking;speaking=now;
                }
                if(won&&t>12.4&&t<13.1)assert(a==0);
            }
            wave.data.erase(wave.data.begin(),wave.data.begin()+3200);
            film.advance(g,1.f/30,false,false);
        }
        assert(captionEdges==1&&voiceEdges==int(withVoice)&&audible>15000);
        assert(!out.Pump(&wave,film,false,false,bus)&&wave.data.empty());
    }
    USoundWaveProcedural wave;Sand::StoryEpilogue f;
    Sand::Game g;g.selectSeries(Sand::Series::Story);g.level=18;g.phase=Sand::Champion;g.wait=1;
    assert(f.begin(g,false));f.time=13.5;
    assert(out.Pump(&wave,f,false,false,bus)&&!wave.quiet());
    assert(out.Pump(&wave,f,true,false,bus)&&wave.quiet());
    assert(out.Pump(&wave,f,false,true,bus)&&wave.quiet());
    f.advance(g,.1f,true,false);
    assert(!out.Pump(&wave,f,false,false,bus)&&wave.data.empty());
    puts("48 kHz stereo, 2 lines with/without PCM, silence, mute, pause and skip cleanup OK");
}
