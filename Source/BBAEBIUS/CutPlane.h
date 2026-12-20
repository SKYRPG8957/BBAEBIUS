#pragma once
// Included inside Sand. A cut survives longer than the last four impact
// events. Store it on its owner in the shared reference pose, never a world
// location: characters can turn, fall, swap slots and reload their saves.
struct CutPlane {
    enum Slot { LeftArm, RightArm, LeftLeg, RightLeg, Waist, Count };
    int bone=0;
    float along=0;
    V normal{};
    static int slot(int zone,bool right){return zone==Chest?Waist:(zone==Leg?LeftLeg:LeftArm)+int(right);}
    static int start(int id){return id==LeftArm?13:id==RightArm?6:id==LeftLeg?16:id==RightLeg?9:1;}
    static bool accepts(int id,int joint){
        return id>=0&&id<Count&&joint>=start(id)&&joint<=start(id)+(id==Waist?1:2);
    }
    bool sane(int id)const{
        if(!bone)return along==0&&normal.len()==0;
        return accepts(id,bone)&&along>=0&&along<=1&&fabsf(normal.len()-1)<.002f;
    }
    static V direction(int index){
        switch(index){
            case 6: case 13:return V{-3.7f,index==6?8.2f:-8.2f,-29.7f}.unit();
            case 7: case 14:return V{12.2f,index==7?2.2f:-2.2f,-29.1f}.unit();
            case 9: case 16:return V{3.8f,0,-37.9f}.unit();
            case 10: case 17:return V{-3.4f,0,-37.5f}.unit();
            default:return {0,0,-1};
        }
    }
    static CutPlane measure(int id,const Contact& c){
        if(!accepts(id,c.bone)||c.shield||!c.valid()||!(c.along>=0&&c.along<=1)||
           !std::isfinite(c.plane.len()))return {};
        const V axis=direction(c.bone);
        const float sign=dot(c.plane,axis)>=0?1.f:-1.f;
        const V plane=c.plane*sign;
        const float axial=dot(plane,axis);
        // Parallel scrapes must never make an arbitrarily long cross section.
        const V slope=plane-axis*axial;
        const V n=(axis+slope*(1.f/fmaxf(axial,1.58f*slope.len()+.001f))).unit();
        const int part=c.bone-start(id);
        if(id==Waist){
            const float z=c.bone==1?80.2f+22.f*c.along:104.2f+33.f*c.along;
            if(z<93.5f||z>114.f||axial<.56f)return {};
            return {c.bone,c.along,n};
        }
        // The final short capsule contains the hand or the foot. Strike at
        // the joint rather than carrying the whole lower limb with it.
        if(part==2)return {c.bone,0,n};
        return {c.bone,cap(c.along,.015f,.985f),n};
    }
    float width(int id)const{
        if(id==Waist)return .164f;
        const int piece=bone-start(id);
        if(id<LeftLeg)return piece==2?.037f:piece==1?.054f-.018f*along:.065f-.011f*along;
        return piece==2?.047f:piece==1?.073f-.029f*along:.095f-.022f*along;
    }
};
