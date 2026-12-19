# CEZBYTE CHARM · Watch 11 Pro

**CezWare é uma ferramenta de firmware desenvolvida pela CEZBYTE para o projeto CEZBYTE CHARM.** O código próprio está sob [licença proprietária da CEZBYTE](LICENSE), com todos os direitos reservados. Componentes de terceiros mantêm suas próprias licenças.

O **CEZBYTE CHARM** é um projeto para integrar o Muse ao Watch 11 Pro com o firmware CezWare. O iPhone 16e fará a ponte com a internet. O plano inclui conectar o WhatsApp por QR Code e enviar mensagens em português por áudio ou voz transcrita.

**Versão experimental para simulação.** O núcleo original em C, a abertura privada, o adaptador do SDK da Meta e a entrada de notificações NJY foram exercitados no laço de uma placa simulada. A integração com o relógio físico e o WhatsApp real segue pendente.

- [Bancada visual](simulator/index.html) — salve o HTML e abra localmente. Simula coroa, voz, rascunhos, confirmação manual e configurações. Não envia mensagens.
- [Protocolo NJY](docs/protocolo-njy.md) · [Módulo C](njy_proto/README.md) · [Captura com privacidade](docs/ROTEIRO-CAPTURA-BLE.md)
- [Análise do MActivePro 2.1.0](docs/ANALISE-MACTIVEPRO.md) · [Muse](docs/MUSE_INTEGRATION.md) · [WhatsApp](docs/WHATSAPP_INTEGRATION.md)
- [Assinatura de abertura](branding/README.md) — o PNG é privado e deve ser fornecido localmente.
- [Resultados de testes](docs/TEST_REPORT.md) · [Matriz de hardware](docs/COMPATIBILITY_MATRIX.md) · [Próximas etapas](HANDOFF.md)

Para testar localmente, use GCC, Make e Python 3.11 ou superior. Para o navegador, instale Playwright para Python e Chromium em /usr/bin/chromium.

```sh
sh tools/fetch_sdk.sh
make ci
# Verificações extras com GCC, Chromium e Playwright
make static browser
```

## Firmware e validação

[CI no GitHub](https://github.com/Zybyte0retr0/MUSE_CHARM_ForWatch11Pro/actions/workflows/ci.yml) · [Memória e pilha](docs/STACK_AND_MEMORY_BUDGET.md) · [Ensaios](docs/TEST_REPORT.md) · [Primeiro teste seguro](docs/BRINGUP_PLAYBOOK.md)

A CI usa Linux, GCC, Python e Node. A arte oficial e a assinatura visual ficam com a CEZBYTE. A compilação pública usa pixels sintéticos. No ambiente privado, execute `make ci ASSETS=` com os cabeçalhos locais. O alvo físico permanece bloqueado por configuração.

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

O script baixa o SDK Umeox e a distribuição PI32v2 de terceiros, verifica os hashes e gera um ELF da demo. O CezWare está em `firmware/`. O SDK Muse é externo. O firmware original NJ-LFH-2.0.5 continua indisponível.

**Não instale a demo no relógio.** Pinagem, tela, toque, memória e recuperação da placa ainda dependem de confirmação. Preserve uma cópia verificável do original antes de qualquer gravação.

## Testar o leitor

Em um ambiente Python com Playwright e Chromium em /usr/bin/chromium, execute os testes com respostas simuladas.

```sh
cd Ultron
python3 test_leitor.py
```
