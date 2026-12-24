void CameraTest(const Mesh& Site)
{
    Proof::Tree Guard;
    for (const Face& F:Site.Faces)
        if (CameraFace(F)) Guard.Site.Faces.push_back(F);
    // Quantize to millimetres, offset the boundary away from regular stone courses.
    uint32_t Signature=2166136261u;
    for (const Face& F:Guard.Site.Faces)
        for (V P:{F.A,F.B,F.C})
            for (double Axis:{P.X,P.Y,P.Z})
                Signature=(Signature^uint32_t(int(std::floor(Axis*1000.+.347))))*16777619u;
    std::printf("Camera geometry %08x\n",unsigned(Signature));
    Guard.Build(0,int(Guard.Site.Faces.size()));
    auto Blocks=[&](V A,V B)
    {
        double T=1.;
        return Guard.Hit(Proof::Ray(A,B-A),T)>=0;
    };
    for(Point Bell : {Outer,Inner})
    {
        V Pivot{Bell.X+3.,Bell.Y,1.64};
        Check(Blocks(Pivot,Pivot+V{-3.804,.76,1.466}),"camera entered bell");
        Check(!Blocks(Pivot,Pivot+V{-4.,0,.23}),"rope blocked camera");
    }
    int CliffHits=0;
    for(int Y=17;Y<=31;Y++)
        if(Blocks({52.,double(Y),3.02},{54.99,double(Y),3.02})) ++CliffHits;
    Check(CliffHits>=9,"decorative cliffs missing from camera shell");
    for(double Rate : {15.,24.,30.,60.,120.,144.})
    {
        FerryLook Look;
        for(int I=0;I<8.2*Rate;I++){
            const double T=I/Rate;
            Check(Look.Track(T,1./Rate,I%2?-1:1,0,false),"small jitter cut ferry shot");
            if(T>6.1) {
                const Point P=Sample(VoyageProgress(T));
                const double Target=std::atan2(P.Y,P.X-24.)*180/Pi;
                Check(std::abs(FerryLook::Pan(T,{24,0})-Target)<13.,"bend off centre");
            }
        }
        Check(!Look.Track(8.24,1./Rate,16,0,false),"manual takeover");
        Check(!Look.Track(8.26,1./Rate,0,0,false),"reacquired camera");
        Look.Track(-1,1./Rate,0,0,false);
        Check(Look.Track(0,1./Rate,0,0,false),"replay");
        Check(!Look.Track(.1,1./Rate,0,0,true),"walking did not cancel");
        Look.Track(-1,1./Rate,0,0,false);
        for(int i=0;i<Rate;++i)Look.Track(i/Rate,1./Rate,120/Rate,0,false);
        Check(!Look.Active,"deliberate slow pan ignored");
        Look.Track(-1,1./Rate,0,0,false);
        Look.Track(0,1./Rate,0,0,false);
        Check(!Look.Track(9,1./Rate,0,0,false),"tracking continued past fork");
    }
    std::printf("PASS: %zu camera triangles, two bells, %d cliff cuts, six camera rates.\n",
        Guard.Site.Faces.size(),CliffHits);
}
