// The missing bay of the customs arcade collapsed towards the old shore.
// The remaining springers are radial wedges, not a second usable doorway.
{
    auto Heap=[&](V O,double R,int CountDebris)
    {
        for(int I=0;I<CountDebris;++I)
        {
            double A=Draw()*Pi*2.,D=Draw();
            double B=(.10+.57*Draw())*(1.-.73*D);
            V P=O+V{R*D*std::cos(A),R*.69*D*std::sin(A),-.052};
            const double Height=.08+.35*B;
            const double Tilt=Draw()*.48-.24;
            const double Value=.63+.37*Draw();
            Slab(P,{1.45*B,B,Height},A+.7,Tilt,.18,I%9==3?Salt:(I%3?Shale:Sandstone),Value);
        }
    };
    auto Pier=[&](double X,double Y,double H,double Lean,int Left)
    {
        V Base{X,Y,0};
        const int N=int(std::ceil(H/1.28));
        const double Rise=H/N;
        for(int I=0;I<N;++I)
        {
            const double T=double(I)/N;
            V P=Base+V{Lean*T,.31*T*T,H*T};
            double R=(I==0?3.55:(I==N-1?3.26:2.85-.33*T));
            double Tilt=I==N-1 && !Left?.26:.015;
            double Yaw=.09*Draw()-.045+Lean*T*.071;
            double Bright=.62+Draw()*.32;
            Slab(P,{R*1.11,R,Rise*1.08},Yaw,Tilt,-Tilt*.64,I%4?Sandstone:Shale,Bright);
            if(P.Z<3.1) Blocks.push_back({P+V{0,0,Rise*.5},{R*1.07,R*.971,Rise}});
        }
        if(H>8.4)
        {
            for(int I=0;I<24;++I){
                const double D=.17+.8*Draw();
                V P=Base+V{Lean*8/H-1.45,(I-11.)*.106,8.11};
                Rod(P,P+V{-.015,.013,-D},.062,.021,I%6?Salt:Patina,5);
            }
        }
        if(Left)
        {
            const V Centre=Base+V{Lean,Left*5.38+.31,H-.17};
            auto Arch=[&](double A,double Rad,double T){
                return Centre+V{T,-Left*Rad*std::cos(A),Rad*std::sin(A)};
            };
            for(int J=0;J<(Left<0?4:6);++J)
            {
                const double A=J*.165, B=A+.162;
                const double Out=6.4-.23*Draw(), Thick=1.32-.19*Draw();
                // Keep the full RNG sequence. At the high terrace this
                // broken springer previously hid the entire central dial.
                if(Port && !Sample && Base.X==35.5 && J>0)continue;
                for(double S:{-1.,1.})
                {
                    Quad(Arch(A,4.18,S*Thick),Arch(B,4.18,S*Thick),Arch(B,Out,S*Thick),Arch(A,Out,S*Thick),Sandstone,.86);
                    double C=S<0?A:B;
                    Quad(Arch(C,4.18,Thick),Arch(C,4.18,-Thick),Arch(C,Out,-Thick),Arch(C,Out,Thick),Shale);
                    double Radius=S<0?4.18:Out;
                    Quad(Arch(A,Radius,Thick),Arch(A,Radius,-Thick),Arch(B,Radius,-Thick),Arch(B,Radius,Thick),J%3?Shale:Sandstone,.87);
                }
            }
        }
        Heap(Base,4.2,34);
    };
    Pier(-6.2,-2.8,8.93,.38,-1);
    Pier(-5.91,-13.56,3.35,-.55,0);
    Pier(3.6,24.0,11.6,1.16,1);
    Pier(4.6,34.76,11.6,.16,-1);
    Pier(10.,-24.,6.76,-.94,0);
    Pier(35.5,-27.,9.7,-.24,1);
    Pier(40.,30.,4.4,-.51,0);
    Pier(78.,39.5,8.87,-.82,1);
    // Fallen drums and voussoirs. Segmented hulls leave room to walk around
    // the individual pieces rather than blocking a whole debris fan.
    for(V O : {V{-14.,2.3,0},V{-6.,-10.4,0},V{1.2,26.8,0},V{28.,-25.,0},
               V{42.,26.,0},V{84.,23.,0},V{22.,21.,0},V{57.,-23.,0}})
    {
        const double A=Draw()*2*Pi;
        for(int J=0;J<5;++J){
            V P=O+V{J*1.42*std::cos(A),J*1.42*std::sin(A),-.16};
            double H=1.48-.18*J+.18*Draw();
            Slab(P,{1.48,1.68,H},A+.15*J,.21,-.19,J==1?Basalt:Sandstone,.8);
            Blocks.push_back({P+V{0,0,H*.48},{1.43,1.52,H*.96}});
        }
        Heap(O,4.,28);
    }
    // A grounded cargo boat lists to starboard. Its ribs pass through the
    // crust; the surviving gunwale still has a bronze shoe and a torn hawser.
    auto Hulk=[&](V O,double A,double Scale)
    {
        const V Bow{std::cos(A)*Scale,std::sin(A)*Scale,0};
        const V Beam{-Bow.Y,Bow.X,0};
        auto Rail=[&](double T,double Side,double Height){
            const double B=Side*(.21+1.45*(1.-T*T))*(.49+.51*Height);
            return O+Bow*(T*5.51)+Beam*(B+.29*Height)+V{0,0,Scale*(-.24+1.76*Height+.69*T*T-.31*B)};
        };
        for(int I=0;I<18;++I)
        {
            const double T=I/9.-1.,Next=T+1./9.;
            V C=O+Bow*(5.51*(T+.056));
            const double R=(.38+1.28*(1.-T*T))*Scale;
            Blocks.push_back({C+Beam*.19+V{0,0,.45*Scale},{.76*Scale,R*1.87,.91*Scale}});
            for(int S:{-1,1}){
                if(I!=6 && I!=11){
                    double End=(S<0 && I>=8 && I<=13)?.38+.46*Draw():.98+.15*Draw();
                    V K=Rail(T,S,.36);
                    Rod(Rail(T,S,-.19),K,.121*Scale,.105*Scale,Shale,7);
                    Rod(K,Rail(T,S,End),.105*Scale,.063*Scale,Shale,7);
                }
                for(int J=0;J<6;++J){
                    if((S<0 && I>5 && I<14 && J>1) || (J>1 && Draw()<.13)) continue;
                    double L=.16*J,U=L+.145;
                    Quad(Rail(T,S,L),Rail(Next,S,L),Rail(Next,S,U),Rail(T,S,U),J==4?Patina:Basalt,.72+.27*Draw());
                    Rod(Rail(T,S,U),Rail(Next,S,U),.023*Scale,.023*Scale,J==4?Bronze:Shale,5);
                }
            }
        }
        V Stem=Rail(-1.,0.,1.);
        Rod(Stem-V{0,0,Scale*2.24},Stem,.24*Scale,.13*Scale,Shale,8);
        Rod(Stem,Stem-Bow*.31+V{0,0,.52*Scale},.15*Scale,.078*Scale,Bronze,8);
        V Spar=O+Bow*.64+Beam*.22;
        V Tip=Spar+Bow*1.25+Beam*1.87+V{0,0,4.6*Scale};
        Rod(Spar,Tip,.174*Scale,.082*Scale,Shale,9);
        Rod(Tip,Tip-Bow*.32+V{0,0,-.55*Scale},.032,.025,Rope,6);
        auto Line=[&](double T){return Tip+(Stem-Tip)*T-V{0,0,4*Scale*T*(1.-T)};};
        for(int I=0;I<24;++I) Rod(Line(I/24.),Line((I+1)/24.),.026,.024,Rope,6);
        Heap(O-Bow*5.4,3.8,37);
    };
    Hulk({-8.3,17.43,0},-.26,1.);
    Hulk({84.6,37.8,0},.16,.78);
    // Jagged retreat scallops in the mineral crust. Each deposit feathers
    // out over a separate patch of the lake floor.
    for(int Fan=0;Fan<74;++Fan){
        V O{-31.+Draw()*115.,-28.+Draw()*64.,.012};
        double L=1.3+Draw()*7.,Phase=Draw()*Pi;
        for(int I=0;I<27;++I){
            double T=I/27.;
            V P=O+V{T*L,.9*std::sin(Phase+T*3.)+Draw()*.18,0};
            const double W=.028+.21*Draw()*std::sin(T*Pi);
            Tri(P,P+V{L/25.,.13,.002},P+V{.12,W,.012+W*.17},I%7?Salt:Granite,.54+.45*Draw());
        }
    }
}
