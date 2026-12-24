// A slip register on the exposed bed. Its emblem is repeated beyond the
// second bell. All large props carry their own walking hulls.
{
    using namespace SaltHarbor;
    auto Mark=[&](double X,double Y,double Z,double R,int Tone)
    {
        Prow([&](double A,double B,double C,double D){
            Rod({X,Y+R*A,Z+R*B},{X,Y+R*C,Z+R*D},.042*R,.042*R,Tone,7);
        });
    };
    auto Jar=[&](double X,double Y,double Z,double R,int Tone,bool Broken)
    {
        auto At=[&](double T){return V{X,Y,Z+T*R};};
        Rod(At(0),At(.18),.26*R,.36*R,Tone,12);
        Rod(At(.18),At(.79),.36*R,.50*R,Tone,12,false);
        Rod(At(.79),At(.96),.50*R,.46*R,Tone,12,false);
        Rod(At(.57),At(.62),.474*R,.485*R,Basalt,12,false);
        Rod(At(.73),At(.774),.505*R,.512*R,Salt,12,false);
        if (Broken)
        {
            Rod(At(.91),At(.92),.45*R,.45*R,Ink,12);
            return;
        }
        Rod(At(.96),At(1.15),.46*R,.21*R,Tone,12,false);
        Rod(At(1.15),At(1.29),.19*R,.2*R,Tone,12,false);
        Rod(At(1.29),At(1.34),.245*R,.25*R,Tone,12,false);
        Rod(At(1.305),At(1.316),.199*R,.2*R,Basalt,12);
        for(int Side:{-1,1}){
            V D{0,Side*R,0};
            Rod(At(.89)+D*.421,At(1.18)+D*.5,.04*R,.044*R,Tone,6);
            Rod(At(1.18)+D*.5,At(1.215)+D*.17,.044*R,.043*R,Tone,6);
        }
    };
    // Painted low relief: two bearers with a load slung from their pole.
    auto Relief=[&](double X,double Y,double Z){
        Brick({X+.09,Y,Z},{.18,4.88,2.48},Basalt,false,.75);
        auto Line=[&](double A,double B,double C,double D,double W,int Tone){
            Rod({X-.023,Y+A,Z+B},{X-.023,Y+C,Z+D},W,W,Tone,6);
        };
        for(double L:{-1.14,-.93,.94,1.14})
            Line(-2.4,L,2.4,L,.024,Bronze);
        for(int J=0;J<18;++J){
            double A=-2.27+J*.262;
            Line(A,.976,A+.082,1.10,.012,J%3?Patina:Bronze);
            Line(A+.082,1.10,A+.183,.976,.015,Bronze);
            if(J%4!=1)Line(A,-1.09,A+.16,-1.,.017,Patina);
        }
        for(double U:{-1.96,-.63}){
            Rod({X-.02,Y+U,Z+.432},{X-.112,Y+U,Z+.432},.135,.119,Bronze,12);
            Line(U-.156,.53,U+.146,.53,.035,Salt);
            Line(U-.15,.52,U-.245,.32,.034,Patina);
            Line(U,.27,U-.046,-.16,.112,Sandstone);
            Line(U,.186,U+.24,.054,.047,Bronze);
            Line(U+.24,.054,U+.298,.292,.043,Bronze);
            for(int S:{-1,1}){
                Line(U-.06,-.16,U+.205*S,-.46,.061,Bronze);
                Line(U+.205*S,-.46,U+.293*S,-.707,.048,Bronze);
                Line(U+.293*S,-.714,U+.293*S+.14,-.714,.039,Salt);
            }
        }
        Line(-2.27,.274,-.134,.274,.038,Salt);
        for(double A:{-1.57,-1.13}) Line(A,.264,A,-.28,.016,Patina);
        Line(-1.58,-.28,-1.12,-.28,.09,Bronze);
        Line(-1.52,-.41,-1.18,-.41,.071,Sandstone);
        Mark(X-.053,1.11+Y,Z,.983,Bronze);
        for(int J=0;J<3;++J) Line(.46+.49*J,-.7,.76+.49*J,-.68,.029,Patina);
    };
    auto Store=[&](double X,double Y)
    {
        Brick({X+.41,Y,1.67},{.94,5.46,3.34},Shale,true);
        Brick({X+.19,Y,.36},{1.41,5.83,.72},Sandstone,true,.69);
        Brick({X+.22,Y,3.37},{1.32,5.71,.21},Sandstone,true);
        Relief(X-.16,Y,1.99);
        // Four bronze inserts survive. The last recess was left empty.
        for(int J=0;J<5;++J){
            double U=Y+.21+.43*J;
            Brick({X-.516,U,.395},{.043,.284,.367},Ink);
            if(J<4) Brick({X-.549,U,.395},{.044,.185,.303},Bronze);
        }
        for(int S:{-1,1}){
            Brick({X-.075,Y+S*2.62,1.94},{.42,.36,2.52},Patina,true,.69);
            for(int J=0;J<7;++J){
                double Z=1.06+J*.29;
                int T=J%3?Bronze:Salt;
                Brick({X-.299,Y+S*2.62,Z},{.045,.16,.032},T);
                Brick({X-.299,Y+S*(J%2?2.69:2.57),Z+.054},{.045,.034,.124},T);
            }
        }
        // The cluster is bounded by a waist-high stone rack and a flaking rim.
        Brick({X-1.07,Y-1.96,.126},{1.14,2.31,.252},Shale,true);
        Blocks.push_back({{X-1.03,Y-1.96,.659},{.84,2.09,.858}});
        for(int J=0;J<3;++J) Jar(X-1.02,Y-2.67+.709*J,.253,.65-J*.04,J==0?Patina:Sandstone,J==1);
        for (double Z:{.448,.538})
            Rod({X-1.46,Y-3.06,Z},{X-1.46,Y-.86,Z},.049,.049,Rope,7);
        for(int J=0;J<4;++J)
            Rod({X-1.46,Y-3.06+.73*J,.17},{X-1.46,Y-3.06+.73*J,.63},.039,.038,Bronze,6);
        // Three turns of abandoned mooring line, trailing off into the sand.
        V End{};
        for(int J=0;J<=82;++J){
            double A=J*.25,R=.27+.0042*J;
            V Q{X-1.84+R*std::cos(A),Y+1.45+.8*R*std::sin(A),.038+.009*std::cos(3*A)};
            if(J) Rod(End,Q,.038,.038,Rope,5,false);
            End=Q;
        }
        Rod(End,{X-.56,Y+2.46,.036},.038,.026,Rope,6);
    };
    Store(16.78,-3.77);
    // At the bend, a split gauge preserves only the old crest and the
    // staff. Its counterpart has toppled, with its scale facing the sky.
    {
        const double X=52.78,Y=24.43;
        Brick({X,Y,.32},{1.78,3.32,.64},Shale,true);
        Brick({X,Y,1.78},{.93,2.7,2.54},Basalt,true);
        Brick({X,Y-.91,3.46},{.84,.83,.98},Shale,true);
        Brick({X,Y+.12,3.17},{.92,1.22,.31},Sandstone,true);
        Mark(X-.48,Y,1.82,1.09,Patina);
        for(int J=0;J<12;++J){
            double Z=.79+.235*J;
            Brick({X-.49,Y-1.18,Z},{.07,J%3?.13:.32,.055},J%3?Bronze:Salt);
        }
        Brick({X-.67,Y+2.94,.29},{1.17,2.41,.58},Sandstone,true,.74);
        for(int J=0;J<9;++J)
            Brick({X-.68,Y+2.08+.212*J,.59},{J%3?.31:.66,.056,.046},J%3?Patina:Bronze);
        for(int J=0;J<6;++J)
            Brick({X-.1,Y+1.16-J*.422,.625},{.88,.133,.17},Salt);
    }

    // Two receiving stations in the dock. Leave a clear view between them.
    for(int S:{-1,1})
    {
        double Y=31+S*RegisterY;
        Brick({RegisterX+.64,Y,3.25},{1.13,3.85,6.5},Shale,true);
        Brick({RegisterX+.04,Y,RegisterZ},{.14,3.38,2.83},Basalt,true);
        Brick({RegisterX+.61,Y,.52},{1.96,4.28,1.04},Granite,true);
        Brick({RegisterX+.39,Y,6.4},{1.85,4.26,.32},Patina,true);
        for(double Z:{2.11,2.22,5.25,5.38})
            Brick({RegisterX,Y,Z},{.21,3.8,.078},Bronze);
        Mark(RegisterX-.017,Y,RegisterZ,1.42,Patina);
        for(int J=0;J<5;++J){
            double U=Y+SlotY(J);
            Brick({RegisterX,U,1.49},{.174,.30,.49},Ink);
            if(J<4) Brick({RegisterX-.09,U,1.49},{.045,.20,.38},Bronze);
            for(int K:{-1,1})
                Brick({RegisterX-.08,U+.165*K,1.49},{.05,.027,.53},Patina);
        }
    }
}
