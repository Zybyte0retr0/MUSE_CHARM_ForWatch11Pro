"""Vetores locais do CezWare. Apenas codificação e validação, sem rádio."""
SERVICE = "000001ff-3c17-d293-8e48-14fe2e4da212"
TX = "0000ff02-0000-1000-8000-00805f9b34fb"
RX = "0000ff03-0000-1000-8000-00805f9b34fb"
READS = {0x3E: "firmware", 0x3C: "produto", 0x3F: "UI", 0x48: "bateria", 0x79: "funções"}
NOTIFY, SMS = 0x0B, 3


def frame(cmd, control, payload):
    return bytes([0xBC, cmd, control, len(payload)]) + payload + bytes([sum(payload) & 0xFF])


def read_request(cmd):
    return frame(cmd, 1, b"\x00")


def notification(title, content):
    if not content.strip():
        raise ValueError("conteúdo vazio")
    head = title.encode()[:98].decode(errors="ignore").encode() + b": "
    body = content.encode()[:100].decode(errors="ignore").encode()
    return frame(NOTIFY, 2, bytes([SMS, len(head) - 2, len(body)]) + head + body)


def check(packet):
    """Última barreira antes do rádio: recusa tudo que não está na lista."""
    if not parse(packet):
        raise PermissionError("quadro inválido")
    cmd, control = packet[1], packet[2]
    if control == 1 and cmd in READS and packet == read_request(cmd):
        return packet
    if control == 2 and cmd == NOTIFY:
        return packet
    raise PermissionError(f"comando não autorizado: {packet.hex(' ')}")


def parse(data):
    ok = len(data) >= 5 and data[0] == 0xBC and len(data) == data[3] + 5 and sum(data[4:-1]) & 0xFF == data[-1]
    return (data[1], data[4:-1]) if ok else None

