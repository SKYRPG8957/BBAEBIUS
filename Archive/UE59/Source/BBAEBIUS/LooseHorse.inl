// Part of Sand::Game. Keep the horse in world space after the saddle is
// vacated. In particular a fallen rider cannot carry the whole steed along.
struct LooseHorse {
    float speed=0,seconds=0,avoid=0;
    bool unseated=false,called=false;
    void depart(float running,float side){
        speed=cap(running,4.6f,Game::Gallop);
        seconds=0;avoid=-side;unseated=true;called=false;
    }
    void step(float dt,V& position,float& yaw,V rider,V foe,float wall){
        if(!called && speed<=0)return;
        seconds+=dt;
        V here=dir(yaw);
        const float dist=(rider-position).len();
        if(called){
            // Slow to walking pace near the rider and never run through him.
            const V reach=rider-position;
            float heading=atan2f(reach.y,reach.x);
            float turn=atan2f(sinf(heading-yaw),cosf(heading-yaw));
            const float limit=dt*(3.2f-.12f*speed);
            yaw+=cap(turn,-limit,limit);
            const float goal=cap(sqrtf(17.f*fmaxf(0,dist-1.32f)),0,13.6f)*cap(1.18f-fabsf(turn));
            speed+=cap(goal-speed,-dt*15.5f,dt*9.f);
            if(dist<=1.38f||(!speed&&dist<1.6f)){
                speed=0;called=false;unseated=false;return;
            }
        }else{
            if(seconds<.75f)yaw+=dt*avoid*(1.2f-.045f*speed);
            if(seconds>.26f)speed=fmaxf(0,speed-dt*(speed>6.f?11.5f:6.7f));
        }
        // Turn aside from the other combatant if the projected path
        // passes through their space. This does not deal contact damage.
        const V path=foe-position;
        const float ahead=dot(here,path),across=dot(here.right(),path);
        if(ahead>0&&ahead<1.8f+speed*.4f&&fabsf(across)<1.52f){
            yaw+=dt*(across<0?1.f:-1.f)*2.82f;
            if(ahead<2.f)speed=fminf(speed,2.3f);
        }
        const V next=position+dir(yaw)*(dt*speed);
        if(next.len()>wall){
            position=next.unit()*wall;
            if(!called)speed=0;
        }else position=next;
    }
} loose;
void loseSaddle(){
    parked=a.p;
    horseYaw=atan2f(a.face.y,a.face.x);
    const float side=dot(a.face.right(),a.push)<0?-1.f:1.f;
    loose.depart(fmaxf(a.speed,travel.len()),side);
    a.mounted=false;parkedHorse=true;travel={};mountDelay=.9f;
    if(a.hp){
        // A recoverable spill shares the same push and roll direction as
        // the fall animation. Keep the trailing hooves off the rider.
        a.trauma.impulse=a.trauma.impulse+a.face.right()*(side*2.72f);
    }
}

