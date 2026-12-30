// The lower landing sits just above the tide. A narrower gallery carries
// the counting rooms between the stone piers. Local +X is into the quay.
struct Wharf
{
    double X,Y,Deck,Pitch;
    int Bays;
    int Broken;  // detached span, -1 for intact
    bool Across;
};
constexpr Wharf Galleries[]={
    {65.7,-44.9,Tide+1.32,5.33,2,-1,false},
    {65.7,-22.,16.85,4*Course,2,-1,false},
    {65.7,10.9,16.85,4*Course,2,-1,false},
    {65.7,36.9,Tide+1.32,3*Course,2,-1,false},
    {55.,15.6,10.28,4.22,4,3,false},
    {16.,-34.,Tide+1.55,5.5,8,4,true},
    {111.,16.5,Tide+1.5,5.5,5,2,false}
};

inline void Gallery(Mesh& M,const Wharf& W)
{
    const auto First=M.Faces.size();
    auto CourseStone=[&](Mesh& Out,V P,V S,double Tint){
        if(W.Across)WornBlock(Out,P,S,Tint);else Stone(Out,P,S,Tint);
    };
    const double B=W.Deck,L=W.Pitch,R=.382*L;
    const double Rise=.79*L,Spring=B+Rise,Roof=Spring+1.38*R;
    for(int i=0;i<=W.Bays;i++){
        const double Y=L*i;
        const bool Crack=i==W.Broken;
        // A corbel underneath each load path and a projecting drip lip.
        for(int j=0;j<3;j++)
            CourseStone(M,{-.35-.28*j,Y,B-1.07+j*.314},{.96+.56*j,1.51-j*.09,.329},.64+.081*j);
        for(int j=0;j<(Crack?3:6);j++){
            double H=Rise/6.,Lip=j==0||j==5?.13:0.;
            CourseStone(M,{-1.66,Y,B+(j+.5)*H},{1.22+Lip,1.07+Lip,H-.013},.66+.2*M.Random());
        }
        if(W.Across && !Crack){
            // Stepped capitals and a keyed bearing for the beam ends.
            for(int j=0;j<3;j++){
                WornBlock(M,{-1.74,Y,Spring-.53+.121*j},{1.45+.12*j,1.18+.11*j,.108},.83);
                WornBlock(M,{-1.68,Y,B+.108+j*.18},{1.36-.071*j,1.29-.084*j,.17},.75);
            }
            for(int j=-1;j<=1;j++){
                const double H=2.53-.26*(i==0 && j==-1);
                WornBlock(M,{-2.296,Y+.276*j,B+.69+H*.5},{.144,.185,H},.79);
            }
            M.Brick({-2.398,Y,B+3.521},{.14,.94,.2},Basalt);
            for(int j=-2;j<=2;j++)
                M.Rod({-2.487,Y+j*.153,B+3.46},{-2.487,Y+j*.153+.053,B+3.58},.019,.012,Patina,7);
        }
        if(!Crack){
            CourseStone(M,{-1.62,Y,Spring-.08},{1.62,1.49,.33},.84);
            M.Brick({-2.453,Y,Spring-.18},{.034,1.17,.092},Patina,false,.69);
        }
        if(i==W.Bays)continue;
        const double Mid=Y+L*.5;
        const bool Ruined=i==W.Broken || i+1==W.Broken;
        if(W.Across && !Ruined)Trades(M,i,Mid,L,B,Roof);
        CourseStone(M,{-1.23,Mid,B-.224},{2.87,L-.013,.45},.87);
        M.Brick({-2.63,Mid,B-.347},{.14,L-.019,.12},Basalt,false,.62);
        // Staggered inner courses follow the load path. Where the springer
        // has failed, open the back to the cliff and expose broken joists.
        if(!W.Across || i>=2){
            for(int row=0;row<5;++row){
                const int N=3+row%2;
                const double Bed=.168*(Roof-B);
                for(int n=0;n<N;++n){
                    const double Along=(n+.5)/N;
                    const double Span=i==W.Broken?Along:1.-Along;
                    if(Ruined && row>int(3.8*Span))continue;
                    const double Y0=Mid+(Along-.5)*(L-.27);
                    CourseStone(M,{-.31-.09*M.Random(),Y0,B+(row+.5)*Bed},
                            {.46+.22*M.Random(),(L-.27)/N-.023,Bed-.028},.42+.23*M.Random());
                }
            }
            if(Ruined){
                const double Sign=i==W.Broken?1.:-1.;
                const V Split{-1.32,Mid-Sign*.19*L,B+.43};
                M.Rod({-.91,Mid+Sign*.41*L,Spring-.36},Split,.235,.18,Timber,7);
                for(int n=0;n<5;++n)M.Rod(Split+V{.044*n,0.,0.},
                    Split+V{.023*n,-Sign*(.13+.23*M.Random()),-.11-.051*n},.055,.014,Timber,5);
                for(int n=0;n<9;++n){
                    const double H=.12+.36*M.Random();
                    CourseStone(M,{-1.51+.7*std::sin(3.1*n),Mid+Sign*(.34*n-1.37),B+H*.5},
                            {.43+.17*M.Random(),.29+.15*M.Random(),H},.73);
                }
            }
        }
        for(int j=0;j<15;j++){
            if(Ruined && (i==W.Broken?j>3:j<10))continue;
            const double A=(j+.023)*Pi/15.,C=(j+.977)*Pi/15.;
            const double Outer=R+(j==7?.77:.55);
            const double Front=j==7?-2.537:-2.39-.058*M.Random();
            auto At=[&](double X,double T,double Rad){
                return V{X,Mid+Rad*std::cos(T),Spring+1.018*Rad*std::sin(T)};
            };
            V F[]={At(Front,A,R),At(Front,C,R),At(Front,C,Outer),At(Front,A,Outer)};
            V G[]={At(-.32,A,R),At(-.32,C,R),At(-.32,C,Outer),At(-.32,A,Outer)};
            M.Quad(F[0],F[1],F[2],F[3],Sandstone,.71+.24*M.Random());
            M.Quad(G[3],G[2],G[1],G[0],Sandstone,.54);
            for(int k=0;k<4;k++){
                int l=(k+1)%4;
                M.Quad(F[l],F[k],G[k],G[l],Sandstone,k==0?.48:.67);
            }
        }
        if(!Ruined){
            // Flat springers carry the next storey over the spandrels.
            for(int j=0;j<14;j++){
                const double U=L*((j+.5)/14.-.5);
                const double Z=Spring+std::sqrt(std::max(0.,(R+.32)*(R+.32)-U*U));
                if(Roof>Z)M.Brick({-1.15,Mid+U,(Z+Roof)*.5},{1.89,L/14.,Roof-Z},Shale,false,.78);
            }
            CourseStone(M,{-1.27,Mid,Roof+.19},{2.86,L-.018,.41},.82);
            for(int j=0;j<4;++j)
                if(i%3 || j!=2)CourseStone(M,{-2.11,Y+(j+.5)*L*.25,Roof+.62},{.69,L*.25-.02,.47},.71);
        }else{
            for(int j=0;j<7;j++){
                double A1=M.Random(),A2=M.Random();
                CourseStone(M,{-.85-.93*A1,Mid+1.96*(A2-.5),B+.22},{.44+.25*A2,.53+.24*A1,.49},.81);
            }
        }
    }
    // Rotate the long unloading quay so the open bays face the salt flat.
    auto World=[&](V P){return W.Across?V{W.X+P.Y,W.Y-P.X,P.Z}:V{W.X+P.X,W.Y+P.Y,P.Z};};
    for(auto i=First;i<M.Faces.size();++i){
        auto& F=M.Faces[i];F.A=World(F.A);F.B=World(F.B);F.C=World(F.C);
    }
}
inline void PortTown(Mesh& M)
{
    for(const auto& W:Galleries)Gallery(M,W);
    DockReturn(M);
    // Open service stair rises along the existing quay, above the player.
    for(int i=0;i<26;i++){
        double X=25.8+i*.364,H=.243*i+.25;
        if(i==16 || i==17)continue;
        Stone(M,{X,-34.5,9.49+H*.5},{.36,2.32,H},.67+.2*M.Random());
        if(i%4==1)Stone(M,{X,-33.55,9.82+H},{.36,.39,.72},.66);
    }
    // A timber cargo hoist at each of the two surviving landing platforms.
    for(double X:{21.5,49.}){
        const V Post{X,-31.71,9.82};
        if(X<30.)CargoTackle(M,Post);
        const double Bed=X<30.?9.18:9.48;
        Stone(M,{X,-32.78,Bed},{4.08,5.27,.66},.87);
        M.Rod(Post,Post+V{0,0,4.91},.247,.162,Timber,9);
        M.Rod(Post+V{0,-.58,4.27},Post+V{0,4.29,4.22},.152,.121,Timber,8);
        M.Rod(Post+V{0,0,1.17},Post+V{0,2.75,4.24},.12,.088,Patina,8);
        M.Rod(Post+V{0,4.02,4.25},Post+V{0,4.02,X<30.?2.34:1.06},.038,.039,Rope,6);
        for(double S:{-.34,.34})
            M.Rod(Post+V{S,.47,.33},Post+V{S,.47,.94},.173,.211,Patina,8);
    }
}
