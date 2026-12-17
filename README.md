# CEZBYTE CHARM · Watch 11 Pro

O **CEZBYTE CHARM** é um projeto para integrar o Muse ao Watch 11 Pro com o firmware CezWare. O iPhone 16e fará a ponte com a internet. O plano inclui conectar o WhatsApp por QR Code e enviar mensagens em português por áudio ou voz transcrita.

Nesta etapa, o repositório reúne ferramentas de diagnóstico Bluetooth do Ultron (MActivePro), um leitor de respostas RCSP e scripts para compilar uma demonstração de relógio com o SDK JL701N.

## Diagnóstico Bluetooth

[Baixar o kit RCSP](https://github.com/Zybyte0retr0/MUSE_CHARM_ForWatch11Pro/raw/refs/heads/main/Ultron-RCSP.zip) · [Guia para iPhone](Ultron/Consulta.txt) · [Leitor offline](Ultron/Leitor.html)

Comece pela identificação dos serviços no nRF Connect. A consulta opcional exige um aparelho compatível com RCSP e transmite uma solicitação via GATT. A resposta do Watch 11 Pro ainda precisa de validação física. O leitor roda localmente após extrair o ZIP e abrir Leitor.html no navegador. Ele interpreta as versões, a indicação de banco duplo e os limites dos pacotes. A capacidade da Flash permanece desconhecida.

## Desenvolvimento

- [Notas técnicas, identificação e recuperação](docs/Notas.md)
- [Compilação de referência e alertas do linker](docs/Compilacao-JL701N.md)
- [Mapa das placas de demonstração](docs/mapa-referencia.txt)

Para analisar um ZIP do SDK sem executar seu conteúdo, use Python 3.

```sh
python3 tools/inspecionar.py caminho/para/sdk.zip > mapa.txt
```

Para reproduzir a compilação de referência em Linux x86-64 com acesso de escrita a /workspace/shared, use Bash, Python 3, Make, curl, tar, xz e sha256sum.

```sh
bash tools/preparar-jl701n.sh
```

O script baixa o SDK Umeox e a distribuição PI32v2 de terceiros, verifica os hashes e gera um ELF da demo. Os fontes do CezWare e do pareamento Muse e o firmware original NJ-LFH-2.0.5 ainda não estão neste repositório.

**Não instale a demo no relógio.** Pinagem, tela, toque, memória e recuperação da placa ainda dependem de confirmação. Preserve uma cópia verificável do original antes de qualquer gravação.

## Testar o leitor

Em um ambiente Python com Playwright e Chromium em /usr/bin/chromium, execute os testes com respostas simuladas.

```sh
cd Ultron
python3 test_leitor.py
```
