// The catchment behind the gate. Each buttress forks into shorter ribs
// downhill. Adjacent facets share vertices, including across the snow line.
{
    const int N=612,Rows=38;
    auto Ridge=[&](int I,int J){
        const double A=-1.36+2.72*I/N;
        const double U=double(J)/Rows;
        const double D=std::abs(A+.024);
        const double Peak=174.-std::min(89.,181.*D)+16.*std::cos(14.*A-.31)
            +6.*std::sin(A*38.)+4.*std::sin(A*96.)+2.7*std::cos(A*211.);
        const double Grooves=std::abs(std::sin(A*38.+U*3.+std::sin(13*A+U)))
                            +.49*std::abs(std::sin(106*A-U*5.2))+.28*std::cos(267*A+U*12.);
        const double R=173.+128.*U+14.*std::cos(A*13.+1.)-12.*Grooves*std::sin(Pi*U);
        const double B=A+.048*(1.-U)*std::cos(7.*A+3.*U);
        double H=Peak*std::pow(U,1.55)+(17.*Grooves-13.)*std::sin(Pi*U)+
                 1.57*std::sin(19.54*I+15.98*J)+.83*std::cos(7.1*I+23.*J);
        return V{R*std::cos(B),R*std::sin(B),H-8.};
    };
    auto Shelf=[&](V A,V B,V C){
        V Nrm=Normal(Cross(B-A,C-A));
        double H=A.Z+9.*std::sin(A.Y*.37)+5.*std::sin(A.X*.42);
        double Bank=H+Nrm.Z*53.+Nrm.Y*18.;
        bool Ice=Bank>133. || (Bank>104. && Nrm.Z>.65);
        double Lightness=(Ice?.62:.49)+.20*Nrm.Y+.12*Nrm.Z;
        Tri(A,B,C,Ice?Snow:Granite,Lightness);
    };
    for(int I=0;I<N;++I)for(int J=0;J<Rows;++J){
        V A=Ridge(I,J),B=Ridge(I+1,J),C=Ridge(I+1,J+1),D=Ridge(I,J+1);
        Shelf(A,D,C); Shelf(A,C,B);
    }
}
