import io
import json
import unittest
import tempfile
from pathlib import Path
from zipfile import ZipFile
from tools.apks_inventory import inventory


def pack(files):
    out=io.BytesIO()
    with ZipFile(out,'w') as z:
        for name,data in files.items():
            z.writestr(name,data)
    return out.getvalue()


class Inventory(unittest.TestCase):
    def test_split(self):
        base=pack({'AndroidManifest.xml':'com.njj.mactivepro'.encode('utf-16le'),
                   'classes.dex':b'opaque 000001ff-3c17-d293-8e48-14fe2e4da212'})
        lib=pack({'lib/arm64/libgojni.so':b'fake_whatsmeow','assets/fake.ufw':b'abc'})
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'sample.apks'
            path.write_bytes(pack({'base.apk':base,'arm.apk':lib}))
            report=inventory(path)
            self.assertEqual(len(report['apks']),2)
            output=json.dumps(report)
            for marker in ('pacote','NJY','WhatsApp','Go','.ufw'):
                self.assertIn(marker,output)
            self.assertNotIn('fake',output)

    def test_invalid(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'empty.zip'
            path.write_bytes(pack({}))
            with self.assertRaises(ValueError):
                inventory(path)

class TextInventory(unittest.TestCase):
    def test_report(self):
        from tools.inventory_report import report
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'sample.txt'
            digest='0'*64
            head=f'== test.xapk  (128 bytes, sha256={digest})\n   base.apk  80 bytes\n'
            child=f'  == base.apk  (80 bytes, sha256={digest})\n     lib/arm/libjl_opus.so  10 bytes'
            path.write_text(head+child)
            self.assertEqual(report(path)['jl_libraries'],['libjl_opus.so'])
            path.write_text(head+child.replace('80 bytes','90 bytes'))
            with self.assertRaises(ValueError):
                report(path)
