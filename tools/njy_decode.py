#!/usr/bin/env python3
"""NJY offline. Entradas aceitas e limites em docs/protocolo-njy.md."""
import argparse
import collections
import json
import re
import sys

CTRL = {1: "READ", 2: "WRITE", 3: "SYNC", 4: "RESPONSE"}

CMD = {
    11: "ALERT_MSG (notificacao)", 33: "SHUTDOWN", 34: "REBOOT", 35: "RESET",
    36: "LOW_POWER_SHUTDOWN", 60: "PRODUCT_ID", 61: "TP_VER",
    62: "FIRMWARE_VER", 63: "UI_VER", 65: "USER_INFO", 66: "UNIT_SYSTEM",
    67: "DATE_TIME", 68: "TIME_MODE", 69: "TEMP_UNIT", 70: "LANGUAGE",
    71: "TIME_STYLE", 72: "BAT (bateria)", 73: "TARGET_STEP",
    76: "NOTIFICATIONS (config)", 77: "DISPLAY_TIME", 78: "BAND_CONFIG",
    84: "RAISE_WRIST", 85: "DISTURB", 86: "LONG_SIT", 87: "DRINK_WATER",
    88: "WASH_HAND", 89: "SCHEDULE", 90: "ALARM", 100: "TAKE_PHOTO",
    101: "CTRL_MUSIC", 102: "BAND_CONFIG1", 103: "PHONE_SYSTEM_TYPE",
    105: "APP_REQUEST_SYNC", 106: "FIND_PHONE", 108: "QR_CODE (tipo<10)",
    109: "QR_CODE (tipo>=10)", 111: "ANDROID_PHONE_CTRL", 112: "UNBIND",
    121: "DEVICE_FUN (capacidades)", 122: "WATCH_CALL_INFO",
    130: "RECORD_LIST", 133: "VOICE (assistente/transcricao)",
    203: "RECORD_DL_START", 204: "RECORD_DL_DATA/ACK", 205: "RECORD_DL_END",
}

NOTIF_TYPE = {0: "generico", 4: "Messenger", 6: "WhatsApp", 7: "WeChat",
              10: "Instagram", 11: "Facebook"}


def frame(cmd, ctrl, payload=b''):
    if ctrl not in CTRL or len(payload) > 255:
        raise ValueError("controle ou tamanho")
    return bytes([188, cmd, ctrl, len(payload)]) + payload + bytes([sum(payload) % 256])


def payload_info(cmd, ctrl, p):
    """Somente após validar enquadramento e soma. Não infere direção por opcode."""
    if ctrl == 1:
        return {"pedido": True}
    if cmd in (60, 61, 62, 63):
        if not p or not all(32 <= c < 127 for c in p):
            raise ValueError("identificação ASCII inválida")
        return {"valor": p.decode('ascii')}
    if cmd == 72:
        if not p or p[0] > 100:
            raise ValueError("bateria fora do intervalo")
        return {"percentual_presumido": p[0]}
    if cmd in (67, 103):
        if len(p) != (4 if cmd == 67 else 1):
            raise ValueError("tamanho incompatível")
        return {("epoch_local" if cmd == 67 else "phone_type"): int.from_bytes(p, 'little')}
    if cmd == 121:
        if len(p) < 9:
            raise ValueError("capacidades incompletas")
        h, w, ph, pw = [int.from_bytes(p[i:i+2], 'little') for i in range(0, 8, 2)]
        return dict(altura_le=h, altura_app=p[0] | p[6] << 8, largura=w,
                    preview_h=ph, preview_w=pw, lcd=p[8], flags=p[9:37].hex(),
                    extras=p[37:].hex())
    if cmd == 11:
        if len(p) < 3:
            raise ValueError("notificação incompleta")
        t, a, b = p[:3]
        if a > 98 or not 1 <= b <= 100 or len(p) != 5+a+b or p[3+a:5+a] != b': ':
            raise ValueError("título ou corpo inconsistente")
        return dict(tipo=t, app_provavel=NOTIF_TYPE.get(t, '?'),
                    titulo=p[3:3+a].decode(), texto=p[5+a:].decode())
    if cmd in (108, 109):
        if not 2 <= len(p) <= 231:
            raise ValueError("tamanho QR")
        return {"tipo_cartao": p[0], "bytes": len(p)-1}
    if cmd == 133:
        if not p or p[0] > 4:
            raise ValueError("subtipo de voz desconhecido")
        sub = p[0]
        if sub == 0:
            return {"suporte": list(p[1:])}
        if sub == 1 and len(p) == 3 and p[1] in (0, 1):
            return {"status": p[1], "sessao": p[2]}
        if sub == 2 and len(p) > 2:
            return {"id": p[1], "bytes_opus_presumido": len(p)-2}
        if sub in (3, 4) and 5 <= len(p) <= 203 and len(p) % 2 and 1 <= p[1] <= 3 and p[2] <= p[1]:
            block = p[3:]
            codec = 'utf-16' if block.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-16-le'
            info = dict(subtipo=sub, total=p[1], indice=p[2], codec=codec)
            try:
                info["texto_bloco"] = block.decode(codec)
            except UnicodeDecodeError:
                info["aviso"] = "UTF-16 incompleto ou inválido"
            return info
        raise ValueError("formato de voz incompatível")
    if cmd in (203, 204):
        if len(p) < 4:
            raise ValueError("gravador sem tamanho ou offset")
        return {("tamanho" if cmd == 203 else "offset"): int.from_bytes(p[:4], 'little'),
                "bytes_restantes": len(p)-4}
    return {}


