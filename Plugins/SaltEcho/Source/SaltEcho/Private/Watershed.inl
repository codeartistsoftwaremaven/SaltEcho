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
        const double Peaks=std::max({Shoulder(-.305,313.,357.),Shoulder(.168,326.,440.),
                  Shoulder(.54,276.,375.),Shoulder(-.97,256.,479.),Shoulder(1.22,342.,360.)});
        const double Forks=std::abs(std::sin(34.*A+3.*U+1.27*std::cos(9.*A+4.*U)))+
               .48*std::abs(std::sin(86.*A-4.*U+std::sin(38.*A)))+.14*std::cos(225.*A-7.*U);
        const double Summit=Peaks+6.*std::sin(37.*A)+4.*std::cos(74.*A)+1.7*std::cos(237.*A);
        const double R=205.+282.*U-22.*Forks*std::sin(Pi*U)+8.*std::sin(7.*A);
        const double B=A+.068*(1.-U)*std::cos(9.*A+2.*U);
        const double H=Summit*std::pow(U,1.24)+(29.*Forks-21.)*std::sin(Pi*U)+
                  1.21*std::sin(19.54*I+15.98*J)+.78*std::cos(7.1*I+23.*J);
        // Preserve the original buried skirt and collision samples.
        // Above it, diagonally draining snow bowls divide a broken crest.
        const double Blend=SaltHarbor::Ease((U-.22)*3.1);
        const double Wind=A+.031*std::sin(13.*A+2.3*U)+.087*(1.-U);
        const double Valley=std::abs(std::sin(19.*Wind-4.*U+.81*std::sin(42.*A+7.*U)));
        const double Rib=std::abs(std::sin(53.*Wind+9.*U+.57*std::sin(23.*A)));
        const double Break=15.*std::sin(15.*A)+12.*std::cos(26.*A+.4)+6.*std::sin(52.*A);
        const double Z=(Summit+Break-19.)*std::pow(U,1.13)+
            (21.*Valley+6.*Rib-12.)*std::sin(Pi*U)+1.7*std::cos(91.*A+43.*U);
        const double Dist=R+Blend*(205.+282.*U+19.*std::cos(11.*A)-14.*Valley-R);
        const double Azimuth=B+Blend*(A-B);
        return V{Dist*std::cos(Azimuth),Dist*std::sin(Azimuth),H+Blend*(Z-H)-11.};
    };
    auto Shelf=[&](V A,V B,V C){
        V Nrm=Normal(Cross(B-A,C-A));
        double H=A.Z+13.*std::sin(A.Y*.078)+8.*std::sin(A.X*.22);
        double Bank=H+Nrm.Z*49.+Nrm.Y*11.+14.*std::sin(A.Y*.034-A.Z*.066)
            +6.*std::sin(A.Y*.256+A.Z*.14);
        bool Ice=Bank>259. || (Bank>222. && Nrm.Z>.55);
        Tri(A,B,C,Ice?Snow:Granite,(Ice?.76:.64)+.24*Nrm.Y+.18*Nrm.Z);
    };
    for(int I=0;I<Count;++I)for(int J=0;J<Steps;++J){
        V A=Ridge(I,J),B=Ridge(I+1,J),C=Ridge(I+1,J+1),D=Ridge(I,J+1);
        Shelf(A,D,C); Shelf(A,C,B);
    }
}
