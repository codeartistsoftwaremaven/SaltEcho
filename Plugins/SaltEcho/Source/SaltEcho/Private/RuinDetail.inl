// An arch of deep-cut voussoirs. Its feet and the flanking piers carry the
// salt line. The entrance past the screen remains hidden from the bell.
{
    const auto ArchStart=Faces.size();
    const auto& Arch=SaltMasonry::Layout[sizeof(SaltMasonry::Layout)/sizeof(SaltMasonry::Span)-2];
    const auto& Pier=SaltMasonry::Layout[sizeof(SaltMasonry::Layout)/sizeof(SaltMasonry::Span)-1];
    auto Arc=[&](double X,double T,double R) {
        return V{X,R*std::cos(T),Arch.Y+R*std::sin(T)*(1.-.17*std::abs(std::cos(T)))};
    };
    for(int Row=0;Row<int(Arch.W);++Row)
    {
        const int N=32+Row*4;
        double InnerR=Arch.H+Row*.91;
        double OuterR=InnerR+.895;
        double X=Arch.X-Row*.286;
        for(int I=0;I<N;++I)
        {
            double L=Pi*(I+.009)/N,H=Pi*(I+.991)/N;
            double Front=X-.145*Random();
            V A=Arc(Front,L,InnerR),B=Arc(Front,L,OuterR),C=Arc(Front,H,OuterR),D1=Arc(Front,H,InnerR);
            V E=Arc(67.22,L,InnerR),F=Arc(67.22,H,InnerR),U=Arc(67.22,L,OuterR),W=Arc(67.22,H,OuterR);
            int Tone=Row==0?Basalt:(Row==2?Shale:Sandstone);
            double S=.59+.39*Random();
            // The upper right haunch has shed three courses. The central
            // arch still carries the load, with its keystone exposed.
            if((Row>=2 && I>=6 && I<6+2*Row) || (Row==3 && I>=29 && I<=31)) continue;
            Quad(A,D1,C,B,Tone,S); Quad(A,E,F,D1,Tone,S*.72);
            Quad(B,C,W,U,Tone,S); Quad(A,B,U,E,Tone,S*.84); Quad(D1,F,W,C,Tone,S*.84);
            if (Row==1 && I%2==0)
                Rod(Arc(Front-.034,L,InnerR+.21),Arc(Front-.034,H,InnerR+.21),.065,.065,Patina,6);
        }
        for (int J=0;J<9;++J) for (int Side:{-1,1})
        {
            double Z=(J+.5)*1.6;
            double Depth=67.31-X+.12*Random();
            Brick({67.31-Depth*.5,Side*(InnerR+.45),Z},{Depth,.89,1.584},Row==0?Basalt:(Row==2?Shale:Sandstone),J<2,.62+.35*Random());
        }
    }
    if(Port)Reface(ArchStart,Port,true);
    const auto FluteStart=Faces.size();
    // Vertical flutes and a chipped cornice break up the huge plane.
    for(int Side:{-1,1}) for(int P=0;P<int(Pier.W);++P)
    {
        double Y=Side*(Pier.Y+P*Pier.H);
        const double Crowns[2][3]={{37.1,28.1,30.8},{32.3,34.2,26.9}};
        double H=Crowns[Side>0][P];
        const double Cap=H-1.68;
        Brick({Pier.X,Y,Cap*.5},{2.46,2.8,Cap},Shale,true,.85);
        // The moulding projects up to 37 cm beyond the flat stone. Step its
        // walking hull in three strips so the capsule slides around the return.
        for(int Flute=-1;Flute<=1;++Flute)
        {
            const double FaceX=63.72+.12*std::abs(Flute);
            const double Width=Flute==0?.66:.96;
            Blocks.push_back({{(FaceX+64.2)*.5,Y+.81*Flute,2.25},{64.2-FaceX,Width,4.5}});
        }
        for(int I=-2;I<=2;++I)
        {
            double X=64.05+.12*std::abs(I);
            double Height=H-Random()*.91-((Side<0 && P==1)||(Side>0 && P==2)?(I+2)*1.45:0.);
            Rod({X,Y+.48*I,1},{X,Y+.48*I,Height},.33,.24,Sandstone,8);
            for(double Z:{7.88,8.20,17.2,25.4})
                if(Z<Height) Rod({X,Y+.48*I,Z},{X,Y+.48*I,Z+.13},.34,.34,Z<9?Salt:Basalt,8);
        }
        if((Side>0 && P==1) || (Side<0 && P!=1)) for(int J=0;J<4;++J)
            Brick({65.18,Y,H-2.4+.46*J},{3+J*.24,3.8+.13*J,.44},J==1?Basalt:Shale,false,.75+.2*Random());
        for(int J=-3;J<4;++J)
        {
            double Z=.36+1.6*Random();
            double Bright=.56+.33*Random();
            if(P==1 && Side<0 && J>0) continue;
            Slab({65.1,Y+J*.55,H-1.86},{2.95,.62,Z+1.26},.014*J,.17,.12,Sandstone,Bright);
        }
    }
    if(Port && !Sample)Reface(FluteStart,Port,true);
    // Rust runs from the mooring plates and crystalline deposits follow the tide.
    for(double Y:{-26.,-14.,14.})
    {
        const auto PlateStart=Faces.size();
        double X=Y==-26.?64.87:63.53;
        Brick({X,Y,10.84},{1.03,3.5,6.6},Shale,false,.87);
        Brick({X-.52,Y,11.74},{.3,1.55,2.43},Patina,false,.77);
        for(int I=0;I<18;++I)
        {
            double H=.2+2.6*Random();
            const double OxideOffset=Random();
            const double OxideWidth=Random();
            const double OxideShade=Random();
            Brick({X-.531,Y+OxideOffset*1.55-.775,10.63-H*.5},{.057,.03+.08*OxideWidth,H},Patina,false,.32+.48*OxideShade);
        }
        Brick({X-.46,Y,8.07},{.54,3.55,.32},Salt,false,.88);
        for(double S:{-1.,1.})
            for(int I=0;I<5;++I) {
                double H=1.12*Random();
                const double SaltWidth=Random();
                const double SaltShade=Random();
                Brick({X-.61,Y+S*(.7+.22*I),7.94-H*.5},{.25,.12+.07*SaltWidth,H},Salt,false,.81+.17*SaltShade);
            }
        if(Port && (!Sample || Y==-14.))Reface(PlateStart,Port);
    }
}
