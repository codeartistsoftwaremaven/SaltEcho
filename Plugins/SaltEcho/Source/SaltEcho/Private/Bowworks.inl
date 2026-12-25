// Remnants of the elevated bow. A bronze wear strip, two broken battens
// and a loop of pale line mark the only solid footholds in the ribs.
{
    constexpr double X=SaltSurvey::Eye.X,Y=SaltSurvey::Edge,Z=SaltSurvey::Height;
    Blocks.push_back({{X+.16,Y+1.3,Z-.11},{2.96,2.6,.22}});
    for(int I=0;I<12;++I){
        double W=.246,Length=2.66+.18*std::cos(1.72*I);
        double U=X-1.32+W*(I+.5);
        Brick({U,Y+Length*.5,Z-.072},{W-.007,Length,.144},I%4?Shale:Basalt,false,.82+.16*std::cos(I*.3));
        for(double B:{.12,.64,1.96}){
            Rod({U,Y+B,Z},{U,Y+B,Z+.009},.018,.016,Bronze,7);
        }
        for(int J=0;J<3;J++){
            double A=U-.09+.073*J, B=Y+.12+std::abs(std::sin(I*1.1+J));
            Tri({A,B,Z+.002},{A+.01,B,Z+.002},{A-.009,B+.68,Z+.002},Basalt);
        }
    }
    for(double B:{.19,1.42,2.28}){
        Brick({X+.16,Y+B,Z-.216},{3.14,.21,.17},Basalt);
    }
    for(int I:{-1,1}){
        double U=X+.69*I;
        Rod({U,Y+.08,-.12},{U,Y+.08,2.19},.12,.102,Shale,8);
        for(double A:{.49,1.11,1.66,1.98}){
            for(int J=0;J<4;J++){
                V P{U,Y+.08,A+.026*J};
                Rod(P,P+V{0,0,.024},.129,.131,J==2?Salt:Rope,10);
            }
        }
        Rod({U,Y+.12,1.55},{U,Y+1.55,.12},.105,.093,Shale,7);
        Rod({U,Y+.08,0.},{U,Y+.08,1.99},.056,.044,Basalt,8);
        Blocks.push_back({{U,Y+.08,.96},{.23,.23,1.99}});
    }
    for(int I=0;I<3;I++){
        double H=.43+.54*I;
        Brick({X+.06*(I-1),Y-.042,H},{1.71,.185,.136},I==1?Shale:Basalt,true);
        Brick({X,Y-.136,H+.023},{.87,.017,.039},Salt);
    }
    Brick({X+.16,Y-.014,Z-.085},{3.03,.11,.15},Shale,true);
    Brick({X,Y-.076,Z-.043},{1.53,.042,.068},Bronze);
    for(int I=-2;I<=2;I++)
        Brick({X+.18*I,Y-.101,Z-.043},{.068,.025,.074},I==2?Patina:Salt);
    // Salt packed in the ends of split planks. Vary the length across
    // each joint and leave the light-coloured climbing marks clear.
    for(int I=0;I<12;I++){
        double U=X-1.31+.246*I;
        for(int J=0;J<7;J++){
            double U0=U+.029*J;
            double H=.02+.043*std::abs(std::sin(I*17.+J));
            Tri({U0,Y-.001,Z+.005},{U0+.025,Y-.001,Z+.003},
                {U0+.008,Y+.14+H,Z+.005},J%3?Sandstone:Salt,.69);
            if(I<2 || I>8)Rod({U0,Y-.009,Z},{U0,Y-.008,Z-H},.014,.004,Salt,5);
        }
    }
    // Tarnished cleat and abandoned cable coiled beside the perch.
    V P{X-.87,Y+1.94,Z};
    Rod(P,P+V{0,0,.52},.13,.088,Patina,12);
    Rod(P+V{0,0,.47},P+V{0,0,.56},.181,.17,Bronze,12);
    for(int I=0;I<91;I++){
        auto Coil=[&](double J){
            double R=.179+.0034*J;
            return P+V{R*std::cos(J*.32),R*std::sin(J*.32),.032+.093*std::exp(-.09*J)};
        };
        Rod(Coil(I),Coil(I+1),.029,.028,Rope,6,false);
    }
    for(int I=0;I<5;++I){
        double A=.07*I;
        Rod({X-.53-A,Y-.105,.03},{X-.87,Y+1.+A,1.54},.031,.017,Shale,5);
    }
}
// A fallen lock wall split off the left bank. The lower passage is narrow
// enough to sidle, while the centre of the old channel stays navigable.
{
    Brick({76.72,25.39,1.9},{3.16,1.22,3.8},Shale,true);
    Brick({74.55,28.06,1.95},{5.12,1.88,3.9},Basalt,true);
    for(int I=0;I<4;I++){
        double X=72.61+1.27*I;
        for(int J=0;J<3;J++){
            double H=J*1.32;
            Slab({X,28.18,H},{1.52,1.87,1.41},.027*I,-.039,.012,Shale,.82);
        }
        double R=1.3+.43*std::cos(1.3*I);
        Slab({X,28.14,3.83},{1.53,2.12,R},.16*I,.13,-.17,Sandstone,.87);
        for(int K=0;K<12;K++){
            V P{X-.59+K*.102,27.126,2.78};
            Rod(P,P-V{0,0,.11+.29*std::abs(std::sin(K*7+I))},.041,.008,Salt,5);
        }
    }
    for(double X:{71.964,77.142}){
        Brick({X,27.78,1.69},{.081,1.02,1.14},Shale);
        SaltHarbor::Prow([&](double A,double B,double C,double D){
            double F=X+(X<74?-.058:.058);
            Rod({F,27.78+.5*A,1.69+.5*B},{F,27.78+.5*C,1.69+.5*D},.023,.023,Patina,6);
        });
    }
    // Scratches in a bronze register, seen at eye level from the split.
    Brick({74.41,26.021,1.61},{1.67,.045,.54},Basalt);
    for(int J=0;J<5;++J){
        double X=73.79+J*.31;
        Brick({X,26.06,1.61},{.222,.041,.357},J<4?Bronze:Ink);
        Brick({X,26.088,1.77},{.23,.018,.029},Patina);
        if(J==4) continue;
        // Only the plates present at the old water line collected gypsum.
        for(int K=0;K<22;++K){
            double A=X-.105+.00955*K;
            double Z=1.521+.005*std::sin(1.08*K+J)+.006*std::sin(.74*K+J*3.);
            double D=.007+.031*std::pow(.5+.5*std::cos(1.61*K+J),3.);
            Rod({A,26.083,Z},{A+.001,26.084,Z-D},.0069,.002,Salt,5);
            if(K%4==J)Rod({A,26.082,1.74},{A-.003,26.083,1.71-D},.009,.002,Patina,5);
        }
        for(double A:{X-.084,X+.084}){
            Rod({A,26.078,1.717},{A,26.091,1.717},.011,.008,Patina,10);
            Rod({A,26.078,1.46},{A,26.093,1.46},.011,.008,Bronze,10);
        }
    }
}
