// Above the spillways: load-bearing piers, inhabited retaining walls,
// flood observation stations and open inspection galleries. No accessible
// floor here. Keep the playable collision and the seeded quay unchanged.
inline void Catchment(Mesh& M){
    struct Waterway{ double X,Y; int Count; double Pitch,Deck; int Gap; };
    struct District{ double X,Y; int Count; double Pitch,Level; };
    struct Beacon{ double X,Y,Width,Roof; };
    #include "CityLayout.inl"
    const auto Save=M.Seed;
    M.Seed=41517;
    auto Box=[&](V P,V S,int K,double Shade=1.){M.Brick(P,S,K,false,Shade);};
    // Behind the power house a cut separates the silhouette of the tide dial
    // from the catchment. Recess windows behind projecting lintels.
    for(auto Row:precincts)for(int I=0;I<Row.Count;I++){
        double Y=Row.Y+I*Row.Pitch,W=Row.Pitch;
        double X=Row.X+M.Random()*6.;
        double H=Row.Level+6.*std::sin(Y*.123)+8.*M.Random()-(std::abs(Y)<17?12.:0);
        double Deck=H-5.4;
        Box({X+12.,Y,Deck*.5+5.},{24.,W+.05,Deck-10.},I%3?Shale:Coursed,.77);
        Box({X+4.,Y,H-2.86},{7.,W-.26,5.66},Basalt,.58);
        for(int J=0;J<4;J++)
            Box({X-.04,Y+W*(J/3.-.5),H-2.93},{1.52,.72,5.66},Sandstone);
        Box({X+3.,Y,Deck},{9.,W,.59},Sandstone);
        Box({X+4.,Y,H},{10.5,W+.38,1.06},Coursed);
        Box({X-.97,Y,H+.66},{.66,W+.57,.32},I%3?Patina:Sandstone);
        if(I%4!=0)Box({X+3.,Y-.31,H+1.24},{6.,W*.72,1.68},Shale);
    }
    for(auto A:spillways){
        const double R=A.Pitch*.5-1.22;
        for(int I=0;I<=A.Count;I++){
            double Y=A.Y+A.Pitch*I;
            double Spring=A.Deck-R-1.6;
            Box({A.X,Y,Spring*.5+6.},{5.,2.46,Spring-12.},Coursed);
            Box({A.X,Y,Spring-.27},{5.66,3.15,.84},Sandstone);
            if(I==A.Count)break;
            auto Point=[&](int K,double Radius){
                const double Angle=Pi*K/16.;
                return V{A.X-2.42,Y+A.Pitch*.5+Radius*std::cos(Angle),Spring+Radius*std::sin(Angle)};
            };
            const V Depth{4.84,0,0};
            for(int J=0;J<16;J++){
                if(I==A.Gap && J>1 && J<13)continue;
                V P=Point(J,R),Q=Point(J+1,R),L=Point(J,R+1.22),H=Point(J+1,R+1.22);
                M.Quad(P,Q,H,L,Sandstone,.96-.09*(J%3));
                M.Quad(P+Depth,L+Depth,H+Depth,Q+Depth,Sandstone);
                M.Quad(P,P+Depth,Q+Depth,Q,Shale);
                M.Quad(L,H,H+Depth,L+Depth,Coursed);
                if(J==0 || (I==A.Gap && J==13)) M.Quad(P,L,L+Depth,P+Depth,Coursed);
                if(J==15 || (I==A.Gap && J==1)) M.Quad(Q,Q+Depth,H+Depth,H,Coursed);
            }
            if(I==A.Gap)continue;
            Box({A.X,Y+A.Pitch*.5,A.Deck},{5.63,A.Pitch,.92},Sandstone);
            for(int S:{-1,1})Box({A.X+S*2.34,Y+A.Pitch*.5,A.Deck+.91},{.56,A.Pitch,.93},Patina);
        }
    }
    for(auto B:watch){
        double X=B.X,Y=B.Y,W=B.Width,H=B.Roof;
        Box({X,Y,(H+10.)*.5},{W,W,H-24.},Coursed);
        for(int S:{-1,1})for(int K:{-1,1}){
            double U=X+S*W*.436,Vy=Y+K*W*.436;
            Box({U,Vy,H*.5+9.},{W*.21,W*.21,H-18.},Sandstone);
            Box({U,Vy,H+.11},{W*.27,W*.27,1.4},Coursed);
            Box({U,Vy,H+1.77},{.82,.82,2.34},Patina);
        }
        for(double Z:{H-7.28,H}){
            Box({X,Y,Z},{W*1.17,W*1.17,1.28},Sandstone);
            Box({X,Y,Z+.8},{W*1.21,W*1.21,.41},Patina);
        }
        for(int K=-1;K<=1;K++)
            Box({X-W*.5,Y+K*W*.2,H-3.93},{1.08,.73,7.1},Sandstone);
        for(int K=0;K<3;K++)Box({X,Y,H+1.36+K*.83},{W*(.78-K*.17),W*(.78-K*.17),.922},Shale);
        M.Rod({X,Y,H+2.},{X,Y,H+5.47},.86,.47,Patina,8);
        M.Ring({X,Y,H+6.73},1.77,.228,false,Bronze);
    }
    M.Seed=Save;
}
