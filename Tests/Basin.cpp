#include "BasinMesh.h"
#include "BerthMesh.h"
#include "BowSurvey.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
namespace
{
void Require(bool Pass,const char* Name)
{
    if(!Pass){std::fprintf(stderr,"FAIL: %s\n",Name);std::exit(1);}
}
// Use the same rounded capsule as the character. Compare the old diagonal
// with retreat and approach, oversampling each start independently of FPS.
void BoardGrid()
{
    using namespace SaltSurvey;
    SaltScene::Mesh Harbor;
    Harbor.BuildHarbor();
    std::vector<SaltScene::Solid> Boxes;
    for(auto B:Harbor.Blocks){
        auto P=B.Center,S=B.Size*.5;
        if(P.X+S.X< -15.1 || P.X-S.X> -10.7 || P.Y+S.Y<13.8 || P.Y-S.Y>17.7 ||
           P.Z-S.Z>1.9 || P.Z+S.Z<=0.)continue;
        Boxes.push_back(B);
    }
    auto Hits=[&](Pose P){
        for(auto B:Boxes){
            auto Q=B.Center,S=B.Size*.5;
            double X=std::max(0.,std::abs(Q.X-P.X)-S.X),Y=std::max(0.,std::abs(Q.Y-P.Y)-S.Y);
            double Z=std::max(0.,std::abs(Q.Z-P.Z)-S.Z-.54);
            if(X*X+Y*Y+Z*Z<.38*.38)return true;
        }
        return false;
    };
    int Valid=0,Previous=0,Current=0;
    for(int I=0;I<172;++I)for(int J=0;J<134;++J){
        Pose A{(-1460+2*I)/100.,(1425+2*J)/100.,Capsule};
        Station Mount;
        if(Hits(A)||!Mount.Begin(A))continue;
        ++Valid;
        bool Before=false,After=false;
        for(int N=0;N<=90;++N){
            double U=N/90.;Mount.T=-(Mount.Align+Mount.Backstep)*(1-U);
            Before|=Hits({A.X+(Eye.X-A.X)*U,A.Y+(Landing-A.Y)*U,Capsule});
            After|=Hits(Mount.Position());
        }
        Previous+=Before;Current+=After;
    }
    std::printf("Bow: %d valid starts, old %d, new %d collisions\n",Valid,Previous,Current);
    Require(Valid>21000 && Previous>300 && Current==0,"approach sweep");
}
void Waterworks()
{
    using namespace SaltBasin;
    Berth Dock;
    Require(!Dock.Wake.Faces.empty() && !Dock.Trace.Faces.empty() && !Dock.Posts.Faces.empty() &&
            !Dock.Hawser.Faces.empty(),"berth geometry");
    int Samples=0;
    for(int I=0;I<75;++I)for(int J=0;J<70;++J)for(int Page=0;Page<3;++Page){
        Control Book;
        Book.Inside=true;Book.Age=10.;Book.Page=Page;
        const double X=77.+I*.14,Y=1.+J*.08;
        const bool Desk=Book.AtDesk(X,Y),Lock=Book.AtSeal(X,Y);
        const bool Opens=Page==2 && Lock;
        const Focus Expected=Desk && !Opens?Focus::Desk:(Lock?Focus::Seal:Focus::None);
        Require(Book.Interaction(X,Y)==Expected,"registry prompt");
        Book.Step(.025,X,Y,true,false);
        Require(Book.Page==(Desk && Page<2?Page+1:Page) && Book.Unsealed==Opens,"registry action");
        ++Samples;
    }
    std::printf("PASS: %d registry samples, %zu berth triangles\n",Samples,
        Dock.Trace.Faces.size()+Dock.Wake.Faces.size()+Dock.Posts.Faces.size()+Dock.Hawser.Faces.size());
    Vault City;
    City.Build();
    size_t Faces=City.Stone.Faces.size()+City.Tide.Faces.size()+City.Dial.Faces.size()+City.Float.Faces.size();
    Faces+=City.Street.Faces.size()+City.Door.Faces.size()+City.Entry.Faces.size();
    bool Closed=false;
    for(const auto& F:City.Stone.Faces)
        if(F.A.X==-6. && F.B.X==-6. && F.C.X==-6. && std::abs(F.A.Y)>=109. &&
            std::abs(F.B.Y)>=109. && std::abs(F.C.Y)>=109. && std::abs(F.A.Z-Floor)>72.)
            Closed=true;
    Require(Closed,"west endcap");
    for(auto& D:City.Lamps){
        Require(!D.Faces.empty(),"empty district");
        Faces+=D.Faces.size();
    }
    for(int I=0;I<330;++I)for(auto Box:City.Stone.Blocks){
        auto D=Box.Size*.5,P=Box.Center;
        if(P.Z+D.Z<=Floor || P.Z-D.Z>=Floor+1.88)continue;
        Require(std::abs(P.X-I*.1)>D.X+.38 || std::abs(P.Y)>D.Y+.38 || I>323,"route blocked");
    }
    for(int Fps:{15,24,30,60,120,144}){
        double Dt=1./Fps;
        Control C;
        C.Inside=true;
        auto Hold=[&](double Seconds,bool Down){
            for(int I=0;I<int(Seconds*Fps);++I)C.Step(Dt,31.,0.,false,Down);
        };
        C.Step(Dt,1.,0.,true,true);
        Hold(2.,true);
        Require(!C.Online() && C.Detent==0 && C.Feedback>0,"dry latch");
        for(int I=0;I<6;I++){
            C.Step(Dt,31.,0.,true,false);
            Hold(1.5,false);
            Require(C.Detent==(I+1)%4,"ratchet");
        }
        Require(C.Ready() && std::abs(C.WaterZ()-Floor+10.)<.015,"crest alignment");
        Hold(.7,true);Hold(.1,false);Hold(.7,true);
        Require(!C.Online(),"interrupted hold");
        Hold(.7,true);
        Require(C.Online(),"gear engagement");
        for(int J=0;J<10*Fps;++J){
            C.Step(Dt,31.,0.,false,false);
            double Age=C.Age;
            C.Step(0.,31.,0.,true,true);
            Require(C.Age==Age && C.Ready(),"paused time");
            for(int I=1;I<Districts;I++)Require(C.Lights(I)<=C.Lights(I-1),"light ordering");
        }
        Require(C.Lights(Districts-1)==1.,"last lights");
        Control Saved{};
        C.Preview=true;
        C.Step(Dt,83.4,4.,true,false);
        Require(!C.Unsealed && C.Page==1,"overlap opens register");
        Require(C.Interaction(83.4,4.)==Focus::Desk,"turn page first");
        C.Step(Dt,80.,3.7,true,false);
        C.Step(Dt,83.4,4.,true,false);
        Hold(3.,false);
        Require(C.Page==2 && C.Gate==1.,"tomorrow");
        Transfer(C,Saved,false,false);Transfer(C,Saved,true,false);
        Require(C.Inside && !C.Online() && C.Page==0 && !C.Unsealed && C.Detent==0,"preview leaks");
        C.Step(Dt,31.,0.,true,false);C.Step(Dt,31.,0.,true,false);
        Hold(.31,true);
        Require(!C.Ready() && C.Feedback==0. && C.Held==0.,"settling feedback");
        Hold(3.,true);
        Require(C.Online(),"early hold");
        Transfer(C,Saved,false,false);Transfer(C,Saved,true,false);
        for(int I=0;I<15*Fps;++I)C.Step(Dt,10.,0.,false,false);
        Require(C.Age==0. && !C.StairOpen(),"lighting discarded in corridor");
        Hold(10.,false);
        double Elapsed=C.Age;
        Transfer(C,Saved,false,false);Transfer(C,Saved,true,true);
        Require(!C.Online(),"trial leaks");
        Transfer(C,Saved,false,false);Transfer(C,Saved,true,false);
        Require(C.Online() && C.Age==Elapsed && C.StairOpen(),"formal progress");
        C.Observe(true,.1);C.Observe(false,.1);
        Require(!C.Inscribed && C.Study==0.,"accidental glance");
        for(int J=0;J<Fps;J++)C.Observe(true,Dt);
        Require(C.Inscribed,"inscription");
        C.Unsealed=true;C.Gate=1.;C.Page=2;
        auto& Signal=C.Signal;
        Signal.Step(Dt,C.OnPier(91.),true,0,0);
        Require(Signal.Time<0.,"early wake");
        for(int I=0;I<5*Fps;++I)Signal.Step(Dt,C.OnPier(94.),true,0,0);
        Require(Signal.Glass && Signal.Fix==0.,"must aim");
        Signal.Step(Dt,true,true,151,-82);
        Require(Signal.Fix>0.,"sight acquired");
        Signal.Step(Dt,true,false,0,0);
        Require(Signal.Fix==0. && !Signal.Glass,"release");
        for(int I=0;I<2*Fps;++I)Signal.Step(Dt,true,true,0,0);
        Require(Signal.End>=0. && Signal.Fix==1.,"inbound signal");
        Transfer(C,Saved,false,false);Transfer(C,Saved,true,false);
        Require(C.Page==2 && C.Gate==1. && C.Signal.Time<0. && !C.Signal.Glass,"return to pier");
    }
    std::printf("PASS: %zu vault triangles, 9 districts, water lock and pause at six rates\n",Faces);
}
}
int main(){BoardGrid();Waterworks();}