HEX = re.compile(r'(?:0x)?[0-9a-f]{2}(?:[\s:-]*(?:0x)?[0-9a-f]{2})*', re.I)
META = re.compile(r'(?:(?P<time>\d[\d.:T+Z-]*)\s+)?(?:(?P<conn>[\w.-]+)\s+)?'
                  r'(?P<direction>TX|RX|app->relogio|relogio->app|ff02|ff03)\s*[: ]\s*(?P<data>.+)', re.I)


def parse_line(line, fmt):
    line = line.strip().split('|')[0].rstrip()
    meta = {}
    if fmt == 'tsv' or (fmt == 'auto' and line.count('\t') == 3):
        ts, conn, direction, line = line.split('\t')
        if not conn or not ts or direction.lower() not in ('ff02', 'ff03', 'tx', 'rx'):
            raise ValueError
        meta = dict(time=ts, conn=conn, direction=direction.lower())
    elif fmt != 'hex':
        m = META.fullmatch(line)
        if m:
            meta = {k: v for k, v in m.groupdict().items() if v and k != 'data'}
            meta['direction'] = meta['direction'].lower()
            line = m['data']
        # Dump textual somente do valor ATT, com offset de 4 ou 8 dígitos.
        offset = re.fullmatch(r'([0-9a-fA-F]{4}(?:[0-9a-fA-F]{4})?):?  +(.+)', line)
        if offset:
            line = re.split(' {3,}', offset[2])[0]
    if len(line) > 16384 or not HEX.fullmatch(line):
        raise ValueError
    return meta, bytes.fromhex(re.sub('0[xX]|[ :-]', '', line))


def events(lines, fmt='auto', redact=False):
    streams = {}
    ids = {}

    def result(meta, status, **extra):
        if redact:
            meta = {k: v for k, v in meta.items() if k in ('line', 'direction')}
            extra = {k: v for k, v in extra.items() if k in ('cmd','ctrl','n','name','error','confidence')}
        return {**meta, 'status': status, **extra}

    def consume(buf, meta, final, current=None):
        while buf:
            if buf[0] != 188:
                n = buf.find(188)
                del buf[:n if n >= 0 else len(buf)]
                yield result(meta, 'ruido')
                continue
            if len(buf) < 4 or len(buf) < 5+buf[3]:
                if not final:
                    return
                yield result(meta, 'truncado')
                del buf[0]
                continue
            _, cmd, ctrl, size = buf[:4]
            p = bytes(buf[4:4+size])
            header = dict(cmd=cmd, ctrl=ctrl, n=size)
            if ctrl not in CTRL or sum(p) % 256 != buf[4+size]:
                yield result(meta, 'controle' if ctrl not in CTRL else 'checksum', **header)
                del buf[0]
                continue
            del buf[:5+size]
            header.update(name=CMD.get(cmd, '★ desconhecido'), confidence='tabela' if cmd in CMD else 'baixa')
            try:
                info = payload_info(cmd, ctrl, p)
            except (ValueError, UnicodeError) as e:
                yield result(meta, 'payload_invalido', error='UTF inválido' if isinstance(e, UnicodeError) else str(e), **header)
            else:
                yield result(meta, 'ok', payload=p.hex(' '), info=info, **header)
            meta = current or meta

    for no, line in enumerate(lines, 1):
        if not line.strip():
            continue
        try:
            m, data = parse_line(line, fmt)
        except ValueError:
            for buf, start in streams.values():
                yield from consume(buf, start, True)
            streams.clear()
            yield result({'line': no}, 'entrada_invalida')
            continue
        m['line'] = no
        key = (m.get('conn'), m.get('direction'))
        join = all(key)
        if join:
            ids.setdefault(key[0], len(ids)+1)
            if redact:
                m['direction'] = f"fluxo{ids[key[0]]}/{key[1]}"
        buf, start = streams.pop(key, (bytearray(), m))
        buf.extend(data)
        yield from consume(buf, start, not join, m)
        if buf:
            streams[key] = (buf, start if len(buf) > len(data) else m)
    for buf, start in streams.values():
        yield from consume(buf, start, True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    src = parser.add_mutually_exclusive_group()
    src.add_argument('file', nargs='?', type=argparse.FileType('r', encoding='utf-8'))
    src.add_argument('--hex', nargs='+')
    parser.add_argument('--format', choices=['auto', 'hex', 'tsv'], default='auto')
    for flag in ('strict', 'json', 'redact', 'summary'):
        parser.add_argument('--'+flag, action='store_true')
    args = parser.parse_args()
    lines = [' '.join(args.hex)] if args.hex else args.file or sys.stdin
    counts = collections.Counter()
    for row in events(lines, args.format, args.redact):
        counts[row['status']] += 1
        if not args.summary:
            print(json.dumps(row, ensure_ascii=False) if args.json else
                  ' | '.join(f'{k}={v}' for k,v in row.items()))
    if args.summary or not args.json:
        print(json.dumps(dict(counts)) if args.json else f'Resumo {dict(counts)}')
    return int(args.strict and (not counts or set(counts) != {'ok'}))


if __name__ == '__main__':
    sys.exit(main())
