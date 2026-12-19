import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "bluetooth"))
import njy


class Tests(unittest.TestCase):
    def test_vectors(self):
        # vetor de Watchinese tests/test_njy.py
        self.assertEqual(njy.notification("Test", "hello").hex(), "bc0b020e030405546573743a2068656c6c6f1a")
        self.assertEqual(njy.read_request(0x3E).hex(), "bc3e01010000")

    def test_real_reply(self):
        cmd, payload = njy.parse(bytes.fromhex("bc3e030c4e4a2d4c46482d322e302e35bf"))
        self.assertEqual((cmd, payload), (0x3E, b"NJ-LFH-2.0.5"))
        self.assertIsNone(njy.parse(b"\xbc\x3e\x03\x0c"))

    def test_allowlist(self):
        for cmd in (0x3E, 0x3C, 0x3F, 0x48, 0x79):
            njy.check(njy.read_request(cmd))
        for cmd in (0, 0x43, 0x67, 0x4C, 0x70, 200, 201, 202):
            for control in (1, 2):
                with self.assertRaises(PermissionError):
                    njy.check(njy.frame(cmd, control, b"\x00"))
        with self.assertRaises(PermissionError):
            njy.check(njy.frame(0x3E, 2, b"\x00"))


if __name__ == "__main__":
    unittest.main()
