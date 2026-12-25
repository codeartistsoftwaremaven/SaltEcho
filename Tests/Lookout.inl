// The view sample is a window in front of the engraving, not the solid
// behind it. Obstructions include ropes, masts and decorative pieces.
void LookoutChecks(const Mesh& Site,const Proof::Tree& T)
{
    using namespace SaltSurvey;
    auto Samples=[&](V A,V B,double Width,double HeightM){
        int Hits=0;
        for(int J=-6;J<=6;++J)for(int K=-4;K<=4;++K){
            const V Dest=B+V{0.,Width*J/12.,HeightM*K/8.};
            double Far=.999999;
            Hits+=T.Hit(Proof::Ray(A,Dest-A),Far)<0;
        }
        return Hits;
    };
    const V Target{Crest.X,Crest.Y,Crest.Z},Optic{SaltSurvey::Eye.X,SaltSurvey::Eye.Y,SaltSurvey::Eye.Z};
    const int Low=Samples({Start.X,Start.Y,EyeOffset},Target,2.4,1.98);
    const int High=Samples(Optic,Target,2.4,1.98);
    const int Mouth=Samples(Optic,{70.,31.,2.3},6.2,3.65);
    Check(Low<40 && High==117 && Mouth==0,"bow reveals the wrong clue");
    std::printf("Sight window (117 rays): flat %d, deck %d, hidden channel %d.\n",Low,High,Mouth);
    for(int Rate:{15,24,30,60,120,144}){
        double Dt=1./Rate;
        SaltSurvey::Station S;
        Check(!S.Begin({Start.X,Start.Y,Capsule}),"remote mantle");
        Check(S.Begin({-12.53,15.4,Capsule}),"missed plank");
        auto Sweep=[&](){
            for(int J=0;J<5*Rate && S.InMotion();++J){
                const auto A=S.Position();
                S.Advance(0.);
                Check(S.Position().Z==A.Z,"pause");
                S.Advance(Dt);
                const auto B=S.Position();
                for(auto Box:Site.Blocks){
                    Box.Size=Box.Size+V{.76,.76,1.84};
                    Check(!Crosses({A.X,A.Y,A.Z},{B.X,B.Y,B.Z},Box),"climb crosses planks");
                }
            }
        };
        Sweep();
        Check(S.Perched(),"mount");
        S.Observe(true,0.,0.,1.);
        Check(!S.Logged,"unearned fix");
        S.Observe(true,(Bearing()-S.Bore)/.027,(Elevation()-S.Tilt)/.025,Dt);
        S.Observe(false,0.,0.,Dt);
        Check(!S.Logged && !S.Glass && S.Fix==0.,"lost aim");
        for(int J=0;J<Rate;++J) S.Observe(true,0.,0.,Dt);
        Check(S.Logged && S.Fix==1.,"no record");
        S.Lower(); Sweep();
        Check(!S.Mounted() && S.Logged && !S.Glass,"dismount loses notes");
        Check(S.Begin({-14.,16.85,Capsule}),"missed edge approach");
        Sweep();
        Check(S.Perched() && S.Logged,"edge approach failed");
        S.Lower(); Sweep();
        Check(SideStep({74.,Throat,Capsule})==1. && SideStep({74.,31.,Capsule})==0.,"main route changed");
    }
    // Reconstruct a stance in world space from the joint angles. Test
    // constant speeds separately from the start, stop and turning blends.
    for(double Run:{0.,.3,1.})for(double W:{.35,.8,1.}){
        using namespace SaltKit;
        double Worst=0.;
        for(int I=-50;I<=50;++I){
            const double U=I*Stance(Run)/100.,Phase=Pi+2*Pi*U;
            const double Hip=Angle(1,Phase,W,Run)*Pi/180.;
            const double Knee=Hip+Angle(2,Phase,W,Run)*Pi/180.;
            const double BootX=.40*std::sin(Hip)+.381*std::sin(Knee);
            Worst=std::max(Worst,std::abs(Cycle(W,Run)*U+BootX));
        }
        Check(Worst<1.e-5,"stance slip");
    }
    std::puts("PASS: 6 traversal rates, swept deck, calibrated optic, 9 steady stance profiles");
}
