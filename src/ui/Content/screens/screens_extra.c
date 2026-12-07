#include "../../GUI.h"

static lv_obj_t* create_nav_btn(lv_obj_t* parent, const char* txt, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_event_cb_t cb) {
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_align(btn, LV_ALIGN_CENTER);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, w, 34);
    lv_obj_set_style_radius(btn, 12, LV_PART_MAIN);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x00AEEF), LV_PART_MAIN);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_obj_set_align(lbl, LV_ALIGN_CENTER);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbl, &largebold_1, LV_PART_MAIN);
    return btn;
}

static lv_obj_t* create_card(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h, const char* title) {
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_align(card, LV_ALIGN_CENTER);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, w, h);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x002138), LV_PART_MAIN);
    lv_obj_set_style_border_color(card, lv_color_hex(0x0B3B59), LV_PART_MAIN);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(card, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_all(card, 10, LV_PART_MAIN);

    lv_obj_t* hdr = lv_label_create(card);
    lv_obj_set_align(hdr, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(hdr, title);
    lv_obj_set_style_text_color(hdr, lv_color_hex(0x00AEEF), LV_PART_MAIN);
    lv_obj_set_style_text_font(hdr, &defaultsmall_1, LV_PART_MAIN);
    return card;
}

void GUI_initScreen__settings() {
    GUI_Screen__settings = lv_obj_create(NULL);
    lv_obj_remove_flag(GUI_Screen__settings, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(GUI_Screen__settings, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(GUI_Screen__settings, LV_OPA_COVER, LV_PART_MAIN);

    // Top navigation bar
    lv_obj_t* topbar = lv_obj_create(GUI_Screen__settings);
    lv_obj_remove_flag(topbar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_align(topbar, LV_ALIGN_CENTER);
    lv_obj_set_pos(topbar, 0, -202);
    lv_obj_set_size(topbar, 465, 56);
    lv_obj_set_style_bg_color(topbar, lv_color_hex(0x002138), LV_PART_MAIN);
    lv_obj_set_style_border_width(topbar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(topbar, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(topbar, 14, LV_PART_MAIN);

    create_nav_btn(topbar, "< ACCUEIL", -157, 0, 136, GUI_event__Button__nav__to_main);
    lv_obj_t* title = lv_label_create(topbar);
    lv_obj_set_align(title, LV_ALIGN_CENTER);
    lv_obj_set_pos(title, 0, 0);
    lv_label_set_text(title, "REGLAGES");
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &largebold_1, LV_PART_MAIN);
    create_nav_btn(topbar, "CAPTEURS >", 157, 0, 136, GUI_event__Button__nav__to_sensors);

    // Card 1: Display & Night Time Mode
    lv_obj_t* disp_card = create_card(GUI_Screen__settings, 0, -96, 465, 130, "ECRAN & MODE NUIT");

    GUI_Button__settings__ntm = lv_button_create(disp_card);
    lv_obj_set_align(GUI_Button__settings__ntm, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_pos(GUI_Button__settings__ntm, 0, -4);
    lv_obj_set_size(GUI_Button__settings__ntm, 150, 32);
    lv_obj_set_style_radius(GUI_Button__settings__ntm, 12, LV_PART_MAIN);
    lv_obj_set_style_bg_color(GUI_Button__settings__ntm, lv_color_hex(0x0B3B59), LV_PART_MAIN);
    lv_obj_add_event_cb(GUI_Button__settings__ntm, GUI_event__Button__settings__ntm__Clicked, LV_EVENT_CLICKED, NULL);
    GUI_Label__settings__ntm_label = lv_label_create(GUI_Button__settings__ntm);
    lv_obj_set_align(GUI_Label__settings__ntm_label, LV_ALIGN_CENTER);
    lv_label_set_text(GUI_Label__settings__ntm_label, "NUIT: AUTO");
    lv_obj_set_style_text_color(GUI_Label__settings__ntm_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__settings__ntm_label, &largebold_1, LV_PART_MAIN);

    lv_obj_t* br_lbl = lv_label_create(disp_card);
    lv_obj_set_align(br_lbl, LV_ALIGN_BOTTOM_LEFT);
    lv_obj_set_pos(br_lbl, 0, -28);
    lv_label_set_text(br_lbl, "Luminosite");
    lv_obj_set_style_text_color(br_lbl, lv_color_hex(0xCBD5E1), LV_PART_MAIN);
    lv_obj_set_style_text_font(br_lbl, &defaultsmall_1, LV_PART_MAIN);

    GUI_Label__settings__brightness_val = lv_label_create(disp_card);
    lv_obj_set_align(GUI_Label__settings__brightness_val, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_set_pos(GUI_Label__settings__brightness_val, 0, -28);
    lv_label_set_text(GUI_Label__settings__brightness_val, "80%");
    lv_obj_set_style_text_color(GUI_Label__settings__brightness_val, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__settings__brightness_val, &defaultsmall_1, LV_PART_MAIN);

    GUI_Slider__settings__brightness = lv_slider_create(disp_card);
    lv_obj_set_align(GUI_Slider__settings__brightness, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_size(GUI_Slider__settings__brightness, 420, 14);
    lv_slider_set_range(GUI_Slider__settings__brightness, 5, 100);
    lv_slider_set_value(GUI_Slider__settings__brightness, 80, LV_ANIM_OFF);
    lv_obj_add_event_cb(GUI_Slider__settings__brightness, GUI_event__Slider__settings__brightness__Changed, LV_EVENT_VALUE_CHANGED, NULL);

    // Card 2: Timezone
    lv_obj_t* tz_card = create_card(GUI_Screen__settings, 0, 22, 465, 84, "FUSEAU HORAIRE");
    GUI_Dropdown__settings__timezone = lv_dropdown_create(tz_card);
    lv_obj_set_align(GUI_Dropdown__settings__timezone, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_size(GUI_Dropdown__settings__timezone, 420, 36);
    lv_dropdown_set_options(GUI_Dropdown__settings__timezone, "UTC+0\nEurope/Paris (CET)\nEurope/Athenes (EET)\nUS/Est (EST)\nUS/Pacifique (PST)");
    lv_dropdown_set_selected(GUI_Dropdown__settings__timezone, 1);
    lv_obj_add_event_cb(GUI_Dropdown__settings__timezone, GUI_event__Dropdown__settings__timezone__Changed, LV_EVENT_VALUE_CHANGED, NULL);

    // Card 3: Bypass Indicator & Commands
    lv_obj_t* bp_card = create_card(GUI_Screen__settings, 0, 148, 465, 144, "CONTROLE BYPASS");
    GUI_Label__settings__bypass_status = lv_label_create(bp_card);
    lv_obj_set_align(GUI_Label__settings__bypass_status, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(GUI_Label__settings__bypass_status, 0, 28);
    lv_label_set_text(GUI_Label__settings__bypass_status, "Etat: --% (auto)");
    lv_obj_set_style_text_color(GUI_Label__settings__bypass_status, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__settings__bypass_status, &defaultsmall_1, LV_PART_MAIN);

    create_nav_btn(bp_card, "AUTO", -142, 34, 125, GUI_event__Button__settings__bypass_auto__Clicked);
    create_nav_btn(bp_card, "OUVRIR 1H", 0, 34, 125, GUI_event__Button__settings__bypass_open__Clicked);
    create_nav_btn(bp_card, "FERMER 1H", 142, 34, 125, GUI_event__Button__settings__bypass_close__Clicked);
}

void GUI_initScreen__sensors() {
    GUI_Screen__sensors = lv_obj_create(NULL);
    lv_obj_remove_flag(GUI_Screen__sensors, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(GUI_Screen__sensors, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(GUI_Screen__sensors, LV_OPA_COVER, LV_PART_MAIN);

    // Top navigation bar
    lv_obj_t* topbar = lv_obj_create(GUI_Screen__sensors);
    lv_obj_remove_flag(topbar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_align(topbar, LV_ALIGN_CENTER);
    lv_obj_set_pos(topbar, 0, -202);
    lv_obj_set_size(topbar, 465, 56);
    lv_obj_set_style_bg_color(topbar, lv_color_hex(0x002138), LV_PART_MAIN);
    lv_obj_set_style_border_width(topbar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(topbar, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(topbar, 14, LV_PART_MAIN);

    create_nav_btn(topbar, "< REGLAGES", -157, 0, 136, GUI_event__Button__nav__to_settings);
    lv_obj_t* title = lv_label_create(topbar);
    lv_obj_set_align(title, LV_ALIGN_CENTER);
    lv_obj_set_pos(title, 0, 0);
    lv_label_set_text(title, "CAPTEURS");
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &largebold_1, LV_PART_MAIN);
    create_nav_btn(topbar, "ACCUEIL >", 157, 0, 136, GUI_event__Button__nav__to_main);

    lv_obj_t* c_temp = create_card(GUI_Screen__sensors, -118, -55, 226, 185, "TEMPERATURES");
    GUI_Label__sensors__temps = lv_label_create(c_temp);
    lv_obj_set_align(GUI_Label__sensors__temps, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(GUI_Label__sensors__temps, 0, 28);
    lv_label_set_text(GUI_Label__sensors__temps, "Extrait: --.- C\nExterieur: --.- C\nRejet: --.- C\nConsigne: --.- C\nRMOT: --.- C");
    lv_obj_set_style_text_color(GUI_Label__sensors__temps, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__sensors__temps, &defaultsmall_1, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(GUI_Label__sensors__temps, 6, LV_PART_MAIN);

    lv_obj_t* c_hum = create_card(GUI_Screen__sensors, 118, -55, 226, 185, "HUMIDITE");
    GUI_Label__sensors__humidity = lv_label_create(c_hum);
    lv_obj_set_align(GUI_Label__sensors__humidity, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(GUI_Label__sensors__humidity, 0, 28);
    lv_label_set_text(GUI_Label__sensors__humidity, "Extrait: --%\nExterieur: --%\nRejet: --%\nSoufflage: --%");
    lv_obj_set_style_text_color(GUI_Label__sensors__humidity, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__sensors__humidity, &defaultsmall_1, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(GUI_Label__sensors__humidity, 6, LV_PART_MAIN);

    lv_obj_t* c_fan = create_card(GUI_Screen__sensors, -118, 138, 226, 180, "VENTILATEURS");
    GUI_Label__sensors__fans = lv_label_create(c_fan);
    lv_obj_set_align(GUI_Label__sensors__fans, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(GUI_Label__sensors__fans, 0, 28);
    lv_label_set_text(GUI_Label__sensors__fans, "Deb Souf: -- m3/h\nDeb Ext: -- m3/h\nPWM Souf: --%\nPWM Ext: --%");
    lv_obj_set_style_text_color(GUI_Label__sensors__fans, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__sensors__fans, &defaultsmall_1, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(GUI_Label__sensors__fans, 6, LV_PART_MAIN);

    lv_obj_t* c_eng = create_card(GUI_Screen__sensors, 118, 138, 226, 180, "ENERGIE & ETAT");
    GUI_Label__sensors__energy = lv_label_create(c_eng);
    lv_obj_set_align(GUI_Label__sensors__energy, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(GUI_Label__sensors__energy, 0, 28);
    lv_label_set_text(GUI_Label__sensors__energy, "Conso: -- W\nAnnee: -- kWh\nChauf evite: -- W\nBypass: --%\nFiltre: -- j");
    lv_obj_set_style_text_color(GUI_Label__sensors__energy, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(GUI_Label__sensors__energy, &defaultsmall_1, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(GUI_Label__sensors__energy, 6, LV_PART_MAIN);
}
