"""Somente validação offline do único pacote do guia. Sem transporte BLE."""

def permitido(packet):
    return packet == bytes.fromhex('FE DC BA C0 03 00 06 25 00 00 21 A1 01 EF')
