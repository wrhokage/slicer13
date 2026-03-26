#include "screen_service.h"

static service_select_cb_t g_sel = NULL;
static service_back_cb_t   g_back = NULL;

static void btn_sel_cb(lv_event_t *e)
{
    service_action_t act = (service_action_t)(uintptr_t)lv_event_get_user_data(e);
    if (g_sel) g_sel(act);
}

static void btn_back_cb(lv_event_t *e)
{
    (void)e;
    if (g_back) g_back();
}

static lv_obj_t* make_btn(lv_obj_t *parent, const char *txt, int y, service_action_t act)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 560, 90);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, y);
    lv_obj_set_style_radius(btn, 18, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x18212C), 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x2BA6FF), 0);
    lv_obj_add_event_cb(btn, btn_sel_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)act);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);
    lv_obj_center(lbl);
    return btn;
}

void screen_service_show(service_select_cb_t sel_cb, service_back_cb_t back_cb)
{
    g_sel = sel_cb;
    g_back = back_cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SERVICE / CALIBRATION");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_radius(btn_back, 14, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, btn_back_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    make_btn(scr, "CALIBRATE THICKNESS", -160, SERVICE_CAL_THICKNESS);
    make_btn(scr, "CALIBRATE TOUCH",      60, SERVICE_CAL_TOUCH);
    make_btn(scr, "CALIBRATE DEPOSIT ARM",40, SERVICE_CAL_DEPOSIT);
    make_btn(scr, "SHARPEN KNIFE",      140, SERVICE_SHARPEN);
make_btn(scr, "CLEANING MODE",      240, SERVICE_CLEANING);


    lv_obj_t *foot = lv_label_create(scr);
    lv_label_set_text(foot, "NOTE: Calibration is UI-only for now. GPIO + NVS next.");
    lv_obj_set_style_text_color(foot, lv_color_hex(0x60758A), 0);
    lv_obj_align(foot, LV_ALIGN_BOTTOM_MID, 0, -18);
}
