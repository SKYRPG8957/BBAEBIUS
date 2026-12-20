// Included by ArenaForge, where the livery and ring lathe are defined.
    // The same pigment keys drive the smith's stock, equipped mesh and
    // released fragments. The value is metallic response for M_Patina.
    static constexpr Tint Obsidian=0x23252c,Temper=0x46525d,Polish=0xd6d2c4,
        Bevel=0xb2b6b7,Satin=0x939a9e,Ridge=0x727e86,BlueSteel=0x343f49,
        Copper=0xa3673a,Orichalcum=0xc99451,Wire=0xe8c482,Antique=0x704128,
        Verdigris=0x25514b,Walnut=0x4c2418,Cherry=0x6e3520,AshWood=0x905333,
        Heartwood=0x6d3d26,Cord=0x48271c,Hide=0x653924,Bone=0xdabe8a;
    static constexpr float response(Tint tint){
        switch(tint){
            case Obsidian:return .51f;
            case BlueSteel:case Temper:return .68f;
            case Ridge:case Satin:return .77f;
            case Bevel:return .86f;
            case Polish:return .96f;
            case Wire:case Orichalcum:return .88f;
            case Copper:case Antique:return .69f;
            case Verdigris:return .42f;
            case AshWood:case Heartwood:case Walnut:case Cherry:
            case Hide:case Cord:case Bone:return .035f;
            default:return -1.f;
        }
    }
    // Local cross sections can be turned about the haft, the centre of a
    // pommel, or the transverse eye of a hammer. The sharp change of normal
    // across rings is intentional. Each bevel catches a separate highlight.
    static void ferrule(Mesh& m,int n,std::initializer_list<Ring> nodes,V origin,V axis,
                        float flatten=1.f,float angle=0.f){
        V x=(fabsf(axis.z)>.8f?V{1,0,0}:Up);
        x=(x-axis*dot(axis,x)).unit();
        const V y=cross(axis,x);
        const int start=m.size;
        turn(m,n,nodes);
        const V e=x*cosf(angle)+y*sinf(angle),f=cross(axis,e);
        for(int i=start;i<m.size;i++){
            auto& v=m.data[i];
            v.p=origin+e*(v.p.x*flatten)+f*v.p.y+axis*v.p.z;
            v.n=(e*(v.n.x/flatten)+f*v.n.y+axis*v.n.z).unit();
        }
    }
    // Embossed pointed leaves. Both hems sink into the substrate, with
    // the ridge rising above it. Flip the winding for mirrored leaves.
    static void leafMark(Mesh& m,V root,V tip,V half,V rise,Tint lit,Tint dark){
        const V mid=mix(root,tip,.43f),apex=mid+rise;
        if(dot(cross(tip-root,half),rise)<0)half=half*(-1);
        Shieldwork::tri(m,root,apex,mid+half,lit);
        Shieldwork::tri(m,apex,tip,mid+half,lit);
        Shieldwork::tri(m,root,mid-half,apex,dark);
        Shieldwork::tri(m,apex,mid-half,tip,dark);
    }
    static void boss(Mesh& m,V center,V axis,float radius,Tint frame,Tint inset,int n){
        ferrule(m,n,{{-.20f*radius,radius,frame},{.085f*radius,radius,Wire},
            {.18f*radius,.87f*radius,frame},{.18f*radius,.74f*radius,Obsidian},
            {.085f*radius,.69f*radius,inset},{.22f*radius,.54f*radius,inset},
            {.28f*radius,.22f*radius,frame},{.32f*radius,0,frame}},center,axis);
    }
    static void grip(Mesh& m,Tint trim,bool pole,bool fine,bool ivory=false){
        const float start=pole?-.147f:-.097f,span=pole?.298f:.175f;
        const int count=fine?20:10;
        const int turns=ivory?5:pole?13:9;
        const float pitch=(span-.014f)/turns;
        const float radius=ivory?.019f:.0185f;
        turn(m,count,{{start,0,Cord},{start,radius,Cord},{start+span,radius,Cord},{start+span,0,Cord}});
        // A continuous helical strip for leather. The gladius has finger
        // scallops instead, with a dark binding in each recessed valley.
        for(int j=0;j<turns;j++){
            const float base=start+.007f+j*pitch;
            if(ivory){
                turn(m,count,{{base,.0189f,Bone},{base+pitch*.14f,.0215f,Bone},
                    {base+pitch*.56f,.0199f,Bone},{base+pitch*.86f,.0213f,Copper},
                    {base+pitch,.019f,Cord}});
                continue;
            }
            const int edges=fine?16:10;
            auto wrap=[&](float t,int k){
                const float z=base+t*(pitch-.001f/turns);
                const float w[]={0,.14f,.81f,1};
                const float r[]={.0183f,.0209f,.0201f,.0183f};
                return dir(Tau*t)*r[k]+Up*(z+pitch*w[k]);
            };
            for(int i=0;i<edges;i++){
                float u=float(i)/edges,v=float(i+1)/edges;
                const Tint tints[]={Cherry,j%3?Hide:Cord,Walnut};
                for(int k=0;k<3;k++){
                    Shieldwork::quad(m,wrap(u,k),wrap(v,k),wrap(v,k+1),wrap(u,k+1),tints[k]);
                }
            }
        }
        for(int end:{0,1}){
            const float h=start+end*(span-.008f);
            turn(m,count,{{h-.002f,.0181f,Antique},{h,.022f,trim},
                {h+.003f,.0225f,Wire},{h+.005f,.0215f,Obsidian},
                {h+.009f,.0215f,trim},{h+.012f,.017f,Antique}});
        }
    }
    static void pommel(Mesh& m,Tint metal,bool heavy,bool fine){
        const Tint heart=heavy?BlueSteel:Walnut;
        const int n=fine?28:14;
        ferrule(m,n,{{-.180f,0,metal},{-.178f,.010f,Wire},{-.174f,.011f,Antique},
            {-.171f,.018f,metal},{-.167f,.024f,heart},{-.158f,.036f,heart},
            {-.148f,.042f,metal},{-.144f,.044f,Wire},{-.141f,.044f,heart},
            {-.126f,.041f,heart},{-.114f,.033f,metal},{-.109f,.028f,Antique},
            {-.104f,.024f,metal},{-.098f,.022f,BlueSteel},{-.091f,.018f,Antique}},
            {},Up,heavy?.82f:.79f);
        if(fine)for(float side:{-1.f,1.f}){
            const V out={side,0,0};
            boss(m,out*.0335f-Up*.139f,out,.014f,metal,heavy?Ridge:Cherry,12);
        }
    }
    // Cross sections are mirrored about the spine and the cutting plane.
    // The fuller ends before the point, leaving an unbroken diamond there.
    struct Blank {float height,width,spine,fuller,offset=0;};
    static void bladeBlank(Mesh& m,std::initializer_list<Blank> rows){
        auto a=rows.begin();
        for(auto b=a+1;b!=rows.end();++a,++b)for(float face:{-1.f,1.f})for(float edge:{-1.f,1.f}){
            const auto point=[&](const Blank& station,int k){
                const float f=station.fuller;
                const float side[]={0,.17f,.28f,.80f,1.f};
                const float relief[]={1.f-.50f*f,.84f-.36f*f,.74f+.26f*f,.26f,0};
                return V{face*station.spine*relief[k],station.offset+edge*station.width*side[k],station.height};
            };
            const Tint alloy[]={a->fuller>.22f?Temper:Ridge,Ridge,Satin,Polish};
            for(int j=0;j<4;++j){
                V u=point(*a,j),v=point(*a,j+1),w=point(*b,j+1),x=point(*b,j);
                if(face*edge<0){const V t=u;u=v;v=t;const V q=w;w=x;x=q;}
                Shieldwork::tri(m,u,v,w,alloy[j]);
                if(b->width>0)Shieldwork::tri(m,u,w,x,alloy[j]);
            }
        }
    }

    static void straight(Mesh& m,bool gild){
        const std::initializer_list<Blank> rows={{.112f,.030f,.010f,0},{.139f,.038f,.009f,0},
            {.185f,.040f,.009f,.8f},{.295f,.036f,.009f,1},{.545f,.034f,.008f,1},
            {.834f,.035f,.007f,.87f},{.921f,.034f,.007f,.21f},{.984f,.029f,.006f,0},{1.14f,0,0,0}};
        if(!gild){bladeBlank(m,rows);return;}
        // The central channel is not a constant depth. Interpolate the
        // same two vertices as the actual centre and shoulder of its floor.
        // Each side of the gold bead ends 0.18 mm inside the bevel.
        auto a=rows.begin();
        for(auto b=a+1;b!=rows.end();++a,++b){
            const float lo=fmaxf(a->height,.151f),hi=fminf(b->height,.766f);
            if(lo>=hi)continue;
            for(float face:{-1.f,1.f}){
                auto rail=[&](const Blank& p,int k){
                    const float x=p.spine*(1-.50f*p.fuller);
                    const float y=p.spine*(.84f-.36f*p.fuller);
                    return V{face*(k?.64f*x+.36f*y-.00018f:x+.00085f),
                        face*k*.36f*.17f*p.width,p.height};
                };
                auto at=[&](float z,int k){
                    const float f=(z-a->height)/(b->height-a->height);
                    return rail(*a,k)*(1-f)+rail(*b,k)*f;
                };
                for(int j=-1;j<1;++j)
                    Shieldwork::quad(m,at(lo,j),at(lo,j+1),at(hi,j+1),at(hi,j),j?Gilt:Gold);
                if(lo==.151f)Shieldwork::tri(m,at(lo,-1),at(lo,0),at(lo,1),Gilt);
                if(hi==.766f)Shieldwork::tri(m,at(hi,1),at(hi,0),at(hi,-1),Gilt);
            }
        }
    }

    // Lenticular guard with a domed walnut belly below the bronze cap.
    // Two swept ears distinguish the leaf blade and the forward-curved sica.
    static void guard(Mesh& m,Tint trim,bool leaf,bool hooked,bool fine){
        const int n=fine?32:16;
        const Tint shell=hooked?BlueSteel:leaf?Verdigris:Walnut;
        ferrule(m,n,{{.071f,0,Temper},{.072f,.031f,trim},{.077f,.038f,Wire},
            {.080f,.043f,shell},{.084f,.055f,shell},{.093f,.068f,shell},
            {.108f,.078f,trim},{.112f,.079f,Antique},{.116f,.080f,trim},
            {.122f,.079f,Wire},{.126f,.075f,BlueSteel},{.129f,.065f,Temper},
            {.129f,0,Temper}}, {},Up,.439f);
        for(float sign:{-1.f,1.f}){
            const V out={sign,0,0};
            boss(m,out*.0332f+Up*.109f,out,.0185f,trim,hooked?Copper:shell,fine?16:8);
            if(fine)for(float s:{-1.f,1.f}){
                // Engrave the brass lip in a fan on both sides.
                for(int i=0;i<4;++i){
                    const float a=.29f+i*.168f;
                    const V radial={sign*.439f*cosf(a),s*sinf(a),0};
                    const V across={-sign*.0024f*sinf(a),s*.0055f*cosf(a),0};
                    leafMark(m,radial*.068f+Up*.094f,radial*.0785f+Up*.119f,
                        across,out*.0025f,Wire,trim);
                }
            }
        }
        if(!hooked&&!leaf)return;
        for(float s:{-1.f,1.f}){
            const int first=m.size;
            // Small rolled, chamfered quillons swept with the cutting line.
            turn(m,10,{{.049f,.014f,Antique},{.066f,.017f,trim},
                {.077f,.013f,BlueSteel},{.101f,.010f,trim},{.112f,.013f,Wire},
                {.116f,.013f,Antique},{.124f,.008f,trim},{.129f,0,Wire}});
            for(int i=first;i<m.size;i++){
                auto& v=m.data[i];
                const float u=v.p.z-.049f;
                const float k=hooked?4.1f*s:5.6f;
                const V b=v.n;
                v.n=V{b.x,s*b.z+2.f*u*k*b.y,-s*b.y}.unit();
                v.p={v.p.x,s*v.p.z,.106f-s*v.p.y+k*u*u};
            }
        }
    }
    static void sword(Mesh& m,Tint trim,bool leaf,bool hook,bool fine){
        grip(m,trim,false,fine,!leaf&&!hook);
        pommel(m,trim,false,fine);
        guard(m,trim,leaf,hook,fine);
        if(hook){
            // Matched to all three segments of the curved contact envelope.
            bladeBlank(m,{{.117f,.032f,.009f,0},{.145f,.043f,.009f,.3f},
                {.19f,.040f,.0085f,.82f},{.343f,.033f,.008f,1},
                {.4644f,.034f,.008f,.87f},{.524f,.036f,.008f,.8f,.004f},
                {.58f,.037f,.008f,.78f,.015f},{.64f,.038f,.007f,.72f,.036f},
                {.7022f,.041f,.007f,.65f,.065f},{.76f,.042f,.007f,.5f,.100f},
                {.82f,.038f,.006f,.35f,.144f},{.864f,.031f,.005f,.22f,.182f},
                {.901f,.019f,.004f,0,.219f},{.940f,0,0,0,.260f}});
        }else if(leaf){
            bladeBlank(m,{{.111f,.030f,.010f,0},{.14f,.040f,.010f,.45f},
                {.22f,.035f,.009f,.70f},{.34f,.028f,.008f,.88f},
                {.433f,.027f,.008f,.87f},{.54f,.031f,.008f,.68f},
                {.66f,.041f,.008f,.53f},{.78f,.048f,.007f,.40f},
                {.855f,.047f,.007f,.27f},{.948f,.038f,.006f,.14f},
                {1.045f,.021f,.004f,0},{1.14f,0,0,0}});
        }else straight(m,false);
        if(!fine)return;
        // Laurel branches seated on either side of the fuller. Leave the
        // channel free along the whole length for the earned upgrade bead.
        for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){
            for(int i=0;i<5;i++){
                const float z=.155f+i*.025f;
                const float lean=1.f-i*.052f;
                leafMark(m,{x*.0064f,y*.012f,z},{x*.003f,y*.024f*lean,z+.035f},
                    {0,y*.0029f,-.002f},{x*.0024f,0,0},i==4?Wire:trim,Antique);
            }
        }
    }
    static void waveSword(Mesh& m,Tint trim,bool fine){
        grip(m,trim,false,fine);
        pommel(m,trim,false,fine);
        guard(m,trim,true,false,fine);
        // The edge follows the fuller. Keep the point on the straight thrust line.
        bladeBlank(m,{{.112f,.031f,.010f,0},{.151f,.042f,.009f,.42f},
            {.198f,.038f,.009f,.78f,.007f},{.239f,.035f,.009f,1,.014f},
            {.285f,.034f,.008f,1,.009f},{.363f,.034f,.008f,1,-.013f},
            {.408f,.034f,.008f,1,-.017f},{.449f,.034f,.008f,1,-.012f},
            {.540f,.035f,.008f,.94f,.014f},{.584f,.035f,.007f,.90f,.017f},
            {.631f,.035f,.007f,.86f,.011f},{.722f,.034f,.007f,.76f,-.014f},
            {.762f,.034f,.006f,.69f,-.016f},{.812f,.034f,.006f,.60f,-.011f},
            {.889f,.030f,.005f,.45f,.008f},{.932f,.022f,.004f,.2f,.010f},
            {.975f,.012f,.003f,0,.006f},{1.015f,0,0,0}});
        if(fine)for(float s:{-1.f,1.f})
            boss(m,{s*.0091f,0,.155f},{s,0,0},.013f,Orichalcum,Verdigris,12);
    }
    static void shaft(Mesh& m,Tint trim,bool wood,bool fine){
        turn(m,fine?24:12,{{.069f,.018f,Antique},{.076f,.024f,trim},{.080f,.028f,Wire},
            {.086f,.028f,BlueSteel},{.107f,.024f,Copper},{.117f,.027f,trim},
            {.121f,.027f,Antique},{.129f,.019f,BlueSteel},{.134f,.017f,Obsidian}});
        // Spiral fluting is a changing cross section, not a row of cylinders.
        // Long wooden staves use the same loft at a gentler twist.
        const int facets=fine?32:16,rows=fine?14:7;
        auto p=[&](int row,int j){
            const float u=float(row)/rows;
            const int band=(j%facets)%4;
            const float cut=band==1||band==2?0.f:wood?.00035f:.00235f;
            const float radius=.021f+.003f*u-cut;
            return Up*(.117f+.534f*u)+dir(Tau*(j%facets)/facets+u*(wood?.068f:1.82f))*radius;
        };
        const Tint iron[]={Ridge,Satin,Temper,BlueSteel};
        const Tint timber[]={Cherry,Heartwood,AshWood,Heartwood};
        for(int i=0;i<rows;i++)for(int j=0;j<facets;j++)
            Shieldwork::quad(m,p(i,j),p(i,j+1),p(i+1,j+1),p(i+1,j),wood?timber[j%4]:iron[j%4]);
        turn(m,fine?24:12,{{.624f,.020f,Antique},{.627f,.026f,trim},{.635f,.027f,Wire},
            {.640f,.026f,Obsidian},{.652f,.027f,trim},{.657f,.036f,Ridge},
            {.663f,.036f,BlueSteel},{.683f,.032f,trim},{.693f,.046f,Temper},
            {.700f,.047f,Wire},{.704f,.039f,BlueSteel},{.704f,0,Iron}});
        if(fine)for(int i=0;i<10;i++){
            const V d=dir(Tau*i/10);
            leafMark(m,d*.024f+Up*.625f,d*.022f+Up*(.532f+(i%2)*.031f),
                d.right()*.0054f,d*.0038f,trim,Antique);
        }
    }
    static void flanges(Mesh& m,Tint trim,bool fine){
        struct Course {float h,r;};
        // Forge each flange from a thick back with a honed, bright land
        // instead of a set of planar fans. The points flank a shallow waist.
        constexpr Course profile[]={{.699f,.046f},{.719f,.064f},{.750f,.078f},
            {.773f,.108f},{.793f,.105f},{.823f,.102f},{.856f,.111f},
            {.867f,.102f},{.892f,.068f},{.908f,.048f}};
        const int ribs=fine?8:6;
        for(int i=0;i<ribs;i++){
            const V d=dir(Tau*i/ribs),s=d.right();
            auto point=[&](int j,int side,int k){
                const float r=profile[j].r;
                const float depth[]={.034f,r-.007f,r};
                const float width[]={.010f,.0067f,.0022f};
                return Up*profile[j].h+d*depth[k]+s*(width[k]*side);
            };
            for(int j=0;j<9;j++){
                for(int sign:{1,-1})for(int k=0;k<2;k++){
                    const V a=point(j,sign,k),b=point(j+1,sign,k);
                    const V c=point(j+1,sign,k+1),e=point(j,sign,k+1);
                    const Tint shade=k?Bevel:(sign==1?Ridge:Temper);
                    if(sign==1)Shieldwork::quad(m,a,b,c,e,shade);
                    else Shieldwork::quad(m,a,e,c,b,shade);
                }
                Shieldwork::quad(m,point(j,-1,2),point(j,1,2),
                    point(j+1,1,2),point(j+1,-1,2),Polish);
            }
            for(int j:{0,9})for(int k=0;k<2;k++){
                const int side=j?1:-1;
                Shieldwork::quad(m,point(j,-side,k),point(j,-side,k+1),
                    point(j,side,k+1),point(j,side,k),trim);
            }
            if(fine)for(float side:{-1.f,1.f}){
                const V low=d*.046f+s*(.0086f*side)+Up*.731f;
                const V high=low+Up*.151f;
                const V crest=low+Up*.086f+d*.036f-s*(.0012f*side);
                leafMark(m,low,crest,Up*.011f,s*(side*.0026f),trim,Antique);
                leafMark(m,high,crest,Up*.010f,s*(side*.0026f),trim,Antique);
            }
        }
    }
    static void spiked(Mesh& m,Tint trim,bool fine){
        for(int row=-1;row<=1;row++)for(int i=0;i<8;i++){
            const V ray=dir(Tau*(i+(row?.5f:0.f))/8);
            const V base=Up*(.805f+.052f*row)+ray*(row?.052f:.065f);
            const V axis=(ray+Up*(row*.55f)).unit();
            if(fine)ferrule(m,10,{{-.005f,.020f,Antique},{.001f,.020f,trim},
                {.005f,.017f,Wire},{.008f,.014f,BlueSteel},{.009f,.011f,Iron}},base,axis);
            const V x=ray.right(),y=cross(axis,x);
            auto point=[&](int k){
                const float a=Tau*(k%6)/6;
                return base+(x*cosf(a)+y*sinf(a))*.015f+axis*(fine?.006f:-.004f);
            };
            for(int k=0;k<6;k++){
                const V a=point(k),b=point(k+1);
                Shieldwork::tri(m,a,b,base+axis*(row?.046f:.049f),k%3==1?Polish:k%3?Satin:Ridge);
            }
        }
    }
    static void hammer(Mesh& m,Tint trim,bool fine){
        const V axis{0,1,0},center=Up*.84f;
        turn(m,fine?20:12,{{.696f,.031f,BlueSteel},{.742f,.033f,Temper},
            {.757f,.048f,trim},{.765f,.048f,Wire},{.78f,.042f,Ridge},
            {.903f,.039f,trim},{.916f,.042f,Wire},{.922f,.034f,Temper},
            {.932f,.032f,BlueSteel},{.935f,.023f,trim},{.95f,0,Polish}});
        // The poll, inset eye and tapered beak share a single octagonal
        // forging. Bend the beak toward the shaft and transport its normals.
        const int first=m.size;
        ferrule(m,8,{{-.202f,0,Polish},{-.184f,.008f,Bevel},{-.143f,.025f,Satin},
            {-.111f,.040f,Ridge},{-.089f,.052f,BlueSteel},{-.079f,.062f,trim},
            {-.071f,.069f,Wire},{-.065f,.069f,Temper},{-.058f,.072f,BlueSteel},
            {.062f,.072f,trim},{.068f,.068f,Wire},{.075f,.068f,Temper},
            {.087f,.055f,Satin},{.108f,.045f,Ridge},{.121f,.044f,BlueSteel},
            {.132f,.057f,trim},{.135f,.062f,Bevel},{.141f,.066f,Temper},
            {.162f,.068f,Polish},{.172f,.060f,Satin},{.174f,0,Satin}},
            center,axis,1,Tau/16);
        for(int j=first;j<m.size;j++){
            auto& v=m.data[j];
            const float u=fmaxf(0.f,-v.p.y-.088f);
            v.p.z-=2.24f*u*u;
            v.n=(v.n-axis*(4.48f*u*v.n.z)).unit();
        }
        for(float sign:{-1.f,1.f}){
            const V out{sign,0,0};
            boss(m,center+out*.066f,out,.041f,trim,BlueSteel,fine?24:10);
            if(fine){
                for(int k=0;k<8;k++){
                    const V d=axis*cosf(Tau*k/8)+Up*sinf(Tau*k/8);
                    const V p=center+out*.076f;
                    leafMark(m,p+d*.007f,p+d*.026f,cross(out,d)*.004f,out*.0029f,Wire,Copper);
                }
                for(int j=0;j<3;j++)
                    boss(m,out*.032f+Up*(.700f+j*.020f),out,.006f,trim,Polish,8);
            }
        }
    }
    static void mace(Mesh& m,Tint trim,int form,bool fine){
        grip(m,trim,false,fine);
        pommel(m,trim,true,fine);
        shaft(m,trim,form==2,fine);
        if(form==2){hammer(m,trim,fine);return;}
        if(form==3){
            // Hollow bronze head, raised equatorial band and two staggered rows of studs.
            turn(m,fine?32:16,{{.685f,.032f,BlueSteel},{.707f,.043f,trim},
                {.715f,.041f,Antique},{.723f,.059f,Copper},{.742f,.079f,Antique},
                {.770f,.095f,Copper},{.797f,.101f,Orichalcum},{.799f,.105f,Wire},
                {.806f,.105f,BlueSteel},{.820f,.105f,Orichalcum},{.823f,.101f,Wire},
                {.850f,.095f,Copper},{.878f,.079f,Antique},{.897f,.059f,Copper},
                {.908f,.042f,trim},{.916f,.042f,Orichalcum},{.920f,.027f,BlueSteel},
                {.935f,.020f,Wire},{.950f,0,Antique}});
            for(float side:{-1.f,1.f})for(int i=0;i<10;++i){
                const V axis=dir(Tau*(i+side*.25f)/10)*.875f+Up*(side*.484f);
                boss(m,Up*.810f+axis*.101f,axis,.019f,Orichalcum,BlueSteel,fine?12:6);
            }
            return;
        }
        const bool star=form==1;
        turn(m,fine?24:12,{{.686f,.033f,BlueSteel},{.705f,.044f,trim},
            {.716f,.046f,Temper},{.749f,star?.057f:.040f,BlueSteel},
            {.789f,star?.065f:.037f,Copper},{.798f,star?.067f:.038f,Orichalcum},
            {.811f,star?.067f:.038f,Antique},{.824f,star?.065f:.037f,BlueSteel},
            {.859f,star?.057f:.040f,Temper},{.898f,.048f,trim},
            {.908f,.044f,Wire},{.915f,.045f,BlueSteel},{.924f,.035f,trim},
            {.932f,.029f,Bevel},{.940f,.017f,Temper},{.950f,0,Polish}});
        if(star)spiked(m,trim,fine);else flanges(m,trim,fine);
    }
    static void stock(Mesh& m,Tint trim,bool fine){
        const int n=fine?24:12;
        turn(m,n,{{-.590f,0,Bevel},{-.543f,.017f,BlueSteel},{-.536f,.021f,trim},
            {-.526f,.022f,Ridge},{-.493f,.020f,Orichalcum},{-.488f,.023f,Wire},
            {-.482f,.023f,Antique},{-.476f,.019f,Heartwood},{-.186f,.019f,trim},
            {-.178f,.021f,Cord},{-.158f,.021f,trim},{-.154f,.022f,BlueSteel},
            {-.144f,.017f,Cherry},{.146f,.017f,trim},{.162f,.021f,BlueSteel},
            {.180f,.020f,Wire},{.185f,.021f,Antique},{.189f,.017f,AshWood},
            {.197f,.017f,Heartwood}});
        // Slight rays of darker heartwood along the shaft. No noisy stripes
        // across the player's hand or the metal socket.
        const int rows=fine?7:2;
        auto rail=[&](int i,int j){
            const float u=float(j)/rows;
            const float phi=Tau*(i%n)/n;
            return dir(phi+.046f*sinf(2*phi+u*5.f))*(.0188f-.0021f*u)+Up*(.185f+1.118f*u);
        };
        for(int i=0;i<n;i++)for(int j=0;j<rows;j++){
            const auto x=rail(i,j),y=rail(i+1,j),z=rail(i+1,j+1),w=rail(i,j+1);
            const Tint c=(i*17)%11<3?Heartwood:AshWood;
            auto add=[&](V p){m.put(p,V{p.x,p.y,0}.unit(),c);};
            add(x);add(y);add(z);add(x);add(z);add(w);
        }
        turn(m,n,{{1.178f,.016f,Copper},{1.185f,.020f,Wire},{1.192f,.020f,Cord},
            {1.236f,.020f,trim},{1.241f,.023f,Antique},{1.248f,.020f,BlueSteel},
            {1.275f,.019f,Ridge},{1.333f,.024f,trim},{1.339f,.028f,Wire},
            {1.346f,.027f,Temper},{1.372f,.024f,trim},{1.380f,.029f,Wire},
            {1.387f,.030f,BlueSteel},{1.424f,.025f,trim},{1.437f,.021f,Wire},
            {1.443f,0,BlueSteel}});
        if(fine){
            for(int i=0;i<8;i++){
                const V d=dir(Tau*i/8);
                leafMark(m,d*.017f+Up*1.254f,d*.024f+Up*1.332f,
                    d.right()*.0065f,d*.0034f,Orichalcum,Antique);
            }
            for(int j=0;j<4;j++){
                const float z=1.192f+.010f*j;
                turn(m,16,{{z,.0199f,Hide},{z+.004f,.021f,Cord},{z+.010f,.0199f,Hide}});
            }
        }
    }
    static void fork(Mesh& m,Tint trim,bool fine){
        // Both shoulders are continuous, octagonal sweeps. The outer two
        // points and the centre spear end exactly at the three live tips.
        for(float s:{-1.f,1.f}){
            constexpr float y[]={.004f,.036f,.071f,.102f,.117f,.124f,.130f,.135f};
            constexpr float z[]={1.396f,1.402f,1.410f,1.429f,1.460f,1.512f,1.589f,1.663f};
            constexpr float r[]={.022f,.019f,.014f,.015f,.0175f,.013f,.011f,.009f};
            auto at=[&](int k){return V{0,s*y[k],z[k]};};
            auto ring=[&](int k,int j){
                const V d=(at(k<7?k+1:k)-at(k?k-1:0)).unit();
                const float a=Tau*(j%8)/8;
                return at(k)+(V{1,0,0}*cosf(a)+V{0,d.z,-d.y}*sinf(a))*r[k];
            };
            for(int k=0;k<7;k++)for(int j=0;j<8;j++)
                Shieldwork::quad(m,ring(k,j),ring(k,j+1),ring(k+1,j+1),ring(k+1,j),
                    k==4?trim:j%4==0?Bevel:j%4==2?Ridge:Satin);
            const V base=at(7);
            const V stem=(V{0,-s*.72f,-1}).unit();
            ferrule(m,8,{{-.033f,.010f,Temper},{-.018f,.017f,trim},{-.012f,.019f,Wire},
                {-.008f,.015f,Ridge},{.005f,.023f,Bevel},{.057f,0,Polish}},base,Up,.62f);
            ferrule(m,6,{{-.009f,.014f,Ridge},{.004f,.015f,Bevel},{.058f,0,Polish}},base,stem,.68f);
        }
        bladeBlank(m,{{1.399f,.017f,.014f,0},{1.460f,.027f,.013f,.3f},
            {1.554f,.015f,.009f,.5f},{1.658f,.014f,.009f,.35f},
            {1.693f,.024f,.012f,0},{1.718f,.022f,.012f,0},{1.794f,0,0,0}});
        if(fine)for(float s:{-1.f,1.f})
            boss(m,{s*.029f,0,1.402f},{s,0,0},.021f,trim,Verdigris,16);
    }
    static void spear(Mesh& m,Tint trim,int form,bool fine){
        grip(m,trim,true,fine);
        stock(m,trim,fine);
        if(form==2){fork(m,trim,fine);return;}
        if(form==3){
            bladeBlank(m,{{1.406f,.017f,.018f,0},{1.489f,.022f,.017f,.28f},
                {1.519f,.049f,.016f,.52f},{1.552f,.071f,.015f,.61f},
                {1.584f,.066f,.014f,.54f},{1.690f,.042f,.012f,.38f},
                {1.796f,.019f,.008f,.15f},{1.88f,0,0,0}});
            for(float t:{-1.f,1.f}){
                const V axis={0,t*.96f,.28f};
                ferrule(m,10,{{0,.027f,Antique},{.035f,.026f,BlueSteel},
                    {.044f,.025f,Orichalcum},{.056f,.022f,Ridge},{.094f,.014f,Bevel},
                    {.118f,0,Polish}},Up*1.444f,axis,.48f);
                if(fine)for(float s:{-1.f,1.f})
                    leafMark(m,{s*.014f,t*.021f,1.531f},{s*.004f,t*.034f,1.665f},
                        {0,.008f,0},{s*.006f,0,0},Wire,Antique);
            }
            turn(m,16,{{1.404f,.023f,Copper},{1.424f,.024f,Wire},
                {1.439f,.027f,Antique},{1.454f,.027f,Orichalcum},{1.467f,.021f,Ridge}});
            return;
        }
        const bool narrow=form==1;
        if(narrow)bladeBlank(m,{{1.415f,.017f,.016f,0},{1.46f,.028f,.019f,0},
            {1.514f,.024f,.019f,0},{1.653f,.017f,.014f,0},
            {1.79f,.009f,.008f,0},{1.88f,0,0,0}});
        else bladeBlank(m,{{1.411f,.014f,.015f,.12f},{1.457f,.027f,.014f,.46f},
            {1.495f,.052f,.014f,.70f},{1.542f,.056f,.013f,.64f},
            {1.603f,.051f,.012f,.53f},{1.703f,.035f,.010f,.40f},
            {1.810f,.012f,.006f,.17f},{1.88f,0,0,0}});
        if(fine)for(float s:{-1.f,1.f}){
            boss(m,{s*.024f,0,1.4f},{s,0,0},.018f,trim,BlueSteel,12);
            if(narrow)continue;
            for(float t:{-1.f,1.f})for(int i=0;i<3;i++){
                const float z=1.498f+.042f*i;
                leafMark(m,{s*.009f,t*.016f,z},{s*.002f,t*.038f,z+.043f},
                    {0,.004f,-.003f*t},{s*.0034f,0,0},Wire,Orichalcum);
            }
        }
    }
    static void primary(Mesh& m,School kit,bool blunt,int gear,bool hero=false){
        const bool fine=hero||!ArenaKit::active(gear);
        const int model=ArenaKit::active(gear)?ArenaKit::variant(gear):CampaignKit::read(gear).hand;
        const Tint trim=ArenaKit::active(gear)?colors(gear).trim:
            gear&1?Wire:model==1?Orichalcum:Copper;
        if(kit==School::Hoplomachus||kit==School::Retiarius)
            spear(m,trim,kit==School::Retiarius?2:model,fine);
        else if(blunt&&kit==School::Open)mace(m,trim,model,fine);
        else if(model==3&&kit!=School::Thraex)waveSword(m,trim,fine);
        else sword(m,trim,model==1,kit==School::Thraex,fine);
    }
