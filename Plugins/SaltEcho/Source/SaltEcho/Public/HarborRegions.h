#pragma once
#include "HarborScene.h"
#include <cstring>

namespace SaltScene {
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
