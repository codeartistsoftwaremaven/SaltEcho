#include "HarborScene.h"
namespace SaltScene
{
void Mesh::BuildFerry()
{
    // Curved keel, flared gunwales and raised stems. Bow toward +X.
    auto HullPoint=[](int I,int S,int J)
    {
        double U=I/24., W=std::sin(Pi*U), Lip=std::pow(1-W,2);
        double Beam=(.10+.82*std::sqrt(SaltHarbor::Unit(W)))*S;
        return V{(U-.5)*(4.52+.66*J/3.),Beam*J/3.,-.42+.33*J+Lip*(.73+.21*U)};
    };
    for (int I=0;I<24;++I) for (int S : {-1,1})
    {
        for (int J=0;J<3;++J)
        {
            V A=HullPoint(I,S,J), B=HullPoint(I+1,S,J), C=HullPoint(I+1,S,J+1), D=HullPoint(I,S,J+1);
            if (S==1) Quad(A,D,C,B,Hull); else Quad(A,B,C,D,Hull);
            if (J!=1) Rod(D,C,J==2?.048:.019,J==2?.048:.019,Light,6,false);
            if (I%4==0) Rod(A,D,.023,.023,Silk,5);
        }
        if (S==1) Quad(HullPoint(I,-1,3),HullPoint(I+1,-1,3),HullPoint(I+1,1,3),HullPoint(I,1,3),Hull);
    }
    Rod({.1,0,.39},{.1,0,3.67},.083,.036,Light);
    auto CanvasPoint=[](int I,int J)
    {
        double U=I/8., T=J/10.;
        return V{.1-1.75*U+.38*T,.39*std::sin(Pi*U)*std::sin(T*Pi),1.04+2.41*T-U*.35};
    };
    for (int J=0;J<10;++J) for (int I=0;I<8;++I)
    {
        Quad(CanvasPoint(I,J),CanvasPoint(I+1,J),CanvasPoint(I+1,J+1),CanvasPoint(I,J+1),Silk);
        if (J%2==0 || J==9) Rod(CanvasPoint(I,J),CanvasPoint(I+1,J),.021,.021,Light,5);
    }
    for (double X:{-1.77,1.82}) Rod({X,0,.66},{.1,0,3.64},.013,.013,Light,5);
}
void Mesh::BuildLake()
{
    auto Wave=[](double X,double Y)
    {
        return V{X,Y,.048*std::sin(X*.84+Y*1.43)+.033*std::cos(X*1.88-Y*.76)};
    };
    for (int I=0;I<84;++I) for (int J=-35;J<43;++J)
    {
        double X=I+4;
        Quad(Wave(X,J),Wave(X+1,J),Wave(X+1,J+1),Wave(X,J+1),Lake,.72+.22*Random());
        if (Random()>.075) continue;
        V A=Wave(X,J), B=Wave(X+.6+Random(),J+.18), W{0,.019,0};
        Quad(A-W,B-W,B+W,A+W,Foam,.25+.6*Random());
    }
}
}
