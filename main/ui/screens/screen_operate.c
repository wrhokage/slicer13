#include "screen_operate.h"
#include "rumba_comms.h" 
#include <stdio.h>
#include <stdlib.h>
#include "esp_log.h"

static operate_back_cb_t g_back = NULL;

// UI Object Pointers
static lv_obj_t *lbl_thickness;
static lv_obj_t *sld_thickness;
static lv_obj_t *lbl_conveyor;
static lv_obj_t *sld_conveyor;
static lv_obj_t *lbl_carriage;
static lv_obj_t *sld_carriage;
static lv_obj_t *lbl_chain;
static lv_obj_t *sld_chain;
static lv_obj_t *lbl_feed;
static lv_obj_t *sld_feed;

static lv_obj_t *btn_start;
static lv_obj_t *btn_stop;
static lv_obj_t *lbl_status;

// Current State
static operate_state_t st = {
    .thickness_tenths_mm = 15,
    .conveyor_pct = 35,
    .carriage_pct = 50,
    .chain_pct = 50,
    .feed_pct = 50,
    .running = false
};

static void set_status(const char *txt) {
    lv_label_set_text(lbl_status, txt);
}

// --- CALLBACKS ---

static void thickness_cb(lv_event_t *e) {
    st.thickness_tenths_mm = (uint16_t)lv_slider_get_value(sld_thickness);
    char buf[64];
    snprintf(buf, sizeof(buf), "Thickness: %.1f mm", st.thickness_tenths_mm / 10.0f);
    lv_label_set_text(lbl_thickness, buf);
}

static void motor_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    lv_obj_t *label = (lv_obj_t *)lv_event_get_user_data(e);
    int val = lv_slider_get_value(slider);
    const char *name = "";

    if (slider == sld_conveyor) { st.conveyor_pct = val; name = "Conveyor"; }
    else if (slider == sld_carriage) { st.carriage_pct = val; name = "Carriage"; }
    else if (slider == sld_chain) { st.chain_pct = val; name = "Chain"; }
    else if (slider == sld_feed) { st.feed_pct = val; name = "Feed"; }

    char buf[64];
    snprintf(buf, sizeof(buf), "%s: %d%%", name, val);
    lv_label_set_text(label, buf);
}

static void start_cb(lv_event_t *e) {
    st.running = true;
    set_status("RUNNING");
    lv_obj_add_state(btn_start, LV_STATE_DISABLED);
    lv_obj_clear_state(btn_stop, LV_STATE_DISABLED);

    rumba_comms_send_start_recipe(
        st.thickness_tenths_mm, 
        (float)st.conveyor_pct / 100.0f,
        (float)st.carriage_pct / 100.0f,
        (float)st.chain_pct / 100.0f,
        (float)st.feed_pct / 100.0f
    );
}

static void stop_cb(lv_event_t *e) {
    st.running = false;
    set_status("STOPPED");
    lv_obj_clear_state(btn_start, LV_STATE_DISABLED);
    lv_obj_add_state(btn_stop, LV_STATE_DISABLED);
    rumba_comms_send_stop();
}

static void back_cb(lv_event_t *e) {
    if (g_back) g_back();
}

// --- MAIN UI RENDERER ---

