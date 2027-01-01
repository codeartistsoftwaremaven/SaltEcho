"""Re-export manually edited E geometry without regenerating it."""
import sys
from pathlib import Path
import bpy
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Export017 import export
if __name__=='__main__':
    scene,=[s for s in bpy.data.scenes if s.name.startswith('E |')]
    export(scene,sys.argv[sys.argv.index('--')+1])
