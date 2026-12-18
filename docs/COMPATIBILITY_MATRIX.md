# Compatibilidade do Watch 11 Pro

Data de referência de todas as linhas 18/12/2026. R indica o relato histórico fornecido, incluindo medidas anteriores. D indica o build da demo Umeox d36f956. A indica análise do MActivePro 1.5.6 descrita no relatório. Nenhuma linha representa nova medição física nesta execução.

|Item|Estado|Valor e fonte no respectivo escopo|Risco e verificação necessária|
|---|---|---|---|
|SoC|HIPÓTESE|JL7012F7 ou A7, R|Código incompatível. Confirmar marcação ou documentação da placa|
|Arquitetura|CONFIRMADO POR SOFTWARE|PI32v2 r3 na D|Não identifica o SoC do relógio. Conferir chip|
|Bootloader|DESCONHECIDO|UBOOT não medido|Recuperação indisponível. Verificar versão e suporte documentado|
|Display|HIPÓTESE|AMOLED SH8601A ou GC9B71, R|Inicialização incorreta. Identificar painel|
|Resolução|CONFIRMADO POR SOFTWARE|480×410 reportado por R para 0x79. D usa 368×448|Recorte. Obter bytes e comparar ficha 410×480|
|Orientação|DESCONHECIDO|Altura com duas interpretações em A|Eixos invertidos. Conferir 0x79 e painel|
|Barramento LCD|HIPÓTESE|SPI ou QSPI, R|Conflito de sinais. Exigir esquema|
|Touch|HIPÓTESE|CST8xx ou BL6133, R. CHSC6X apenas na D|Sem entrada. Identificar CI|
|Barramento touch|HIPÓTESE|I²C, R|Endereço errado. Conferir esquema|
|Coroa e botão|HIPÓTESE|Quadratura e contato, R|Eventos invertidos. Confirmar pinos e polaridade|
|Microfone|DESCONHECIDO|Sem ligações verificadas|Falha de captura. Conferir circuito|
|Alto-falante|DESCONHECIDO|Amplificação desconhecida|Dano elétrico. Exigir esquema|
|Codec|CONFIRMADO POR SOFTWARE|Opus do assistente em A|Chat e Muse podem diferir. Verificar captura autorizada|
|Vibração|DESCONHECIDO|Sem pinagem|Sobrecarga. Identificar driver|
|Flash|HIPÓTESE|4 ou 8 MiB em R. 16 MiB apenas na D|Perda de dados. Confirmar modelo e tamanho|
|RAM|DESCONHECIDO|Sem mapa do LFH|Estouro. Obter mapa e medir uso|
|Bluetooth|CONFIRMADO POR SOFTWARE|Ultron, NJY e AE00 em R|Perfil pode variar. Conferir serviços e propriedades|
|MTU|DESCONHECIDO|Sem negociação registrada|Truncamento. Capturar ATT e comparar limites RCSP|
|Energia|DESCONHECIDO|Sem esquema|Dano. Confirmar tensões e sequenciamento|
|Carga|DESCONHECIDO|Sem perfil elétrico|Risco térmico. Exigir especificação|
|Bateria|CONFIRMADO POR SOFTWARE|81% histórico em R|Leitura antiga. Comparar novamente com tela|
|Partições|DESCONHECIDO|Sem mapa original|Sobreposição. Exigir documentação de memória|
|OTA|HIPÓTESE|JieLi em A e AE00 em R|Firmware incorreto. Confirmar pacote e revisão|
|Banco duplo|DESCONHECIDO|Configurado na D apenas|Falha de recuperação. Aguardar resposta RCSP|
|Recuperação|DESCONHECIDO|Sem original verificado|Inutilização. Validar cópia e restauração separadamente|
