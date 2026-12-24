// 在 Tests 目录执行  g++ -std=c++17 Check.cpp -o check  或  cl /std:c++17 /EHsc /utf-8 Check.cpp
// 只验证纯 C++ 剧情和几何，不依赖虚幻引擎，不模拟角色移动组件。
#include "../Plugins/SaltEcho/Source/SaltEcho/Public/HarborLogic.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <vector>

namespace
{
using namespace SaltHarbor;

void Require(bool Ok, const char* Why)
{
    if (!Ok) { std::fprintf(stderr, "FAIL: %s\n", Why); std::exit(1); }
}

struct Bounds { double X0, X1, Y0, Y1, Z0, Z1; };
std::vector<Bounds> Blocks;
void Box(double X, double Y, double Z, double W, double D, double H, int Tone)
{
    Require(W > 0 && D > 0 && H > 0 && Tone >= 0 && Tone <= 5, "invalid box");
    Blocks.push_back({X-W/2, X+W/2, Y-D/2, Y+D/2, Z-H/2, Z+H/2});
}

void Build()
{
#include "../Plugins/SaltEcho/Source/SaltEcho/Private/HarborLayout.inl"
}

bool Clear(const Bounds& A)
{
    for (const auto& B : Blocks)
        if (B.X0 < A.X1 && B.X1 > A.X0 && B.Y0 < A.Y1 && B.Y1 > A.Y0 &&
            B.Z0 < A.Z1 && B.Z1 > A.Z0) return false;
    return true;
}

// 将石墙向外扩半米后，对湖床上的 25 厘米网格做广度优先搜索。
// 第二遍封住右侧转弯，确保从正面无法穿墙进入船坞。
bool Walkable(bool CloseTurn)
{
    constexpr int Scale = 4, W = 166*Scale, H = 92*Scale;
    std::vector<bool> Closed(W*H);
    for (const auto& B : Blocks)
    {
        if (B.Z1 <= 0 || B.Z0 >= 2) continue;
        int X0 = std::max(0, int(std::floor((B.X0+52-.5)*Scale)));
        int X1 = std::min(W-1, int(std::ceil((B.X1+52+.5)*Scale)));
        int Y0 = std::max(0, int(std::floor((B.Y0+46-.5)*Scale)));
        int Y1 = std::min(H-1, int(std::ceil((B.Y1+46+.5)*Scale)));
        for (int Y=Y0; Y<=Y1; ++Y)
            for (int X=X0; X<=X1; ++X) Closed[Y*W+X] = true;
    }
    auto Cell = [](Point P) { return (int(P.Y*Scale)+46*Scale)*W+int(P.X*Scale)+52*Scale; };
    std::queue<int> Q;
    int Start = Cell(SaltHarbor::Start);
    Require(!Closed[Start], "spawn blocked");
    Q.push(Start);
    Closed[Start] = true;
    bool SeenOuter = false, SeenInner = false;
    while (!Q.empty())
    {
        const int I = Q.front();
        Q.pop();
        SeenOuter |= I == Cell(Outer);
        SeenInner |= I == Cell(Inner);
        for (int D : {-1, 1, W, -W})
        {
            int J = I+D;
            if (J<0 || J>=W*H || (std::abs(D)==1 && I/W!=J/W)) continue;
            if (CloseTurn && J/W > (46+33)*Scale) continue;
            if (!Closed[J]) { Closed[J] = true; Q.push(J); }
        }
    }
    Require(SeenOuter, "first bell out of reach");
    return SeenInner;
}

void CheckGeometry()
{
    Build();
    Require(Walkable(false) && !Walkable(true), "walking route or bypass");
    Require(Clear({40,61,37,42,0,14}), "right corridor blocked");
    Require(Clear({65,76,26,36,0,14}), "port passage blocked");
    Require(Clear({76,110,16,45,0,14}), "inner hall blocked");
    Require(Distance(Sample(-1), Route[0])<1e-8 && Distance(Sample(2), Route[Count-1])<1e-8, "route bounds");
    for (int I=0; I<=2000; ++I)
    {
        const Point P = Sample(I/2000.0);
        Require(Clear({P.X-1,P.X+1,P.Y-1,P.Y+1,Water-1,Water+4}), "boat center clearance");
        // 2.7 米为船首到船心的最大水平距离，尾迹单独用线条渲染。
        for (const auto& B : Blocks)
        {
            if (B.Z0 >= Water+4 || B.Z1 <= Water-1) continue;
            const Point Q{std::min(std::max(P.X,B.X0),B.X1),std::min(std::max(P.Y,B.Y0),B.Y1)};
            Require(Distance(P,Q)>2.70, "boat hull clearance");
        }
    }
}

void CheckStory()
{
    Sequence S;
    Require(!S.Step(0, {0,0}, true).Ring && !S.Sailing(), "interaction from afar");
    Require(!S.Step(0, Outer, false).Ring, "bell must wait for input");
    Require(S.Step(0, Outer, true).Ring && S.Sailing() && S.HasRung, "start voyage");
    Require(!S.Step(1, Outer, true).Ring && S.Voyage == 1, "double tap");
    S.Step(Playback, Outer, false);
    Require(!S.Sailing() && S.Step(0, Outer, true).Ring, "replay");
    Require(S.Step(0, Inner, true).Ring && !S.Sailing(), "inner interrupts voyage");
    const Events Early = S.Step(1.5, Inner, true);
    Require(!Early.ReplyA && !Early.ReplyB && !Early.Ring, "early response");
    const Events First = S.Step(.2, Inner, false);
    Require(First.ReplyA && !First.ReplyB && !S.Finished(), "first reply");
    const Events Last = S.Step(.86, Inner, false);
    Require(!Last.ReplyA && Last.ReplyB && S.Finished(), "second reply");
    const Events More = S.Step(2, Outer, true);
    Require(!More.Ring && !More.ReplyA && !More.ReplyB, "duplicate ending");
    Sequence Shortcut;
    Require(Shortcut.Step(0, Inner, true).Ring, "inner bell without outer bell");
    Shortcut.Step(1.5,Inner,false);
    const Events Hitch=Shortcut.Step(1.5,Inner,false);
    Require(Hitch.ReplyA && !Hitch.ReplyB && !Shortcut.Finished() &&
        Shortcut.Answer==ReplyOne && Shortcut.ReplyStage()==1, "long frame skipped first reply");
    Shortcut.Step(3,Inner,false,0);
    Require(Shortcut.Answer==ReplyOne,"ran past unpresented reply");
    Require(!Shortcut.Step(.849,Inner,false,1).ReplyB, "early second attack");
    Require(Shortcut.Step(.002,Inner,false,1).ReplyB && Shortcut.Answer==ReplyTwo, "missing second");
    Require(!Shortcut.Step(40.,Inner,true,1).ReplyB && Shortcut.Answer==ReplyTwo, "repeat on freeze");
    Shortcut.Step(1.,Inner,false,2);
    Require(Shortcut.ReplyStage()==2 && Shortcut.Answer>FifthOn,"failed to resume");

    Sequence Log;
    int Frames=0;
    for(int J=0;J<=540;++J){
        Point P=Mix(SaltHarbor::Start,Outer,J/540.);
        if(Inspectable(P)==Relief){
            ++Frames;
            Log.Step(.02,P,true);
        }
    }
    Require(Frames>48 && Log.Reading==Relief && !Log.HasRung,"missed register while sprinting");
    Log.Step(4.6,{48,24},false);
    Require(Log.Reading==NoneFound && Log.Notes==Relief,"bad note expiry");
    Log.Step(.1,{48,24},true);
    Require(Log.Compared() && Log.Reading==Gauge,"gauge not linked");
    for(int Side:{-1,1}) Require(Inspectable({99,31+Side*7.76})==Station,"dock register");
    Require(Log.Step(.01,Inner,true).Ring && Log.Reading==NoneFound,"reading blocked bell");
    std::printf("PASS: 1.5 to 3 s hitch, ACK fences, observations, %.1f m approach prompt.\n",Frames*.1);

}
}

int main()
{
    CheckGeometry();
    CheckStory();
    std::printf("PASS: %zu boxes, walkable detour, 2001 boat samples, bell sequence.\n", Blocks.size());
}
