// Probe each flute from the lake and each pier and arch return from its side.
// An unobstructed centre line can hide a missing narrow column between samples.
void GateAndReplay(const Mesh& Site)
{
    int Holes=0, Missed=0, Probes=0;
    auto Probe=[&](V StartAt,V EndAt){
        ++Probes;
        for (const auto& B:Site.Blocks) if (Crosses(StartAt,EndAt,B)) return;
        ++Holes;
    };
    for (int Sign:{-1,1})
    {
        for (int K=0;K<3;++K)
        {
            const double Y=Sign*(12.6+4.24*K);
            for (int I=-2;I<=2;++I)
            {
                const double X=64.05+.12*std::abs(I);
                Probe({X-1,Y+.48*I,1.4},{X-.30,Y+.48*I,1.4});
            }
            for (int Side:{-1,1})
                Probe({64.55,Y+Side*1.9,.68},{64.55,Y+Side*1.38,.68});
        }
        for (int Row=0;Row<4;++Row)
        {
            const double Y=Sign*(8.46+.91*Row);
            Probe({63,Y,.9},{65.35-.286*Row,Y,.9});
        }
    }
    for (int Rate:{15,24,30,60,120,144})
    {
        const double Dt=1./Rate;
        Sequence S;
        FerryLook Look;
        S.Step(0,Outer,true);
        Look.Track(S.Voyage,Dt,0,0,false,true);
        for(int I=1; I<Rate*int(Playback); ++I)
        {
            // Sample exact clock positions even when dt doesn't divide evenly in binary.
            S.Step(I/double(Rate)-S.Voyage,Outer,false);
            Look.Track(S.Voyage,Dt,0,0,false,true);
        }
        Check(!Look.Active,"guide should be idle");
        Check(S.Step(Playback-S.Voyage,Outer,true).Ring && S.Voyage==0,"boundary re-ring failed");
        if(!Look.Track(S.Voyage,Dt,0,0,false,true)) ++Missed;
        Check(!Look.Track(0,0,20,0,false,true) && !Look.Track(0,0,0,0,false,true),"pause reacquired control");
    }
    std::printf("Gate holes: %d/%d. Missed exact-frame camera restarts: %d/6.\n",Holes,Probes,Missed);
    Check(!Holes && !Missed,"gate or re-ring regression");
}
