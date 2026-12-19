# CEZBYTE CHARM · Continuidade

CezWare é uma ferramenta da CEZBYTE. O ZIP privado foi incorporado seletivamente. Nunca publicar sprites, PNG, capturas, credenciais, dados do aparelho ou binários. O SDK da Meta fica em third-party após `sh tools/fetch_sdk.sh`. Nenhum teste aqui autoriza rádio, escrita no relógio ou contorno de autenticação.

## Fase 1

O núcleo C original está em firmware/core. Leia [medições e 20 maiores funções](docs/STACK_AND_MEMORY_BUDGET.md). O simulador público anterior continua separado da arte. Use os cabeçalhos privados somente no ambiente do proprietário. A licença da fonte está em firmware/core/OFL-Noto.txt.

## Fase 2

`make fuzz test` valida o fluxo NJY por byte, segmentos de texto, UTF-8/UTF-16LE e Opus já codificado. Uma instância por conexão e um único dono serial. O prazo de 500 ms é hipótese de bancada. Após perda do link, zere a remontagem e a fila. Não há codec Opus ou transporte físico aqui. Os callbacks de chat aguardam captura sanitizada. Nenhum opcode de chat foi presumido.

## Fase 3

`make core` testa estados, alerta, política de bateria (5% protege, 10% libera), coroa e watchdog. Apenas a confirmação explícita válida chama on_send. Um toque anterior à prévia é descartado. O vínculo de voz só deve sinalizar disponibilidade após autorização do serviço. O simulador web é demonstrativo.

## Fase 4

A seleção da placa é feita em firmware/hal. A implementação de laboratório injeta a tabela de funções. Modelos de painel, toque, flash e todos os sinais continuam em aberto. `sh tests/guard.sh` deve recusar TARGET_HARDWARE. O teste negativo precisará de uma fixture dedicada quando existir uma placa aprovada.

## Fase 5

No Linux, execute `sh tools/fetch_sdk.sh` e `make ci`. A suíte usa apenas a CPU e dados sintéticos. O SDK está fixado por hash. A etapa budget promove avisos de pilha acima de 256 bytes por função a erro no GCC e mostra as seções. A versão pública de tools/bluetooth/njy.py contém apenas o codec de teste.

## Renderização

`make render` compara as faixas e regiões alteradas com um framebuffer de referência do PC. Use `make render ASSETS=` somente com os dois cabeçalhos privados. A rotação de 90 graus usa LCD_WIDTH=480, LCD_HEIGHT=410 e LCD_SWAP_XY=1. A faixa de quatro linhas exige 3280 bytes, ou 6560 com transposição. A LUT de brilho é provisória.

## Áudio

`make audio` usa PCM mono 16 kHz, blocos de 10 ms e voz sintética. O teste aceita um caminho .pcm como argumento. A fila é opcional, 26 pacotes de 20 ms, suficiente para a pausa simulada de 500 ms. Testar limiar, ganho e microfone reais. Sem codec Opus, full-duplex físico ou envio. O SBC oficial do Muse segue separado.

## Link

`make link-test` modela estados e MTU, com recuo limitado. Autorização do serviço é explícita após a assinatura. O rascunho do chat é local e não é retransmitido. Ao cair a conexão a tela volta a desconectado e só mostra o Muse disponível após nova autorização. Intervalos simulados aguardam validação no iPhone.

## Persistência e diagnóstico

`make storage` usa dois setores independentes em RAM simulada. Cada registro tem 24 bytes lógicos, 5 de preferências. A HAL futura deve respeitar alinhamento, tamanho, ordem e barreiras reais de escrita. A seção .noinit de 12 bytes precisa ser preservada pelo linker e pela partida. O endpoint local crash_diagnostic só responde em Sobre com toque de 1,5 s. Nenhum áudio, texto ou identidade é persistido.

## Cenários no PC

`make scenarios` inclui bateria, queda BLE, 10 alertas e reboot com corte de energia. O cenário de link usa um emoji dividido entre blocos UTF-16LE, perda da conexão e reconexão sem repetição. A prévia mantém somente a última notificação aceita e a apaga ao fechar.

## Integração do laço

`make port` executa a placa simulada, o adaptador de configuração da Meta e as transições originais. `cezware_bind` injeta a HAL e os contextos antes da partida. A marca aparece por 1,4 s sem atraso bloqueante. Sem transporte, on_send recusa saída. A rotina consome apenas quadros de alerta e retorno de transcrição na entrada NJY. A pilha BLE, a credencial, o codec Opus e a sessão real do Muse não estão ativos. A tarefa dona da UI deve serializar as chamadas.

## Liberação

Leia [roteiro de bancada](docs/BRINGUP_PLAYBOOK.md). `sh scripts/check_release_readiness.sh` deve bloquear a placa atual. O proprietário mantém private/assets.sha256 com os hashes esperados da fonte, sprites e assinatura. A auditoria exige comparar os hashes, não gerar novamente o manifesto para contornar uma divergência. Os dois cabeçalhos privados e a captura BLE do chat nunca entram no repositório.
