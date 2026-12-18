#pragma once

namespace Sand {
// Only the title button may start the story. The fade phases own input, too.
struct Prologue {
    enum class Stage { Idle, LeaveTitle, Playing, FadeOut, EnterArena };
    enum class Event { NonePending, OpenMovie, BeginDuel };
    Stage stage=Stage::Idle;
    float age=0, idleTime=0;
    double position=0;
    bool ended=false, failed=false;
    static constexpr float X=168, Y=530, W=394, H=66;
    static bool hit(float x,float y,float width,float height){
        float s=width/1440.f<height/810.f?width/1440.f:height/810.f;
        if(s<=0)return false;
        x=(x-(width-1440*s)*.5f)/s;
        y=(y-(height-810*s)*.5f)/s;
        return x>=X&&x<=X+W&&y>=Y&&y<=Y+H;
    }
    bool active()const{return stage!=Stage::Idle;}
    bool start(bool title,bool overlay,bool automation,bool pressed){
        if(active()||!title||overlay||automation||!pressed)return false;
        *this=Prologue{};
        stage=Stage::LeaveTitle;
        return true;
    }
    float darkness()const{
        switch(stage){
            case Stage::LeaveTitle:return age/.36f;
            case Stage::FadeOut:return age/.32f;
            case Stage::EnterArena:return 1-age/.44f;
            default:return 0;
        }
    }
    Event step(float dt,double mediaSeconds,bool skip){
        age+=dt;
        switch(stage){
        case Stage::LeaveTitle:
            if(age>=.36f){
                stage=Stage::Playing;age=0;
                return Event::OpenMovie;
            }
            break;
        case Stage::Playing:
            if(mediaSeconds>position){position=mediaSeconds;idleTime=0;}
            else idleTime+=dt;
            if(idleTime>=8.f)failed=true;
            if(failed||ended||(age>.20f&&skip)){
                stage=Stage::FadeOut;age=0;
            }
            break;
        case Stage::FadeOut:
            if(age>=.32f){
                stage=Stage::EnterArena;age=0;
                return Event::BeginDuel;
            }
            break;
        case Stage::EnterArena:
            if(age>=.44f){stage=Stage::Idle;age=0;}
            break;
        default:break;
        }
        return Event::NonePending;
    }
};
}
