# Testes em 18/12/2026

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
