"""Check the original wave payloads and the source project, without Unreal."""
import json
import struct
import wave
from pathlib import Path
from configparser import ConfigParser

plugin = Path('Plugins/SaltEcho')
rules = (plugin/'Source/SaltEcho/SaltEcho.Build.cs').read_text()
for name in ('HarborBell.wav', 'DistantReply.wav', 'Inbound.wav','Gravel.wav', 'Wade.wav', 'Clasp.wav', 'Breath.wav','Batten.wav','Cistern.wav'):
    path = plugin/'Resources'/name
    raw = path.read_bytes()
    with wave.open(str(path), 'rb') as w:
        assert w.getparams()[:3] == (1, 2, 44100)
        assert w.getcomptype() == 'NONE'
        assert struct.unpack_from('<I', raw, 40)[0] == len(raw)-44 == w.getnframes()*2
        assert raw[36:40] == b'data' and w.readframes(w.getnframes()) == raw[44:]
        assert name in rules
        print('PASS: %s mono PCM, %.2f s' % (name, w.getnframes()/44100.))
project = json.loads(Path('SaltEchoGame.uproject').read_text())
desc = json.loads((plugin/'SaltEcho.uplugin').read_text())
assert project['Modules'][0]['Name'] == 'SaltEchoGame'
assert desc['Modules'][0]['Name'] == 'SaltEcho'
assert any(p['Name']=='ProceduralMeshComponent' and p['Enabled'] for p in desc['Plugins'])
assert all(Path('Source/SaltEchoGame'+suffix+'.Target.cs').exists() for suffix in ('','Editor'))
engine = ConfigParser()
engine.read('Config/DefaultEngine.ini')
game = engine['/Script/EngineSettings.GameMapsSettings']
assert game['GameDefaultMap'] == '/Engine/Maps/Entry'
assert game['GlobalDefaultGameMode'] == '/Script/SaltEchoGame.EchoGameMode'
script = Path('Tools/Materials.py').read_text()
compile(script, 'Tools/Materials.py', 'exec')
print('PASS: project descriptor, module links, default map, Python syntax (UE API not executed)')
assert project['EngineAssociation'] == '5.4'
for target in ('SaltEchoGame','SaltEchoGameEditor'):
    config=Path('Source',target+'.Target.cs').read_text()
    assert 'EngineIncludeOrderVersion.Unreal5_4' in config
    assert 'BuildSettingsVersion.V5' in config
assert engine['/Script/LinuxTargetPlatform.LinuxTargetSettings']['+TargetedRHIs']=='SF_VULKAN_SM5'
print('PASS: UE 5.4 association, editor and game targets, Linux Vulkan SM5 profile')
