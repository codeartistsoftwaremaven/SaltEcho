void EvidenceRoutes(){
    using namespace SaltBasin;
    // Cross each pair of restorations with disk state and a second failed attempt.
    int Faults=0;
    for(int Mask=0;Mask<16;++Mask){
        Control C,Saved;
        C.Inside=true;
        C.Finds.Notes=C.Finds.Mill=7;
        C.Finds.Restored=(Mask&1)!=0;
        C.Finds.Woven=(Mask&2)!=0;
        Require(!C.Finds.Ninth && !C.Finds.Matched,"no passenger record before lock");
        C.Finds.Identify();
        Require(C.Finds.Matched==bool(Mask&1) && C.Finds.Ninth==((Mask&3)==3),"lens reward");
        Require(C.Finds.Detail(7.)==C.Finds.Ninth && !C.Finds.Detail(9.6),"insert timing");
        Require(C.Finds.Epilogue(18.)>7.,"credits reachable");
        TCheckpointQueue<int> Q;
        int Disk=(Mask&4)?1:-1, Attempts=0;
        auto Fail=[&](int){++Attempts;return false;};
        Q.Stage(2,2);Q.Flush(0.,Fail);
        int Latest=3+(Mask&3);
        Require(Q.Needs(Latest),"advance while blocked");
        Q.Stage(Latest,Latest);
        Transfer(C,Saved,false,false);
        Q.Flush(.4,Fail);
        Require(Attempts==1 && (Q.Dirty()?Q.Data:Disk)==Latest,"surface L stale or retry too fast");
        if(Mask&8){
            Transfer(C,Saved,true,true);
            Q.Flush(1.,Fail);
            Require(C.Preview && !C.Finds.Ninth && Q.Data==Latest,"preview replaced pending save");
        }
        Q.Flush(2.,[&](int Data){Disk=Data;return true;});
        Require(!Q.Needs(Latest) && !Q.Dirty() && Disk==Latest,"recovered checkpoint");
        ++Faults;
    }
    std::printf("PASS: %d checkpoint faults and provenance combinations\n",Faults);
    int Orders=0,Repeat=0;
    const double Sites[][2]={{63.,3.6},{69.,3.5},{71.9,4.5},{71.3,11.4},{66.,11.4},{68.7,14.6}};
    for(int Rate:{15,24,30,60,120,144})for(int Set:{0,3}){
        const double Dt=1./Rate;
        int Order[]={Set,Set+1,Set+2};
        do{
            Research R;
            for(int I:Order){
                double X=Sites[I][0],Y=Sites[I][1];
                Require(R.Pending(X,Y)==I+1,"prompt is not actionable");
                for(int J=0;J<Rate*2.1;++J)R.Step(Dt,X,Y,J==0,false,false);
                Require(R.Found(I+1) && !R.Active && R.Message>4.,"evidence completion");
                Require(R.Discovery(X,Y)==I+1,"last clue swallowed");
                for(int J=Set;J<Set+3;++J)if(!R.Found(J+1))
                    Require(!R.Discovery(Sites[J][0],Sites[J][1]),"old subtitle masked E");
                R.Step(Dt,X,Y,true,false,false);
                Require(!R.Active && !R.Pending(X,Y),"duplicate animation");
                ++Repeat;
            }
            Require(!R.Restored && !R.Woven,"evidence is not reconstruction");
            const double X=Sites[Order[2]][0],Y=Sites[Order[2]][1];
            Require(R.Discovery(68.75,Set?12.:5.)==Order[2]+1,"line lost on walk");
            Require(!R.Discovery(68.75,Set?5.:12.),"line crossed threshold");
            if(Set==0){
                Require(R.CanRestore(X,Y),"prompt before leaving home");
                Require(R.CanRestore(74.9,3.5) && !R.CanRestore(75.,3.5),"exit");
                R.Step(Dt,X,Y,false,false,true);
                Require(R.Restored && R.Reconstruct && !R.Woven,"home provenance");
            }else{
                Require(R.CanRun(X,Y),"workshop Q prompt");
                R.Step(Dt,X,Y,false,false,true);
                Require(R.Woven && R.Running && !R.Restored,"workshop is not home");
            }
            R.Cancel();
            Require(!R.Running && !R.Reconstruct && R.Restored==(Set==0),"history");
            ++Orders;
        }while(std::next_permutation(Order,Order+3));
    }
    int Routes=0;
    int Sequence[]={0,1,2,3,4,5};
    do{
        for(int Rate:{15,24,30,60,120,144})for(int Lens=0;Lens<4;++Lens){
            Research R;
            const double Dt=1./Rate;
            for(int I:Sequence){
                const auto& Place=Sites[I];
                const double X=Place[0],Y=Place[1];
                for(int J=0;J<Rate*2.1;++J)R.Step(Dt,X,Y,J==0,false,false);
                Require(R.Discovery(X,Y)==I+1,"lost last line after crossing rooms");
                if((I<3 && R.CanRestore(X,Y) && (Lens&1)) ||
                   (I>=3 && R.CanRun(X,Y) && (Lens&2))){
                    R.Step(Dt,X,Y,false,false,true);
                    R.Step(Dt,X,Y,false,false,false);
                }
            }
            Require(!R.Ninth && !R.Matched && R.Notes==7 && R.Mill==7,"premature manifest");
            Require(R.ToRegistry(68.,11.)==(Lens==3) && R.ToRegistry(68.,4.)==(Lens==3)
                && !R.ToRegistry(80.,3.),"registry direction after both lenses");
            R.Identify();
            Require(R.Matched==bool(Lens&1) && R.Ninth==(Lens==3),"wrong reward after room swap");
            ++Routes;
        }
    }while(std::next_permutation(Sequence,Sequence+6));
    std::printf("PASS: %d six-clue routes, both restoration orders and all four lens choices\n",Routes);
    WeavingHall Hall;
    Require(!Hall.Pennant.Faces.empty() && !Hall.Textile.Faces.empty() && !Hall.Shuttle.Faces.empty(),"cloth missing");
    Require(!Hall.Repair.Faces.empty() && !Hall.Drive.Faces.empty() && !Hall.Reed.Faces.empty(),"missing linkage");
    for(int Rate:{15,24,30,60,120,144})for(int T=0;T<=12*Rate;++T){
        const double Time=T/double(Rate);
        Require(std::abs(WeavingHall::Stroke(Time)-1.68*std::cos(WeavingHall::Turn(Time)))<1.e-6,"pick phase");
        if(T%Rate==0)Require(WeavingHall::Beat(Time)>.99,"beater missed shuttle box");
    }
    Require(WeavingHall::Stroke(0)>1.6 && WeavingHall::Stroke(1)<-1.6,"shuttle stroke");
    Vault V;V.Build();
    for(auto* Mesh:{&Hall.Stone,&V.Street})for(const auto& Box:Mesh->Blocks){
        auto H=Box.Size*.5,C=Box.Center;
        if(C.Z+H.Z<=Floor-9.9+.001 || C.Z-H.Z>Floor-8.04)continue;
        auto Clear=[&](double X,double Y){
            return std::abs(X-C.X)>H.X+.38 || std::abs(Y-C.Y)>H.Y+.38;
        };
        for(int I=0;I<110;++I)Require(Clear(68.75,3.76+I*.1),"passage blocked");
        for(int I=0;I<54;++I)Require(Clear(66.05+I*.1,11.4),"loom floor blocked");
    }
    std::printf("PASS: %d site orders, %d repeats, workshop and old home independent\n",Orders,Repeat);
}
void GloveSweep(){
    using namespace SaltKit;
    Gear Kit;
    int Hits=0,Checks=0;
    // A centimetre spacing along the approach. Include the wall-contact start.
    for(int Start=0;Start<=157;++Start)for(int Step=0;Step<=355;++Step){
        double T=Step*.001,R=Pi/180.,Lean=5.*SaltHarbor::Ease(T/.114);
        double Base=52.5+.01*Start;
        double X=Base+(53.97-Base)*SaltHarbor::Ease(T/.27)-Lean*.0149+1.405*std::sin(Lean*R);
        double Z=-10.92+.948+1.66*SaltHarbor::Ease((T-.16)/.49)+.08*std::sin(T*Pi)-.92+1.405*std::cos(Lean*R);
        auto P=ApproachRail(T,54.303-X,Z+9.235);
        const double A=P.Upper*R,B=A+P.Lower*R,C=B+P.Wrist*R;
        X+=.294*std::sin(A)+.273*std::sin(B);
        Z-=.294*std::cos(A)+.273*std::cos(B);
        const double S=std::sin(C),D=std::cos(C);
        bool Hit=false;
        for(int Bone:{12,13,15,16})for(const auto& F:Kit.Pieces[Bone].Faces)
            for(auto V:{F.A,F.B,F.C}){
                if(Bone>=15)V=V+(Pivot[Bone]-Pivot[Parent[Bone]]);
                double U=X+D*V.X-S*V.Z,H=Z+S*V.X+D*V.Z;
                Hit|=U>54.45 && H< -9.26;
                for(int I=0;I<3 && U>54.34;++I)Hit|=U<54.46 && std::abs(H+9.35+.28*I)<.0525;
            }
        if(Hit && Hits<2)std::printf("grip overlap, start %.3f at %.3f\n",Base,T);
        Hits+=Hit;++Checks;
    }
    std::printf("Glove sweep: %d poses, %d hits\n",Checks,Hits);
    Require(!Hits,"early glove clearance");
}
// Walk both legs, including the skinned knee seams, through the pull. Values
// are metres above the basin datum, with the pawn on the canal centreline.
void CanalBoots(double Start=53.47){
    using namespace SaltKit;
    Gear Kit;
    int Poses=0,Hits=0;
    for(int Rate:{15,24,30,60,120,144})for(int Dir:{1,-1}){
        float U=Dir>0?0.f:1.f;
        for(;;){
            for(double Left=1.f/Rate;Left>0.;){
                const double Dt=std::min(Left,1./90.);
                U+=float(Dir*Dt/1.7);Left-=Dt;
            }
            if(U<=0.f || U>=1.f)break;
            const double Lift=SaltHarbor::Ease(U/.114)*SaltHarbor::Ease((1.-U)/.14);
            const double Load=Lift*SaltHarbor::Ease((U-.40)/.38),Lean=18.*Load+5.*Lift;
            const double From=Dir>0?Start:53.5;
            const double X=From+(53.97-From)*SaltHarbor::Ease(U/.27)+1.63*SaltHarbor::Ease((U-.65)/.35);
            const double Z=-10.92+.948+1.66*SaltHarbor::Ease((U-.16)/.49)+.08*std::sin(U*Pi);
            bool Hit=false;
            for(int BootId:{9,10}){
                double Pitch=-Lean;
                auto Rotate=[](V P,double Degrees){
                    const double T=Degrees*Pi/180.,C=std::cos(T),S=std::sin(T);
                    return V{C*P.X-S*P.Z,P.Y,S*P.X+C*P.Z};
                };
                V At{X-.0149*Lean,0.,Z-.92-.062*Load};
                for(int I:{Parent[Parent[BootId]],Parent[BootId],BootId}){
                    const double ParentPitch=Pitch;
                    At=At+Rotate(Pivot[I]-Pivot[Parent[I]],ParentPitch);
                    const double Rest=Angle(I,0.,0.);
                    Pitch+=CanalLeg(I,U,Rest+Lift*(Mantle(I,U)-Rest));
                    for(const auto& F:Kit.Pieces[I].Faces)for(V Local:{F.A,F.B,F.C}){
                        auto P=At+Rotate(Local,Pitch);
                        if(I!=BootId && F.Tone==Khaki){
                            const double W=.78*SaltHarbor::Ease((Local.Z+.132)/.192);
                            P=P*(1.-W)+(At+Rotate(Local,ParentPitch))*W;
                        }
                        Hit|=P.X>54.45 && P.Z< -9.26;
                        Hit|=P.X>=52.72 && P.X<=54.45 && P.Z< -10.92;
                        for(int J=0;J<3;++J){
                            const double D=std::abs(P.Z+9.35+.28*J);
                            Hit|=std::abs(P.X-54.40)<.06 && D<.0525;
                            Hit|=std::abs(P.X-54.325)<.03 && D<.027 && std::abs(P.Y)<.225;
                        }
                    }
                }
            }
            ++Poses;Hits+=Hit;
        }
    }
    std::printf("Canal legs and boots from %.2f: %d poses, %d hits\n",Start,Poses,Hits);
    Require(!Hits,"leg and boot clearance at the canal");
}
