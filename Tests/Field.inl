void KitAndMarks()
{
    using namespace SaltKit;
    const Gear Kit;
    size_t Faces=0;
    for (int J=0;J<9;++J)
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
    std::printf("PASS: %zu field kit triangles, 9 pivots, two signal panels.\n",Faces);
}
