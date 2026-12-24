// Salt accumulated against the two receiving stations. Leave all five
// slots clear, including the missing tally on the right.
{
    for(int Side:{-1,1})
    {
        const double Y=31.+Side*SaltHarbor::RegisterY;
        for(int I=-3;I<=3;++I)
        {
            if(Side<0 && I>1) continue;
            double H=.26+.48*Draw();
            Slab({102.94,Y+.56*I,6.46},{1.4,.57,H},I*.035,.15,-.25,Shale,.74);
        }
        for(int I=0;I<26;++I)
        {
            const double Y1=Y+(I%2?1.:-1.)*(2.22+2.72*Draw());
            const double X=100.12+Draw()*4.48;
            double R=.14+.67*Draw();
            double H=.08+R*Draw();
            Slab({X,Y1,-.052},{R*1.35,R,H},I*.63,.16,.19,I%3?Shale:Salt,.72);
            if(H>.34) Blocks.push_back({{X,Y1,H*.43},{R*1.11,R,H*.84}});
        }
        // Hang a broken load chain over the side aisle. It stops above
        // head height, well outside the bell and chart sight lines.
        double LastZ=18.21;
        for(int J=0;J<(Side<0?18:12);++J)
        {
            V C{97.82+.32*std::sin(J*.29),31.+Side*10.74,LastZ-.37};
            auto Link=[&](int I){
                double T=I*Pi/7.;
                return C+V{J%2?.21*std::cos(T):0.,J%2?0.:.21*std::cos(T),.416*std::sin(T)};
            };
            for(int I=0;I<14;++I) Rod(Link(I),Link(I+1),.067,.067,J%6?Patina:Bronze,6);
            LastZ-=.667;
        }
    }
    // Collapsed bays on the eastern wall, below a ragged lintel with
    // salt-encrusted bronze ties. Keep the skylight open over the map.
    for(int I=0;I<12;++I)
    {
        double Y=18.+I*2.37;
        double Height=I<5?3.+Draw()*5.6:1.3+Draw()*2.1;
        const double X=107.9+Draw();
        Slab({X,Y,-.15},{3.31,2.76,Height},.22*I,-.18,.13,I%3?Shale:Sandstone,.71);
        Blocks.push_back({{X,Y,Height*.45},{3.2,2.54,Height*.9}});
        for(int J=0;J<6;++J)
        {
            double H=.15+.64*Draw();
            double East=105.32+Draw()*1.53;
            Slab({East,Y+.4*J,-.063},{H*1.87,H*1.16,H},J*.39,-.11,.24,J%3?Shale:Granite,.78);
            if(H>.36) Blocks.push_back({{East,Y+.4*J,H*.43},{H*1.58,H*1.1,H*.86}});
        }
        if(I==4 || I==5 || I==10) continue;
        Slab({109.85,Y,9.84},{3.19,2.43,.88+.42*Draw()},.04,.11,-.18,Shale,.84);
        Rod({108.49,Y,10.1},{108.34,Y,9.32},.16,.14,Patina,8);
    }
}
