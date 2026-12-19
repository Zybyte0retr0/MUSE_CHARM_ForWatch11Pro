# Testes de integração em 19/12/2026

CezWare em Linux x86-64. `make ci` passa no [GitHub Actions](https://github.com/Zybyte0retr0/MUSE_CHARM_ForWatch11Pro/actions/runs/50488415257) com dados sintéticos. A mesma suíte com `ASSETS=` passou no ambiente privado com sprites e assinatura. Sem acesso ao relógio, iPhone, cadastro, microfone ou chat real.

| Ensaio | Resultado observado |
|---|---|
| Python, Node e C | 31 testes Python, 7 Node, 162 passos de estados compartilhados. Invariantes de confirmação em 4048 combinações de estado, evento, tempo, toque e conexão. |
| ASan e UBSan | 20000 fluxos determinísticos NJY, 1024 pacotes Opus sintéticos e demais testes sem diagnóstico nos caminhos executados. |
| Painel | A comparação com a tela integral passou em retrato e a 90° com offsets. 196800 pixels completos, 163072 no avatar, 17425 para bateria e 49200 para ENVIAR. Um quadro sem alterações envia zero pixels. |
| Áudio | 100000 blocos de PCM mono a 16 kHz, 160 amostras. GCC -O2 no host mediu 0,828 µs de CPU por bloco em uma execução. Fila sem perda nas pausas simuladas de 200, 300, 400 e 500 ms com um pacote a cada 20 ms. Estouro, falta e transporte ocupado também exercitados. |
| Cenários | 100%, 15%, 5% e recuperação em 10%. Queda em voz, UTF-16 e envio. Dez alertas com acentos e emoji. 49 pontos de corte na troca de setor e rejeição de CRC inválido. |
| Testes adicionais | GCC -fanalyzer para NJY, chat e apresentação. Testes do leitor RCSP e do navegador. Abertura, reinício e cancelamento no simulador privado. |
| Build | Objetos PI32v2 e mapa parcial. `sh scripts/check_release_readiness.sh` recusou a placa não confirmada e os pinos pendentes, mesmo com hashes privados corretos. |

Não foram medidos consumo, FPS, RAM livre, estabilidade do rádio ou resistência física da flash. O filtro usa energia e não distingue fala de todo ruído. Os estados BLE modelam o acessório e não comprovam o comportamento do CoreBluetooth. Ver [orçamento](STACK_AND_MEMORY_BUDGET.md).

## Histórico de 18/12/2026

Execução em Linux x86-64 no checkout do projeto, sem dispositivo, conta pessoal ou backend de chat. As quantidades dos grupos abaixo não são somadas como se fossem casos independentes.

|Comando ou artefato|Resultado|Escopo|
|---|---|---|
|make test|25 testes Python passaram, zero falhas. Duas bancadas C passaram|22 cenários do leitor NJY e três de inventários. Sete quadros emitidos em C passaram pela leitura Python estrita. Dados sintéticos|
|make sanitize|Passou|ASan e UBSan nas bancadas de voz, animação, NJY e chat. Sem diagnóstico nos caminhos exercitados|
|make static|Passou|GCC -fanalyzer no núcleo NJY, chat e apresentação|
|make browser|Passou|13 cenários do leitor RCSP, limpeza e verificação do pedido. 3.570 mutações de um byte recusadas. Chromium também testou abertura com PNG local quando disponível, segurar/soltar, QR simulado, cancelamento, confirmar, desconexão, aceite, recibo, ajustes e reinício|
|make pi32|Passou|Objeto relocável com .text 0x978 para NJY, chat e apresentação. Dependências finais da plataforma ainda não resolvidas|
|tools/test_muse.sh com 702544c|Passou|Adapter testado no host e objeto combinado do setup para PI32v2. Link parcial, não emparelhamento no dispositivo|
|xplat/mg_link_setup/tests/run.sh da Meta|Passou nas configurações disponíveis|1.502.096 verificações, zero falhas na variante -O2 e novamente com sanitizadores. Nas três execuções de integração, 74 de 80, 73 de 80 e 36 de 36 passaram. Foram pulados respectivamente 6, 7 e 0. Backend PSA não executado por falta de mbedcrypto|
|tools/preparar-jl701n.sh|ELF da referência aprovado, com alertas|[Diagnóstico](SDK_STACK_ANALYSIS.md). Compilação limpa com raiz de trabalho isolada|
|tools/build_logo.sh com entrada privada|ELF gerado na cópia e dados conferidos|336 × 189 em RGB565, 127.008 bytes. Mesmos 90 avisos e símbolo pendente. Prévia reconstruída dos bytes do ELF|
|tools/inventory_report.py|20 APKs conferidos no texto|[Relatório](ANALISE-MACTIVEPRO.md). Sem acesso ao conteúdo binário original|

O controle de sessões NJY valida tamanho, checksum, ordem, repetições, perda de conexão, dados de voz artificiais, UTF-16 com e sem BOM, tamanho dos campos UTF-8 e erro de transporte. O simulador C trata buffers e callbacks. O HTML é um mock separado. O fluxo com o SDK da Meta usa uma identidade artificial só no teste de host. Sem testes físicos, teste do CezWare do PC, compatibilidade do MActivePro iOS ou funcionalidade WhatsApp real. Não há medição de cobertura.
