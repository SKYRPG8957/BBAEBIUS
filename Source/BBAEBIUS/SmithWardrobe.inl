// Local to the midpoint of the smith's two shoulders. The shirt covers
// the donor torso, while the apron and buckles are cut from the same
// surface. Only this garment and the sleeves travel with the smith.
inline V linenAt(float a,float z,float inset=0){
    const float neck=fade(z,.046f,.145f);
    const float waist=fade(-z,.065f,.285f);
    const float tension=sinf(4*a-5*z);
    const float v=.0037f*cosf(17*a+tension)+.0014f*cosf(43*a-8*z)+.0021f*sinf(13*a+40*z);
    const float d=(.204f-.064f*neck-.023f*waist)+inset+v;
    const float w=(.279f-.136f*neck-.057f*waist)+inset+v;
    return {.085f+.016f*neck-cosf(a)*d,sinf(a)*w,z};
}
inline void tunic(Mesh& m){
    m.size=0;
    // Bias-cut indigo linen with a short folded collar. The top extends
    // above the lintel even at the bottom of the breathing cycle.
    for(int i=0;i<68;++i){
        const float a=Tau*i/68,b=Tau*(i+1)/68;
        for(int j=0;j<32;++j){
            const float l=-.395f+j*.024f,h=l+.024f;
            const Tint t=j>=18&&j<=20?0x37413c:0x414f51;
            m.quad(linenAt(a,l),linenAt(a,h),linenAt(b,h),linenAt(b,l),
                shade(t,1+.046f*cosf(9.31f*i+j*.65f)));
        }
        for(float z:{.034f,.092f})m.rod(linenAt(a,z,.003f),linenAt(b,z,.003f),.003f,.003f,0x766550,5);
    }
    auto bib=[](float u,float t,float extra=0.f){
        const float a=u*(.60f+.60f*fade(t,0,.71f));
        const float z=-.069f-.31f*t+.019f*u*u+.006f*sinf(3*u+.21f);
        return linenAt(a,z,.014f+.0027f*cosf(6*a-2*t)+extra);
    };
    constexpr int Width=32,Length=13;
    // A hand-stitched hide bib. Stitch lengths are measured on the bib,
    // not in screen pixels.
    for(int i=0;i<Width;++i){
        const float u=2.f*i/Width-1,v=u+2.f/Width;
        for(int j=0;j<Length;++j){
            const float t=float(j)/Length,h=float(j+1)/Length;
            const float wear=.94f+.023f*sinf(65.f*i+4*j)+.106f*cosf(u*4+.6f*t);
            m.quad(bib(u,h),bib(u,t),bib(v,t),bib(v,h),shade(0x773f25,wear));
        }
        m.rod(bib(u,0),bib(v,0),.0035f,.0035f,0x4b2416,6);
        m.rod(bib(u,.024f,.003f),bib(u+.039f,.024f,.003f),.00092f,.00092f,0xc58c59,4);
    }
    const V out=ForwardAxis*(-1.f);
    for(float dir:{-1.f,1.f}){
        auto strap=[&](float t,float v){
            const float z=-.115f+t*.184f;
            return linenAt(dir*(.404f+.61f*t+.076f*v),z,.025f);
        };
        for(int i=0;i<22;++i){
            const float t=i/22.f,h=(i+1)/22.f;
            m.quad(strap(t,-dir),strap(h,-dir),strap(h,dir),strap(t,dir),0x542919);
            for(float k:{-1.f,1.f})
                m.rod(strap(t,k),strap(h,k),.00155f,.00155f,0xa76437,5);
        }
        for(float t:{.05f,.27f}){
            const V p=strap(t,0),n=(out+Across*(dir*.35f)).unit();
            m.rod(p-n*.006f,p+n*.004f,.007f,.0058f,0xbd8a43,10);
            m.rod(p+n*.004f,p+n*.006f,.0038f,.003f,0xd6b875,9);
        }
        const V h=strap(.477f,0)+out*.005f;
        const V b=(Across+ForwardAxis*(dir*.57f))*.022f,u=Up*.014f+Across*(dir*.0105f);
        for(float k:{-1.f,1.f}){
            m.rod(h+b*k-u,h+b*k+u,.003f,.003f,Brass,8);
            m.rod(h+u*k-b,h+u*k+b,.003f,.003f,0xe5b46d,8);
        }
    }
    // A curved slip pocket, with the exposed handle of an awl.
    for(int i=0;i<18;++i){
        const float a=-.48f+i*.053f,b=a+.053f;
        auto pocket=[&](float u,float t){return bib(u,t+.062f*u,.017f-.01f*sq(2*u));};
        m.quad(pocket(a,.87f),pocket(a,.40f),pocket(b,.40f),pocket(b,.87f),0x5b2d19);
        m.rod(pocket(a,.40f),pocket(b,.40f),.0027f,.0027f,0x9e5731,6);
    }
    const V grip=bib(.25f,.40f,.007f),top=grip+V{-.004f,.018f,.081f};
    m.rod(grip,top,.005f,.009f,0x9c623f,10);
    m.band(grip,top,.94f,.0094f,Brass,.0075f);
    // The opening catches the cuffs, not the chest behind the lintel.
    for(int i=0;i<m.size;++i)m.data[i].color=shade(m.data[i].color,.009f);
}
inline void counterHood(Mesh& m){
    m.size=0;
    auto block=[&](V p,float depth,float width,float height,Tint color){
        m.box(p,ForwardAxis*(.5f*depth),Across*(.5f*width),Up*(.5f*height),color);
    };
    // The counter is an exchange hatch, not a theatre. The solid timber
    // lintel masks the hidden face even at the low point of the reach.
    block({-.081f,0,1.498f},.126f,2.356f,.206f,0x44251a);
    block({-.132f,0,1.492f},.042f,2.345f,.113f,0x622f1c);
    for(float h:{1.396f,1.563f}){
        block({-.142f,0,h},.034f,2.35f,.039f,0x3c1c12);
        block({-.163f,0,h+.007f},.010f,2.35f,.006f,0xb88b52);
    }
    for(int i=-3;i<=3;++i){
        const float y=.35f*i;
        block({-.158f,y,1.48f},.013f,.039f,.124f,0x3e3329);
        for(float h:{1.443f,1.517f})
            m.rod({-.164f,y,h},{-.172f,y,h},.0085f,.006f,0xbf8c47,8);
    }
    // The fixed recess is a light trap. No person-sized curtain, open
    // workshop or lit backdrop behind the moving pair of hands.
    block({.93f,0,1.28f},.025f,2.35f,.62f,0x020102);
    for(float side:{-1.f,1.f})block({.47f,1.149f*side,1.28f},.93f,.018f,.60f,0x100906);
    block({.47f,0,.997f},.93f,2.32f,.006f,0x020102);
    block({.47f,0,1.38f},.93f,2.32f,.026f,0x080507);
}
