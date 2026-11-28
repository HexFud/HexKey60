// HexKey60 - protocollo Raw HID per il controller RGB (host -> LED per frame)
#include QMK_KEYBOARD_H
#include "raw_hid.h"
#define NLED 68
static bool host_mode = false, was_on = true;
static uint32_t last_frame = 0;
static uint8_t front[NLED][3], back[NLED][3];

static void set_host(bool on) {
    if (on == host_mode) return;
    host_mode = on; last_frame = timer_read32();
    if (on) { was_on = rgb_matrix_is_enabled(); rgb_matrix_enable_noeeprom(); }
    else if (!was_on) rgb_matrix_disable_noeeprom();
}
void raw_hid_receive(uint8_t *d, uint8_t len) {
    switch (d[0]) {
        case 0x01: { uint8_t r[32] = {1, 1, NLED, MATRIX_ROWS, MATRIX_COLS, host_mode}; raw_hid_send(r, 32); } break;
        case 0x02: set_host(d[1]); break;                                  // modalita' host on/off
        case 0x10: for (uint8_t i = 0; i < d[2] && i < 9 && d[1] + i < NLED; i++) memcpy(back[d[1] + i], &d[3 + 3 * i], 3); break;
        case 0x11: memcpy(front, back, sizeof front); last_frame = timer_read32(); break; // commit frame
        case 0x03: was_on = true; rgb_matrix_enable(); rgb_matrix_mode(RGB_MATRIX_SOLID_COLOR); rgb_matrix_sethsv(d[1], d[2], d[3]); break; // salva su EEPROM
    }
}
void keyboard_pre_init_kb(void) {
    wait_ms(150);
    keyboard_pre_init_user();
}
void housekeeping_task_kb(void) { if (host_mode && timer_elapsed32(last_frame) > 2000) set_host(false); } // software chiuso
bool rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max) {
    if (!rgb_matrix_indicators_advanced_user(led_min, led_max)) return false;
    if (host_mode) for (uint8_t i = led_min; i < led_max; i++) rgb_matrix_set_color(i, front[i][0], front[i][1], front[i][2]);
    return true;
}
bool process_record_kb(uint16_t kc, keyrecord_t *rec) {
    if (host_mode && rec->event.type == KEY_EVENT) { uint8_t r[32] = {0x20, rec->event.key.row, rec->event.key.col, rec->event.pressed}; raw_hid_send(r, 32); }
    return process_record_user(kc, rec);
}
