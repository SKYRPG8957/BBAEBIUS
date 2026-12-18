#pragma once
// Include inside Sand after Contact.h. Lengths start at the hand component
// pivot, in metres. Masses tune the dropped rigid bodies in kilograms.
struct WeaponRemnant {
    enum class Kind { None, Sword, Sica, Mace, Spear, Trident };
    Kind kind=Kind::None;
    float original=0,length=0,start=0,radius=0;
    float mass=0,gripMass=0;
    bool blunt=false;
    constexpr bool active()const{return kind!=Kind::None;}
    constexpr float loss()const{return original-length;}

    static constexpr WeaponRemnant profile(School school,bool mace){
        switch(school){
            case School::Open:
                if(mace)return {Kind::Mace,.95f,.57f,.17f,.023f,1.90f,.58f,true};
                [[fallthrough]];
            case School::Murmillo:
            case School::Secutor:
                return {Kind::Sword,1.14f,.48f,.15f,.034f,1.03f,.51f,false};
            case School::Thraex:
                return {Kind::Sica,.94f,.42f,.16f,.041f,.94f,.45f,false};
            case School::Hoplomachus:
                return {Kind::Spear,1.88f,.82f,.22f,.019f,1.65f,.73f,true};
            case School::Retiarius:
                return {Kind::Trident,1.794f,.82f,.22f,.019f,2.22f,.78f,true};
            default:return {};
        }
    }

    // Use immediately after FallingBlade::weapon, before going to world space.
    // The sica breaks below its bend. A headless pole or mace strikes with
    // its surviving shaft, never with the detached tips or the old head width.
    template<class Frame>
    static bool trim(Frame& frame,School school,bool mace,bool broken){
        const auto p=profile(school,mace);
        if(!broken||!p.active()||!(frame.blade.radius>0))return false;
        frame.blade={Up*p.start,Up*(p.length-p.radius),p.radius};
        frame.extras=0;
        for(auto& edge:frame.extra)edge={};
        return true;
    }
};
