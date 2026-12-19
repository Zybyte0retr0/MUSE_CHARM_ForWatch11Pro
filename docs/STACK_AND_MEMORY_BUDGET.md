# Orçamento de pilha e memória

## CezWare no PC e objetos para PI32v2

Revisão da primeira fase. Mesmo arquivo charm.c antes e depois, Clang JieLi 4.0.1, r3, -Os, seções individuais. Valores em bytes por objeto, antes de coleta do linker, sem alinhamento de partições, boot ou OTA. Use `python3 tools/measure_sections.py caminho/charm.o`. O script `sh firmware/host/pi32v2.sh` usa JIELI_BIN e grava o mapa do link relocável no diretório temporário exibido. A compilação privada exige os dois cabeçalhos de arte. A CI usa dados artificiais.

| Medida | Original | Fase 1 |
|---|---:|---:|
| .text | 6186 | 6338 |
| .rodata | 1216822 | 744404 |
| .data | 0 | 0 |
| .bss | 0 | 488 |
| Flash estimada de charm.o | 1223008 | 750742 |
| Sprites incluindo índice | 1165984 | 714540 |
| Fonte incluindo métricas | 50404 | 29430 |
| Pilha de charm_render no GCC x86-64 -Os | 736 | 192 |

A abertura adiciona 127008 bytes de pixels privados em outro objeto. O original completo com porta e SBC somava 1234385 bytes de flash e 13840 de BSS. Noto Sans 25 px em células de 34 px, 123 glifos A4, licença OFL 1.1 junto à máscara. Para regenerar execute `python3 tools/font_bitmap.py /usr/share/fonts/truetype/noto/NotoSans-Regular.ttf` com Pillow. As duas linhas RGB565 e os vértices têm dono único na tarefa de UI. A renderização é serial, sem reentrada. Compilação GCC com -Os -fstack-usage -Wstack-usage=256. Maior quadro após separação das funções nesta fase, menu_sample com 224 bytes. Cada valor é por função. Medir cadeia de chamadas, interrupções e marca d'água em cada tarefa continua obrigatório.

## Compressão sem perdas

Execute `python3 tools/bench_sprites.py private/sprites-original.h --generate` com liblz4, depois `cc tests/test_pixels.c -o build/pixels && build/pixels`. O gerador só aceita o atlas 64 × 90 × 112 do dono. O teste compara cada um dos 645120 pixels do decodificador C com o RGB565 expandido do RLE original. Nenhuma divergência. As variantes de paleta são contagens teóricas exatas por linha, as demais foram codificadas.

| Estratégia | Bytes com índice | Acesso |
|---|---:|---|
| RLE de pares de 16 bits | 1165984 | linha |
| RLE, paleta 4 bits, literal quando excede | 957631 | 4892 linhas excedem 16 cores |
| RLE, paleta 8 bits | 1017816 | tabela por linha |
| LZ4 por linha | 787528 | 180 bytes por linha |
| LZ4 por quadro | 572028 | expansão de 20160 bytes por quadro |
| RLE com trechos literais RGB565 | 714540 | linha, escolha do CezWare |

Vinte animações adicionais com a mesma média ocupariam cerca de 1786350 bytes extras. Medir com a arte definitiva. Uma opção futura é LZ4 por blocos intermediários se couber na RAM. Nenhuma capacidade da flash foi confirmada.

## Triagem separada da referência Umeox d36f956

O log da compilação existente foi reanalisado com `python3 tools/sdk_stack.py DIRETORIO`. O plugin LLVM gold do link usa -warn-stack-size=256. Foram 90 avisos, 6 críticos (≥1024), 13 altos (512–1023), 71 médios (257–511). O ELF da referência agrega constantes a .text (0x1aec94), tem .data 0x2ae0, .bss 0x1172c, .data_code 0xb4ec e pilha IRQ 0x2000. Conferir sdk.map e objdump -h. São sinais para triagem da referência. O CezWare não incorpora esse firmware, suas bibliotecas ou pinos.

