// Local wharf frame: -X opens over the water. All overhangs bear on
// existing pier axes. Leave the two counting rooms and sight lines clear.
inline void Trades(Mesh& M,int Bay,double Mid,double Pitch,double Bed,double Roof)
{
    const auto Previous=M.Seed;
    M.Seed=4500+Bay;
    auto Beam=[&](V P,V Size,double Tone=.75){M.Brick(P,Size,Timber,false,Tone);};
    // Loft over the ledgers. Wind screens have gone on the lake-facing
    // side. The lower slats and the western sun hood still hang from ties.
    if(Bay==0 || Bay==1){
        const double Eave=Roof+(Bay==0?2.21:1.69);
        for(double Side:{-.5,0.,.5}){
            if(Side==-.5 && Bay==1){
                Beam({-1.9,Mid-Pitch*.5,Eave-.13},{3.76,.207,.24});
                continue;
            }
            const double Y=Mid+Pitch*Side;
            Beam({-2.12,Y,(Eave+Roof)*.5},{.25,.23,Eave-Roof});
            M.Rod({-2.17,Y,Roof+.43},{-3.32,Y,Eave-.14},.118,.094,Timber,7);
            Beam({-1.9,Y,Eave-.13},{3.76,.207,.24});
        }
        for(int i=0;i<10;i++){
            if(Bay==1 && (i==6 || i==7))continue;
            const double Len=3.42+.19*std::cos(7.*i)+.24*M.Random();
            Beam({-.12-Len*.5,Mid+Pitch*((i+.5)/10.-.5),Eave+.02},{Len,.537,.14},.57+.32*M.Random());
        }
        Beam({-3.48,Mid,Eave-.13},{.131,Pitch,.18});
        Beam({-2.21,Mid,Eave-.25},{.26,Pitch,.31});
        M.Brick({-3.53,Mid,Eave-.021},{.071,Pitch,.128},Patina,false,.61);
        if(Bay==0){
            for(int i=0;i<9;i++)Beam({-1.48,Mid-1.22+i*.279,Roof+1.21},{.12,.17,1.59},.54);
        }
    }
    // A shuttered scale house in the third arch. One broken leaf exposes
    // the masonry behind. Bronze suspension, unequal pans, stone weight.
    if(Bay==2){
        for(int k=-6;k<=6;k++){
            if(k==-5 || k==-4)continue;
            double H=k==-3?1.97:3.87+.05*M.Random();
            Beam({-1.14,Mid+k*.289,Bed+H*.5},{.131,.276,H},.45+.24*M.Random());
        }
        for(double S:{-1.,1.}){
            const double Y=Mid+S*1.94;
            Beam({-1.93,Y,Bed+2.11},{.36,.21,4.22});
            Beam({-2.38,Y,Bed+4.17},{2.67,.23,.25});
            M.Rod({-2.09,Y,Bed+3.05},{-3.37,Y,Bed+4.1},.121,.093,Timber,7);
            M.Brick({-3.55,Y,Bed+4.17},{.21,.256,.28},Patina);
        }
        for(int J=0;J<8;J++) Beam({-1.21-.295*J,Mid,Bed+4.36},{.279,4.43,.16});
        Beam({-2.34,Mid,Bed+4.05},{.27,4.23,.25});
        M.Rod({-2.33,Mid,Bed+4.08},{-2.33,Mid,Bed+2.65},.031,.047,Patina,8);
        M.Rod({-2.33,Mid-1.29,Bed+2.52},{-2.33,Mid+1.29,Bed+2.78},.062,.062,Bronze,8);
        for(double S:{-1.,1.}){
            const V Top{-2.33,Mid+S*1.13,Bed+2.65+S*.114},Pan=Top-V{0,0,1.13};
            for(int k=0;k<3;k++){
                double A=k*2.*Pi/3.;
                M.Rod(Top,Pan+V{.34*std::cos(A),.34*std::sin(A),0},.015,.011,Rope,6);
            }
            M.Rod(Pan-V{0,0,.117},Pan,.18,.36,Patina,16);
            if(S<0)M.Rod(Pan,Pan+V{0,0,.217},.164,.12,Basalt,8);
        }
    }
    // Lower the parapet where the next pier has lost its springer.
    if(Bay==5 || Bay==7){
        for(int i=0;i<(Bay==5?2:4);i++)
            WornBlock(M,{-1.34,Mid+Pitch*(.375-i*.25),Roof+.87},{1.62,Pitch*.244,1.03+.12*i},.59+.15*M.Random());
    }
    M.Seed=Previous;
}

// Return of the starboard spillway beside the main gate. The masonry is
// recessed into the existing hull. Projecting drip stones are above reach.
inline void DockReturn(Mesh& M)
{
    const auto Saved=M.Seed;
    M.Seed=93847;
    for(int row=0;row<17;row++){
        const double Z=.51+row*.985;
        for(int J=0;J<6;J++){
            const double Left=55.+((row%2)?.71:0.)+1.81*J;
            const double Right=std::min(65.61,Left+1.81);
            if(Right-Left<.22)continue;
            if(row==7 && (J==1 || J==4))continue;
            const double Y=15.11+.043*M.Random();
            WornBlock(M,{(Left+Right)*.5,Y,Z},{Right-Left-.017,.437,.969},.55+.34*M.Random());
        }
        if(row%2)WornBlock(M,{55.35,15.092,Z},{.677,.399,.958},.69);
    }
    for(double X:{57.715,63.145}){
        const double C=X+.71;
        M.Brick({C,15.02,7.41},{1.8,.09,.93},Basalt);
        for(double S:{-1.,1.})
            WornBlock(M,{C+S*.688,14.955,7.41},{.41,.49,.97},.69);
        WornBlock(M,{C,14.905,6.99},{1.97,.821,.201},.73);
        for(int j=-2;j<=2;j++)
            M.Rod({C+j*.151,14.89,7.08},{C+j*.151,14.89,7.93},.038,.04,Patina,7);
        Weep(M,{C,14.823,6.88},1.71,.44);
    }
    for(int i=0;i<9;i++){
        const double X=55.62+1.17*i;
        WornBlock(M,{X,14.89,10.09},{1.15,.62,.52},.75);
        M.Brick({X,14.802,Tide},{1.17,.062,.113+.191*M.Random()},Salt,false,.84);
        for(int j=0;j<12;j++){
            double S=X-.57+.098*j,Len=.068+.48*std::pow(M.Random(),2.);
            M.Rod({S,14.77,Tide},{S+.04,14.82,Tide-Len},.048,.008,Salt,5);
        }
    }
    M.Seed=Saved;
}
