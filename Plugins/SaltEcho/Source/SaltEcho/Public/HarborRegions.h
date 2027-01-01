#pragma once
#include "HarborScene.h"
#include <cstring>

namespace SaltScene {
// Rebuilt shore only. Stone017.dress adds four courses below the ring
// in front of the original six-metre core. Keep both faces walk-solid.
inline void AddMooring017(Mesh& Site) {
    Site.Blocks.push_back({{-4.,-34.6,7.},{6.,6.6,14.}});
    Site.Blocks.push_back({{-7.62,-34.6,2.765},{1.72,5.28,5.54}});
}

// LE XYZ metres. Blender winding and Y are reversed exactly once in Export017.
struct HarborRecord { float P[9]; int32_t Material; float Value; };
static_assert(sizeof(HarborRecord)==44,"Region ABI");
inline bool ReadRegion(const unsigned char* Bytes, size_t Count, Mesh& Out) {
    if(!Count || Count%sizeof(HarborRecord) || Count>44000000)return false;
    size_t BaseIndex=Out.Faces.size();
    for(size_t I=0; I<Count; I+=sizeof(HarborRecord)){
        HarborRecord R;
        std::memcpy(&R,Bytes+I,sizeof(R));
        bool Valid=R.Material>=0 && R.Material<SkinCount && R.Value>=0 && R.Value<=4;
        for(float N:R.P)if(!(N>=-1500 && N<=1500))Valid=false;
        if(!Valid){Out.Faces.resize(BaseIndex);return false;}
        const float* P=R.P;
        Out.Faces.push_back({{P[0],P[1],P[2]},{P[3],P[4],P[5]},{P[6],P[7],P[8]},R.Material,R.Value});
    }
    return true;
}
}
