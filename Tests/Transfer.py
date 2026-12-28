#!/usr/bin/env python3
"""Salt Echo · 断渠上攀离线检查。改自 9e0567b 复查附件，适用于 0.13。
使用仓库 Tests/Skinned.cpp 的上攀姿态和 Lin.fbx，逐 0.1% 取样。
仅运行自己信任的仓库代码。Python 3.6+，C++14。无 UE 依赖。
"""
import argparse
import csv
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path.cwd()
INC = ROOT / 'Plugins/SaltEcho/Source/SaltEcho'


def validate():
    for path, markers in [
        (ROOT/'Source/SaltEchoGame/Lin.cpp', ['Ease((Haul-.16)/.116)', 'Ease(((Side<0?.644:.672)-Haul)/.117)']),
        (INC/'Public/SunkenStreet.h', ['B(58.725,Y0,-11.26,8.55,3.74,4.,Shale,true)', 'B(54.40,Y0,-9.35-.28*I,.12,2.94,.105', 'B(54.325,Y0,-9.35-.28*I,.06,.45,.054']),
        (ROOT/'Source/SaltEchoGame/Traverse.cpp', ['(High-5397.)*SaltHarbor::Ease((T-.65)/.35)', '1.66*SaltHarbor::Ease((T-.16)/.49)']),
    ]:
        compact = ''.join(path.read_text(encoding='utf-8').split())
        if any(mark not in compact for mark in markers):
            raise ValueError(f"需对照新版本更新检查公式，文件 {path}")


def source():
    # 直接重用项目单元测试里的运动学与蒙皮公式，替换帧循环和测量代码。
    test = (ROOT / 'Tests/Skinned.cpp').read_text(encoding='utf-8')
    prefix = test[:test.index('    int Fail=')]
    body = test[test.index('                const double Lift'):test.index('                        Hit|=P.X')]
    return prefix + r"""
    const double Initial=53.47;
    const int Dir=1;
    std::fprintf(stderr, "leg probes = %zu\n", Vertices.size());
    std::puts("progress,ik_left,ik_right,lowest_z_above_top_cm,nearest_solid_cm,nearest_top_cm,lowest_z_over_deck_cm");
    auto Pos=[](double x){return std::max(0.,x);};
    for(int step=500;step<=1000;++step){
        const double U=step*.001;
        const auto IK=[&](double End){
            return SaltHarbor::Ease((U-.16)/.116)*SaltHarbor::Ease((End-U)/.117);
        };
        double Lowest=999., Solid=999., Top=999., Over=999.;
""" + body.replace('bool Hit=false;', '') + r"""
                        // 距闭合轴对齐长方体的距离。简化场景与断渠中心线一致。
                        auto Box=[&](double X, double Z, double hx, double hy, double hz){
                            const double dx=Pos(std::abs(P.X-X)-hx),dy=Pos(std::abs(P.Y)-hy),dz=Pos(std::abs(P.Z-Z)-hz);
                            Solid=std::min(Solid,std::sqrt(dx*dx+dy*dy+dz*dz));
                        };
                        Box(58.725,-11.26,4.275,1.87,2.);
                        Box(53.585,-11.56,.865,1.87,.64);
                        for(int j=0;j<3;j++){
                            Box(54.40,-9.35-.28*j,.06,1.47,.0525);
                            Box(54.325,-9.35-.28*j,.03,.225,.027);
                        }
                        const double h=P.Z+9.26;
                        Lowest=std::min(Lowest,h);
                        const double x=std::max({54.45-P.X,P.X-63.,0.}),y=Pos(std::abs(P.Y)-1.87);
                        Top=std::min(Top,std::sqrt(x*x+y*y+h*h));
                        if(x==0. && y==0.)Over=std::min(Over,h);
                    }
                }
        std::printf("%.3f,%.6f,%.6f,%.5f,%.5f,%.5f,",U,IK(.644),IK(.672),100*Lowest,100*Solid,100*Top);
        if(Over<999.)std::printf("%.5f",100*Over);
        std::puts("");
    }
    return 0;
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--csv', type=Path, help='可选，另存全量 501 行。不覆盖已有文件。')
    args = parser.parse_args()
    validate()
    with tempfile.TemporaryDirectory() as folder:
        d = Path(folder)
        for rel in ('Saved/Surveyor/Lin.fbx','Tools/InspectLin.py'):
            (d/rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(str(ROOT/rel),str(d/rel))
        subprocess.run([sys.executable, '-B', 'Tools/InspectLin.py'], cwd=d, check=True)
        (d/'probe.cpp').write_text(source(), encoding='utf-8')
        subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++14', '-O2',
                        '-I'+str(INC/'Public'), '-I'+str(INC/'Private'), 'probe.cpp', '-o', 'probe'], cwd=d, check=True)
        raw = subprocess.check_output([str(d/'probe')], cwd=d, universal_newlines=True)
    rows = list(csv.DictReader(io.StringIO(raw)))
    if len(rows) != 501:
        raise ValueError('采样不完整')
    if args.csv:
        with args.csv.open('x', encoding='utf-8', newline='') as out:
            out.write(raw)
    late = [float(r['nearest_top_cm']) for r in rows if .555<=float(r['progress'])<=.90]
    assert late and max(late)<=5., max(late)
    print('  进度   左手IK  右手IK  最低点相对台面高度   距最近结构   距台面矩形  (cm)')
    for i in [0,15,40,110,132,157,180,210,240,250,310,340,360,400,450,500]:
        u,l,r,h,d,t,_ = rows[i].values()
        print(f'{float(u):6.1%}  {float(l):6.3f}  {float(r):6.3f}  {float(h):13.2f}  {float(d):10.2f}  {float(t):10.2f}')
    print('仅计算上攀中心线和腿靴采样顶点。IK 为程序支撑权重，不代表接触力。')

if __name__ == '__main__':
    main()
