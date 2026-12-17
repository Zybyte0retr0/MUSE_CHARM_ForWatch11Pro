"""Uso: python3 inspecionar.py arquivo.zip > mapa.txt. Nenhum arquivo é extraído."""
import hashlib
import re
import sys
from zipfile import ZipFile

with open(sys.argv[1], 'rb') as source:
    digest = hashlib.sha256()
    for block in iter(lambda: source.read(1048576), b''):
        digest.update(block)
print('SHA256', digest.hexdigest())
print('Inventário estático. Condições #if não avaliadas. Nomes e macros não identificam a placa física.')
with ZipFile(sys.argv[1]) as archive:
    count = 0
    budget = 24 * 1024 * 1024
    for entry in archive.infolist():
        path = entry.filename.replace('\\', '/')
        lower = '/' + path.lower()
        if lower.endswith(('.ufw', '/isd_config.ini')) or (
            lower.endswith('.c') and ('/touch_panel/' in lower or '/lcd_drive/' in lower)):
            print('Arquivo', ascii(path), entry.file_size)
        board = '/apps/watch/board/' in lower and lower.endswith(('board_config.h', '_cfg.h'))
        if not (board or lower.endswith('/makefile') or ('sh8601' in lower and lower.endswith('.c'))):
            continue
        if entry.file_size > min(budget, 2097152):
            print('Ignorado por tamanho', ascii(path))
            continue
        budget -= entry.file_size
        text = archive.read(entry).decode('utf-8', 'replace')
        if board:
            count += 1
        if not board and lower.endswith('/makefile') and 'pi32' not in text.lower():
            continue
        print('\nFonte', ascii(path))
        text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m[0].count('\n'), text, flags=re.S)
        for n, line in enumerate(text.splitlines(), 1):
            line = line.split('//')[0].strip()
            if re.match(r'#\s*define\s+(CONFIG_BOARD_|CONFIG_FLASH_SIZE\b|LCD_[WH]\b|TCFG_(LCD_|TP_|TOUCH_USER_IIC|SW_I2C0_|RDEC_KEY_|RDEC0_ECODE|IOKEY0\b|IOKEY_ENABLE|SPI_LCD|TFT_LCD))', line) or re.match(r'(TOOL_DIR|POST_SCRIPT)\s*[:?]?=', line):
                print(n, ascii(' '.join(line.split())[:150]))
    print('Cabeçalhos de placas watch analisados:', count)
    if not count:
        sys.exit('Nenhum cabeçalho watch reconhecido. Verifique a estrutura ou se há arquivos compactados internos.')
