#pragma once
#include "ArenaRun.h"
#include <cmath>

namespace Sand {
// Silhouette of one fighter over the shared 65-bone rig. Every bone keeps its
// length, so grips, foot plants and joint pivots stay on the authored points.
// Only the cross-section changes. Stature scales the whole actor, while
// the head, hands and everything held stay life-size: a taller man does not
// carry a longer sword.
struct Physique {
    struct Girth { float depth=1,width=1; };
    float chest=1,belly=1,neck=1,arm=1,fore=1,thigh=1,calf=1,stature=1;
    // Standing manner, radians. Released while a swing or a guard is live.
    float stoop=0,sway=0;
    bool plain=true;

    static constexpr int Bones=19;
    // 1 pelvis, 2 spine, 3 neck, 4 head, 5..8 right arm, 9..11 right leg,
    // 12..15 left arm, 16..18 left leg.
    static constexpr bool lifesize(int bone){return bone==4||bone==8||bone==15;}
    Girth girth(int bone)const{
        switch(bone){
            case 1: return {belly,.5f*(belly+chest)};
            case 2: return {.45f*belly+.55f*chest,chest};
            case 3: return {neck,neck};
            case 5: case 12: return {.5f*(1+chest),.5f*(1+chest)};
            case 6: case 13: return {arm,arm};
            case 7: case 14: return {fore,fore};
            case 9: case 16: return {thigh,thigh};
            case 10: case 17: return {calf,calf};
            default: return {};
        }
    }
    static Physique make(float chest,float belly,float neck,float arm,float fore,float thigh,float calf,
                         float stature,float stoop,float sway){
        Physique p;
        p.chest=chest;p.belly=belly;p.neck=neck;p.arm=arm;p.fore=fore;p.thigh=thigh;p.calf=calf;
        p.stature=stature;p.stoop=stoop;p.sway=sway;p.plain=false;
        return p;
    }
    static Physique of(School school,bool boss,int style){
        Physique p;
        switch(school){
            // A wall behind a tower shield.
            case School::Murmillo: p=make(1.10f,1.00f,1.15f,1.26f,1.14f,1.10f,1.06f,1.075f,.045f,.040f);break;
            // Quick curved blade. Long muscles and a narrow waist.
            case School::Thraex: p=make(.90f,.77f,.95f,.95f,.97f,.87f,.88f,1.030f,.070f,.018f);break;
            // Tall spearman.
            case School::Hoplomachus: p=make(.88f,.77f,.93f,.90f,.92f,.86f,.87f,1.090f,-.010f,.020f);break;
            // Barely armoured net fighter. Wiry.
            case School::Retiarius: p=make(.82f,.72f,.88f,.80f,.86f,.80f,.84f,1.050f,.090f,.014f);break;
            // Short, thick and close to the ground.
            case School::Secutor: p=make(1.10f,1.22f,1.18f,1.22f,1.12f,1.20f,1.14f,.955f,.060f,.052f);break;
            case School::Slinger: p=make(.82f,.76f,.87f,.80f,.85f,.81f,.84f,.980f,.080f,.012f);break;
            default: p=make(.93f,.84f,.98f,.98f,.98f,.92f,.92f,1.035f,.030f,.024f);break;
        }
        // Two men of one school are not twins.
        const float turn=sinf(float(style)*2.399f+.7f);
        p.chest+=.022f*turn;p.belly+=.030f*cosf(float(style)*1.71f);p.arm+=.035f*turn;
        p.stature+=.010f*sinf(float(style)*3.17f);
        if(boss){
            p.chest+=.05f;p.arm+=.10f;p.fore+=.06f;p.neck+=.08f;p.thigh+=.05f;p.calf+=.04f;
            p.stature=fminf(p.stature+.025f,1.11f);p.stoop*=.4f;
        }
        return p;
    }
};
}
