#include <cstdio>
#include <cstdint>
#include <ctime>
#include <thread>
#include <chrono>

#include "lvgl.h"
#include "ui/GUI.h"
#include "time/date_i18n.h"

static uint8_t sim_fan_speed = 2;
static uint8_t sim_speed_before_boost = 2;
static bool sim_boost_active = false;
static int sim_boost_minutes = 0;
static uint8_t sim_temp_profile = 0;
static bool sim_auto_mode = false;
static bool sim_low_2h_active = false;
static bool sim_was_auto_before_low = false;
static uint8_t sim_speed_before_low = 2;
static int sim_low_seconds_left = 0;

static void update_auto_ui() {
    lv_color_t bg = sim_auto_mode ? lv_color_hex(0x00AEEF) : lv_color_hex(0x002138);
    lv_obj_set_style_bg_color(GUI_Button__screen__buttonauto, bg, LV_PART_MAIN);
    lv_obj_invalidate(GUI_Button__screen__buttonauto);
}

static void update_low2h_ui() {
    lv_color_t bg = sim_low_2h_active ? lv_color_hex(0x00AEEF) : lv_color_hex(0x002138);
    lv_obj_set_style_bg_color(GUI_Button__screen__buttonlow2h, bg, LV_PART_MAIN);
    if (sim_low_2h_active) {
        int mins = (sim_low_seconds_left + 59) / 60;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "1 (%d')", mins);
        lv_label_set_text(GUI_Label__screen__labellow2h, buf);
    } else {
        lv_label_set_text(GUI_Label__screen__labellow2h, "MIN 2H");
    }
    lv_obj_invalidate(GUI_Button__screen__buttonlow2h);
}

