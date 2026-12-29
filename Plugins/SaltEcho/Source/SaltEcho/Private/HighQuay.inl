// Old cargo stair on the lake side of the left quay. All heights are
// metres above the bed. The walking surfaces share the masonry datums.
inline void UpperLanding(Mesh& M){
    constexpr double Top=Tide+1.55,Y=-28.97,Width=3.14,Start=-7.2,End=14.;
    constexpr int Count=40;
    constexpr double Rise=Top/Count,Run=(End-Start-2*1.1)/Count;
    const auto Seed=M.Seed;
    M.Seed=18807;
    auto Solid=[&](V P,V Size){M.Blocks.push_back({P,Size});};
    auto Block=[&](V P,V Size,double Shade){
        Stone(M,P,Size,Shade);Solid(P,Size);
    };
    // The missing treads at the old waterline are bridged with planks.
    double X=Start;
    for(int i=0;i<Count;++i){
        const double D=Run+((i==12 || i==25)?1.1:0.);
        const double Z=Rise*(i+1),C=X+D*.5;
        bool Wood=i==16 || i==17 || i==31 || i==32;
        Solid({C,Y,Z*.5},{D,Width,Z});
        if(Z>.37){
            M.Brick({C,Y,(Z-.21)*.5},{D,Width-.28,Z-.21},Shale,false,.69+.1*M.Random());
            for(int s:{-1,1}){
                const double H=std::min(Z-.21,.41+M.Random()*.72);
                Stone(M,{C,Y+s*(Width*.5-.125),H*.5},{D-.008,.25,H},.67);
                if(Z>8.4)M.Brick({C,Y+s*(Width*.5-.126),Tide},{D,.031,.18+.19*M.Random()},Salt);
            }
        }
        if(Wood){
            for(int j=0;j<3;++j){
                const double U=X+(j+.5)*D/3;
                M.Brick({U,Y,Z-.102},{D/3-.009,Width+.04,.203},Timber,false,.64+.25*M.Random());
                for(int s:{-1,1})M.Rod({U,Y+s*1.17,Z-.01},{U,Y+s*1.17,Z+.008},.023,.021,Bronze,7);
            }
        }else{
            const double Seam=.31*std::sin(4.32*i);
            for(int s:{-1,1}){
                double W=Width*.5-s*Seam;
                Stone(M,{C,Y+Seam+s*W*.5,Z-.11},{D-.006,W-.01,.22},.78+.2*M.Random());
            }
        }
        // Low parapet follows each step. Taller ropes are visual guides.
        for(int s:{-1,1}){
            const double Edge=Y+s*(Width*.5-.08);
            // The outward cheek settles on either side of the repairs.
            const double Subsidence=(s==1?.165:.096)*(.5+.5*std::sin(.61*i+s));
            const double H=.572-Subsidence;
            Block({C,Edge,Z+H*.5},{D,.209,H},.72);
            if(i%7==3){
                M.Brick({C,Edge+s*.109,Z+.128},{.195,.047,.114},Basalt);
                for(int n=0;n<6;++n){
                    const double L=.09+.37*M.Random(),U=C-.093+.032*n;
                    M.Rod({U,Edge+s*.134,Z+.074},{U+.014,Edge+s*.139,Z+.074-L},.017,.004,Salt,5);
                }
            }
            if(i%4==0){
                Stone(M,{C,Edge,Z+.61-Subsidence},{.31,.315,.62},.86);
                M.Brick({C,Edge,Z+.83-Subsidence},{.32,.33,.06},Patina);
            }
        }
        X+=D;
    }
    // Stone quay and its supporting retaining wall. A continuous slab
    // keeps thin joints and edge chips out of the walking collision.
    constexpr double A=14.,B=33.,In=-31.49,Out=-27.4;
    Solid({(A+B)*.5,(In+Out)*.5,Top*.5},{B-A,Out-In,Top});
    M.Brick({23.5,-29.62,(Top-.41)*.5},{19.,3.74,Top-.41},Shale,false,.74);
    for(int i=0;i<16;++i){
        double L=(B-A)/16.,C=A+L*(i+.5);
        for(int k=0;k<3;k++)
            Stone(M,{C,In+(k+.5)*(Out-In)/3,Top-.21},{L-.012,(Out-In)/3-.009,.42},.79+.18*M.Random());
        Stone(M,{C,Out-.09,Top-.65},{L-.015,.52,.46},.76);
        M.Brick({C,Out-.31,Tide},{L,.13,.22+.18*M.Random()},Salt,false,.9);
        if(i%3==0){
            Stone(M,{C,Out-.14,4.31},{.74,.58,8.61},.74);
            Solid({C,Out-.14,4.31},{.74,.58,8.61});
            M.Brick({C,Out+.16,Tide},{.71,.02,.304},Salt);
        }
    }
    auto Rail=[&](V P,V Q,int N){
        const V D=(Q-P)*(1./N);
        Solid((P+Q)*.5+V{0,0,.48},{std::abs(P.X-Q.X)+.16,std::abs(P.Y-Q.Y)+.16,.96});
        for(int i=0;i<=N;i++){
            V F=P+D*i;
            Stone(M,F+V{0,0,.43},{.33,.33,.86},.72);
            M.Brick(F+V{0,0,.82},{.34,.34,.109},Patina,false,.79);
            if(i==N)break;
            for(double z:{.49,.91}){
                V U=F+V{0,0,z},V1=U+D*.5-V{0,0,.127};
                M.Rod(U,V1,.032,.029,Rope,7);M.Rod(V1,U+D,.029,.032,Rope,7);
            }
        }
    };
    Rail({14.,-27.53,Top},{32.89,-27.53,Top},10);
    Rail({32.89,-27.53,Top},{32.89,-31.43,Top},2);
    Rail({14.,-30.44,Top},{14.,-31.43,Top},1);
    Rail({14.,-31.43,Top},{16.,-31.43,Top},1);
    // Two full-depth counting rooms behind the first two arches.
    for(int i=0;i<2;++i){
        double C=18.75+5.5*i;
        Block({C,-34.71,Top+2.13},{5.5,.34,4.26},.69);
        Block({C,-33.4,Top+4.18},{5.48,3.12,.4},.72);
        Solid({C,-32.125,Top-.2},{5.5,1.27,.4});
        Block({C,-33.74,Top-.19},{5.5,1.96,.38},.79);
        for(int k=0;k<5;++k){
            double P=C-2.27+1.137*k;
            Stone(M,{P,-34.47,Top+1.97},{1.117,.18,3.83},.56+.23*M.Random());
            M.Brick({P,-34.348,Top+2.67},{1.114,.077,.083},Patina);
            M.Rod({P,-34.41,Top+3.77},{P,-31.85,Top+3.77},.129,.118,Timber,8);
        }
        Block({C,-33.96,Top+.462},{2.42,.74,.924},.76);
        M.Brick({C,-33.96,Top+.974},{2.69,.847,.132},Basalt);
        if(!i){
            // Seven paired load stamps. The last wage has only a short,
            // salt-filled first incision. The tally stick lies below it.
            M.Brick({C,-34.33,Top+1.74},{1.99,.122,1.23},Timber);
            for(int s:{-1,1}){
                const double Z=Top+1.74+s*.23;
                M.Brick({C,-34.251,Z},{1.88,.04,.365},Basalt);
                for(int k=0;k<7;k++){
                    const bool Last=k==6 && s<0;
                    const double X0=C-.735+k*.244,H=.117+.012*std::sin(k+2*s);
                    const V From{X0-.053,-34.222,Z-H};
                    M.Rod(From,From+V{Last?.028:.106,0,Last?.067:2*H},
                          .021,.014,Last?Salt:Patina,7);
                    if(!Last)M.Rod({X0-.072,-34.215,Z+.036},{X0+.064,-34.215,Z-.025},.016,.014,Bronze,7);
                }
            }
            M.Rod({C+.39,-33.82,Top+1.066},{C+.91,-33.99,Top+1.066},.035,.022,Timber,8);
            M.Rod({C+.36,-33.81,Top+1.066},{C+.43,-33.833,Top+1.066},.012,.032,Patina,7);
            for(int k=0;k<9;++k){
                const double X0=C+.55+.024*k;
                M.Brick({X0,-33.86-.014*k,Top+1.048},{.018,.021,.016},Salt);
            }
        }else{
            for(int k=0;k<4;k++)for(int j=0;j<22;j++){
                auto Coil=[&](int n){double a=Pi*2*n/22;return V{C-.47+.37*std::cos(a),-33.93+.29*std::sin(a),Top+1.065+.043*k};};
                M.Rod(Coil(j),Coil(j+1),.023,.023,Rope,6);
            }
            M.Rod({C+.53,-33.88,Top+1.04},{C+.53,-33.88,Top+1.17},.106,.194,Bronze,15);
            M.Rod({C+.53,-33.88,Top+1.17},{C+.53,-33.88,Top+1.18},.159,.153,Salt,15);
            for(int n=0;n<48;++n){
                const double Azimuth=2.4*n,R=.144*std::sqrt(n/48.);
                const V P{C+.53+R*std::cos(Azimuth),-33.88+R*std::sin(Azimuth),Top+1.178};
                M.Rod(P,P+V{.012*std::sin(Azimuth),.011*std::cos(Azimuth),.031+.069*M.Random()-.16*R},.031,.017,Salt,4);
            }
            // Six pale circular tide stains from the other shares.
            for(int k=0;k<6;++k){
                const V P{C+.04+.213*(k%2),-34.19+.214*(k/2),Top+1.045};
                auto Rim=[&](int j){double t=j*Pi/8;return P+V{.079*std::cos(t),.077*std::sin(t),0};};
                for(int j=0;j<14-k;++j)M.Rod(Rim(j),Rim(j+1),.006,.003,Salt,4);
            }
        }
    }
    for(int k=0;k<3;k++){
        const double C=16.+5.5*k;
        Solid({C,-32.34,Top+2.17},{1.25,1.36,4.34});
        Block({C,-33.8,Top+2.01},{.95,1.6,4.02},.82);
    }
    Solid({21.5,-31.71,Top+2.2},{.57,.62,4.4});
    Block({29.96,-31.74,Top+.45},{5.99,.54,.9},.72);
    M.Seed=Seed;
}
