#include "../GUI.h"

#ifdef GUI_EXTERNAL_CUSTOM_CALLBACK_FUNCTION_FILE
 #include GUI_EXTERNAL_CUSTOM_CALLBACK_FUNCTION_FILE
#endif

#include <stdio.h>
#include <Arduino.h>

extern void control_manager_increase_fan_speed();
extern void control_manager_decrease_fan_speed();
extern void control_manager_activate_boost();
extern void control_manager_set_auto_mode();
extern void control_manager_activate_low_2h();
extern void control_manager_set_away_days(uint16_t days);
extern void error_data_populate_alerts(char* buf, size_t len);
extern void control_manager_set_bypass(uint8_t mode);
extern uint8_t screen_manager_cycle_ntm_override();
extern void screen_manager_set_brightness(uint8_t brightness);
extern void time_manager_set_timezone(uint8_t tz_index);
extern void control_manager_set_temp_profile(uint8_t profile);

static volatile bool refresh_requested = false;


// ============================================================================
// OPTIMIZED DEBOUNCE - Faster double-tap capability
// ============================================================================

static unsigned long last_plus_press = 0;
static unsigned long last_minus_press = 0;
static unsigned long last_boost_press = 0;
static unsigned long last_auto_press = 0;
static unsigned long last_low2h_press = 0;
static unsigned long last_dropdown_change = 0;

// ⚡ OPTIMIZED: 100ms debounce
static const unsigned long BUTTON_DEBOUNCE_MS = 50;

static bool is_too_soon(unsigned long* last_press_time) {
    unsigned long now = millis();
    unsigned long elapsed = now - *last_press_time;
    
    if (elapsed < BUTTON_DEBOUNCE_MS) {
        printf("⚠️  Button debounce (%lu ms since last)\n", elapsed);
        return true;
    }
    
    *last_press_time = now;
    return false;
}

// ============================================================================
// DISPLAY REFRESH - ONLY FOR BACKGROUND UPDATES (like TimeManager)
// ============================================================================

void GUI_request_display_refresh(void) {
    refresh_requested = true;
}

void GUI_process_display_refresh(void) {
    if (refresh_requested) {
        lv_refr_now(NULL);
        refresh_requested = false;
    }
}

// ============================================================================
// BUTTON HANDLERS - Fast and responsive WITHOUT forced refresh!
// ============================================================================

void GUI_event__Button__screen__BSpeedPlus__Clicked (lv_event_t* event) {
    if (is_too_soon(&last_plus_press)) return;
    
    printf(" [+] Fan Speed\n");
    control_manager_increase_fan_speed();
    GUI_request_display_refresh();
    //  NO GUI_request_display_refresh() - images update on next timer cycle
    // This happens in < 1ms because main loop calls lv_timer_handler() constantly
}

void GUI_event__Button__screen__BSpeedMinus__Clicked (lv_event_t* event) {
    if (is_too_soon(&last_minus_press)) return;
    
    printf(" [-] Fan Speed\n");
    control_manager_decrease_fan_speed();
    GUI_request_display_refresh();
    //  NO forced refresh needed
}

void GUI_event__Button__screen__buttonspeedboost__Clicked (lv_event_t* event) {
    if (is_too_soon(&last_boost_press)) return;
    
    printf(" [BOOST]\n");
    control_manager_activate_boost();
    GUI_request_display_refresh();
    //  NO forced refresh needed
}

void GUI_event__Button__screen__buttonauto__Clicked (lv_event_t* event) {
    if (is_too_soon(&last_auto_press)) return;

    printf(" [AUTO]\n");
    control_manager_set_auto_mode();
    GUI_request_display_refresh();
}

void GUI_event__Button__screen__buttonlow2h__Clicked (lv_event_t* event) {
    if (is_too_soon(&last_low2h_press)) return;

    printf(" [LOW 2H]\n");
    control_manager_activate_low_2h();
    GUI_request_display_refresh();
}

static uint16_t away_days_draft = 7;

static void update_away_modal_label(void) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%u j", (unsigned)away_days_draft);
    lv_label_set_text(GUI_Label__screen__away_days_val, buf);
}

