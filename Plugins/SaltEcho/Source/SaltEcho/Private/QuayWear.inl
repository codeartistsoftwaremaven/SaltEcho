// Split coursing on the west landing. Geometry is inset from the nominal
// envelope. The capsule still walks the original continuous stair/deck.
inline void WornBlock(Mesh& M,V O,V S,double Value=1.)
{
    const auto Save=M.Seed;
    M.Seed=unsigned((O.X+161.)*10907)+unsigned((O.Y+113.)*13793)+unsigned(O.Z*137831);
    const double Lip=std::min({.057,.22*S.X,.22*S.Y,.19*S.Z});
    const int Break=int(M.Random()*12);
    const double Scar=.9+1.7*M.Random();
    const double A=S.X*.5,B=S.Y*.5,C=S.Z*.5;
    V P[4][12];
    for(int j=0;j<12;j++){
        const int K=j/3;
        const double X=K==0 || K==3?-1.:1.,Y=K<2?-1.:1.;
        const double L=std::min(4.*Lip,.58*std::min(A,B))*(.42+.53*M.Random());
        const double Rim=std::min(.43*std::min(A,B),L*.38);
        // Sweep each corner monotonically. Random cap inset used to invert thin fans.
        const int Step=K%2?2-j%3:j%3;
        const double DX=Step==0?0.:(Step==1?Rim:L);
        const double DY=Step==2?0.:(Step==1?Rim:L);
        const double Nick=j==Break?Scar:.27*M.Random();
        for(int k=0;k<4;k++){
            const bool Cap=k==0 || k==3;
            const double Bevel=Cap?Lip*.66:0.;
            const double Z=Cap?C:C-Lip*(.64+.21*M.Random()+(k==2?Nick:0.));
            P[k][j]=O+V{X*(A-DX-Bevel),Y*(B-DY-Bevel),(k<2?-1.:1.)*Z};
        }
    }
    for(int j=0;j<12;j++){
        const int n=(j+1)%12;
        for(int k=0;k<3;k++)
            M.Quad(P[k][j],P[k][n],P[k+1][n],P[k+1][j],Sandstone,
                   Value*(k==1?1.:.76+.22*M.Random()));
        M.Tri(O+V{0,0,C},P[3][j],P[3][n],Sandstone,Value);
        M.Tri(O-V{0,0,C},P[0][n],P[0][j],Sandstone,.61*Value);
    }
    M.Seed=Save;
}

// A mineral fan below the slot. Branches follow gravity and stop at
// the next bed joint rather than continuing through empty space.
inline void Weep(Mesh& M,V P,double Length,double Width)
{
    for(int k=0;k<13;k++){
        const double T=(k-6.)/6.,L=Length*(1.-T*T*.84)*(.43+.57*M.Random());
        V Base=P+V{T*Width,0,0};
        for(int j=0;j<3;j++){
            const V Q=Base+V{.011*(M.Random()-.5),.001,-L/3};
            const double R=Width*(.175-.047*j);
            M.Quad(Base-V{R,0,0},Base+V{R,0,0},Q+V{R*.53,0,0},Q-V{R*.53,0,0},
                   Salt,.52+.31*M.Random());
            Base=Q;
        }
    }
}

// Lashed collars on surviving uprights, two linked sheaves and an
// unloaded hook. A snapped fall lies coiled on the salt table inside.
inline void CargoTackle(Mesh& M,V Post)
{
    for(double H:{.49,1.13,3.86,4.21}){
        for(int j=-1;j<=1;j++){
            const V P=Post+V{0,0,H+.054*j};
            const double R=.273-H*.016;
            M.Rod(P,P+V{0,0,.052},R,R,j?Patina:Bronze,14);
        }
    }
    for(double Off:{1.62,3.86}){
        V P=Post+V{0,Off,4.25};
        for(double X:{-.107,.107}){
            V A=P+V{X,0,0};
            M.Rod(A,A+V{0,0,-.44},.054,.075,Patina,8);
            M.Rod(A+V{-.021,0,-.38},A+V{.025,0,-.38},.216,.216,Bronze,14);
        }
        M.Rod(P+V{0,0,-.55},P+V{0,0,-.30},.061,.071,Rope,6);
    }
    M.Rod(Post+V{0,.49,.66},Post+V{0,1.45,3.93},.028,.028,Rope,8);
    M.Rod(Post+V{0,1.62,4.04},Post+V{0,3.86,4.04},.032,.032,Rope,8);
    const V P=Post+V{0,4.02,2.34};
    M.Rod(P,P+V{0,0,-.17},.069,.048,Patina,9);
    auto Hook=[&](int j){double T=j*.414;return P+V{0,.105*(1.-std::cos(T)),-.17-.114*std::sin(T)};};
    for(int j=0;j<10;j++)M.Rod(Hook(j),Hook(j+1),.047-j*.0036,.043-j*.0036,Bronze,8);
}
