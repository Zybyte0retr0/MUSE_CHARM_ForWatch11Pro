# Assinatura de abertura

O PNG, o cabeçalho de pixels, a prévia e o ELF com a imagem são privados. O GitHub contém somente a lógica. Não publique saídas da compilação. O programa falha sem um PNG e não usa uma imagem substituta.

1. Prepare a demo Umeox em Linux com `bash tools/preparar-jl701n.sh`.
2. Com Node.js, ImageMagick 7 e readelf instalados, rode na raiz `bash tools/build_logo.sh private/logo-cezbyte.png`.
3. Inspecione o diretório assinatura.* impresso pelo script. Cada execução usa uma cópia local. JL_BUILD pode indicar outro diretório de build da mesma revisão. O alvo é apenas sdk.elf. Não existe etapa de empacotamento, download para o dispositivo ou OTA.

A conversão lê o PNG original sem alterá-lo, preserva a proporção com arredondamento para pixels inteiros e compõe transparência sobre branco para destacar as letras escuras. O limite é 336 × 300 na demo de 368 × 448. Cada pixel usa dois bytes RGB565 em ordem alta primeiro, conforme lv_conf.h da placa. O verificador compara os dados no símbolo cezbyte_pixels da seção .text com a matriz gerada. A prévia abertura.html usa esses bytes e simula a posição central. Ela não é uma captura física.

A integração usa LVGL 8. O hook roda apenas no ramo de inicialização sem carregamento, na tarefa LVGL, após ui_menu_jump. A assinatura ocupa a camada superior por 1400 ms de tempo LVGL e deixa a tela inicial livre em seguida. A emissão de luz, a ordem física dos canais de cor e o tempo até o primeiro desenho dependem da placa.

Na integração com o CezWare do PC, se não houver LVGL, reutilize os bytes via função de desenho da HAL, por linha, depois de conferir resolução, stride e ordem RGB565. Não transporte os pinos ou o boot da placa Umeox. Não aloque um segundo framebuffer para a assinatura.