void GUI_event__Button__screen__buttonaway__Clicked (lv_event_t* event) {
    (void)event;
    update_away_modal_label();
    lv_obj_clear_flag(GUI_Panel__screen__away_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Button__away__minus__Clicked (lv_event_t* event) {
    (void)event;
    if (away_days_draft > 1) {
        away_days_draft--;
        update_away_modal_label();
        GUI_request_display_refresh();
    }
}

void GUI_event__Button__away__plus__Clicked (lv_event_t* event) {
    (void)event;
    if (away_days_draft < 30) {
        away_days_draft++;
        update_away_modal_label();
        GUI_request_display_refresh();
    }
}

void GUI_event__Button__away__confirm__Clicked (lv_event_t* event) {
    (void)event;
    control_manager_set_away_days(away_days_draft);
    lv_obj_add_flag(GUI_Panel__screen__away_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Button__away__off__Clicked (lv_event_t* event) {
    (void)event;
    control_manager_set_away_days(0);
    lv_obj_add_flag(GUI_Panel__screen__away_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Button__away__close__Clicked (lv_event_t* event) {
    (void)event;
    lv_obj_add_flag(GUI_Panel__screen__away_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Image__screen__warning__Clicked (lv_event_t* event) {
    (void)event;
    char buf[256];
    error_data_populate_alerts(buf, sizeof(buf));
    lv_label_set_text(GUI_Label__screen__alert_text, buf);
    lv_obj_clear_flag(GUI_Panel__screen__alert_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Button__alert__close__Clicked (lv_event_t* event) {
    (void)event;
    lv_obj_add_flag(GUI_Panel__screen__alert_modal, LV_OBJ_FLAG_HIDDEN);
    GUI_request_display_refresh();
}

void GUI_event__Button__screen__buttonmenu__Clicked (lv_event_t* event) {
    (void)event;
    lv_screen_load(GUI_Screen__settings);
    GUI_request_display_refresh();
}

void GUI_event__Button__nav__to_main (lv_event_t* event) {
    (void)event;
    lv_screen_load(GUI_Screen__screen);
    GUI_request_display_refresh();
}

void GUI_event__Button__nav__to_settings (lv_event_t* event) {
    (void)event;
    lv_screen_load(GUI_Screen__settings);
    GUI_request_display_refresh();
}

void GUI_event__Button__nav__to_sensors (lv_event_t* event) {
    (void)event;
    lv_screen_load(GUI_Screen__sensors);
    GUI_request_display_refresh();
}

void GUI_event__Button__settings__ntm__Clicked (lv_event_t* event) {
    (void)event;
    uint8_t mode = screen_manager_cycle_ntm_override();
    const char* labels[] = { "NUIT: AUTO", "NUIT: ON", "NUIT: OFF" };
    if (mode > 2) mode = 0;
    lv_label_set_text(GUI_Label__settings__ntm_label, labels[mode]);
    GUI_request_display_refresh();
}

void GUI_event__Slider__settings__brightness__Changed (lv_event_t* event) {
    lv_obj_t* slider = lv_event_get_target(event);
    int32_t val = lv_slider_get_value(slider);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", (int)val);
    lv_label_set_text(GUI_Label__settings__brightness_val, buf);
    screen_manager_set_brightness((uint8_t)val);
}

void GUI_event__Dropdown__settings__timezone__Changed (lv_event_t* event) {
    lv_obj_t* dd = lv_event_get_target(event);
    uint16_t sel = lv_dropdown_get_selected(dd);
    time_manager_set_timezone((uint8_t)sel);
    GUI_request_display_refresh();
}

void GUI_event__Button__settings__bypass_auto__Clicked (lv_event_t* event) {
    (void)event;
    control_manager_set_bypass(0);
}

void GUI_event__Button__settings__bypass_open__Clicked (lv_event_t* event) {
    (void)event;
    control_manager_set_bypass(1);
}

void GUI_event__Button__settings__bypass_close__Clicked (lv_event_t* event) {
    (void)event;
    control_manager_set_bypass(2);
}

//==============TEST=============
// Called on LV_EVENT_PRESSED to make sure the dropdown list gets drawn immediately



void GUI_event__Dropdown__screen__modedropdown__Ready(lv_event_t* e) {
    lv_obj_t *dropdown= lv_event_get_target(e);
//essential for the list to display instantly
    GUI_request_display_refresh();   

}

//============================


// ============================================================================
// DROPDOWN HANDLER - Closes dropdown WITHOUT blocking refresh
// ============================================================================

void GUI_event__Dropdown__screen__modedropdown__Value_Changed (lv_event_t* event) {
    if (is_too_soon(&last_dropdown_change)) return;
    
    lv_obj_t *dropdown = lv_event_get_target(event);
    uint16_t selected = lv_dropdown_get_selected(dropdown);
    
    printf(" [DROPDOWN] %d\n", selected);
        //  Close dropdown and invalidate - NO forced refresh!
    lv_dropdown_close(dropdown);
    GUI_request_display_refresh();   
    lv_obj_invalidate(dropdown);

    control_manager_set_temp_profile((uint8_t)selected);
    

    
    // Dropdown will close on next lv_timer_handler() cycle (< 1ms)
}

// ============================================================================
// DROPDOWN STYLING
// ============================================================================

static void dropdown_list_styling_cb(lv_event_t *e) {
    lv_obj_t *list = lv_event_get_target(e);
    lv_obj_set_style_bg_color(list, lv_color_hex(0x002138), LV_PART_MAIN);
    lv_obj_set_style_text_color(list, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_bg_color(list, lv_color_hex(0xFFC802), LV_PART_SELECTED);
    lv_obj_set_style_text_color(list, lv_color_hex(0x000000), LV_PART_SELECTED);
}

void GUI_init_dropdown_styling(void) {
    lv_obj_t *list = lv_dropdown_get_list(GUI_Dropdown__screen__modedropdown);
    if (list) {
        lv_obj_set_style_bg_color(list, lv_color_hex(0x002138), LV_PART_MAIN);
        lv_obj_set_style_text_color(list, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_set_style_bg_color(list, lv_color_hex(0xFFC802), LV_PART_SELECTED);
        lv_obj_set_style_text_color(list, lv_color_hex(0x000000), LV_PART_SELECTED);
        
        lv_obj_add_event_cb(list, dropdown_list_styling_cb, LV_EVENT_CLICKED, NULL);
        
        printf("Dropdown styled\n");
    }
}

void GUI_init_fan_speed_display(void) {
    printf("Fan speed display handled by control manager\n");
}