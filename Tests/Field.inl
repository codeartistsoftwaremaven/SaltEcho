void KitAndMarks()
{
    using namespace SaltKit;
    const Gear Kit;
    size_t Faces=0;
    for (int J=0;J<SaltKit::JointCount;++J)
    {
        Check(Parent[J]<J && !Kit.Pieces[J].Faces.empty(),"broken rig");
        Check(Kit.Pieces[J].Blocks.empty(),"clothing must not block the pawn");
        for (const auto& F:Kit.Pieces[J].Faces)
        {
            Check(F.Tone>=Ochre && F.Tone<DyeEnd,"missing field kit dye");
            for (V P:{F.A,F.B,F.C}){
                V Rest=P+Pivot[J];
                Check(Rest.Z>-.01 && Rest.Z<1.95 && std::abs(Rest.X)<.42 &&
                    std::abs(Rest.Y)<.38,"field kit out of bounds");
            }
            ++Faces;
        }
    }
    for(double W:{.12,.5,1.}) for(int I=0;I<360;++I)
    {
        const double T=I*Pi/180.;
        for(int J:{1,5})
        {
            const double A=Angle(J,T,W)*Pi/180.,B=A+Angle(J+1,T,W)*Pi/180.;
            const double C=B+Angle(J==1?9:10,T,W)*Pi/180.;
            const double Z=.906+Sway(T,W).Z-.40*std::cos(A)-.381*std::cos(B);
            Check(Z-.125*std::cos(C)+.20*std::sin(C)>-.0001,"toe through salt");
            if((J==1?1:-1)*std::cos(T)<0.)
                Check(std::abs(Z-.125)<1e-6 && std::abs(C)<1e-6,"boot not planted");
        }
    }
    int Matched=0;
    for(int Rate:{15,24,30,60,120,144})for(int I=0;I<120;++I){
        const double Old=I*Pi/60.,Distance=3.94/Rate;
        double Next=MatchStep(Old,Distance,.25,.61,1.);
        const double Default=Old+Distance*2.*Pi/Cycle(1.,.61);
        const double Error=std::abs(std::remainder(Next-Default,2.*Pi));
        Check(std::isfinite(Next) && Error<=.181,"gait phase jump");
        Check(std::abs(MatchStep(Old,Distance,.61,.61,1.)-std::fmod(Default,2.*Pi))<1.e-8,"steady phase");
        Matched+=Error>.0001;
    }
    Check(Matched>0,"transition search never selects another pose");
    auto CountMarks=[](double T,int Left,int Right){
        int A=0,B=0;
        AnswerMarks(T,[&](double X,double Y,double Z,double U,double W){
            Check(X>101 && X<103 && std::abs(Y-31)<9.3 && std::abs(U-31)<9.3 &&
                Z>2 && Z<5.2 && W>2 && W<5.2,"signal off panel");
            if(Y<31)++A;else ++B;
        });
        Check(A==Left && B==Right,"incorrect signal order");
    };
    CountMarks(-1,0,0);
    CountMarks(ReplyOne,0,0);
    CountMarks(ReplyTwo,11,0);
    CountMarks(ReplyTwo+.7,11,11);
    CountMarks(EndTitle,11,11);
    for(double Time:{ReplyTwo,FifthOn+.2,DockAt,Beyond,ChartEnd})
    {
        int Fifth=0,Known=0,New=0;
        RegisterAndChart(Time,[&](double X,double Y,double Z,double U,double W,double H,double Width){
            if(X>102.) {
                Check(Y>39.8 && Y<40.2 && Z>=1.29 && H<=1.7,"not the fifth socket");
                ++Fifth;
            } else {
                Check(Distance({U,W},{98.9,31})<2.84,"route left chart");
                if(Width>.06) ++New;
                else if(Width>.04) ++Known;
            }
        });
        Check(Fifth==(Time>FifthOn?3:0),"fifth register timing");
        Check(Known==(Time>=DockAt?Count-1:0),"old channel timing");
        Check(New==(Time>=ChartEnd?2:0),"premature crossing");
    }
    for(int Rate:{15,24,30,60,120,144})
    {
        ChartLook Shot;
        const double Dt=1./Rate;
        for(int I=0;I<Rate*8;++I)
        {
            Shot.Step(I*Dt,Dt,false,false,true);
            if(I*Dt<LiftAt) Check(Shot.Blend==0.,"early camera");
        }
        Check(Shot.Blend==1.,"chart never framed");
        Shot.Step(8.,Dt,true,false,true);
        Shot.Step(9.,Dt,false,false,true);
        Check(Shot.Blend==0.,"player lost control");
        for(int I=0;I<Rate*3;++I) Shot.Step(10.+I*Dt,Dt,false,true,true);
        Check(Shot.Blend==1.,"F must open once");
        Shot.Step(14.,Dt,false,false,false);
        Check(Shot.Blend==0.,"remote camera");
        Shot.Step(-1.,Dt,false,false,true);
        Shot.Step(1.,Dt,true,false,true);
        Shot.Step(6.,Dt,false,false,true);
        Check(!Shot.Blend,"walk during reply didn't veto");
    }
    std::printf("PASS: %zu field kit triangles, %d pivots, two signal panels.\n",Faces,JointCount);
}
