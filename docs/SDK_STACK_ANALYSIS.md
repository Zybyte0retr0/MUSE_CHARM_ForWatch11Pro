# Pilha e resolução de símbolos da demo Umeox

Compilação limpa em 18/12/2026 com Clang 4.0.1 PI32v2 r3, revisão d36f956. Os 844 objetos do projeto e o adaptador de assert geraram um ELF com entrada 0x06000120. Não houve símbolos nomeados UND na tabela do ELF. O link manteve os avisos. A redução de pilha no hardware ainda não foi validada.

## 90 avisos

O [inventário](stack.tsv) registra a parte variável da mensagem `LLVM gold plugin: stack size limit exceeded (bytes) in funcao`. Reproduza com `python3 tools/sdk_stack.py /workspace/shared/CHARM/jl701n-d36f956/atual`. Origens vêm de sdk.elf.resolution.txt e busca de definições no código. O sufixo (?) indica só ocorrência de nome em arquivo de biblioteca, que pode ser uma referência. Duas origens seguem indeterminadas.

O Makefile usa -warn-stack-size=256. Esse limiar por função não mede a pilha livre da tarefa. A triagem ordena a investigação por tamanho, sem estimar probabilidade de falha. Seis funções têm pelo menos 1024 bytes, 13 ficam entre 512 e 1023, 71 abaixo de 512. Um quadro pequeno também pode ser crítico numa cadeia profunda.

1. Em libgomore.a, wristOnDetect (3028), executeActType (1436), getTimeRR (1424) e getFreqPQI (1284) são os maiores quadros. Solicitar ao fornecedor uso por caminho e buffers de trabalho externos. Confirmar se devem integrar a configuração final antes de remover módulos.
2. smartbox_browser_task (1076) usa FS_DIR_INFO e FILE_BS_DEAL locais em apps/watch/smartbox/browser/browser.c. FILE_BROWSE_TASK_NAME aponta para file_bs com stack_size 768 em apps/watch/common/task_table.c. A unidade da camada proprietária não foi confirmada. Em bytes seria insuficiente, em palavras de 32 bits seriam 3072 bytes antes das chamadas. Medir a margem e considerar contexto por instância com liberação em todas as saídas.
3. lv_chart_event (1032) em lv_chart.c pertence ao LVGL. Avaliar a cadeia de desenho e chamadas indiretas de eventos, incluindo inlining. A tabela contém variantes de ui condicionais. Isolar grandes temporários por instância depois de medir.
4. Nos demais casos, mapear tarefas de BLE, áudio, arquivos e UI, verificar recursão, preempção e pilha de interrupção. Medir marca de uso máximo sob carga em placa de desenvolvimento validada. A análise estática de um único quadro pode superestimar caminhos nunca executados e subestimar o pico acumulado. Não somar a coluna como demanda de RAM.

## Aviso independente

`WARNING: -use-symbol-list nor_rec_fs_vfs_ops not found` vem da lista de retenção do plugin. cpu/br28/sdk_used_list.c linha 31 solicita esse nome quando VFS está ativo com NOR SFC, NOR ou VIRFAT. Confirmei a entrada em sdk_used_list.used e sdk.ld. Não há definição encontrada na resolução LTO nem referência obrigatória sem solução no ELF final. Isto não prova incompatibilidade de ABI nem duplicidade. Pode faltar o registro do sistema de arquivos de gravações ou a lista estar desatualizada. Conferir as variantes das bibliotecas e se o produto usa esse VFS antes de condicionar a retenção. Sem stub, edição de biblioteca, supressão ou aumento geral de pilhas.
