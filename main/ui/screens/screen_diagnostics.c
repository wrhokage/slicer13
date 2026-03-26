#include "screen_diagnostics.h"

#define MOTORS 7

static const char *motor_names[MOTORS] = {
    "CARRIAGE", "CONVEYOR","THICKNESS", "CHAIN", "DEFLECTOR UP", "FEEDER", "DEFLECTOR DOWN" };

static lv_obj_t *rpm_bar[MOTORS];
static lv_obj_t *pwm_bar[MOTORS];
static lv_obj_t *tach_led[MOTORS];
static lv_obj_t *therm_led[MOTORS];

static lv_obj_t *led_estop;
static lv_obj_t *led_guard;
static lv_obj_t *led_home;
static lv_obj_t *led_knife;
static lv_obj_t *lbl_status;

static diag_back_cb_t g_back = NULL;
static lv_timer_t *demo_timer = NULL;

static void style_led(lv_obj_t *led, bool on, lv_color_t on_col, lv_color_t off_col)
{
    lv_obj_set_style_bg_color(led, on ? on_col : off_col, 0);
    lv_obj_set_style_radius(led, LV_RADIUS_CIRCLE, 0);
}

static lv_color_t rpm_color(uint16_t v) {
    if (v < 60) return lv_color_hex(0x2ECC71);  // green
    if (v < 85) return lv_color_hex(0xF1C40F);  // yellow
    return lv_color_hex(0xE74C3C);              // red
}

static void back_btn_cb(lv_event_t *e)
{
    (void)e;
    if (demo_timer) { lv_timer_del(demo_timer); demo_timer = NULL; }
    if (g_back) g_back();
}

static void demo_tick(lv_timer_t *t)
{
    (void)t;
    static uint8_t p = 0;
    p = (p + 3) % 101;

    // fake moving values so you SEE activity immediately
    for (int i = 0; i < MOTORS; i++) {
        uint16_t rpm = (p + i * 11) % 101;
        uint8_t pwm  = (p + i * 7) % 101;
        bool tach_ok = true;
        bool th_ok   = true;

        diag_set_motor((uint8_t)i, rpm, pwm, tach_ok, th_ok);
    }

    // fake safety/knife
    diag_set_safety(true, true, true);
    diag_set_knife((p > 50));
    diag_set_status("OK: Demo data running (replace with real sensors)");
}

static lv_obj_t *make_led_label(lv_obj_t *parent, const char *txt, int x, int y, lv_obj_t **out_led)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, 200, 40);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_pos(cont, x, y);

    lv_obj_t *led = lv_obj_create(cont);
    lv_obj_set_size(led, 18, 18);
    lv_obj_align(led, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *lbl = lv_label_create(cont);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xE6EEF7), 0);
    lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 28, 0);

    *out_led = led;
    return cont;
}

