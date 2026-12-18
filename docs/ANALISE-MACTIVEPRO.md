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

## Conferência adicional do inventário 2.1.0

Reprodução em 18/12/2026 com `python3 tools/inventory_report.py private/apks-inventory-2.1.0.txt`. O arquivo de texto tem SHA-256 `6e7e338eb5cb0cb130aaef818773219d1e9141811c9b96ce01cf4a269dd5336c`. O gerador recebido registra nomes e tamanhos, hashes de contêineres e só os primeiros 2.000 caracteres de manifest.json. Não o executei sobre pacotes. Ele usa nomes temporários previsíveis em /tmp, que poderiam coincidir com arquivos existentes. O leitor novo opera diretamente sobre o texto. Validei a correspondência de nomes e tamanhos externos e internos dos 20 APKs. Os hashes de APK são declarações do inventário, sem recálculo possível.

- Contêiner declarado com.njj.mactivepro.xapk, 316.154.542 bytes, SHA-256 `0c41bfcf5265f4f7903c3a3fd798d4d043788f3f0c839479944e09be485d1f8c`. Para comparar com o APKS do APKCube, primeiro conferir os hashes dos dois APKs internos abaixo. Reempacotar pode alterar o hash externo.
- Base com.njj.mactivepro.apk, 108.748.038 bytes, SHA-256 `f0d23deb2ef5546317776901731437259279a9a2366da877cbf09c8448a303cc`.
- config.armeabi_v7a.apk, 200.189.222 bytes, SHA-256 `5bac591e57d004745b671ccc2ee4541c0198b26445f7a551b2aea042c516a413`. A ABI ARMv7 é do **telefone**, não identifica o chip do relógio.
- Prefixo do manifesto XAPK informa com.njj.mactivepro, 2.1.0 (210000), Android SDK mínimo 27 e alvo 36. Aparecem permissões BLUETOOTH_SCAN, CONNECT, ADVERTISE, RECORD_AUDIO e POST_NOTIFICATIONS. São declarações, sem evidência de concessão ou uso.
- 7.523 entradas internas, 62 .so, um classes.dex de 20.109.480 bytes e assets/libjiagu.so e libjiagu_a64.so. Esses nomes são compatíveis com o relato de proteção. A contagem não permite determinar quais classes estão disponíveis.

|Área|Evidência diretamente listada|Interpretação e limite|
|---|---|---|
|JieLi|libjl_auth, bmp_convert, crc, enc, fatfs, opus, ota_auth, pack_format e speex, todos .so com prefixo libjl_|Há componentes para autenticação, arquivos, áudio e OTA. Não deduzir algoritmo, versão RCSP ou autorização de atualização|
|Atualização|activity_jieli_ota_from_file.xml e activity_firmware_ota.xml|Layouts de interface, não execução. Zero arquivos nomeados .ufw ou .buf. Há seis ZIP internos não examinados|
|Mostradores|activity_test_ry_dial.xml, activity_dial_custom.xml, activity_dial_video_custom.xml e oito assets/bin/*.bin que somam 2.903.232 bytes|Pistas para a família RY e temas. Não confundir esses arquivos por nome ou tamanho com firmware. São 22 .bin ao todo, inclusive modelos de voz e navegação|
|Voz|libjl_opus, libst_opus, libjl_speex, libst_speex, Microsoft Speech, libsilk_v3_decoder, sherpa-ncnn, ty_vad.bin e ty_kws.bin|Vários caminhos possíveis. O diretório de reconhecimento zipformer declara zh-en. config.pt.apk de 315.801 bytes comprova um pacote de idioma, não reconhecimento local de português|
|Mensageria|libgojni.so de 34.687.316 bytes, ic_qr_card_whatsapp.png, activity_sync_qr_code.xml, activity_telegram_code.xml|A presença do cartão WhatsApp não prova QR de login. O inventário não expõe as strings internas de Go, o conteúdo de conversation.json, recibos, identidade de navegador ou comandos de envio|
|BLE|activity_edit_ble_name.xml e permissões|Nenhum UUID NJY completo aparece nos nomes. Ocorrências de ae00 e ff03 no meio de hashes de recursos não são UUIDs GATT|

Não há correspondência nominal com NJ-LFH-2.0.5, UA5_1.3 ou w171.ufw. Para orientar a próxima análise sem receber o pacote, o leitor binário local tools/apks_inventory.py pode procurar indicadores dentro dos arquivos em vez de apenas em seus nomes. A prova de semântica dos comandos requer dados adicionais e comparação com o tráfego normal.
