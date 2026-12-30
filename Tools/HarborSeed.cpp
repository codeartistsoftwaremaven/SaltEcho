// Export only the playable substrate. Everything above the cut is authored in Blender.
#include "HarborScene.h"
#include <cstdio>
#include <cstdlib>
using namespace SaltScene;
int main(){
    Mesh s,p;
    s.BuildHarbor(&p,false,true);
    FILE* ref=fopen("Reference.seed","w");
    if(!ref)return 1;
    s.Blocks.push_back({{-4.,-34.6,7.},{6.,6.6,14.}});
    for(auto b:s.Blocks)
        fprintf(ref,"solid %.8f %.8f %.8f %.8f %.8f %.8f\n",b.Center.X,b.Center.Y,b.Center.Z,b.Size.X,b.Size.Y,b.Size.Z);
    for(auto v:SaltHarbor::Route)
        fprintf(ref,"point %.8f %.8f %.8f\n",v.X,v.Y,SaltHarbor::Water);
    if(fclose(ref))return 1;
    for(auto* m:{&s,&p}){
        FILE* out=fopen(m==&s?"Strand.seed":"Landing.seed","wb");
        if(!out)return 2;
        for(const Face& f:m->Faces){
            V c=(f.A+f.B+f.C)*(1./3.);
            double x=c.X,y=c.Y,z=c.Z;
            if(m==&p){
                if(x>60 || z>27 || (y<-35 && z>14))continue;
            }else if(f.Tone!=Bed){
                if(x>129 || x< -68 || std::abs(y)>65)continue;
                if(x>60 && x<77 && y<27 && z>.04)continue;
                if(z>18 && x>60 && x<87 && y<26)continue;
                if(z>7 && x> -15 && x<63 && y< -35)continue;
            }
            for(V v:{f.A,f.B,f.C}){
                float a[]={float(v.X),float(v.Y),float(v.Z)};
                fwrite(a,4,3,out);
            }
            float shade=float(f.Shade);
            fwrite(&f.Tone,4,1,out);
            fwrite(&shade,4,1,out);
        }
        if(fclose(out))return 3;
    }
}
