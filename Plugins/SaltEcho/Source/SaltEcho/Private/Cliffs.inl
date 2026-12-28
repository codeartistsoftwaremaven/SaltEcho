// Faceted columnar outcrops. Decorative skins stop above the walking capsule.
// Keep the low part of the walls flush with the original collision faces.
auto Outcrop=[&](double X,double Y,double RX,double RY,double H,int M)
{
    constexpr int Sides=8;
    const double Lean=Random()*.53-.265;
    const double Phase=Random()*.51;
    double Radii[Sides];
    for (double& R:Radii) R=.85+.15*Random();
    V Last[Sides]={};
    for (int Slice=0;Slice<=14;++Slice)
    {
        double T=Slice/14.;
        if (Slice%3==2) T-=.043;
        double W=Slice%3==1?.91:1.;
        if (Slice==0) W=.14;
        if (Slice==14) W=.67;
        V Next[Sides];
        for (int J=0;J<Sides;++J)
        {
            double A=Phase+J*2*Pi/Sides+.091*std::sin(9*T+X+J*.66);
            double Rift=std::sin(4*A+X*.21+Y*.32+.9*T);
            double Scar=std::cos(15*T+Y*.34+1.8*std::sin(A));
            double Cut=.088*Rift+.088*Scar-.18*std::pow(.5+.5*Rift,6.);
            double Crown=std::pow(T,5.)*(.56+.44*std::sin(3*A+X));
            double L=Radii[J]*W*(.92+.08*Random())*(1.+Cut*SaltHarbor::Ease(4*T));
            Next[J]={X+RX*(L*std::cos(A)+T*Lean),Y+RY*L*std::sin(A),
                ((Slice==0)?-.36:2.32+(H-2.32)*T)+(.2+T)*std::cos(A+Phase)*.68+T*(.325*Scar-.55*Rift)-Crown*H*.135};
        }
        // A rockfall tore out the crest behind the broken masonry. Reshape
        // the high outcrop only, preserving the stream of random rock samples.
        if(Port && !Sample && X==76. && Y>-34. && Y<-22.){
            const double Drop=SaltHarbor::Ease((6.-std::abs(Y+27.6))/3.8);
            for(auto& P:Next) P.Z-=Drop*.86*std::max(0.,P.Z-16.);
        }
        V Summit{X+RX*Lean,Y,H*(.91+.041*std::sin(Y))};
        if(Slice==14 && Port && !Sample && X==76. && Y>-34. && Y<-22.){
            // Every triangle in the fan must share the exact same summit.
            Summit={};
            for(auto P:Next) Summit=Summit+P*(1./Sides);
        }
        if (Slice>0)
        {
            double Shade=.67+.29*Random();
            for (int J=0;J<Sides;++J)
            {
                int K=(J+1)%Sides;
                Quad(Last[J],Last[K],Next[K],Next[J],Slice%3?M:Shale,Shade);
                if (Slice==14) Tri(Next[J],Next[K],Summit,M);
            }
        }
        for (int J=0;J<Sides;++J) Last[J]=Next[J];
    }
};
for (int I=0;I<11;++I)
{
    double Y=15.8+I*1.54;
    // Evaluate each draw separately. GCC and Clang may order arguments differently.
    const double RadiusDraw=Random();
    const double HeightDraw=Random();
    Outcrop(55.38,Y,1.3+RadiusDraw*.62,1.56,29.7-I*.57+HeightDraw*3.5,I%3?Sandstone:Shale);
}
for (int I=0;I<32;++I)
{
    double X=-7+I*2.65;
    Outcrop(X,-38.3,3.25,3.6,12+5*std::sin(I*.35)+Random()*5,Shale);
    Outcrop(X,X<14?39.0:45.3,3.5,2.58,23+6*std::cos(I*.41)+Random()*9,I%5?Sandstone:Shale);
}
for (int I=0;I<16;++I)
{
    double Y=-42.5+I*2.42;
    Outcrop(76,Y,5.6,3.1,29+std::abs(Y)*.36+Random()*8,Shale);
}
for (int I=0;I<28;++I)
{
    double Y=-44+I*3.2;
    Outcrop(-51.7,Y,3.6,3.2,12+Random()*9,Shale);
}
