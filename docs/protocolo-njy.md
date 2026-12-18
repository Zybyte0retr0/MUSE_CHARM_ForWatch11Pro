# NJY no Ultron

**PENDENTE_CAPTURA_BLE.** A auditoria relata o serviço 000001ff-3c17-d293-8e48-14fe2e4da212. A significa app, R relógio. A→R em ff02, R→A em ff03. Só os sufixos das características foram reportados. Base das estruturas abaixo é a análise estática da versão Android 1.5.6 relatada em 18/12. Controles e tamanhos desconhecidos ficam em aberto. Os exemplos são sintéticos, não capturas.

Um quadro contém BC, comando, controle, N de um byte, N bytes e a soma do payload módulo 256. Controles 1 leitura, 2 escrita, 3 sincronização, 4 resposta. Total de 5 a 260 bytes. O controle e o comando não são protegidos pela soma. Não use o checksum como autenticação. Para leitura de versão, pedido `BC 3E 01 01 00 00`. Para a string de 12 bytes, resposta sintética `BC 3E 04 0C 4E 4A 2D 4C 46 48 2D 32 2E 30 2E 35 BF`. O exemplo antigo 0B/A9 falha.

|Hex / decimal|Direção e controle|Conteúdo de exemplo ou estrutura|Suporte na base experimental|
|---|---|---|---|
|3C / 60|A→R 1, R→A 4|00 → ASCII variável, por exemplo SIM|Resposta configurável. rawVersion real desconhecido|
|3D / 61|incerto|TP_VER sem uso confirmado|Nome e hipótese ASCII no leitor|
|3E / 62|A→R 1, R→A 4|00 → ASCII como no vetor|Versão configurável apenas em simulação|
|3F / 63|incerto|UI_VER sem uso confirmado|Nome e hipótese ASCII|
|79 / 121|A→R 1, R→A 4|00 → 9+ bytes de capacidades|Fixture opaca em C e comparação em Python|
|48 / 72|A→R 1, R→A 4|00 → 1 byte, ex. 4B|Percentual presumido, sem bit de carga|
|43 / 67|A→R 2|4 bytes LE, epoch local + deslocamento aplicado uma vez|Evento com valor bruto sem acertar relógio|
|67 / 103|A→R 2 presumido|02 Android, 01 iOS hipotético|Evento de 1 byte|
|4E / 78 e 66 / 102|A→R 1 presumido|Configurações sem layout confirmado|Nome apenas|
|0B / 11|A→R 2|06 02 08 e UTF-8 de CZ seguido de dois-pontos, espaço e TESTE123|Recepção, sem ACK|
|85 / 133|R→A e A→R, controle por validar|Subtipos abaixo|Sessão, Opus opaco, remontagem em C|
|6C / 108 e 6D / 109|A→R, controle incerto|tipo menor que 10 ou a partir de 10 e UTF-8 até 230 bytes|Cartão ou pagamento. Sem vínculo WhatsApp|
|82 / 130|incerto|Lista do gravador, tamanho incerto|Nome apenas|
|CB / 203|R→A presumido|Tamanho u32 LE e nome UTF-16LE relatado|Leitor extrai primeiro inteiro|
|CC / 204|R→A, ACK A→R|Offset u32 LE e dados, confirmação por offset|Leitor extrai primeiro inteiro|
|CD / 205|R→A presumido|Fim com indicador de erro, tamanho incerto|Nome apenas|

0x79 guarda altura convencional em [0,1] e largura em [2,3] LE. A leitura atribuída ao app combina [0,6]. Para E0 01 9A 01 08 00 02 00 01 as alturas são 480 e 736. Preview H/W em 4..7, tipo LCD em 8, flags em 9..36, extras após 36. Não reordenar a amostra para coincidir com o painel. A simulação usa largura 410 e altura 480. A ordem do handshake e a fragmentação física ainda exigem captura.

Notificação usa tipo, bytes do título sem sufixo, bytes do corpo, título mais ": " e corpo. Cada campo completo ocupa no máximo 100 bytes. Rejeitar UTF-8 truncado. A emissão de notificação não é função do firmware. Tipo 6 é hipótese para WhatsApp, sem confirmação de entrega.

Voz 0x85 é diferente de 85 decimal. Subtipo 0 pergunta suporte, 1 traz status 0 início ou 1 fim e sessão (zero IA ou outra transcrição), 2 traz id e Opus sem assumir OGG, taxa ou canais. Retorno 3 e tradução 4 trazem total, índice e até 200 bytes UTF-16 em até três blocos. C exige ordem, base configurável 0 ou 1, LE padrão, BOM LE ou BE no início. Rejeita lacunas e duplicatas. Não trata esses blocos como comandos de chat.

## Leitura local

```sh
python3 tools/njy_decode.py --hex "BC 3E 01 01 00 00"
python3 tools/njy_decode.py --format tsv --strict --redact --json private/valores.tsv
```

Arquivo ou stdin. Hex compacto, espaços, dois-pontos, hífens, prefixos 0x. Formato auto aceita linhas como `12:34:56.120 s1 RX BC 3E 01 01 00 00 | ASCII`, dump do valor ATT com offset e TSV do [roteiro](ROTEIRO-CAPTURA-BLE.md). Para fragmentos use sempre conexão e sentido explícitos. Sem ambos, cada linha encerra o fluxo. Não misture formatos. Formato hex evita interpretar metadados. Uma entrada inválida interrompe as remontagens. Apenas a opção --redact omite payload, textos, horários e identidades. --json imprime JSON por linha. --summary agrega contagens. --strict falha com erro ou entrada vazia. Um ★ significa apenas comando fora da tabela.
