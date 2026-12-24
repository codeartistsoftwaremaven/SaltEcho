"""Report UE 5.4 host, build and graphics readiness separately. Read-only."""
import ctypes
import json
import os
import platform
import subprocess
import sys
from pathlib import Path


def version(value):
    return tuple(int(p) for p in value.split('.')[:2])


def check_vulkan(loader):
    """Test a minimal instance and enumerate adapters, even without a display."""
    class InstanceInfo(ctypes.Structure):
        _fields_ = [('sType', ctypes.c_uint32), ('pNext', ctypes.c_void_p),
                    ('flags', ctypes.c_uint32), ('app', ctypes.c_void_p),
                    ('n_layers', ctypes.c_uint32), ('layers', ctypes.c_void_p),
                    ('n_extensions', ctypes.c_uint32), ('extensions', ctypes.c_void_p)]

    for name in ('vkCreateInstance', 'vkEnumeratePhysicalDevices', 'vkDestroyInstance'):
        if not hasattr(loader, name):
            return 'no ' + name
    instance = ctypes.c_void_p()
    # VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO. All optional fields stay null.
    result = loader.vkCreateInstance(ctypes.byref(InstanceInfo(1)), None, ctypes.byref(instance))
    if result:
        return 'vkCreateInstance failed ({})'.format(result)
    try:
        count = ctypes.c_uint32()
        result = loader.vkEnumeratePhysicalDevices(instance, ctypes.byref(count), None)
        if result:
            return 'vkEnumeratePhysicalDevices failed ({})'.format(result)
        if not count.value:
            return 'no physical Vulkan device'
    finally:
        loader.vkDestroyInstance.restype = None
        loader.vkDestroyInstance(instance, None)
    return None


def diagnose(action):
    kernel = platform.release().split('-')[0]
    libc = os.confstr('CS_GNU_LIBC_VERSION').split()[-1]
    base = platform.machine() == 'x86_64' and version(kernel) >= (3, 0) and version(libc) >= (2, 17)
    print('HOST {} | {} kernel {} glibc {} (UE 5.4 minimum version checks only)'.format(
        'OK' if base else 'BLOCKED', platform.machine(), kernel, libc))
    errors = []
    root = os.environ.get('UE_ROOT')
    engine = Path(root, 'Engine') if root else None
    if not root:
        errors.append('UE_ROOT not set. Point it at an authorized Linux UE 5.4 installation.')
    else:
        try:
            entry = json.loads((engine/'Build/Build.version').read_text(encoding='utf-8'))
            if (entry['MajorVersion'], entry['MinorVersion']) != (5, 4):
                errors.append('Wrong engine version. Expected 5.4.x.')
            else:
                print('ENGINE 5.4.{}'.format(entry.get('PatchVersion', '?')))
        except (OSError, ValueError, KeyError):
            errors.append('Missing or invalid Engine/Build/Build.version.')
        if not (engine/'Build/BatchFiles/Linux/Build.sh').is_file():
            errors.append('Missing Linux Build.sh.')
        editor = engine/'Binaries/Linux/UnrealEditor'
        if not editor.is_file() or not os.access(str(editor), os.X_OK):
            errors.append('Missing executable Linux UnrealEditor.')
    if os.geteuid() == 0:
        errors.append('Run Unreal Editor as an unprivileged user in a writable working copy.')
    for path in (Path.cwd(), Path.home()):
        if not os.access(str(path),os.W_OK | os.X_OK):
            errors.append('Not writable: ' + str(path))
    for reason in errors:
        print('BUILD BLOCKED | ' + reason)

    graphics = []
    try:
        vulkan = ctypes.CDLL('libvulkan.so.1')
        issue = check_vulkan(vulkan)
        if issue:
            graphics.append(issue)
    except OSError:
        graphics.append('Vulkan loader unavailable')
    if not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY')):
        graphics.append('no graphical session')
    try:
        out = subprocess.check_output(['nvidia-smi', '--query-gpu=name,driver_version',
                                      '--format=csv,noheader'], timeout=6, universal_newlines=True,
                                      stderr=subprocess.DEVNULL)
        for row in sorted(set(out.strip().splitlines())):
            print('GPU | ' + row)
            if version(row.rsplit(',',1)[1].strip()) < (535,86):
                print('GPU WARNING | Below the UE 5.4 NVIDIA recommendation of 535.86.')
    except (OSError, ValueError, subprocess.SubprocessError, IndexError):
        print('GPU | NVIDIA driver information unavailable')
    if graphics:
        print('PLAY BLOCKED | ' + ', '.join(graphics))
    else:
        print('PLAY | Vulkan device and display present. UE feature support still untested.')
    if not base or errors or (action == 'play' and graphics):
        return 1
    print('BUILD | Preliminary checks passed. Engine binaries have not yet been launched.')
    return 0


if __name__ == '__main__':
    sys.exit(diagnose(sys.argv[1] if len(sys.argv) > 1 else 'check'))
