// Tide gauges. Two intact moorings straddle the approach; eroded piers
// leading away across the salt record the former extent of the lake.
{
    auto Marker=[&](double X,double Y,double H,bool Whole){
        const auto MooringStart=Faces.size();
        double R=Whole?1.62:1.08;
        Brick({X,Y,H*.5},{R*1.65,2*R,H},Shale,true,.72);
        Brick({X,Y,.49},{R*2.14,R*2.52,.98},Basalt,true,.84);
        for(int S:{-1,1})
        {
            for(double Side:{-1.,1.})
                Rod({X+S*R*.77,Y+Side*R*.93,.8},{X+S*R*.77,Y+Side*R*.93,H+.23},.22,.145,Sandstone,7);
            for(int J=0;J<8;++J)
            {
                const double CutDepth=Random();
                const double CutShade=Random();
                Brick({X+S*(R*.795+.061*CutDepth),Y,H*(J+.5)/8},{.18,R*1.81,H*.124},Sandstone,false,.57+.38*CutShade);
            }
        }
        for(int J=0;J<8;++J) {
            double Dh=.21+Random()*.46;
            Brick({X,Y+R*(J-3.5)*.25,H+Dh*.5},{1.65*R,R*.245,Dh},Shale,false,.79);
        }
        if (Whole)
        {
            for(double Z:{7.84,8.04,8.18,H-.82,H-.46,H-.22})
                Brick({X,Y,Z},{R*1.91,R*2.23,Z<9?.145:.21},Z<9?Salt:Basalt,false,.88);
            for(int J=0;J<28;++J)
            {
                double Dh=.04+.84*Random();
                const double TraceOffset=Random();
                const double TraceWidth=Random();
                const double TraceShade=Random();
                Brick({X-R*.84,Y+R*(TraceOffset*2.-1.),7.86-Dh*.5},{.18,.035+TraceWidth*.14,Dh},Salt,false,.54+.45*TraceShade);
            }
            Brick({X-1.43,Y,9.88},{.41,1.45,1.29},Patina);
            Rod({X-1.34,Y,10.04},{X-2.08,Y,10.04},.34,.28,Bronze);
            Ring({X-1.94,Y,8.91},1.20,.178,true,Patina);
            for(double S:{-1.,1.}) for(double Z:{9.47,10.32})
                Rod({X-1.48,Y+S*.53,Z},{X-1.77,Y+S*.53,Z},.108,.086,Bronze,7);
        }
        if(Port && (!Sample || X==27.))Reface(MooringStart,Port);
        for(int J=0;J<27;++J)
        {
            double A=Random()*2*Pi,L=R*1.21+Random()*2.64;
            V P{X+L*std::cos(A),Y+L*std::sin(A),-.042};
            double Size=.066+.35*std::pow(Random(),2.);
            Rod(P,P+V{.11*Size,-.42*Size,Size*.88},Size,Size*.63,J%4?Shale:Salt,5);
        }
    };
    Marker(27,-14,12.48,true);
    Marker(37,18.8,13.18,true);
    Marker(21.4,-21,5.34,false);
    Marker(18.3,15,2.3,false);
    Marker(44,-20,6.56,false);
    Marker(11.,-8.3,1.16,false);
    Marker(31.,-10.4,3.24,false);

    // Long retreat lines and low banks of evaporite raised above the flats.
    for(int K=0;K<22;++K)
    {
        double X=2+Random()*55,Y=(K%2?-1.:1.)*(4.+Random()*25.);
        double A=Random()*Pi,Length=3.8+Random()*11;
        V Along{std::cos(A),std::sin(A),0},Across{-Along.Y,Along.X,0};
        for (int J=0;J<34;++J)
        {
            double T=J/34.;
            V P=V{X,Y,-.039}+Along*(Length*T)+Across*(.43*std::sin(7*T)+.61*Random());
            double R=(.08+.31*Random())*std::sin(Pi*T);
            if (R<.05 || std::abs(P.Y)<2.9) continue;
            Rod(P,P+Across*(R*.6)+V{0,0,R*(.35+Random()*.45)},R,.68*R,J%7?Salt:Granite,5);
        }
    }
}
