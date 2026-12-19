"""CEZBYTE CHARM - diagnóstico Bluetooth LE somente leitura.

Faz: escanear, conectar, listar serviços e ler apenas Device Information, bateria e GAP.
Nunca faz: escrever, assinar notificações, parear, atualizar.
"""
import argparse
import asyncio
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

BASE = "-0000-1000-8000-00805f9b34fb"


def u16(short):
    return f"0000{short}{BASE}"


# Só anota o que tem fonte (ver research/findings.md).
KNOWN = {
    u16("1800"): "Generic Access (SIG)",
    u16("1801"): "Generic Attribute (SIG)",
    u16("180a"): "Device Information (SIG)",
    u16("180f"): "Battery (SIG)",
    u16("1812"): "HID (SIG)",
    u16("2a00"): "Device Name",
    u16("2a19"): "Battery Level",
    u16("2a23"): "System ID",
    u16("2a24"): "Model Number",
    u16("2a25"): "Serial Number",
    u16("2a26"): "Firmware Revision",
    u16("2a27"): "Hardware Revision",
    u16("2a28"): "Software Revision",
    u16("2a29"): "Manufacturer Name",
    u16("2a50"): "PnP ID",
    u16("ae00"): "JieLi RCSP (Fogg docs)",
    u16("ae01"): "JieLi RCSP write (Fogg docs)",
    u16("ae02"): "JieLi RCSP notify (Fogg docs)",
    "6e400001-b5a3-f393-e0a9-e50e24dcca9e": "Nordic UART",
    "65e6635d-174a-4af0-805e-d1eded7c2a63": "Muse musegadgets",
    "7fdd3d1c-38ea-46cf-8b46-314ecf5f240c": "Muse Link setup",
}

READABLE = {u16(x) for x in ("2a00", "2a19", "2a23", "2a24", "2a25", "2a26", "2a27", "2a28", "2a29", "2a50")}
PRIVATE = {u16("2a23"), u16("2a25")}  # identificam o seu aparelho; ocultos no relatório


def annotate(uuid):
    return KNOWN.get(uuid.lower(), "desconhecido (provável fabricante)")


def hints(service_uuids):
    """Pistas objetivas a partir dos serviços. Ausência não prova nada."""
    s = {u.lower() for u in service_uuids}
    out = []
    if u16("ae00") in s:
        out.append("Serviço AE00 presente: forte indício de chip JieLi (não revela o modelo).")
    if "6e400001-b5a3-f393-e0a9-e50e24dcca9e" in s:
        out.append("Nordic UART presente: compatível com o canal SMA documentado pelo Fogg.")
    if "65e6635d-174a-4af0-805e-d1eded7c2a63" in s:
        out.append("O aparelho já anuncia o serviço Muse (inesperado para o firmware original).")
    elif s:
        out.append("Sem serviço Muse: o app Muse não consegue usar este firmware como gadget.")
    return out


def matches(name, wanted):
    return bool(name) and wanted.lower() in name.lower()


def to_markdown(r):
    lines = [f"# Relatório BLE - {r['name']}", "", f"Data: {r['timestamp']}", f"Endereço: {r['address']}",
             f"RSSI: {r['rssi']} dBm", f"MTU: {r.get('mtu', '-')}", "", "## Anúncio",
             f"- Serviços anunciados: {', '.join(r['adv_services']) or 'nenhum'}",
             f"- Manufacturer data: {r['manufacturer_data'] or 'nenhum'}", "", "## Serviços GATT"]
    for svc in r["services"]:
        lines.append(f"- `{svc['uuid']}` - {svc['label']}")
        for c in svc["characteristics"]:
            value = f" = `{c['value']}`" if "value" in c else ""
            lines.append(f"  - `{c['uuid']}` - {c['label']} [{', '.join(c['properties'])}]{value}")
    if not r["services"]:
        lines.append("- (não foi possível listar)")
    lines += ["", "## Pistas", *[f"- {h}" for h in r["hints"]]]
    if r["errors"]:
        lines += ["", "## Erros", *[f"- {e}" for e in r["errors"]]]
    return "\n".join(lines) + "\n"


def decode(raw):
    try:
        text = bytes(raw).decode("utf-8").rstrip("\0")
    except UnicodeDecodeError:
        return bytes(raw).hex()
    return text if text.isprintable() else bytes(raw).hex()


async def inspect(device, adv):
    from bleak import BleakClient

    report = {
        "timestamp": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "name": adv.local_name or device.name, "address": device.address, "rssi": adv.rssi,
        "adv_services": list(adv.service_uuids),
        "manufacturer_data": {f"0x{k:04x}": v.hex() for k, v in adv.manufacturer_data.items()},
        "services": [], "errors": [],
    }
    try:
        async with BleakClient(device, timeout=20) as client:
            report["mtu"] = client.mtu_size
            for svc in client.services:
                entry = {"uuid": svc.uuid, "label": annotate(svc.uuid), "characteristics": []}
                for ch in svc.characteristics:
                    c = {"uuid": ch.uuid, "label": annotate(ch.uuid), "properties": list(ch.properties)}
                    if ch.uuid.lower() in READABLE and "read" in ch.properties:
                        try:
                            raw = await client.read_gatt_char(ch)
                            if ch.uuid.lower() in PRIVATE:
                                c["value"] = "(oculto)"
                            elif ch.uuid.lower() == u16("2a19") and raw:
                                c["value"] = f"{raw[0]}%"
                            else:
                                c["value"] = decode(raw)
                        except Exception as e:  # leitura protegida etc.: registrar e seguir
                            report["errors"].append(f"leitura {ch.uuid}: {e}")
                    entry["characteristics"].append(c)
                report["services"].append(entry)
    except Exception as e:
        report["errors"].append(f"conexão: {type(e).__name__}: {e}")
    report["hints"] = hints(report["adv_services"] + [s["uuid"] for s in report["services"]])
    return report


async def main(args):
    from bleak import BleakScanner

    print(f"Escaneando por {args.seconds}s...")
    found = await BleakScanner.discover(timeout=args.seconds, return_adv=True)
    for device, adv in sorted(found.values(), key=lambda p: -p[1].rssi):
        name = adv.local_name or device.name
        if name:
            print(f"  {adv.rssi:4} dBm  {device.address}  {name}")

    targets = [(d, a) for d, a in found.values()
               if (args.address and d.address.lower() == args.address.lower())
               or (not args.address and matches(a.local_name or d.name, args.name))]
    if not targets:
        print(f"\nNenhum aparelho com '{args.address or args.name}'. Veja docs/passo-01-bluetooth.md (seção 'Deu errado').")
        return 1
    device, adv = max(targets, key=lambda p: p[1].rssi)
    print(f"\nInspecionando {adv.local_name or device.name} ({device.address}), somente leitura...")
    report = await inspect(device, adv)

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    stem = out / datetime.now().strftime("ble-%Y%m%d-%H%M%S")
    stem.with_suffix(".json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    stem.with_suffix(".md").write_text(to_markdown(report), encoding="utf-8")
    print(to_markdown(report))
    print(f"Salvo em {stem}.json e .md")
    return 0 if report["services"] else 2


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace")
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--name", default="ultron", help="trecho do nome Bluetooth (padrão: ultron)")
    p.add_argument("--address", help="endereço exato, se o nome não aparecer")
    p.add_argument("--seconds", type=float, default=12)
    p.add_argument("--out", default=str(Path(__file__).resolve().parents[2] / "reports"))
    sys.exit(asyncio.run(main(p.parse_args())))
