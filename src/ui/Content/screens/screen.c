#include "../../GUI.h"



void GUI_initScreen__screen () {
    GUI_Screen__screen = lv_obj_create( NULL );
    lv_obj_remove_flag( GUI_Screen__screen, LV_OBJ_FLAG_SCROLLABLE );
     GUI_Panel__screen__panel = lv_obj_create( GUI_Screen__screen );
     lv_obj_remove_flag( GUI_Panel__screen__panel, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Panel__screen__panel, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Panel__screen__panel, -1, -197 );
     lv_obj_set_size( GUI_Panel__screen__panel, 465, 66 );

      GUI_Label__screen__time = lv_label_create( GUI_Panel__screen__panel );
      lv_obj_set_align( GUI_Label__screen__time, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Label__screen__time, -157, -13 );
      lv_obj_set_size( GUI_Label__screen__time, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

      GUI_Label__screen__date = lv_label_create( GUI_Panel__screen__panel );
      lv_obj_set_align( GUI_Label__screen__date, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Label__screen__date, -158, 13 );
      lv_obj_set_size( GUI_Label__screen__date, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

      GUI_Label__screen__filter = lv_label_create( GUI_Panel__screen__panel );
      lv_obj_set_align( GUI_Label__screen__filter, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Label__screen__filter, 128, 1 );
      lv_obj_set_size( GUI_Label__screen__filter, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      lv_obj_set_style_text_align( GUI_Label__screen__filter, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN );

      GUI_Image__screen__image = lv_img_create( GUI_Panel__screen__panel );
      lv_obj_add_flag( GUI_Image__screen__image, LV_OBJ_FLAG_ADV_HITTEST );
      lv_obj_add_flag( GUI_Image__screen__image, LV_OBJ_FLAG_CLICKABLE );
      lv_obj_remove_flag( GUI_Image__screen__image, LV_OBJ_FLAG_SCROLLABLE );
      lv_obj_set_align( GUI_Image__screen__image, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Image__screen__image, 62, -3 );
      lv_obj_set_size( GUI_Image__screen__image, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      lv_obj_add_event_cb( GUI_Image__screen__image, GUI_event__Image__screen__warning__Clicked, LV_EVENT_CLICKED, NULL );

      GUI_Image__screen__wifi = lv_img_create( GUI_Panel__screen__panel );
      lv_obj_add_flag( GUI_Image__screen__wifi, LV_OBJ_FLAG_ADV_HITTEST );
      lv_obj_remove_flag( GUI_Image__screen__wifi, LV_OBJ_FLAG_SCROLLABLE );
      lv_obj_set_align( GUI_Image__screen__wifi, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Image__screen__wifi, -40, 19 );
      lv_obj_set_size( GUI_Image__screen__wifi, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      // Set default WiFi icon opacity to 50% (disconnected state)
      lv_obj_set_style_opa( GUI_Image__screen__wifi, LV_OPA_50, 0 );

      // Time sync clock icon (top) to the right of WiFi icon
      GUI_Image__screen__timesync = lv_img_create( GUI_Panel__screen__panel );
      lv_img_set_src( GUI_Image__screen__timesync, &icon_clock_18 );
      lv_obj_set_align( GUI_Image__screen__timesync, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Image__screen__timesync, 12, -14 );
      lv_obj_set_size( GUI_Image__screen__timesync, 24, 24 );
      lv_obj_set_style_image_recolor( GUI_Image__screen__timesync, lv_color_hex(0x64748B), LV_PART_MAIN );
      lv_obj_set_style_image_recolor_opa( GUI_Image__screen__timesync, LV_OPA_COVER, LV_PART_MAIN );

      // MQTT bee icon (bottom) below clock icon
      GUI_Image__screen__mqttstatus = lv_img_create( GUI_Panel__screen__panel );
      lv_img_set_src( GUI_Image__screen__mqttstatus, &icon_bee_18 );
      lv_obj_set_align( GUI_Image__screen__mqttstatus, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Image__screen__mqttstatus, 12, 14 );
      lv_obj_set_size( GUI_Image__screen__mqttstatus, 24, 24 );
      lv_obj_set_style_image_recolor( GUI_Image__screen__mqttstatus, lv_color_hex(0x64748B), LV_PART_MAIN );
      lv_obj_set_style_image_recolor_opa( GUI_Image__screen__mqttstatus, LV_OPA_COVER, LV_PART_MAIN );

      // Menu button in top bar (opens Settings / Sensors screens)
      GUI_Button__screen__buttonmenu = lv_button_create( GUI_Panel__screen__panel );
      lv_obj_set_align( GUI_Button__screen__buttonmenu, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Button__screen__buttonmenu, 205, 0 );
      lv_obj_set_size( GUI_Button__screen__buttonmenu, 38, 34 );
      lv_obj_set_style_radius( GUI_Button__screen__buttonmenu, 12, LV_PART_MAIN );
      lv_obj_set_style_bg_color( GUI_Button__screen__buttonmenu, lv_color_hex(0x00AEEF), LV_PART_MAIN );
      lv_obj_add_event_cb( GUI_Button__screen__buttonmenu, GUI_event__Button__screen__buttonmenu__Clicked, LV_EVENT_CLICKED, NULL );
       GUI_Label__screen__labelmenu = lv_label_create( GUI_Button__screen__buttonmenu );
       lv_obj_set_align( GUI_Label__screen__labelmenu, LV_ALIGN_CENTER );
       lv_label_set_text( GUI_Label__screen__labelmenu, ">" );
       lv_obj_set_style_text_color( GUI_Label__screen__labelmenu, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
       lv_obj_set_style_text_font( GUI_Label__screen__labelmenu, &largebold_1, LV_PART_MAIN );

     GUI_Panel__screen__panel_1 = lv_obj_create( GUI_Screen__screen );
     lv_obj_remove_flag( GUI_Panel__screen__panel_1, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Panel__screen__panel_1, LV_ALIGN_BOTTOM_LEFT );
     lv_obj_set_pos( GUI_Panel__screen__panel_1, 9, -9 );
     lv_obj_set_size( GUI_Panel__screen__panel_1, 462, 77 );

      GUI_Button__screen__BSpeedMinus = lv_button_create( GUI_Panel__screen__panel_1 );
      lv_obj_set_align( GUI_Button__screen__BSpeedMinus, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Button__screen__BSpeedMinus, 20, 20 );
      lv_obj_set_size( GUI_Button__screen__BSpeedMinus, 150, 66 );
      lv_obj_add_event_cb( GUI_Button__screen__BSpeedMinus, GUI_event__Button__screen__BSpeedMinus__Clicked, LV_EVENT_CLICKED, NULL );

       GUI_Image__screen__minus = lv_img_create( GUI_Button__screen__BSpeedMinus );
       lv_obj_add_flag( GUI_Image__screen__minus, LV_OBJ_FLAG_ADV_HITTEST );
       lv_obj_remove_flag( GUI_Image__screen__minus, LV_OBJ_FLAG_SCROLLABLE );
       lv_obj_set_align( GUI_Image__screen__minus, LV_ALIGN_CENTER );
       lv_obj_set_size( GUI_Image__screen__minus, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

      GUI_Button__screen__BSpeedPlus = lv_button_create( GUI_Panel__screen__panel_1 );
      lv_obj_set_align( GUI_Button__screen__BSpeedPlus, LV_ALIGN_CENTER );
      lv_obj_set_pos( GUI_Button__screen__BSpeedPlus, 40, 40 );
      lv_obj_set_size( GUI_Button__screen__BSpeedPlus, 150, 65 );
      lv_obj_add_event_cb( GUI_Button__screen__BSpeedPlus, GUI_event__Button__screen__BSpeedPlus__Clicked, LV_EVENT_CLICKED, NULL );

       GUI_Image__screen__plus = lv_img_create( GUI_Button__screen__BSpeedPlus );
       lv_obj_add_flag( GUI_Image__screen__plus, LV_OBJ_FLAG_ADV_HITTEST );
       lv_obj_remove_flag( GUI_Image__screen__plus, LV_OBJ_FLAG_SCROLLABLE );
       lv_obj_set_align( GUI_Image__screen__plus, LV_ALIGN_CENTER );
       lv_obj_set_size( GUI_Image__screen__plus, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

      GUI_Button__screen__buttonspeedboost = lv_button_create( GUI_Panel__screen__panel_1 );
      lv_obj_set_align( GUI_Button__screen__buttonspeedboost, LV_ALIGN_CENTER );
      lv_obj_set_size( GUI_Button__screen__buttonspeedboost, 77, 65 );
      lv_obj_add_event_cb( GUI_Button__screen__buttonspeedboost, GUI_event__Button__screen__buttonspeedboost__Clicked, LV_EVENT_CLICKED, NULL );

       GUI_Label__screen__labelboost = lv_label_create( GUI_Button__screen__buttonspeedboost );
       lv_obj_set_align( GUI_Label__screen__labelboost, LV_ALIGN_CENTER );
       lv_obj_set_size( GUI_Label__screen__labelboost, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Label__screen__insideTemp = lv_label_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Label__screen__insideTemp, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Label__screen__insideTemp, 32, 5 );
     lv_obj_set_size( GUI_Label__screen__insideTemp, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Label__screen__outsideTemp = lv_label_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Label__screen__outsideTemp, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Label__screen__outsideTemp, -198, 2 );
     lv_obj_set_size( GUI_Label__screen__outsideTemp, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Label__screen__insideHum = lv_label_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Label__screen__insideHum, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Label__screen__insideHum, 34, 36 );
     lv_obj_set_size( GUI_Label__screen__insideHum, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Label__screen__outsideHum = lv_label_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Label__screen__outsideHum, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Label__screen__outsideHum, -197, 33 );
     lv_obj_set_size( GUI_Label__screen__outsideHum, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Image__screen__fanspeed0 = lv_img_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Image__screen__fanspeed0, LV_OBJ_FLAG_ADV_HITTEST );
     lv_obj_remove_flag( GUI_Image__screen__fanspeed0, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Image__screen__fanspeed0, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Image__screen__fanspeed0, -17, 2 );
     lv_obj_set_size( GUI_Image__screen__fanspeed0, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Image__screen__fanspeed1 = lv_img_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Image__screen__fanspeed1, LV_OBJ_FLAG_ADV_HITTEST );
     lv_obj_remove_flag( GUI_Image__screen__fanspeed1, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Image__screen__fanspeed1, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Image__screen__fanspeed1, -17, 2 );
     lv_obj_set_size( GUI_Image__screen__fanspeed1, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Image__screen__fanspeed2 = lv_img_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Image__screen__fanspeed2, LV_OBJ_FLAG_ADV_HITTEST );
     lv_obj_remove_flag( GUI_Image__screen__fanspeed2, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Image__screen__fanspeed2, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Image__screen__fanspeed2, -17, 2 );
     lv_obj_set_size( GUI_Image__screen__fanspeed2, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Image__screen__fanspeed3 = lv_img_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Image__screen__fanspeed3, LV_OBJ_FLAG_ADV_HITTEST );
     lv_obj_remove_flag( GUI_Image__screen__fanspeed3, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Image__screen__fanspeed3, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Image__screen__fanspeed3, -17, 2 );
     lv_obj_set_size( GUI_Image__screen__fanspeed3, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Image__screen__fanspeedboost = lv_img_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Image__screen__fanspeedboost, LV_OBJ_FLAG_ADV_HITTEST );
     lv_obj_remove_flag( GUI_Image__screen__fanspeedboost, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_align( GUI_Image__screen__fanspeedboost, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Image__screen__fanspeedboost, -17, 2 );
     lv_obj_set_size( GUI_Image__screen__fanspeedboost, LV_SIZE_CONTENT, LV_SIZE_CONTENT );

     GUI_Dropdown__screen__modedropdown = lv_dropdown_create( GUI_Screen__screen );
     lv_obj_add_flag( GUI_Dropdown__screen__modedropdown, LV_OBJ_FLAG_SCROLL_ON_FOCUS );
     lv_dropdown_set_selected_highlight( GUI_Dropdown__screen__modedropdown, true );
     lv_obj_set_align( GUI_Dropdown__screen__modedropdown, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Dropdown__screen__modedropdown, 159, -131 );
     lv_obj_set_size( GUI_Dropdown__screen__modedropdown, 110, 39 );
     lv_obj_add_event_cb( GUI_Dropdown__screen__modedropdown, GUI_event__Dropdown__screen__modedropdown__Value_Changed, LV_EVENT_VALUE_CHANGED, NULL );
//TEST
     lv_obj_add_event_cb(GUI_Dropdown__screen__modedropdown,GUI_event__Dropdown__screen__modedropdown__Ready,LV_EVENT_READY,NULL);
//TEST
     GUI_Button__screen__centerfan = lv_button_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Button__screen__centerfan, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Button__screen__centerfan, -91, 11 );
     lv_obj_set_size( GUI_Button__screen__centerfan, 30, 30 );

      // NEW: Boost timer label centered on centerfan button
      GUI_Label__screen__boosttimer = lv_label_create( GUI_Button__screen__centerfan );
      lv_obj_set_align( GUI_Label__screen__boosttimer, LV_ALIGN_CENTER );
      lv_obj_set_size( GUI_Label__screen__boosttimer, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      lv_label_set_text( GUI_Label__screen__boosttimer, "00" );
      lv_obj_set_style_text_color( GUI_Label__screen__boosttimer, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
      lv_obj_set_style_text_font( GUI_Label__screen__boosttimer, &defaultsmall_1, LV_PART_MAIN );
      lv_obj_add_flag( GUI_Label__screen__boosttimer, LV_OBJ_FLAG_HIDDEN );  // Hidden by default

     GUI_Button__screen__buttonauto = lv_button_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Button__screen__buttonauto, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Button__screen__buttonauto, 34, 80 );
     lv_obj_set_size( GUI_Button__screen__buttonauto, 96, 34 );
     lv_obj_set_style_radius( GUI_Button__screen__buttonauto, 17, LV_PART_MAIN );
     lv_obj_set_style_bg_color( GUI_Button__screen__buttonauto, lv_color_hex(0x002138), LV_PART_MAIN );
     lv_obj_set_style_bg_opa( GUI_Button__screen__buttonauto, LV_OPA_COVER, LV_PART_MAIN );
     lv_obj_set_style_border_color( GUI_Button__screen__buttonauto, lv_color_hex(0x00AEEF), LV_PART_MAIN );
     lv_obj_set_style_border_width( GUI_Button__screen__buttonauto, 2, LV_PART_MAIN );
     lv_obj_add_event_cb( GUI_Button__screen__buttonauto, GUI_event__Button__screen__buttonauto__Clicked, LV_EVENT_CLICKED, NULL );

      GUI_Label__screen__labelauto = lv_label_create( GUI_Button__screen__buttonauto );
      lv_obj_set_align( GUI_Label__screen__labelauto, LV_ALIGN_CENTER );
      lv_obj_set_size( GUI_Label__screen__labelauto, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      lv_obj_set_style_text_color( GUI_Label__screen__labelauto, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
      lv_obj_set_style_text_font( GUI_Label__screen__labelauto, &defaultsmall_1, LV_PART_MAIN );

     GUI_Button__screen__buttonlow2h = lv_button_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Button__screen__buttonlow2h, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Button__screen__buttonlow2h, -159, -131 );
     lv_obj_set_size( GUI_Button__screen__buttonlow2h, 120, 39 );
     lv_obj_set_style_radius( GUI_Button__screen__buttonlow2h, 19, LV_PART_MAIN );
     lv_obj_set_style_bg_color( GUI_Button__screen__buttonlow2h, lv_color_hex(0x002138), LV_PART_MAIN );
     lv_obj_set_style_bg_opa( GUI_Button__screen__buttonlow2h, LV_OPA_COVER, LV_PART_MAIN );
     lv_obj_set_style_border_color( GUI_Button__screen__buttonlow2h, lv_color_hex(0x00AEEF), LV_PART_MAIN );
     lv_obj_set_style_border_width( GUI_Button__screen__buttonlow2h, 2, LV_PART_MAIN );
     lv_obj_add_event_cb( GUI_Button__screen__buttonlow2h, GUI_event__Button__screen__buttonlow2h__Clicked, LV_EVENT_CLICKED, NULL );

      GUI_Label__screen__labellow2h = lv_label_create( GUI_Button__screen__buttonlow2h );
      lv_obj_set_align( GUI_Label__screen__labellow2h, LV_ALIGN_CENTER );
      lv_obj_set_size( GUI_Label__screen__labellow2h, LV_SIZE_CONTENT, LV_SIZE_CONTENT );
      lv_obj_set_style_text_color( GUI_Label__screen__labellow2h, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
      lv_obj_set_style_text_font( GUI_Label__screen__labellow2h, &largebold_1, LV_PART_MAIN );

     GUI_Button__screen__buttonaway = lv_button_create( GUI_Screen__screen );
     lv_obj_set_align( GUI_Button__screen__buttonaway, LV_ALIGN_CENTER );
     lv_obj_set_pos( GUI_Button__screen__buttonaway, 182, 80 );
     lv_obj_set_size( GUI_Button__screen__buttonaway, 56, 56 );
     lv_obj_set_style_bg_opa( GUI_Button__screen__buttonaway, LV_OPA_TRANSP, LV_PART_MAIN );
     lv_obj_set_style_border_width( GUI_Button__screen__buttonaway, 0, LV_PART_MAIN );
     lv_obj_set_style_shadow_width( GUI_Button__screen__buttonaway, 0, LV_PART_MAIN );
     lv_obj_add_event_cb( GUI_Button__screen__buttonaway, GUI_event__Button__screen__buttonaway__Clicked, LV_EVENT_CLICKED, NULL );

      GUI_Image__screen__away_icon = lv_img_create( GUI_Button__screen__buttonaway );
      lv_img_set_src( GUI_Image__screen__away_icon, &icon_suitcase_24 );
      lv_obj_set_align( GUI_Image__screen__away_icon, LV_ALIGN_CENTER );
      lv_image_set_scale( GUI_Image__screen__away_icon, 512 );
      lv_obj_set_style_image_recolor( GUI_Image__screen__away_icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
      lv_obj_set_style_image_recolor_opa( GUI_Image__screen__away_icon, LV_OPA_COVER, LV_PART_MAIN );

     // Modal popup for configuring Away days (hidden by default)
     GUI_Panel__screen__away_modal = lv_obj_create( GUI_Screen__screen );
     lv_obj_remove_flag( GUI_Panel__screen__away_modal, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_size( GUI_Panel__screen__away_modal, 480, 480 );
     lv_obj_set_align( GUI_Panel__screen__away_modal, LV_ALIGN_CENTER );
     lv_obj_set_style_bg_color( GUI_Panel__screen__away_modal, lv_color_hex(0x000000), LV_PART_MAIN );
     lv_obj_set_style_bg_opa( GUI_Panel__screen__away_modal, LV_OPA_70, LV_PART_MAIN );
     lv_obj_set_style_border_width( GUI_Panel__screen__away_modal, 0, LV_PART_MAIN );
     lv_obj_add_flag( GUI_Panel__screen__away_modal, LV_OBJ_FLAG_HIDDEN );

      lv_obj_t* away_card = lv_obj_create( GUI_Panel__screen__away_modal );
      lv_obj_remove_flag( away_card, LV_OBJ_FLAG_SCROLLABLE );
      lv_obj_set_size( away_card, 350, 230 );
      lv_obj_set_align( away_card, LV_ALIGN_CENTER );
      lv_obj_set_style_bg_color( away_card, lv_color_hex(0x002138), LV_PART_MAIN );
      lv_obj_set_style_border_color( away_card, lv_color_hex(0x00AEEF), LV_PART_MAIN );
      lv_obj_set_style_border_width( away_card, 2, LV_PART_MAIN );
      lv_obj_set_style_radius( away_card, 16, LV_PART_MAIN );

       lv_obj_t* away_title = lv_label_create( away_card );
       lv_obj_set_align( away_title, LV_ALIGN_TOP_MID );
       lv_label_set_text( away_title, "MODE ABSENCE" );
       lv_obj_set_style_text_color( away_title, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
       lv_obj_set_style_text_font( away_title, &largebold_1, LV_PART_MAIN );

       lv_obj_t* btn_minus = lv_button_create( away_card );
       lv_obj_set_align( btn_minus, LV_ALIGN_CENTER );
       lv_obj_set_pos( btn_minus, -95, -5 );
       lv_obj_set_size( btn_minus, 64, 48 );
       lv_obj_set_style_radius( btn_minus, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_minus, lv_color_hex(0x00AEEF), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_minus, GUI_event__Button__away__minus__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_m = lv_label_create( btn_minus );
       lv_obj_set_align( lbl_m, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_m, "-" );
       lv_obj_set_style_text_font( lbl_m, &largebold_1, LV_PART_MAIN );

       GUI_Label__screen__away_days_val = lv_label_create( away_card );
       lv_obj_set_align( GUI_Label__screen__away_days_val, LV_ALIGN_CENTER );
       lv_obj_set_pos( GUI_Label__screen__away_days_val, 0, -5 );
       lv_label_set_text( GUI_Label__screen__away_days_val, "7 j" );
       lv_obj_set_style_text_color( GUI_Label__screen__away_days_val, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
       lv_obj_set_style_text_font( GUI_Label__screen__away_days_val, &largebold_1, LV_PART_MAIN );

       lv_obj_t* btn_plus = lv_button_create( away_card );
       lv_obj_set_align( btn_plus, LV_ALIGN_CENTER );
       lv_obj_set_pos( btn_plus, 95, -5 );
       lv_obj_set_size( btn_plus, 64, 48 );
       lv_obj_set_style_radius( btn_plus, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_plus, lv_color_hex(0x00AEEF), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_plus, GUI_event__Button__away__plus__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_p = lv_label_create( btn_plus );
       lv_obj_set_align( lbl_p, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_p, "+" );
       lv_obj_set_style_text_font( lbl_p, &largebold_1, LV_PART_MAIN );

       lv_obj_t* btn_close = lv_button_create( away_card );
       lv_obj_set_align( btn_close, LV_ALIGN_BOTTOM_LEFT );
       lv_obj_set_size( btn_close, 96, 40 );
       lv_obj_set_style_radius( btn_close, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_close, lv_color_hex(0x334155), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_close, GUI_event__Button__away__close__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_c = lv_label_create( btn_close );
       lv_obj_set_align( lbl_c, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_c, "FERMER" );
       lv_obj_set_style_text_font( lbl_c, &defaultsmall_1, LV_PART_MAIN );

       lv_obj_t* btn_off = lv_button_create( away_card );
       lv_obj_set_align( btn_off, LV_ALIGN_BOTTOM_MID );
       lv_obj_set_size( btn_off, 96, 40 );
       lv_obj_set_style_radius( btn_off, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_off, lv_color_hex(0xEF4444), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_off, GUI_event__Button__away__off__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_o = lv_label_create( btn_off );
       lv_obj_set_align( lbl_o, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_o, "ARRET" );
       lv_obj_set_style_text_font( lbl_o, &defaultsmall_1, LV_PART_MAIN );

       lv_obj_t* btn_ok = lv_button_create( away_card );
       lv_obj_set_align( btn_ok, LV_ALIGN_BOTTOM_RIGHT );
       lv_obj_set_size( btn_ok, 96, 40 );
       lv_obj_set_style_radius( btn_ok, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_ok, lv_color_hex(0x00AEEF), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_ok, GUI_event__Button__away__confirm__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_ok = lv_label_create( btn_ok );
       lv_obj_set_align( lbl_ok, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_ok, "VALIDER" );
       lv_obj_set_style_text_font( lbl_ok, &defaultsmall_1, LV_PART_MAIN );

     // Modal popup for Alert messages (hidden by default)
     GUI_Panel__screen__alert_modal = lv_obj_create( GUI_Screen__screen );
     lv_obj_remove_flag( GUI_Panel__screen__alert_modal, LV_OBJ_FLAG_SCROLLABLE );
     lv_obj_set_size( GUI_Panel__screen__alert_modal, 480, 480 );
     lv_obj_set_align( GUI_Panel__screen__alert_modal, LV_ALIGN_CENTER );
     lv_obj_set_style_bg_color( GUI_Panel__screen__alert_modal, lv_color_hex(0x000000), LV_PART_MAIN );
     lv_obj_set_style_bg_opa( GUI_Panel__screen__alert_modal, LV_OPA_70, LV_PART_MAIN );
     lv_obj_set_style_border_width( GUI_Panel__screen__alert_modal, 0, LV_PART_MAIN );
     lv_obj_add_flag( GUI_Panel__screen__alert_modal, LV_OBJ_FLAG_HIDDEN );

      lv_obj_t* alert_card = lv_obj_create( GUI_Panel__screen__alert_modal );
      lv_obj_remove_flag( alert_card, LV_OBJ_FLAG_SCROLLABLE );
      lv_obj_set_size( alert_card, 380, 260 );
      lv_obj_set_align( alert_card, LV_ALIGN_CENTER );
      lv_obj_set_style_bg_color( alert_card, lv_color_hex(0x002138), LV_PART_MAIN );
      lv_obj_set_style_border_color( alert_card, lv_color_hex(0xF59E0B), LV_PART_MAIN );
      lv_obj_set_style_border_width( alert_card, 2, LV_PART_MAIN );
      lv_obj_set_style_radius( alert_card, 16, LV_PART_MAIN );

       lv_obj_t* alert_title = lv_label_create( alert_card );
       lv_obj_set_align( alert_title, LV_ALIGN_TOP_MID );
       lv_label_set_text( alert_title, "ALERTES VMC" );
       lv_obj_set_style_text_color( alert_title, lv_color_hex(0xF59E0B), LV_PART_MAIN );
       lv_obj_set_style_text_font( alert_title, &largebold_1, LV_PART_MAIN );

       GUI_Label__screen__alert_text = lv_label_create( alert_card );
       lv_obj_set_align( GUI_Label__screen__alert_text, LV_ALIGN_TOP_LEFT );
       lv_obj_set_pos( GUI_Label__screen__alert_text, 0, 36 );
       lv_obj_set_width( GUI_Label__screen__alert_text, 340 );
       lv_label_set_long_mode( GUI_Label__screen__alert_text, LV_LABEL_LONG_WRAP );
       lv_label_set_text( GUI_Label__screen__alert_text, "Aucune alerte active" );
       lv_obj_set_style_text_color( GUI_Label__screen__alert_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN );
       lv_obj_set_style_text_font( GUI_Label__screen__alert_text, &defaultsmall_1, LV_PART_MAIN );
       lv_obj_set_style_text_line_space( GUI_Label__screen__alert_text, 5, LV_PART_MAIN );

       lv_obj_t* btn_alert_close = lv_button_create( alert_card );
       lv_obj_set_align( btn_alert_close, LV_ALIGN_BOTTOM_MID );
       lv_obj_set_size( btn_alert_close, 130, 40 );
       lv_obj_set_style_radius( btn_alert_close, 12, LV_PART_MAIN );
       lv_obj_set_style_bg_color( btn_alert_close, lv_color_hex(0x00AEEF), LV_PART_MAIN );
       lv_obj_add_event_cb( btn_alert_close, GUI_event__Button__alert__close__Clicked, LV_EVENT_CLICKED, NULL );
       lv_obj_t* lbl_ac = lv_label_create( btn_alert_close );
       lv_obj_set_align( lbl_ac, LV_ALIGN_CENTER );
       lv_label_set_text( lbl_ac, "FERMER" );
       lv_obj_set_style_text_font( lbl_ac, &largebold_1, LV_PART_MAIN );


    GUI_initScreenStyles__screen();
    GUI_initScreenTexts__screen();
}


void GUI_initScreenTexts__screen () {
      lv_label_set_text( GUI_Label__screen__time, "14:15" );
      lv_label_set_text( GUI_Label__screen__date, "2 Sept. 2025" );
      lv_label_set_text( GUI_Label__screen__filter, "Filtre\n45 j" );
       lv_label_set_text( GUI_Label__screen__labelboost, "BOOST" );
     lv_label_set_text( GUI_Label__screen__insideTemp, "22°C" );
     lv_label_set_text( GUI_Label__screen__outsideTemp, "16°C" );
     lv_label_set_text( GUI_Label__screen__insideHum, "45%" );
     lv_label_set_text( GUI_Label__screen__outsideHum, "85%" );
     lv_label_set_text( GUI_Label__screen__labelauto, "AUTO" );
     lv_label_set_text( GUI_Label__screen__labellow2h, "MIN 2H" );
     lv_dropdown_set_options( GUI_Dropdown__screen__modedropdown, "NORMAL\nFROID\nCHAUD" );
}


void GUI_initScreenStyles__screen () {
    lv_obj_add_style( GUI_Screen__screen, &GUI_Style__class_IjzeXjGNl2hqzr__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Panel__screen__panel, &GUI_Style__class_YGYDXpOgt1PZ82__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_obj_add_style( GUI_Label__screen__time, &GUI_Style__class_Togbz3UaTq5x9x__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_obj_add_style( GUI_Label__screen__date, &GUI_Style__class_cGz9MAbjN4QZbT__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_obj_add_style( GUI_Label__screen__filter, &GUI_Style__class_x3c54mLQde9cTS__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_img_set_src( GUI_Image__screen__image, &upload_warningoutline_2343dccdd2da484cab2db0b1a6f4ab6b_png );

      lv_obj_add_style( GUI_Image__screen__image, &GUI_Style__class_2QBFIVRjDIrU4g__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_img_set_src( GUI_Image__screen__wifi, &upload_wifioutline_1922d60a08324fb58b6286008444cc13_png );

      lv_obj_add_style( GUI_Image__screen__wifi, &GUI_Style__class_5up8hpXSh7ZNGY__, LV_PART_MAIN | LV_STATE_DEFAULT );
      // Note: Default 50% opacity is set during object creation above, styles won't override it

     lv_obj_add_style( GUI_Panel__screen__panel_1, &GUI_Style__class_1v6NR7CCKSOY1p__, LV_PART_MAIN | LV_STATE_DEFAULT );

      lv_obj_add_style( GUI_Button__screen__BSpeedMinus, &GUI_Style__class_ZQFNgZyvWmNGIo__, LV_PART_MAIN | LV_STATE_DEFAULT );

       lv_img_set_src( GUI_Image__screen__minus, &upload_minus_22b4150ed8454f4f8d0531614cfc727c_png );

      lv_obj_add_style( GUI_Button__screen__BSpeedPlus, &GUI_Style__class_qitjx2mC7B2BMR__, LV_PART_MAIN | LV_STATE_DEFAULT );

       lv_img_set_src( GUI_Image__screen__plus, &upload_plus_68d2c2cb30b349e2b7f71cb50dfbe8b8_png );

      lv_obj_add_style( GUI_Button__screen__buttonspeedboost, &GUI_Style__class_MeHq32ICIpTQi8__, LV_PART_MAIN | LV_STATE_DEFAULT );

       lv_obj_add_style( GUI_Label__screen__labelboost, &GUI_Style__class_fP8ERHUGv3DkcB__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Label__screen__insideTemp, &GUI_Style__class_LoaGBPa9UrG7CJ__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Label__screen__outsideTemp, &GUI_Style__class_xEEcgMbVy8vNcO__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Label__screen__insideHum, &GUI_Style__class_bAPqNI9bRId5Fl__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Label__screen__outsideHum, &GUI_Style__class_UtNSkp6cFAlBRt__, LV_PART_MAIN | LV_STATE_DEFAULT );

     lv_img_set_src( GUI_Image__screen__fanspeed0, &upload_fan0_4bd7cbea47ab4747a7ba1a8e654304d3_png );

     lv_img_set_src( GUI_Image__screen__fanspeed1, &upload_fan1_5f7d42737550431ebd8adb45b281d499_png );

     lv_img_set_src( GUI_Image__screen__fanspeed2, &upload_fan2_4980bc102f3943d19cdcd71981ffdd64_png );

     lv_img_set_src( GUI_Image__screen__fanspeed3, &upload_fan3_84f063b5abbd4a2eb99f1df624dad654_png );

     lv_img_set_src( GUI_Image__screen__fanspeedboost, &upload_fanboost_09b958c807d44065830a9fbfb5e59bb8_png );

     lv_obj_add_style( GUI_Dropdown__screen__modedropdown, &GUI_Style__class_i65QyXalE1u3QM__, LV_PART_MAIN | LV_STATE_DEFAULT );
     lv_obj_add_style( GUI_Dropdown__screen__modedropdown, &GUI_Style__class_5qfkyxJclqQGgq__, LV_PART_MAIN | LV_STATE_DEFAULT );
     lv_obj_add_style( GUI_Dropdown__screen__modedropdown, &GUI_Style__class_e43nEdwxt3dT0L__, LV_PART_SELECTED | LV_STATE_DEFAULT );
     lv_obj_add_style( GUI_Dropdown__screen__modedropdown, &GUI_Style__class_kr8vNLKWRCqnOJ__, LV_PART_INDICATOR | LV_STATE_DEFAULT );

     lv_obj_add_style( GUI_Button__screen__centerfan, &GUI_Style__class_V1ohqLxZAM4F0a__, LV_PART_MAIN | LV_STATE_DEFAULT );

}