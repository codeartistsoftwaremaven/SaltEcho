"""Bake Quaternius UAL Standard motion as component-plane angles for the field rig."""
from pathlib import Path
import bpy,math

base=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(base/'Art/Field12/library.glb'))
rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
rig.animation_data.use_nla=False
scene=bpy.context.scene
def sample(action):
    rig.animation_data.action=action
    lo,hi=action.frame_range
    def angle(a,b):
        delta=(rig.matrix_world@rig.pose.bones[b].head)-(rig.matrix_world@rig.pose.bones[a].head)
        return math.degrees(math.atan2(-delta.y,-delta.z))
    frames=[]
    for j in range(48):
        f=lo+(hi-lo)*j/48
        scene.frame_set(int(f),subframe=f-int(f))
        row=[]
        for s in ['_l','_r']:
            for a,b,c in [('thigh','calf','foot'),('upperarm','lowerarm','hand')]:
                u=angle(a+s,b+s)
                v=angle(b+s,c+s)
                row.extend((u,(v-u+180)%360-180))
        frames.append(row)
    print('CLIP',action.name,lo,hi,[(round(min(x)),round(max(x))) for x in zip(*frames)])
    return frames

out=base/'Source/SaltEchoGame/FieldClips.inl'
with out.open('w') as f:
    print('// Tools/Retarget.py | Quaternius UAL Standard CC0 | thigh, knee, upper arm, elbow L then R (centidegrees)',file=f)
    print('static constexpr short FieldMotion[3][48][8]={',file=f)
    for name in ['Idle_Loop','Walk_Loop','Jog_Fwd_Loop']:
        clip=next(a for a in bpy.data.actions if a.name.startswith(name))
        frames=sample(clip)
        if name!='Idle_Loop':
            # Align peak left thigh flexion with the distance-based stride oscillator.
            k=max(range(48),key=lambda j:frames[j][0])-12
            frames=frames[k:]+frames[:k]
        print('    { // '+name,file=f)
        for row in frames:print('        {'+','.join(str(round(x*100)) for x in row)+'},',file=f)
        print('    },',file=f)
    print('};',file=f)
