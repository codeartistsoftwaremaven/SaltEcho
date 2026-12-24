// Fracture fans. Each shard starts below the bed; keep the loose pieces
// under the step height and use solid toes for the large broken ledges.
{
    for (int Fan=0;Fan<12;++Fan)
    {
        double X=Fan<4?53.94:(Fan<8?3.7+10.1*(Fan-4):8.5+7.4*(Fan-8));
        double Y=Fan<4?16.3+5.02*Fan:(Fan<8?-31.36:36.17);
        for(int J=0;J<24;++J)
        {
            double A=2*Pi*Random(),B=Random();
            double Shift=Fan<4?1.:1.86;
            double U=X+Shift*B*std::cos(A),W=Y+2.76*B*std::sin(A);
            double R=.085+(1.-B)*(.12+.49*Random());
            double Height=J==0?.54:.062+.22*Random();
            int Tone=J%6==1?Granite:(J%3?Shale:Sandstone);
            if(J==0){
                R=.65;
                Blocks.push_back({{U,W,.24},{1.2,.94,.48}});
            }
            V Top{U+.24*R,W-.13*R,Height};
            V Base[6],Rim[6];
            for(int I=0;I<6;++I){
                double T=I*Pi/3+A;
                V D{R*std::cos(T),R*.81*std::sin(T),0};
                Base[I]=V{U,W,-.062}+D*(.91+.22*Random());
                const double RadiusDraw=Random();
                const double HeightDraw=Random();
                Rim[I]=Top+D*(.57+.33*RadiusDraw)-V{0,0,Height*(.16+.32*HeightDraw)};
            }
            for(int I=0;I<6;++I){
                int K=(I+1)%6;
                Quad(Base[I],Base[K],Rim[K],Rim[I],Tone,.56+.34*Random());
                Tri(Rim[I],Rim[K],Top,Tone,.73+.26*Random());
            }
        }
    }
}