void screen_operate_show(operate_back_cb_t back_fn) {
    g_back = back_fn;
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    // Title
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "OPERATE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    // Back Button (Same size, +4 font notches)
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55); 
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_set_style_text_font(lblb, &lv_font_montserrat_22, 0); 
    lv_obj_center(lblb);

    // Layout Constants for visibility
    int col_l = 30;
    int col_r = 520;
    int sld_w = 380; // Reduced to bring titles "forth"
    int sld_h = 20;

    // --- LEFT COLUMN ---
    lbl_thickness = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_thickness, &lv_font_montserrat_22, 0);
    lv_obj_align(lbl_thickness, LV_ALIGN_TOP_LEFT, col_l, 85);
    sld_thickness = lv_slider_create(scr);
    lv_slider_set_range(sld_thickness, 5, 80);
    lv_obj_set_size(sld_thickness, sld_w, sld_h);
    lv_obj_align(sld_thickness, LV_ALIGN_TOP_LEFT, col_l, 120);
    lv_obj_add_event_cb(sld_thickness, thickness_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lbl_conveyor = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_conveyor, &lv_font_montserrat_22, 0);
    lv_obj_align(lbl_conveyor, LV_ALIGN_TOP_LEFT, col_l, 170);
    sld_conveyor = lv_slider_create(scr);
    lv_obj_set_size(sld_conveyor, sld_w, sld_h);
    lv_obj_align(sld_conveyor, LV_ALIGN_TOP_LEFT, col_l, 205);
    lv_obj_add_event_cb(sld_conveyor, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_conveyor);

    lbl_carriage = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_carriage, &lv_font_montserrat_22, 0);
    lv_obj_align(lbl_carriage, LV_ALIGN_TOP_LEFT, col_l, 255);
    sld_carriage = lv_slider_create(scr);
    lv_obj_set_size(sld_carriage, sld_w, sld_h);
    lv_obj_align(sld_carriage, LV_ALIGN_TOP_LEFT, col_l, 290);
    lv_obj_add_event_cb(sld_carriage, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_carriage);

    // --- RIGHT COLUMN ---
    lbl_chain = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_chain, &lv_font_montserrat_22, 0);
    lv_obj_align(lbl_chain, LV_ALIGN_TOP_LEFT, col_r, 85);
    sld_chain = lv_slider_create(scr);
    lv_obj_set_size(sld_chain, sld_w, sld_h);
    lv_obj_align(sld_chain, LV_ALIGN_TOP_LEFT, col_r, 120);
    lv_obj_add_event_cb(sld_chain, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_chain);

    lbl_feed = lv_label_create(scr);
    lv_obj_set_style_text_font(lbl_feed, &lv_font_montserrat_22, 0);
    lv_obj_align(lbl_feed, LV_ALIGN_TOP_LEFT, col_r, 170);
    sld_feed = lv_slider_create(scr);
    lv_obj_set_size(sld_feed, sld_w, sld_h);
    lv_obj_align(sld_feed, LV_ALIGN_TOP_LEFT, col_r, 205);
    lv_obj_add_event_cb(sld_feed, motor_cb, LV_EVENT_VALUE_CHANGED, lbl_feed);

    // Main Buttons
    btn_start = lv_btn_create(scr);
    lv_obj_set_size(btn_start, 280, 100);
    lv_obj_align(btn_start, LV_ALIGN_BOTTOM_LEFT, 30, -40);
    lv_obj_set_style_bg_color(btn_start, lv_color_hex(0x2ECC71), 0);
    lv_obj_add_event_cb(btn_start, start_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *ls = lv_label_create(btn_start);
    lv_label_set_text(ls, "START");
    lv_obj_set_style_text_font(ls, &lv_font_montserrat_26, 0);
    lv_obj_center(ls);

    btn_stop = lv_btn_create(scr);
    lv_obj_set_size(btn_stop, 280, 100);
    lv_obj_align(btn_stop, LV_ALIGN_BOTTOM_RIGHT, -30, -40);
    lv_obj_set_style_bg_color(btn_stop, lv_color_hex(0xE74C3C), 0);
    lv_obj_add_event_cb(btn_stop, stop_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lp = lv_label_create(btn_stop);
    lv_label_set_text(lp, "STOP");
    lv_obj_set_style_text_font(lp, &lv_font_montserrat_26, 0);
    lv_obj_center(lp);

    lbl_status = lv_label_create(scr);
    lv_obj_align(lbl_status, LV_ALIGN_BOTTOM_MID, 0, -10);
    
    // Initial UI Sync
    operate_set_state(&st);
}

// --- STATE MANAGER ---

void operate_set_state(const operate_state_t *s) {
    if (!s) return;
    st = *s;

    if (sld_thickness) lv_slider_set_value(sld_thickness, st.thickness_tenths_mm, LV_ANIM_OFF);
    if (sld_conveyor)  lv_slider_set_value(sld_conveyor,  st.conveyor_pct, LV_ANIM_OFF);
    if (sld_carriage)  lv_slider_set_value(sld_carriage,  st.carriage_pct, LV_ANIM_OFF);
    if (sld_chain)     lv_slider_set_value(sld_chain,     st.chain_pct, LV_ANIM_OFF);
    if (sld_feed)      lv_slider_set_value(sld_feed,      st.feed_pct, LV_ANIM_OFF);

    thickness_cb(NULL);
    lv_obj_send_event(sld_conveyor, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_carriage, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_chain,    LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(sld_feed,     LV_EVENT_VALUE_CHANGED, NULL);

    if (btn_start && btn_stop) {
        if (st.running) {
            lv_obj_add_state(btn_start, LV_STATE_DISABLED);
            lv_obj_clear_state(btn_stop, LV_STATE_DISABLED);
            set_status("RUNNING");
        } else {
            lv_obj_clear_state(btn_start, LV_STATE_DISABLED);
            lv_obj_add_state(btn_stop, LV_STATE_DISABLED);
            set_status("READY");
        }
    }
}