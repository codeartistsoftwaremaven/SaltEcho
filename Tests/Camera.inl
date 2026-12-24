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
    int Samples=0;
    for(int I=-8;I<=8;++I) for(int J=-16;J<=16;++J)
    {
        const ChartLook::Position Start{Inner.X+I*.25,Inner.Y+J*.25,1.87};
        if(std::abs(I)<=1 && std::abs(std::abs(J)-6)<=1) continue;
        V Prev{Start.East,Start.North,Start.Up};
        for(int K=1;K<=160;++K)
        {
            auto P=ChartLook::Crane(Start,K/160.);
            const V Here{P.East,P.North,P.Up};
            Check(!Blocks(Prev,Here),"crane intersected bell or lintel");
            Check(!(std::hypot(Here.X-94.,Here.Y-31.)<1.01 && Here.Z>2.04 && Here.Z<3.71),
                "no clearance above bell clapper");
            Prev=Here;
            ++Samples;
        }
    }
    std::printf("PASS: %d crane samples around the inner bell.\n",Samples);
    int CliffHits=0;
    for(int Y=17;Y<=31;Y++)
        if(Blocks({52.,double(Y),3.02},{54.99,double(Y),3.02})) ++CliffHits;
    Check(CliffHits>=9,"decorative cliffs missing from camera shell");
    for(double Rate : {15.,24.,30.,60.,120.,144.})
    {
        ChartLook Framing;
        for(int I=0;I<8*Rate;++I)
        {
            double T=I/Rate;
            bool Pan=Framing.AcceptLook(T,1./Rate,I%2?-2:2,0);
            Framing.Step(T,1./Rate,Pan,false,true);
        }
        Check(Framing.Blend==1.,"two pixel jitter cancelled chart");
        bool Taken=false;
        for(int I=0;I<Rate && !Taken;++I)
            Taken=Framing.AcceptLook(8.+I/Rate,1./Rate,120./Rate,0);
        Check(Taken,"deliberate chart pan ignored");
        Framing.Step(9.,1./Rate,Taken,false,true);
        Check(Framing.Blend==0.,"chart did not return control");
        FerryLook Manual;
        for(int I=0;I<=18*Rate;++I){
            Check(!Manual.Track(I/Rate,1./Rate,0,0,I%2==0,false),"unrequested camera takeover");
        }
        Check(!Manual.Track(0,1./Rate,0,0,false,false),"manual replay moved camera");
        Check(Manual.Track(4.3125,1./Rate,0,0,false,true),"hold mid-voyage");
        Check(!Manual.Track(4.35,1./Rate,0,0,false,false),"release ignored");
        Check(!Manual.Track(4.36,0.,0,0,false,false),"pause reacquired guide");
        Check(Manual.Track(4.45,1./Rate,0,0,false,true),"hold again");
        Check(!Manual.Track(4.5,1./Rate,0,0,true,true),"walk override ignored");
        Check(!Manual.Track(4.6,1./Rate,0,0,false,true),"standing reacquired guide");
        FerryLook Look;
        for(int I=0;I<8.2*Rate;I++){
            const double T=I/Rate;
            Check(Look.Track(T,1./Rate,I%2?-1:1,0,false,true),"small jitter cut ferry shot");
            if(T>6.1) {
                const Point P=Sample(VoyageProgress(T));
                const double Target=std::atan2(P.Y,P.X-24.)*180/Pi;
                Check(std::abs(FerryLook::Pan(T,{24,0})-Target)<13.,"bend off centre");
            }
        }
        Check(!Look.Track(8.24,1./Rate,16,0,false,true),"manual takeover");
        Check(!Look.Track(8.26,1./Rate,0,0,false,true),"reacquired camera");
        Look.Track(-1,1./Rate,0,0,false,true);
        Check(Look.Track(0,1./Rate,0,0,false,true),"replay");
        Check(!Look.Track(.1,1./Rate,0,0,true,true),"walking did not cancel");
        Look.Track(-1,1./Rate,0,0,false,true);
        for(int i=0;i<Rate;++i)Look.Track(i/Rate,1./Rate,120/Rate,0,false,true);
        Check(!Look.Active,"deliberate slow pan ignored");
        Look.Track(-1,1./Rate,0,0,false,true);
        Look.Track(0,1./Rate,0,0,false,true);
        Check(!Look.Track(9,1./Rate,0,0,false,true),"tracking continued past fork");
    }
    std::printf("PASS: %zu camera triangles, two bells, %d cliff cuts, six camera rates.\n",
        Guard.Site.Faces.size(),CliffHits);
}
