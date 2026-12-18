#ifndef CEZBYTE_BOOT_H
#define CEZBYTE_BOOT_H
#include "lvgl.h"
#include "cezbyte_pixels.h"
#if LV_COLOR_DEPTH != 16 || LV_COLOR_16_SWAP != 1
#error "Gere os pixels para a ordem RGB565 do novo display"
#endif
/* A camada superior mantém a assinatura visível na primeira troca de tela.
 * Chamar uma vez, na tarefa de UI, após a criação da tela e de seu display. */
static void cezbyte_boot(void) {
    static const lv_img_dsc_t image = {
        .header = {.cf = LV_IMG_CF_TRUE_COLOR, .w = CEZBYTE_W, .h = CEZBYTE_H},
        .data_size = sizeof cezbyte_pixels,
        .data = cezbyte_pixels
    };
    lv_obj_t *panel = lv_obj_create(lv_layer_top());
    if (!panel) return;
    lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *logo = lv_img_create(panel);
    if (!logo) {
        lv_obj_del(panel);
        return;
    }
    lv_img_set_src(logo, &image);
    lv_obj_center(logo);
    lv_obj_del_delayed(panel, 1400);
}
#endif
