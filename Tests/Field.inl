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
    std::printf("PASS: %zu field kit triangles, 9 pivots, two signal panels.\n",Faces);
}