static void update_fan_ui() {
    lv_obj_set_style_opa(GUI_Image__screen__fanspeed0, LV_OPA_0, 0);
    lv_obj_set_style_opa(GUI_Image__screen__fanspeed1, LV_OPA_0, 0);
    lv_obj_set_style_opa(GUI_Image__screen__fanspeed2, LV_OPA_0, 0);
    lv_obj_set_style_opa(GUI_Image__screen__fanspeed3, LV_OPA_0, 0);
    lv_obj_set_style_opa(GUI_Image__screen__fanspeedboost, LV_OPA_0, 0);

    lv_obj_t* active = nullptr;
    if (sim_boost_active) {
        active = GUI_Image__screen__fanspeedboost;
    } else {
        switch (sim_fan_speed) {
            case 0: active = GUI_Image__screen__fanspeed0; break;
            case 1: active = GUI_Image__screen__fanspeed1; break;
            case 2: active = GUI_Image__screen__fanspeed2; break;
            case 3: active = GUI_Image__screen__fanspeed3; break;
        }
    }
    if (active) {
        lv_obj_set_style_opa(active, LV_OPA_COVER, 0);
    }

    if (sim_boost_active && sim_boost_minutes > 0) {
        char buf[8];
        int mins = sim_boost_minutes > 99 ? 99 : sim_boost_minutes;
        snprintf(buf, sizeof(buf), "%02d'", mins);
        lv_label_set_text(GUI_Label__screen__boosttimer, buf);
        lv_obj_clear_flag(GUI_Label__screen__boosttimer, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(GUI_Label__screen__boosttimer, LV_OBJ_FLAG_HIDDEN);
    }
}

extern "C" {
void control_manager_increase_fan_speed() {
    if (sim_low_2h_active) {
        sim_low_2h_active = false;
        update_low2h_ui();
    }
    if (sim_boost_active) {
        sim_boost_active = false;
        sim_boost_minutes = 0;
        sim_fan_speed = sim_speed_before_boost;
    } else if (sim_fan_speed < 3) {
        sim_fan_speed++;
        sim_speed_before_boost = sim_fan_speed;
    }
    std::printf("[SIM] Fan speed -> %u\n", sim_fan_speed);
    sim_auto_mode = false;
    update_auto_ui();
    update_fan_ui();
}

void control_manager_decrease_fan_speed() {
    if (sim_low_2h_active) {
        sim_low_2h_active = false;
        update_low2h_ui();
    }
    if (sim_boost_active) {
        sim_boost_active = false;
        sim_boost_minutes = 0;
        sim_fan_speed = sim_speed_before_boost;
    } else if (sim_fan_speed > 0) {
        sim_fan_speed--;
        sim_speed_before_boost = sim_fan_speed;
    }
    std::printf("[SIM] Fan speed -> %u\n", sim_fan_speed);
    sim_auto_mode = false;
    update_auto_ui();
    update_fan_ui();
}

void control_manager_activate_boost() {
    if (sim_low_2h_active) {
        sim_low_2h_active = false;
        update_low2h_ui();
    }
    if (!sim_boost_active) {
        sim_speed_before_boost = sim_fan_speed;
        sim_boost_active = true;
        sim_boost_minutes = 20;
    } else {
        sim_boost_minutes += 20;
    }
    std::printf("[SIM] Boost -> %d min\n", sim_boost_minutes);
    sim_auto_mode = false;
    update_auto_ui();
    update_fan_ui();
}

void control_manager_set_auto_mode() {
    if (sim_low_2h_active) {
        sim_low_2h_active = false;
        update_low2h_ui();
    }
    if (sim_boost_active) {
        sim_boost_active = false;
        sim_boost_minutes = 0;
        update_fan_ui();
    }
    sim_auto_mode = true;
    std::printf("[SIM] Auto mode -> ON\n");
    update_auto_ui();
}

void control_manager_activate_low_2h() {
    if (sim_low_2h_active) {
        sim_low_2h_active = false;
        update_low2h_ui();
        if (sim_was_auto_before_low) {
            sim_auto_mode = true;
            std::printf("[SIM] Low 2h cancelled -> restored AUTO\n");
            update_auto_ui();
        } else {
            sim_fan_speed = sim_speed_before_low;
            std::printf("[SIM] Low 2h cancelled -> restored speed %u\n", sim_fan_speed);
            update_fan_ui();
        }
        return;
    }
    sim_was_auto_before_low = sim_auto_mode;
    sim_speed_before_low = sim_boost_active ? sim_speed_before_boost : sim_fan_speed;
    if (sim_boost_active) {
        sim_boost_active = false;
        sim_boost_minutes = 0;
    }
    sim_auto_mode = false;
    sim_fan_speed = 1;
    sim_low_2h_active = true;
    sim_low_seconds_left = 120 * 60;
    std::printf("[SIM] Low 2h started (was_auto=%d, prev_speed=%u)\n",
                sim_was_auto_before_low ? 1 : 0, sim_speed_before_low);
    update_auto_ui();
    update_fan_ui();
    update_low2h_ui();
}

void control_manager_set_bypass(uint8_t mode) {
    const char* labels[] = { "Etat: 0% (auto)", "Etat: 100% (ouvert 1h)", "Etat: 0% (ferme 1h)" };
    if (mode > 2) return;
    std::printf("[SIM] Bypass -> %s\n", labels[mode]);
    lv_label_set_text(GUI_Label__settings__bypass_status, labels[mode]);
}

void control_manager_set_away_days(uint16_t days) {
    if (days > 0) {
        lv_obj_set_style_image_recolor(GUI_Image__screen__away_icon, lv_color_hex(0xF97316), LV_PART_MAIN);
        std::printf("[SIM] Away -> %u days\n", (unsigned)days);
    } else {
        lv_obj_set_style_image_recolor(GUI_Image__screen__away_icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        std::printf("[SIM] Away -> OFF\n");
    }
    lv_obj_invalidate(GUI_Image__screen__away_icon);
}

uint8_t screen_manager_cycle_ntm_override() {
    static uint8_t mode = 0;
    mode = (mode + 1) % 3;
    std::printf("[SIM] NTM override -> %u\n", mode);
    return mode;
}

void screen_manager_set_brightness(uint8_t brightness) {
    std::printf("[SIM] Brightness -> %u%%\n", brightness);
}

void time_manager_set_timezone(uint8_t tz_index) {
    std::printf("[SIM] Timezone index -> %u\n", tz_index);
}

void error_data_populate_alerts(char* buf, size_t len) {
    std::snprintf(buf, len, "- Filtre a remplacer bientot\n- Avertissement systeme VMC (simu)");
}

void control_manager_set_temp_profile(uint8_t profile) {
    sim_temp_profile = profile;
    std::printf("[SIM] Temp profile -> %u\n", sim_temp_profile);
}
}

static void populate_demo_data() {
    lv_label_set_text(GUI_Label__screen__insideTemp, "21.4°C");
    lv_label_set_text(GUI_Label__screen__outsideTemp, "8.2°C");
    lv_label_set_text(GUI_Label__screen__insideHum, "46%");
    lv_label_set_text(GUI_Label__screen__outsideHum, "74%");
    char filter_buf[32];
    int sim_filter_days = 120;
    formatLocalizedFilterText(sim_filter_days, filter_buf, sizeof(filter_buf));
    lv_label_set_text(GUI_Label__screen__filter, filter_buf);
    lv_color_t fcol = (sim_filter_days <= 0) ? lv_color_hex(0xEF4444)
                    : (sim_filter_days < 10) ? lv_color_hex(0xF97316)
                                             : lv_color_hex(0xFFFFFF);
    lv_obj_set_style_text_color(GUI_Label__screen__filter, fcol, LV_PART_MAIN);
    lv_obj_set_style_opa(GUI_Image__screen__wifi, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(GUI_Image__screen__timesync, lv_color_hex(0x4ADE80), LV_PART_MAIN);
    lv_obj_set_style_image_recolor(GUI_Image__screen__mqttstatus, lv_color_hex(0x4ADE80), LV_PART_MAIN);

    lv_label_set_text(GUI_Label__sensors__temps,
        "Extrait: 21.4 C\nExterieur: 8.2 C\nRejet: 10.1 C\nConsigne: 21.0 C\nRMOT: 11.5 C");
    lv_label_set_text(GUI_Label__sensors__humidity,
        "Extrait: 46%\nExterieur: 74%\nRejet: 82%\nSoufflage: 39%");
    lv_label_set_text(GUI_Label__sensors__fans,
        "Deb Souf: 185 m3/h\nDeb Ext: 185 m3/h\nPWM Souf: 42%\nPWM Ext: 40%");
    lv_label_set_text(GUI_Label__sensors__energy,
        "Conso: 38 W\nAnnee: 214 kWh\nChauf evite: 8.5 W\nBypass: 0%\nFiltre: 120 j");
    update_fan_ui();
}

static void update_clock() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (!lt) return;

    char time_buf[16];
    char date_buf[32];
    std::snprintf(time_buf, sizeof(time_buf), "%02d:%02d", lt->tm_hour, lt->tm_min);
    formatLocalizedDate(lt, date_buf, sizeof(date_buf));

    lv_label_set_text(GUI_Label__screen__time, time_buf);
    lv_label_set_text(GUI_Label__screen__date, date_buf);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    lv_init();
    lv_display_t* disp = lv_sdl_window_create(480, 480);
    lv_sdl_window_set_title(disp, "ComfoSense-Touch UI Simulator");
    lv_sdl_mouse_create();

    GUI_init();
    GUI_init_dropdown_styling();
    populate_demo_data();
    update_clock();

    auto last_sec = std::chrono::steady_clock::now();
    while (true) {
        lv_timer_handler();
        GUI_process_display_refresh();

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - last_sec).count() >= 1) {
            last_sec = now;
            update_clock();
            if (sim_low_2h_active && sim_low_seconds_left > 0) {
                sim_low_seconds_left--;
                if (sim_low_seconds_left == 0) {
                    control_manager_activate_low_2h();
                } else if (sim_low_seconds_left % 60 == 0) {
                    update_low2h_ui();
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return 0;
}