void screen_diagnostics_show(diag_back_cb_t back_cb)
{
    g_back = back_cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "DIAGNOSTICS");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Back button
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_radius(btn_back, 14, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    // Safety + knife panel
    make_led_label(scr, "HOME POSITION", 20, 90, &led_estop);
    make_led_label(scr, "THICKNESS HOME",  20, 135, &led_guard);
    make_led_label(scr, "FEEDER HOME  ",   20, 180, &led_home);
    make_led_label(scr, "BLADE RELAY",  20, 225, &led_knife);

    // Motor tiles
    const int start_x = 250;
    const int start_y = 90;
    const int col_w   = 250;
    const int row_h   = 120;

    for (int i = 0; i < MOTORS; i++) {
        int col = (i % 3);
        int row = (i / 3);

        lv_obj_t *tile = lv_obj_create(scr);
        lv_obj_set_size(tile, 230, 105);
        lv_obj_set_pos(tile, start_x + col * col_w, start_y + row * row_h);
        lv_obj_set_style_radius(tile, 16, 0);
        lv_obj_set_style_bg_color(tile, lv_color_hex(0x18212C), 0);
        lv_obj_set_style_border_width(tile, 2, 0);
        lv_obj_set_style_border_color(tile, lv_color_hex(0x243244), 0);

        lv_obj_t *name = lv_label_create(tile);
        lv_label_set_text(name, motor_names[i]);
        lv_obj_set_style_text_color(name, lv_color_hex(0xE6EEF7), 0);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, 12, 8);

        lv_obj_t *lbl_rpm = lv_label_create(tile);
        lv_label_set_text(lbl_rpm, "RPM");
        lv_obj_set_style_text_color(lbl_rpm, lv_color_hex(0x8FA3B8), 0);
        lv_obj_align(lbl_rpm, LV_ALIGN_TOP_LEFT, 12, 35);

        rpm_bar[i] = lv_bar_create(tile);
        lv_bar_set_range(rpm_bar[i], 0, 100);
        lv_obj_set_size(rpm_bar[i], 150, 12);
        lv_obj_align(rpm_bar[i], LV_ALIGN_TOP_LEFT, 55, 38);
        lv_obj_set_style_bg_color(rpm_bar[i], lv_color_hex(0x1A2330), LV_PART_MAIN);
        lv_obj_set_style_bg_color(rpm_bar[i], lv_color_hex(0x2ECC71), LV_PART_INDICATOR);

        lv_obj_t *lbl_pwm = lv_label_create(tile);
        lv_label_set_text(lbl_pwm, "PWM");
        lv_obj_set_style_text_color(lbl_pwm, lv_color_hex(0x8FA3B8), 0);
        lv_obj_align(lbl_pwm, LV_ALIGN_TOP_LEFT, 12, 60);

        pwm_bar[i] = lv_bar_create(tile);
        lv_bar_set_range(pwm_bar[i], 0, 100);
        lv_obj_set_size(pwm_bar[i], 150, 12);
        lv_obj_align(pwm_bar[i], LV_ALIGN_TOP_LEFT, 55, 63);
        lv_obj_set_style_bg_color(pwm_bar[i], lv_color_hex(0x1A2330), LV_PART_MAIN);
        lv_obj_set_style_bg_color(pwm_bar[i], lv_color_hex(0x2BA6FF), LV_PART_INDICATOR);

        // Tach + thermal LEDs
        tach_led[i] = lv_obj_create(tile);
        lv_obj_set_size(tach_led[i], 16, 16);
        lv_obj_align(tach_led[i], LV_ALIGN_RIGHT_MID, -12, -10);

        therm_led[i] = lv_obj_create(tile);
        lv_obj_set_size(therm_led[i], 16, 16);
        lv_obj_align(therm_led[i], LV_ALIGN_RIGHT_MID, -12, 18);

        // default states
        style_led(tach_led[i], true, lv_color_hex(0x2ECC71), lv_color_hex(0x2C3E50));
        style_led(therm_led[i], true, lv_color_hex(0x2ECC71), lv_color_hex(0x2C3E50));
    }

    // Status bar
    lbl_status = lv_label_create(scr);
    lv_label_set_text(lbl_status, "Status: ---");
    lv_obj_set_style_text_color(lbl_status, lv_color_hex(0x60758A), 0);
    lv_obj_align(lbl_status, LV_ALIGN_BOTTOM_MID, 0, -18);

    // start demo activity so you see it working immediately
    demo_timer = lv_timer_create(demo_tick, 150, NULL);
}

/* ===== public setters (call from real IO later) ===== */

void diag_set_safety(bool estop_ok, bool guard_ok, bool home_ok)
{
    style_led(led_estop, estop_ok, lv_color_hex(0x2ECC71), lv_color_hex(0xE74C3C));
    style_led(led_guard, guard_ok, lv_color_hex(0x2ECC71), lv_color_hex(0xE74C3C));
    style_led(led_home,  home_ok,  lv_color_hex(0x2ECC71), lv_color_hex(0xE74C3C));
}

void diag_set_knife(bool contactor_on)
{
    style_led(led_knife, contactor_on, lv_color_hex(0x9B59B6), lv_color_hex(0x2C3E50));
}

void diag_set_motor(uint8_t id, uint16_t rpm_pct, uint8_t pwm_pct, bool tach_ok, bool thermal_ok)
{
    if (id >= MOTORS) return;

    lv_bar_set_value(rpm_bar[id], rpm_pct, LV_ANIM_OFF);
    lv_bar_set_value(pwm_bar[id], pwm_pct, LV_ANIM_OFF);

    lv_obj_set_style_bg_color(rpm_bar[id], rpm_color(rpm_pct), LV_PART_INDICATOR);

    style_led(tach_led[id],  tach_ok,   lv_color_hex(0x2ECC71), lv_color_hex(0xE74C3C));
    style_led(therm_led[id], thermal_ok,lv_color_hex(0x2ECC71), lv_color_hex(0xE74C3C));
}

void diag_set_status(const char *text)
{
    if (!lbl_status) return;
    lv_label_set_text(lbl_status, text);
}