| Função | Bytes | Risco | Ação proposta na referência |
|---|---:|---|---|
| `wristOnDetect` | 3028 | crítico | Isolar libgomore e exigir workspace do fornecedor |
| `executeActType` | 1436 | crítico | Excluir classificador sem uso |
| `getTimeRR` | 1424 | crítico | Solicitar janela RR externa |
| `getFreqPQI` | 1284 | crítico | Solicitar FFT em blocos |
| `smartbox_browser_task` | 1076 | crítico | Reusar buffer de navegação por tarefa |
| `lv_chart_event` | 1032 | crítico | Limitar série e fracionar pintura |
| `custom_cfg_item_write` | 812 | alto | Gravar configuração em fragmentos |
| `updateIndex` | 812 | alto | Solicitar vetor em contexto de atividade |
| `executeSleepStage` | 800 | alto | Excluir módulo de sono sem uso |
| `v2xpjfRT5k6771M4M` | 780 | alto | Isolar biblioteca de sensores e obter mapa |
| `__source_send_media_packet` | 728 | alto | Pool de pacotes por conexão |
| `HnnConvolutionForwardQuan` | 664 | alto | Identificar origem e reservar arena por instância |
| `redraw_part_effect` | 632 | alto | Substituir efeito por faixa |
| `executeAccDet` | 608 | alto | Reduzir janela no fornecedor |
| `sm_run` | 604 | alto | Medir tarefa BT e separar eventos |
| `III_reorder` | 576 | alto | Eliminar decoder MP3 sem uso |
| `lv_obj_event` | 564 | alto | Evitar despacho recursivo de eventos |
| `_ZN13Shadow_BFNLMSI9floatReal12floatComplex11fixHalfRealE6filterER6VectorIS2_ES6_S6_P9AllocatorIS0_E` | 552 | alto | Solicitar workspace de filtro por canal |
| `lv_table_event` | 516 | alto | Desenhar somente células visíveis |
| `__fat_fdelete` | 504 | médio | Executar em tarefa de FS dimensionada |

O aviso adicional de nor_rec_fs_vfs_ops vem da lista de retenção sdk_used_list.c guardada por TCFG_NORFLASH_SFC_DEV_ENABLE, TCFG_NORFLASH_DEV_ENABLE ou TCFG_VIRFAT_INSERT_FLASH_ENABLE. O símbolo não aparece no mapa final. Conferir a opção de gravação NOR e a biblioteca correspondente antes de habilitar esse recurso. Não fornecer stub de sucesso. Nenhum dos 91 avisos foi mascarado ou declarado corrigido. Bibliotecas fechadas requerem suporte do fornecedor.

## Fechamento da integração em 19/12/2026

O objeto do núcleo após as proteções e a prévia de alertas tem 7812 bytes de .text, 744389 de .rodata, 0 de .data e 488 de .bss. O maior quadro GCC da compilação privada passou a 224 bytes em charm_render e menu_sample. A porta usa 3280 bytes de pixels em retrato ou 6560 com rotação. O buffer anterior era de 13120 bytes. Nenhum framebuffer completo é usado pela porta.

| Conjunto PI32v2 | .text | .rodata | .data | .bss | .noinit | Estimativa de flash |
|---|---:|---:|---:|---:|---:|---:|
| Original com porta e SBC | 15844 | 1218537 | 4 | 13840 | 0 | 1234385 |
| Revisado com abertura, porta, NJY, DSP, persistência e módulos Meta | 61076 | 878185 | 0 | 4852 | 12 | 939261 |

A estimativa soma seções dos objetos sem descarte. A segunda compilação inclui mg_link_setup e mg_device_session. O adaptador de setup é opcional e a sessão continua sem transporte. O mapa gerado é de um link parcial, com referências de runtime C e __divdi3 a resolver. A compilação com -Wall mantém um aviso de função não usada (sbc_dot5) na libsbc do SDK. Zero avisos do código próprio com as opções estritas do host. A seção .bss não inclui os contextos fornecidos pela placa.

| Contexto medido com sizeof em PI32v2 | Bytes |
|---|---:|
| Adaptador de configuração Muse | 40 |
| Gerenciador de conexão | 40 |
| Link NJY | 912 |
| Fila opcional de 26 pacotes | 6664 |
| Remontagem de quadro | 268 |
| Chat com prévia limitada | 628 |
| Filtro PCM | 12 |

Esses contextos somam 8564 bytes. Com .bss e .noinit são 13428 bytes antes das pilhas, armazenamento do SDK, buffers da placa e da HAL. Não extrapolar para a RAM livre do relógio. O rascunho demonstra armazenamento local limitado a 600 bytes, adequado para texto curto ou referência local a áudio. Não guarda uma gravação longa inteira.
