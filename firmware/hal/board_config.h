#ifndef CEZ_BOARD_CONFIG_H
#define CEZ_BOARD_CONFIG_H
/* Somente bancada. Substituir as confirmações e os limites após identificação. */
#define TBD_PIN (-1)
#define SOC_CONFIRMED 0
#define FLASH_BYTES 0
#define PANEL_CONFIRMED 0
#define PINS_CONFIRMED 0
#define RECOVERY_VERIFIED 0
#define GPIO_LIMIT 0
#define BOARD_SIGNALS(X) \
 X(LCD_CS,TBD_PIN) X(LCD_CLK,TBD_PIN) X(LCD_RESET,TBD_PIN) X(LCD_TE,TBD_PIN) \
 X(LCD_D0,TBD_PIN) X(LCD_D1,TBD_PIN) X(LCD_D2,TBD_PIN) X(LCD_D3,TBD_PIN) \
 X(TOUCH_SDA,TBD_PIN) X(TOUCH_SCL,TBD_PIN) X(TOUCH_IRQ,TBD_PIN) X(TOUCH_RST,TBD_PIN) \
 X(CROWN_A,TBD_PIN) X(CROWN_B,TBD_PIN) X(KEY,TBD_PIN) X(BAT_ADC,TBD_PIN) \
 X(MIC,TBD_PIN) X(SPEAKER,TBD_PIN) X(MOTOR,TBD_PIN)
#ifndef LCD_WIDTH
#define LCD_WIDTH 410
#endif
#ifndef LCD_HEIGHT
#define LCD_HEIGHT 480
#endif
#ifndef LCD_SWAP_XY
#define LCD_SWAP_XY 0
#endif
#ifndef LCD_OFFSET_X
#define LCD_OFFSET_X 0
#endif
#ifndef LCD_OFFSET_Y
#define LCD_OFFSET_Y 0
#endif
#define UI_W (LCD_SWAP_XY ? LCD_HEIGHT : LCD_WIDTH)
#define UI_H (LCD_SWAP_XY ? LCD_WIDTH : LCD_HEIGHT)
_Static_assert(LCD_SWAP_XY==0 || LCD_SWAP_XY==1, "Rotacao invalida");
_Static_assert(UI_W>=200 && UI_W<=512 && UI_H>=200 && UI_H<=512,"Dimensoes invalidas");
_Static_assert(LCD_OFFSET_X>=0 && LCD_OFFSET_Y>=0 && LCD_OFFSET_X<=65535-LCD_WIDTH &&
               LCD_OFFSET_Y<=65535-LCD_HEIGHT,"Janela invalida");
#ifdef TARGET_HARDWARE
#if !SOC_CONFIRMED || FLASH_BYTES <= 0 || !PANEL_CONFIRMED || !PINS_CONFIRMED || !RECOVERY_VERIFIED
#error "Placa ou recuperacao sem confirmacao. Proibido gerar imagem."
#endif
#ifdef CHARM_TEST_ASSETS
#error "Proibido usar fixtures na placa"
#endif
#define REQUIRE_PIN(name,pin) _Static_assert((pin)>=0 && (pin)<GPIO_LIMIT,#name " sem confirmacao");
BOARD_SIGNALS(REQUIRE_PIN)
#undef REQUIRE_PIN
#endif
#endif
