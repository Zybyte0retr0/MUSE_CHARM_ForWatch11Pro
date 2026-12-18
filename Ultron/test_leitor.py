from playwright.sync_api import sync_playwright
from pathlib import Path
req=bytes.fromhex(next(l for l in Path("Consulta.txt").read_text().splitlines() if l.startswith('FEDC')))
assert len(req)==14 and req[:5]==bytes.fromhex('fe dc ba c0 03') and int.from_bytes(req[5:7],'big')==len(req)-8 and req[7]==37 and req[-2:]==b'\x01\xef'
assert int.from_bytes(req[8:12],'big')==sum(1<<x for x in [0,5,7,8,13])
def frame(data):
 b=bytes.fromhex(data)
 return 'fe dc ba 00 03 '+len(b).to_bytes(2,'big').hex()+' '+b.hex()+' ef'
valid=frame('00 25 02 00 13 03 05 20 05 03 07 01 02 04 08 01 00 01 05 0d 01 00 02 00')
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True)
 page=b.new_page(viewport={'width':375,'height':740})
 page.set_content(Path('Leitor.html').read_text())
 for data,check,err in [(valid[:29]+'\n'+valid[29:],'TX 256 · RX 512',False),(frame('00 25 04 08 00 01 01'),'Não',False),(frame('00 25 02 00 ef 03 0b aa bb'),'1 de 5',False),(req.hex(),'Esperada',True),(valid[:-2],'incompleta',True),(valid+valid,'extras',True),(frame('00 24'),'Sequência',True),(frame('02 25'),'status 2',True),(frame('00 25 05 08 01'),'truncado',True),(frame('00 25 02 05 01'),'Tamanho',True),(frame('00 25 02 00 01 02 00 01'),'duplicado',True),('x1','pares',True),(frame('00 25'),'Nenhum',True)]:
  page.fill('#dados',data);page.click('#ler');s=page.inner_text('#saida')
  assert check in s and ('AA BB' not in s) and (page.locator('#saida').get_attribute('class')=='erro')==err,s
  assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
  if 'TX' in s: print(s)
 page.click('#limpar');assert not page.input_value('#dados')
 b.close()
print('OK: pacote, 13 cenários e limpeza')
from allowlist import permitido
assert permitido(req)
assert not permitido(req[:-1]) and not permitido(req+b'\0')
for i in range(len(req)):
    for value in range(256):
        if req[i]!=value:
            assert not permitido(req[:i]+bytes([value])+req[i+1:])
print('OK: lista RCSP, 3570 mutações rejeitadas offline')
