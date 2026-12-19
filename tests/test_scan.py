import asyncio
import re
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace as NS
from unittest import mock

SRC = Path(__file__).resolve().parents[1] / "tools" / "bluetooth" / "cezbyte_scan.py"
sys.path.insert(0, str(SRC.parent))
import cezbyte_scan as s


class FakeClient:
    """Falha de propósito em qualquer método além de ler."""
    mtu_size = 185
    services = [NS(uuid=s.u16("180a"), characteristics=[
        NS(uuid=s.u16("2a26"), properties=["read"]),
        NS(uuid=s.u16("2a25"), properties=["read"]),
        NS(uuid=s.u16("2a27"), properties=["read"]),
    ]), NS(uuid=s.u16("ae00"), characteristics=[NS(uuid=s.u16("ae02"), properties=["read", "notify"])])]
    reads = []

    def __init__(self, *a, **k):
        pass

    async def __aenter__(self):
        return self

    async def __aexit__(self, *a):
        return False

    async def read_gatt_char(self, ch):
        self.reads.append(ch.uuid)
        if ch.uuid == s.u16("2a27"):
            raise PermissionError("exige criptografia")
        return b"NJ-A-LFH-2.0.5\0"


class Tests(unittest.TestCase):
    def test_no_write_paths_in_source(self):
        code = SRC.read_text(encoding="utf-8")
        self.assertIsNone(re.search(r"write_gatt|start_notify|\.pair\(|unpair|write_without", code))

    def test_inspect_reads_only_allowlist_and_redacts(self):
        adv = NS(local_name="Ultron", rssi=-50, service_uuids=[], manufacturer_data={0x05D6: b"\x01\x02"})
        with mock.patch.dict(sys.modules, {"bleak": NS(BleakClient=FakeClient)}):
            r = asyncio.run(s.inspect(NS(address="AA:BB", name="Ultron"), adv))
        self.assertNotIn(s.u16("ae02"), FakeClient.reads)
        values = [c.get("value") for c in r["services"][0]["characteristics"]]
        self.assertEqual(values, ["NJ-A-LFH-2.0.5", "(oculto)", None])
        self.assertIn("exige criptografia", r["errors"][0])
        self.assertTrue(any("JieLi" in h for h in r["hints"]))
        md = s.to_markdown(r)
        self.assertIn("NJ-A-LFH-2.0.5", md)
        self.assertIn("0x05d6", md)

    def test_matches_and_hints(self):
        self.assertTrue(s.matches("ULTRON", "ultron"))
        self.assertFalse(s.matches(None, "ultron"))
        self.assertEqual(s.hints([]), [])
        self.assertEqual(s.decode(b"\x00\x01"), "0001")


if __name__ == "__main__":
    unittest.main()
