"""Test the version and graphics gates without claiming a real editor run."""
import importlib.util
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from contextlib import redirect_stdout
from io import StringIO

spec = importlib.util.spec_from_file_location("preflight", "Tools/preflight.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class Gates(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(dir="Saved")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.ver = self.root / "Engine/Build/Build.version"
        for file in ("Engine/Build/BatchFiles/Linux/Build.sh", "Engine/Binaries/Linux/UnrealEditor"):
            p = self.root / file
            p.parent.mkdir(parents=True)
            p.touch(mode=0o700)
        self.ver.write_text('{"MajorVersion":5,"MinorVersion":4,"PatchVersion":4}')

    def run_gate(self, action, kernel="4.4.0", libc="2.23", uid=1000):
        with patch.dict(module.os.environ, {"UE_ROOT":str(self.root), "DISPLAY":"", "WAYLAND_DISPLAY":""}), \
                patch.object(module.platform, "release", return_value=kernel), \
                patch.object(module.os, "confstr", return_value="glibc "+libc), \
                patch.object(module.os, "geteuid", return_value=uid), \
                patch.object(module.subprocess, "check_output", side_effect=OSError), \
                patch.object(module.ctypes, "CDLL", side_effect=OSError), redirect_stdout(StringIO()):
            return module.diagnose(action)

    def test_headless_and_play(self):
        self.assertEqual(self.run_gate("smoke"), 0)
        self.assertEqual(self.run_gate("play"), 1)

    def test_incompatible_engine(self):
        self.ver.write_text('{"MajorVersion":5,"MinorVersion":5}')
        self.assertEqual(self.run_gate("build"), 1)

    def test_requirements(self):
        self.assertEqual(self.run_gate("check", uid=0), 1)
        self.assertEqual(self.run_gate("check", kernel="2.6.32"), 1)
        self.assertEqual(self.run_gate("check", libc="2.16"), 1)

if __name__ == "__main__":
    unittest.main()
