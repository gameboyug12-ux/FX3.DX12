import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parents[2] / "tools" / "xwepak.py"


class XWePakSmokeTests(unittest.TestCase):
    def run_cli(self, *args):
        return subprocess.run([sys.executable, str(TOOL), *map(str, args)],
                             check=True, capture_output=True, text=True)

    def test_pack_verify_list_unpack_and_split_volumes(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            source = root / "source"
            source.mkdir()
            (source / "hello.txt").write_text("hello XWePak\n", encoding="utf-8")
            nested = source / "assets"
            nested.mkdir()
            (nested / "blob.bin").write_bytes(bytes(range(256)) * 32)
            package = root / "build" / "content.xwepak"
            package.parent.mkdir()
            self.run_cli("pack", source, package, "--split-size", "4096")
            first = Path(str(package) + ".part001")
            self.assertTrue(first.exists())
            self.run_cli("verify", first)
            listing = self.run_cli("list", first).stdout
            self.assertIn("hello.txt", listing)
            out = root / "installed"
            self.run_cli("unpack", first, out)
            self.assertEqual((out / "hello.txt").read_text(encoding="utf-8"),
                             "hello XWePak\n")
            self.assertEqual((out / "assets" / "blob.bin").read_bytes(),
                             (nested / "blob.bin").read_bytes())


if __name__ == "__main__":
    unittest.main()
