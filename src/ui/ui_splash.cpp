#include "ui/ui_splash.h"
#include "ui/ui_theme.h"
#include "ui/images/fluidnc_logo.h"
#include "config.h"

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const SPLASH_FONT_NAME    = &lv_font_montserrat_40;
static const lv_font_t *const SPLASH_FONT_TAGLINE = &lv_font_montserrat_24;
static const lv_font_t *const SPLASH_FONT_VERSION = &lv_font_montserrat_22;

static constexpr int SPLASH_LOGO_Y      = -95;
static constexpr int SPLASH_LOGO_SCALE  = 320;  // 1.25x (256 = 1.0x)
static constexpr int SPLASH_NAME_Y      = 30;
static constexpr int SPLASH_TAGLINE_Y   = 82;
static constexpr int SPLASH_VERSION_Y   = 122;
#else
// Layout constants for 800x480 display
static const lv_font_t *const SPLASH_FONT_NAME    = &lv_font_montserrat_32;
static const lv_font_t *const SPLASH_FONT_TAGLINE = &lv_font_montserrat_18;
static const lv_font_t *const SPLASH_FONT_VERSION = &lv_font_montserrat_18;

static constexpr int SPLASH_LOGO_Y      = -70;
static constexpr int SPLASH_LOGO_SCALE  = 256;  // 1.0x
static constexpr int SPLASH_NAME_Y      = 20;
static constexpr int SPLASH_TAGLINE_Y   = 55;
static constexpr int SPLASH_VERSION_Y   = 85;
#endif

void UISplash::show(lv_display_t *disp) {
    lv_obj_t *splash = lv_obj_create(lv_screen_active());
    lv_obj_set_size(splash, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(splash, UITheme::BG_DARKER, 0);
    lv_obj_set_style_border_width(splash, 0, 0);
    lv_obj_clear_flag(splash, LV_OBJ_FLAG_SCROLLABLE);
    
    // FluidNC Logo Image (365x136 pixels native)
    lv_obj_t *logo_img = lv_img_create(splash);
    lv_img_set_src(logo_img, &fluidnc_logo);
    if (SPLASH_LOGO_SCALE != 256) {
        lv_image_set_scale(logo_img, SPLASH_LOGO_SCALE);
    }
    lv_obj_align(logo_img, LV_ALIGN_CENTER, 0, SPLASH_LOGO_Y);
    
    // Product name
    lv_obj_t *product_name = lv_label_create(splash);
    lv_label_set_text(product_name, "FluidTouch");
    lv_obj_set_style_text_font(product_name, SPLASH_FONT_NAME, 0);
    lv_obj_set_style_text_color(product_name, UITheme::UI_INFO, 0);
    lv_obj_align(product_name, LV_ALIGN_CENTER, 0, SPLASH_NAME_Y);
    
    // Tagline (below product name)
    lv_obj_t *tagline = lv_label_create(splash);
    lv_label_set_text(tagline, "CNC Touch Controller for FluidNC");
    lv_obj_set_style_text_font(tagline, SPLASH_FONT_TAGLINE, 0);
    lv_obj_set_style_text_color(tagline, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(tagline, LV_ALIGN_CENTER, 0, SPLASH_TAGLINE_Y);
    
    // Version info (below tagline)
    lv_obj_t *version = lv_label_create(splash);
#ifdef HARDWARE_WAVESHARE_P4_7B
    lv_label_set_text(version, "Version: " FLUIDTOUCH_VERSION "-P4");
#else
    lv_label_set_text(version, "Version: " FLUIDTOUCH_VERSION);
#endif
    lv_obj_set_style_text_font(version, SPLASH_FONT_VERSION, 0);
    lv_obj_set_style_text_color(version, UITheme::TEXT_MEDIUM, 0);
    lv_obj_align(version, LV_ALIGN_CENTER, 0, SPLASH_VERSION_Y);
    
    // Force LVGL to render the splash screen
    lv_refr_now(disp);
    
    // Display splash for configured duration
    delay(SPLASH_DURATION_MS);
    
    // Delete splash screen
    lv_obj_del(splash);
}