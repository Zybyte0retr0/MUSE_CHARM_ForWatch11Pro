# MActivePro · limites da análise estática

O APKS enviado excedeu o limite de transferência. Não foi instalado, desprotegido ou executado. O relatório recebido examinou outro empacotamento 2.1.0 e uma versão 1.5.6. Não há equivalência binária demonstrada. Nenhuma consulta ao servidor OTA foi realizada.

Para inspecionar localmente o arquivo exato com Python 3.11+, sem enviá-lo para a nuvem, execute na raiz do projeto

```sh
python3 tools/apks_inventory.py MActivePro_2.1.0_apkcube.apks > inventario.json
```

O inventário calcula SHA-256 e busca indicadores de uma lista fixa em manifest, DEX, bibliotecas nativas e recursos de cada APK interno, em ASCII e UTF-16LE. Informa índices de entradas e candidatos .ufw/.buf/.bin. Não exporta conteúdo binário, caminhos de dentro do pacote ou strings livres. Arquivos ignorados e dados protegidos limitam a cobertura. A ferramenta não verifica a assinatura do desenvolvedor, versão declarada ou integridade de código protegido. Só foi validada em arquivos sintéticos. Não confundir strings estáticas com fluxo executado.

|Achado relatado|Onde comparar sem executar|Conclusão permitida|
|---|---|---|
|1.5.6, classes5.dex|Em JADX, com.njj.mactivepro.libble, UUIDConfig, 000001ff, ff02, ff03, 0xBC ou -68, ALERT_MSG, OpusManager|Estrutura candidata [NJY](protocolo-njy.md). Correlacionar horários, controle e tamanhos com [captura local](ROTEIRO-CAPTURA-BLE.md)|
|2.1.0, 360 Jiagu|StubApp e nomes das bibliotecas|A casca limita a leitura das classes. Não contornar a proteção|
|Android 2.1.0|libgojni.so, njjchat, whatsmeow, Firefox, WaCallService|Indícios de mensageria no telefone. Não prova o canal do iPhone ou um opcode de chat|
|Voz|Opus, Speex, sherpa-ncnn e Speech|Biblioteca presente não comprova uso em cada recurso|
|DFU da 1.5.6|GET_UPDATE_DFU_INFO, cmdID 5305, dfuVersion, hardwareInfo e DFUResultVo|Consulta histórica por POST HTTP a api.microwear.com/api/. Resposta com url, updateFlag, version, configDial e firmwareTypeList. Não reproduzir com dados falsos|
|Transporte|JieLiOtaFromFileActivity, jl_bt_ota, RCSP|Possibilidade de OTA em certos aparelhos. Um nome .ufw no código não prova que o pacote inclua firmware LFH|

O fabricante já recebeu um pedido segundo a auditoria. Não há resposta nova registrada aqui. Nenhum pacote de outro modelo serve como cópia de recuperação do LFH.
