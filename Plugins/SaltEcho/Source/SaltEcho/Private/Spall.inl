// Wind-scoured ashlar and cliff slabs. Draw from a private sequence so adding
// debris never changes the ferry, the register or the collision layout.
uint32_t WeatherSeed=0x4b756eUL;
auto Draw=[&](){
    WeatherSeed=1664525u*WeatherSeed+1013904223u;
    return (WeatherSeed>>8)/16777216.;
};
// P is the centre of the footing. Chip each corner to a different depth.
// The top can pitch in both directions, with a second, inset fracture lip.
auto Slab=[&](V P,V Span,double Angle,double PitchX,double PitchY,int Tone,double Bright)
{
    const V U{std::cos(Angle)*Span.X*.5,std::sin(Angle)*Span.X*.5,0};
    const V W{-std::sin(Angle)*Span.Y*.5,std::cos(Angle)*Span.Y*.5,0};
    V BaseV[8],Rim[8],Top[8];
    const double Lean=.13*(Draw()-.5);
    for(int I=0;I<8;++I)
    {
        double A=(I==0||I==3||I==4||I==7)?1.:.51+.37*Draw();
        double B=(I==1||I==2||I==5||I==6)?1.:.52+.34*Draw();
        if(I>=2 && I<=5) A=-A;
        if(I>=4) B=-B;
        const V D=U*A+W*B;
        double H=Span.Z*(.94+.06*Draw()+PitchX*A+PitchY*B);
        BaseV[I]=P+D;
        const double Lip=.96+.04*Draw();
        const double Head=.78+.17*Draw();
        Rim[I]=P+D*Lip+U*Lean+V{0,0,H*Head};
        Top[I]=P+D*(.77+.16*Draw())+U*Lean+V{0,0,H};
    }
    for(int I=0;I<8;++I)
    {
        const int N=(I+1)%8;
        Quad(BaseV[I],BaseV[N],Rim[N],Rim[I],Tone,Bright*(.78+.21*Draw()));
        Quad(Rim[I],Rim[N],Top[N],Top[I],Tone,Bright);
        Tri(Top[I],Top[N],P+V{0,0,Span.Z},Tone,Bright);
        Tri(BaseV[N],BaseV[I],P,Tone,Bright*.58);
    }
};
// Break up the flat perimeter and expose a sloping bedding plane above
// the walking hull. Erosion increases towards the exposed southern rim.
auto Fault=[&](V Center,V Size,int Tone)
{
    double H=Size.Z;
    const double Foot=std::fmin(5.8,.52*H);
    Brick({Center.X,Center.Y,Foot*.5},{Size.X,Size.Y,Foot},Tone,true,.69);
    const bool LongX=Size.X>Size.Y;
    const double Length=LongX?Size.X:Size.Y;
    const int Pieces=2+int(Length/4.1);
    const double Step=Length/Pieces;
    const double Dip=Draw()-.53;
    for(int I=0;I<Pieces;++I)
    {
        const double T=(I+.5)/Pieces-.5;
        double Height=H*(.72+.31*Draw()+Dip*T*.84);
        double Offset=T*Length;
        V BasePt{Center.X+(LongX?Offset:0.),Center.Y+(LongX?0.:Offset),Foot*.54};
        V Span{LongX?Step*1.42:Size.X*(.73+.32*Draw()),LongX?Size.Y:Step*1.44,Height-Foot*.52};
        const double Yaw=.38*(Draw()-.5);
        const double SideTilt=.31*(Draw()-.5);
        Slab(BasePt,Span,Yaw,.22*Dip,SideTilt,I%5?Tone:Shale,.65+.34*Draw());
        BasePt.Z=Height*.54;
        Span=Span*.81;
        Span.Z=Height*(.35+.29*Draw());
        // Broad stepped bedding replaces the repeated sawtooth silhouette.
        Slab(BasePt,Span,Yaw+.064,-.091+.074*std::sin(Offset+Center.Y),
             .19*(Draw()-.5),I%4?Tone:Granite,.72);
    }
};
