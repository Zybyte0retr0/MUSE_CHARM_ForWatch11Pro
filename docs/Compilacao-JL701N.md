# CHARM · Validação de compilação JL701N na nuvem

O ambiente gerou um ELF de desenvolvimento da **demo Umeox JL701N LVGL**. O repositório do CezWare continuava vazio. O ZIP enviado com a revisão 5bb1afa não pôde ser transferido pelo limite de 32 MiB, e o GitLab da JieLi retornou 403 no proxy. O SDK e o compilador abaixo são referências de terceiros.

## Reproduzir

```bash
cd /workspace/shared/CHARM/jl701n-d36f956/atual
bash compilar.sh
toolchain/pi32v2/bin/objdump -h sdk/cpu/br28/tools/sdk.elf
```

Para refazer do zero, execute `bash /workspace/shared/CHARM/preparar-jl701n.sh`. Cada preparo completo usa uma pasta nova e só atualiza o link atual depois de validar o ELF. O script confere ambos os arquivos com SHA-256. Os helpers de compatibilidade estão fora da árvore do SDK. A configuração de placa é a da demo. O alvo de compilação evita executar o script de download.

## Evidências da compilação limpa

- [Umeox, revisão d36f956](https://github.com/zhengzhengchuang/umeox_JL701n_128_lvgl_watch/tree/d36f956a9e61afaf7cbb707a7f1c0f8af74de408/code/sdk). Foram verificados 5.280 arquivos de code/sdk contra os identificadores Git dos blobs.
- [Distribuição Linux PI32v2 20260730.1](https://github.com/DimmKirr/setup-fm1-toolchain/releases/tag/toolchain-20260730.1) com SHA-256 conferido contra o arquivo publicado e os metadados da release. Clang 4.0.1, CPU r3, r3-large.
- 843 fontes em C e 1 em assembly do projeto. Um objeto adicional externo encaminha __assert_func para o ASSERT do BR28 sem desativar as verificações. Um caminho adicional de inclusão resolve a diferença de maiúsculas em Gcalendar_main.h no Linux.
- ELF32-pi32v2 com entrada 0x06000120, sem símbolos nomeados indefinidos. Símbolos ft2308, chsc6x_tp_dect e __assert_func presentes. SHA-256 desta compilação 7b7e1a49cb656ed8599a1196b337b43e645609eda224bade59e25bcae91f32f8. Caminhos de depuração podem mudar o hash em outra pasta.
- O linker emitiu 90 alertas de uso de pilha acima do limite de aviso de 256 bytes e um alerta sobre nor_rec_fs_vfs_ops ausente da resolução de símbolos. Investigar antes de qualquer validação de execução. Registros em build.log e sdk/cpu/br28/tools/sdk.map.
- A demo define JL701N, Flash de 16 MiB, FT2308 368 × 448 e CHSC6X. A tabela de exemplo em apps/watch/smartbox/bt_manage/bt_trans_data/le_smartbox_module.h contém AE00, AE01 e AE02. Nenhum desses dados confirma a configuração do Ultron.
- O ambiente não expôs Bluetooth nem USB do relógio. Não houve teste em hardware, dump, geração de pacote OTA ou gravação. O ELF da demo não deve ser instalado no Watch 11 Pro.
