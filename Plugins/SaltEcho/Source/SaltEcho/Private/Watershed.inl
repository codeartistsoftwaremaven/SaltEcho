// Eroded radial height field. The two spurs framing the tide gauge are
// separate massifs, with glacial saddles and windward snow, not spike meshes.
{
    constexpr int Count=760,Steps=39;
    auto Ridge=[](int I,int J){
        const double A=-1.62+3.24*I/Count,U=double(J)/Steps;
        auto Shoulder=[&](double Axis,double Rise,double Grade){
            double D=A-Axis;
            return Rise-std::abs(D)*(D<0?Grade*.69:Grade);
        };
        const double Peaks=std::max({Shoulder(-.335,323.,454.),Shoulder(.137,348.,610.),
                  Shoulder(.54,276.,375.),Shoulder(-.97,256.,479.),Shoulder(1.22,342.,360.)});
        const double Forks=std::abs(std::sin(34.*A+3.*U+1.27*std::cos(9.*A+4.*U)))+
               .48*std::abs(std::sin(86.*A-4.*U+std::sin(38.*A)))+.14*std::cos(225.*A-7.*U);
        const double Summit=Peaks+6.*std::sin(37.*A)+4.*std::cos(74.*A)+1.7*std::cos(237.*A);
        const double R=205.+282.*U-22.*Forks*std::sin(Pi*U)+8.*std::sin(7.*A);
        const double B=A+.068*(1.-U)*std::cos(9.*A+2.*U);
        const double H=Summit*std::pow(U,1.24)+(29.*Forks-21.)*std::sin(Pi*U)+
                  1.21*std::sin(19.54*I+15.98*J)+.78*std::cos(7.1*I+23.*J);
        return V{R*std::cos(B),R*std::sin(B),H-11.};
    };
    auto Shelf=[&](V A,V B,V C){
        V Nrm=Normal(Cross(B-A,C-A));
        double H=A.Z+13.*std::sin(A.Y*.078)+8.*std::sin(A.X*.22);
        double Bank=H+Nrm.Z*86.+Nrm.Y*26.;
        bool Ice=Bank>278. || (Bank>198. && Nrm.Z>.64);
        Tri(A,B,C,Ice?Snow:Granite,(Ice?.67:.56)+.2*Nrm.Y+.14*Nrm.Z);
    };
    for(int I=0;I<Count;++I)for(int J=0;J<Steps;++J){
        V A=Ridge(I,J),B=Ridge(I+1,J),C=Ridge(I+1,J+1),D=Ridge(I,J+1);
        Shelf(A,D,C); Shelf(A,C,B);
    }
}
