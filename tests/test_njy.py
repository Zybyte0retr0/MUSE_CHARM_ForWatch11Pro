import json
import subprocess
import sys
import unittest
from tools.njy_decode import frame, parse_line, events


def rows(*lines, **kw):
    return list(events([x.hex() if isinstance(x, bytes) else x for x in lines], **kw))


class Decoder(unittest.TestCase):
    version = bytes.fromhex('bc3e040c4e4a2d4c46482d322e302e35bf')
    alert = frame(11, 2, b'\x06\x02\x08CZ: TESTE123')

    def test_version(self):
        self.assertEqual(frame(62,4,b'NJ-LFH-2.0.5'), self.version)
        self.assertEqual(rows(self.version)[0]['info']['valor'], 'NJ-LFH-2.0.5')

    def test_read(self):
        self.assertEqual(rows('BC 3E 01 01 00 00')[0]['info'], {'pedido':True})

    def test_min(self):
        self.assertEqual(rows('bc:e0:03:00:00')[0]['n'],0)

    def test_max(self):
        self.assertEqual(rows(frame(254,3,bytes(range(255))))[0]['n'],255)
        with self.assertRaises(ValueError):
            frame(1,4,bytes(256))

    def test_checksum(self):
        got = rows(self.version[:-1]+b'\xff')[0]
        self.assertEqual(got['status'],'checksum')
        self.assertNotIn('info',got)

    def test_truncated(self):
        self.assertEqual(rows('bc 3e 01')[0]['status'],'truncado')

    def test_concat(self):
        self.assertEqual([x['cmd'] for x in rows(self.version+self.alert)],[62,11])

    def test_inner(self):
        self.assertEqual(len(rows(frame(230,2,self.version))),1)

    def test_resync(self):
        for prefix in (b'\xbc\x00\x01\xff', b'\xbc\x23\x01\x00\xff', b'\xff'):
            self.assertEqual(rows(prefix+self.alert)[-1]['cmd'],11)

    def test_unknown(self):
        self.assertIn('★',rows(frame(220,4))[0]['name'])

    def test_meta(self):
        self.assertEqual(rows('12:34:56.003 RX 0xBC:0x3E:01:01:00:00 | ABCDEF')[0]['time'],'12:34:56.003')

    def test_dump(self):
        self.assertEqual(rows('0000  bc 3e 01 01 00 00    ABCDEF')[0]['status'],'ok')

    def test_invalid(self):
        self.assertEqual(rows('foo 0xbc;bad')[0]['status'],'entrada_invalida')

    def test_caps(self):
        got = rows(frame(121,4,bytes.fromhex('e0019a010800020001')))[0]['info']
        self.assertEqual((got['altura_le'],got['altura_app'],got['largura']),(480,736,410))

    def test_alert(self):
        got=rows(self.alert)[0]['info']
        self.assertEqual((got['tipo'],got['texto']),(6,'TESTE123'))

    def test_bad_alert(self):
        self.assertEqual(rows(frame(11,2,b'\x06\xff\x01: x'))[0]['status'],'payload_invalido')

    def test_opus(self):
        self.assertEqual(rows(frame(133,3,b'\x02\x09\xbc\0'))[0]['info']['bytes_opus_presumido'],2)

    def test_text(self):
        self.assertEqual(rows(frame(133,2,b'\x03\x01\x01'+'Olá'.encode('utf-16-le')))[0]['info']['texto_bloco'],'Olá')

    def test_frags(self):
        part=self.version.hex()
        got=rows('1\ta\tff03\t'+part[:8], '2\tb\tff03\t'+part, '3\ta\tff02\tbc3e01010000','4\ta\tff03\t'+part[8:]+part)
        self.assertEqual([r['time'] for r in got],['2','3','1','4'])

    def test_corrupt_gap(self):
        self.assertFalse(any(r['status']=='ok' for r in rows('1 a RX bc3e','?','2 a RX 01010000')))

    def test_redact(self):
        s=json.dumps(rows('12:56 user123 RX '+self.alert.hex(),redact=True))
        for value in ('user123','TESTE123','12:56','payload','info'):
            self.assertNotIn(value,s)

    def test_cli(self):
        cmd=[sys.executable,'tools/njy_decode.py','--strict','--json','--summary']
        for data,code in [('bc',1),('bc3e01010000',0),('',1)]:
            p=subprocess.run(cmd,input=data,text=True,capture_output=True)
            self.assertEqual(p.returncode,code)
            json.loads(p.stdout)
