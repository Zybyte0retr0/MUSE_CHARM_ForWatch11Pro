# CEZBYTE · Watch 11 Pro — primeira comparação de hardware

**Decisão recomendada** — registrar o perfil BLE do Ultron e comparar o SDK offline antes de escolher placa ou fazer qualquer gravação. Segundo o proprietário, o relógio informa NJ-LFH-2.0.5 e UA5_1.3 e mostrou uma notificação. O nome BLE e essa resposta ainda não identificam protocolo, SoC, controlador, pinagem ou memória.

## O que foi conferido

Li o dossiê. O ZIP 701n excedeu os 32 MiB do canal de transferência. O acesso ao GitLab retornou 403 no proxy. A árvore abaixo é uma referência independente, de terceiros, não uma validação do arquivo enviado nem da procedência oficial do código.

[Referência Umeox fixada no commit d36f956](https://github.com/zhengzhengchuang/umeox_JL701n_128_lvgl_watch/tree/d36f956a9e61afaf7cbb707a7f1c0f8af74de408/code/sdk) · caminhos relativos a code/sdk. O seletor apps/watch/board/br28/board_config.h, linha 10, escolhe a demo LVGL. Os arquivos board_*_cfg.h em cada subdiretório trazem as definições abaixo. Elas podem depender de condições de compilação.

| Item | 701N LVGL demo | 7012A7 demo |
|---|---|---|
| Driver de tela | FT2308, 368 × 448 | SH8601A, 454 × 454 |
| Touch | CHSC6X | BL6133 |
| I²C0 por software CLK / DAT | PG03 / PG04 | PG03 / PG04 |
| Interrupção / reset do touch | PG05 / PG06 | PG05 / PG06 |
| RDEC0 | PC06 / PC07 habilitado | PA03 / PA04 desabilitado |
| IOKEY0 | PB01 desabilitado | PB01 habilitado |

Os drivers estão em cpu/br28/ui_driver/lcd_drive/lcd_spi/. Nenhuma das duas geometrias coincide com 410 × 480. A tabela é apenas para comparar código. Não use como esquema de ligação. O Makefile Linux usa /opt/jieli/pi32v2/bin e indica cpu/br28/tools/download.sh no pós-build. O compilador não foi localizado. Não execute make como teste de leitura com o aparelho conectado.

## Conferir o arquivo original

Com Python 3, salve inspecionar.py e o ZIP na mesma pasta, abra um terminal nela e rode

```sh
python3 inspecionar.py 701n-5bb1afa625615f30a18d8911cb69f43137dfd63a.zip > mapa.txt
```

No Windows, use py -3 no lugar de python3, se necessário. O utilitário lê nomes e definições selecionadas, sem extrair ou rodar o pacote. Não avalia o pré-processador. Confira o relatório antes de compartilhar. Para uma análise manual, bastam inicialmente o Makefile, apps/watch/board/br28/board_config.h, o cabeçalho de configuração selecionado e os fontes de tela e toque correspondentes. Não envie chaves, dados de pareamento ou cópias integrais da memória.

## Próxima coleta no iPhone

1. No nRF Connect, confira se Ultron está próximo pelo sinal e pela presença ao ligar a tela. Se o MActivePro mantiver a conexão ocupada, encerre o app sem apagar o vínculo.
2. Registre os UUIDs anunciados. Se for possível conectar, expanda os serviços e registre os UUIDs e propriedades das características. Não ative notificações nem envie comandos.
3. Se houver Device Information (180A), leia somente as características com Read de fabricante (2A29), modelo (2A24), firmware (2A26) e hardware (2A27). Se aparecer AE00, registre as características filhas. AE00 sozinho não confirma RCSP nem informa a capacidade da memória.
4. Desconecte. Oculte identificadores pessoais, endereço e número de série das capturas. Uma tela com serviços e outra com as características expandidas são suficientes para a próxima comparação.

## Recuperação e fontes

- [jl-uboot-tool](https://github.com/kagaimiq/jl-uboot-tool#supported-chips) lista BR28/AC701N como “seems to work”. O acesso USB aos dados, o chip exato e a cobertura da leitura desta placa continuam em aberto.
- [ElectronicCats, guia de dump](https://github.com/ElectronicCats/jieli-ble-badge-research/blob/main/docs/dump-firmware.md) e [OTA](https://github.com/ElectronicCats/jieli-ble-badge-research/blob/main/docs/ota-howto.md) descrevem um crachá BR35/AC707N. O tamanho de 4 MiB é do E87. Nesse fluxo OTA só CODE é restaurado. Não transfira os tamanhos, chaves ou layouts para o Watch.
- Para futura cópia, confirme a capacidade de cada memória e o método de leitura compatível antes de escolher o intervalo. Guarde duas leituras independentes offline, com tamanhos e SHA-256. Investigue discrepâncias, áreas vazias e repetição de blocos. Hashes iguais indicam repetibilidade, sem comprovar cobertura ou recuperação. Mantenha o original intacto e confirme um caminho de recuperação específico antes de escrever.
- As buscas do GitHub em repositórios e mensagens de commit por NJ-LFH-2.0.5 e NJ-LFH não retornaram resultados. Isso não cobre todo o conteúdo de arquivos. [Microwear S11 Pro](https://github.com/davizerascript/microwear-s11-pro-research) documenta um pacote W002. Não há correspondência demonstrada com NJ-LFH-2.0.5.
