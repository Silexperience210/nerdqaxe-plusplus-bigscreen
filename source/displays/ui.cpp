#include "global_state.h"
#include "ui_helpers.h"
#include "ui.h"

#include <cmath>

#include "displayDriver.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "../macros.h"


#pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"

UI::UI() {
    m_last_screen_change_time = 0;
}

static const char *TAG="ui";

///////////////////// FUNCTIONS ////////////////////

void on_screen_loaded(lv_event_t * e)
{
    DisplayDriver* driver = static_cast<DisplayDriver*>(lv_event_get_user_data(e));
    driver->setScreenAnimationRunning(false);
}

// All positions/sizes below were authored against the 320x170 reference
// canvas; these rescale them to whatever the actual panel resolution is.
// Identity (no-op) on the default 320x170 screen.
inline lv_coord_t scale_x(lv_coord_t value)
{
    return (lv_coord_t) (value * ((float) TDISPLAYS3_LCD_H_RES / 320.0f));
}
inline lv_coord_t scale_y(lv_coord_t value)
{
    return (lv_coord_t) (value * ((float) TDISPLAYS3_LCD_V_RES / 170.0f));
}

// Stat-label fonts. The 480x320 panel uses larger fonts so values stay legible
// on the big screen; the 320x170 panel must keep upstream's original sizes or
// the text overflows the layout. Gated by the BIGSCREEN_480x320 flag.
#ifdef BIGSCREEN_480x320
#define UI_FONT_STAT_L (&ui_font_OpenSansBold24)
#define UI_FONT_STAT_M (&ui_font_OpenSansBold24)
#define UI_FONT_IP     (&lv_font_montserrat_14)
#else
#define UI_FONT_STAT_L (&ui_font_OpenSansBold14)
#define UI_FONT_STAT_M (&ui_font_OpenSansBold13)
#define UI_FONT_IP     (&lv_font_montserrat_10)
#endif

static void apply_img_tint(lv_obj_t *img, lv_color_t color, lv_opa_t opa)
{
    if (img) {
        lv_obj_set_style_img_recolor(img, color, 0);
        lv_obj_set_style_img_recolor_opa(img, opa, 0);
    }
}

// Tint all image children of a screen
static void tint_screen_bg(lv_obj_t *screen, lv_color_t color, lv_opa_t opa)
{
    if (!screen) return;
    uint32_t cnt = lv_obj_get_child_cnt(screen);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(screen, i);
        if (lv_obj_check_type(child, &lv_img_class)) {
            apply_img_tint(child, color, opa);
        }
    }
}

///////////////////// SCREENS ////////////////////

void UI::splash1ScreenInit(void)
{
    ui_Splash1 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Splash1, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_imgSplash1 = lv_img_create(ui_Splash1);
    lv_img_set_src(ui_imgSplash1, m_theme->getInitscreen2());
    lv_obj_set_width(ui_imgSplash1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_imgSplash1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_imgSplash1, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_imgSplash1, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_imgSplash1, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    // lv_obj_add_event_cb(ui_Splash1, ui_event_Splash1, LV_EVENT_ALL, NULL);

    // Liberar memoria de imágenes no utilizadas
    lv_img_cache_invalidate_src(m_theme->getSplashscreen2());

    addInitScreenOverlays();
}

void UI::splash2ScreenInit(void)
{
    ui_Splash2 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Splash2, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_Image1 = lv_img_create(ui_Splash2);
    lv_img_set_src(ui_Image1, m_theme->getSplashscreen2());
    lv_obj_set_width(ui_Image1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Image1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Image1, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image1, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_lbConnect = lv_label_create(ui_Splash2);
    lv_obj_set_width(ui_lbConnect, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbConnect, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbConnect, scale_x(-31));
    lv_obj_set_y(ui_lbConnect, scale_y(-40));
    lv_obj_set_align(ui_lbConnect, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbConnect, "Connecting...");
    lv_obj_set_style_text_color(ui_lbConnect, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbConnect, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbConnect, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbConnect, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);

    // lv_obj_add_event_cb(ui_Splash2, ui_event_Splash2, LV_EVENT_ALL, NULL);

    // Liberar memoria de imágenes no utilizadas
    lv_img_cache_invalidate_src(m_theme->getInitscreen2());

    addSplash2Overlays();

    // Logo de l'atelier, entier (emblème + mot), en couleur, dans la bande noire libre du splash
    // d'origine : 184x90, ~49 Ko. Statique — les animations d'images ont été retirées : elles
    // forçaient des lectures en flash pendant les écritures, ce qui provoque un panic
    // « Cache disabled but cached memory region accessed ». Le fondu d'opacité, lui, est sans risque.
    LV_IMG_DECLARE(ui_img_NerdQaxePlus2_silex_logo_png);
    ui_imgEmbleme = lv_img_create(ui_Splash2);
    lv_img_set_src(ui_imgEmbleme, &ui_img_NerdQaxePlus2_silex_logo_png);
    lv_obj_set_pos(ui_imgEmbleme, 30, 96);
    lv_obj_clear_flag(ui_imgEmbleme, LV_OBJ_FLAG_SCROLLABLE);

    // Apparition en fondu puis « respiration » de l'opacité. Aucun octet de flash, aucune lecture
    // de mémoire en dehors du rendu normal : c'est une interpolation de style, pas une image.
    lv_obj_set_style_img_opa(ui_imgEmbleme, LV_OPA_TRANSP, 0);
    lv_anim_t apparition;
    lv_anim_init(&apparition);
    lv_anim_set_var(&apparition, ui_imgEmbleme);
    lv_anim_set_values(&apparition, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_time(&apparition, 450);
    lv_anim_set_path_cb(&apparition, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&apparition, [](void *obj, int32_t v) {
        lv_obj_set_style_img_opa((lv_obj_t *) obj, (lv_opa_t) v, 0);
    });
    lv_anim_set_ready_cb(&apparition, [](lv_anim_t *a) {
        lv_anim_t respiration;
        lv_anim_init(&respiration);
        lv_anim_set_var(&respiration, a->var);
        lv_anim_set_values(&respiration, 230, LV_OPA_COVER);
        lv_anim_set_time(&respiration, 1700);
        lv_anim_set_playback_time(&respiration, 1700);
        lv_anim_set_repeat_count(&respiration, LV_ANIM_REPEAT_INFINITE);
        lv_anim_set_path_cb(&respiration, lv_anim_path_ease_in_out);
        lv_anim_set_exec_cb(&respiration, [](void *obj, int32_t v) {
            lv_obj_set_style_img_opa((lv_obj_t *) obj, (lv_opa_t) v, 0);
        });
        lv_anim_start(&respiration);
    });
    lv_anim_start(&apparition);

    // le splash est détruit au passage à l'écran suivant : sans cela, la respiration continuerait
    // sur un objet qui n'existe plus
    lv_obj_add_event_cb(ui_Splash2, [](lv_event_t *e) {
        lv_anim_del(lv_event_get_user_data(e), NULL);
    }, LV_EVENT_DELETE, ui_imgEmbleme);
}

bool UI::isGenericTheme() const
{
    LV_IMG_DECLARE(ui_img_Generic_splashscreen2_png);
    return m_theme->getSplashscreen2() == &ui_img_Generic_splashscreen2_png;
}

void UI::addInitScreenOverlays()
{
    if (!isGenericTheme()) return;

    // Device name centered
    lv_obj_t *lbDevice = lv_label_create(ui_Splash1);
    lv_label_set_text(lbDevice, m_board->getDeviceModel());
    lv_obj_set_style_text_color(lbDevice, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbDevice, &ui_font_OpenSansBold45, LV_PART_MAIN);
    lv_obj_align(lbDevice, LV_ALIGN_CENTER, 0, 0);
}

void UI::addMiningScreenOverlays()
{
    if (!isGenericTheme()) return;

    // Device name top left (small)
    lv_obj_t *lbDevice = lv_label_create(ui_MiningScreen);
    lv_label_set_text(lbDevice, m_board->getDeviceModel());
    lv_obj_set_style_text_color(lbDevice, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbDevice, &ui_font_OpenSansBold24, LV_PART_MAIN);
    lv_obj_align(lbDevice, LV_ALIGN_LEFT_MID, 8, -25);
}

void UI::addSplash2Overlays()
{
    if (!isGenericTheme()) return;

    // --- Device name (top left) ---
    lv_obj_t *lbDevice = lv_label_create(ui_Splash2);
    lv_label_set_text(lbDevice, m_board->getDeviceModel());
    lv_obj_set_style_text_color(lbDevice, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbDevice, &ui_font_OpenSansBold45, LV_PART_MAIN);
    lv_obj_align(lbDevice, LV_ALIGN_LEFT_MID, 8, -15);
/*
    // --- Credits (center) ---
    lv_obj_t *lbCredits = lv_label_create(ui_Splash2);
    lv_label_set_text(lbCredits,
        "Credits to\n");
    lv_obj_set_style_text_color(lbCredits, lv_color_hex(0xDEDADE), LV_PART_MAIN);
    lv_obj_set_style_text_font(lbCredits, &ui_font_OpenSansBold13, LV_PART_MAIN);
    lv_obj_set_style_text_align(lbCredits, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(lbCredits, LV_ALIGN_CENTER, 0, 12);
*/
    // --- Donation QR code (right side) ---
    const int maxVer = 6;
    uint8_t *tmpBuf = (uint8_t *) MALLOC(qrcodegen_BUFFER_LEN_FOR_VERSION(maxVer));
    uint8_t *qrBuf  = (uint8_t *) MALLOC(qrcodegen_BUFFER_LEN_FOR_VERSION(maxVer));
    if (!tmpBuf || !qrBuf) {
        free(tmpBuf);
        free(qrBuf);
        return;
    }

    bool ok = qrcodegen_encodeText(CONFIG_DONATE_ADDR, tmpBuf, qrBuf,
        qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN, maxVer,
        qrcodegen_Mask_AUTO, true);
    free(tmpBuf);

    if (!ok) {
        free(qrBuf);
        return;
    }

    int n = qrcodegen_getSize(qrBuf);
    const int quiet = 3;
    const int max_px = 100;
    const int scale = std::max(2, max_px / (n + 2 * quiet));
    const int img = (n + 2 * quiet) * scale;

    m_splash_qr_buf = (lv_color_t *) MALLOC(img * img * sizeof(lv_color_t));
    if (!m_splash_qr_buf) {
        free(qrBuf);
        return;
    }

    lv_obj_t *canvas = lv_canvas_create(ui_Splash2);
    lv_canvas_set_buffer(canvas, m_splash_qr_buf, img, img, LV_IMG_CF_TRUE_COLOR);
    lv_obj_align(canvas, LV_ALIGN_RIGHT_MID, -24, 30);

    // White background
    lv_draw_rect_dsc_t bg;
    lv_draw_rect_dsc_init(&bg);
    bg.bg_color = lv_color_white();
    lv_canvas_draw_rect(canvas, 0, 0, img, img, &bg);

    // Black modules
    lv_draw_rect_dsc_t blk;
    lv_draw_rect_dsc_init(&blk);
    blk.bg_color = lv_color_black();
    blk.border_opa = LV_OPA_TRANSP;

    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            if (!qrcodegen_getModule(qrBuf, x, y)) continue;
            lv_canvas_draw_rect(canvas, (quiet + x) * scale, (quiet + y) * scale, scale, scale, &blk);
        }
    }
    free(qrBuf);
}

void UI::portalScreenInit(void)
{
    ui_PortalScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_PortalScreen, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_Image1 = lv_img_create(ui_PortalScreen);
    lv_img_set_src(ui_Image1, m_theme->getPortalscreen());
    lv_obj_set_width(ui_Image1, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Image1, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Image1, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image1, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_lbSSID = lv_label_create(ui_PortalScreen);
    lv_obj_set_width(ui_lbSSID, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbSSID, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbSSID, scale_x(75));
    lv_obj_set_y(ui_lbSSID, scale_y(52));
    lv_obj_set_align(ui_lbSSID, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbSSID, "NERDAXE_XXXX");
    lv_obj_set_style_text_color(ui_lbSSID, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbSSID, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbSSID, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbSSID, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_PortalScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);

    // lv_obj_add_event_cb(ui_Splash2, ui_event_Splash2, LV_EVENT_ALL, NULL);

    // Liberar memoria de imágenes no utilizadas
    lv_img_cache_invalidate_src(m_theme->getInitscreen2());
}

void UI::miningScreenInit(void)
{
    ui_MiningScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_MiningScreen, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_Image2 = lv_img_create(ui_MiningScreen);
    lv_img_set_src(ui_Image2, m_theme->getMiningscreen2());
    lv_obj_set_width(ui_Image2, LV_SIZE_CONTENT);  /// 320
    lv_obj_set_height(ui_Image2, LV_SIZE_CONTENT); /// 170
    lv_obj_set_align(ui_Image2, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image2, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image2, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_lbVinput = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbVinput, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbVinput, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbVinput, scale_x(234));
    lv_obj_set_y(ui_lbVinput, scale_y(-34));
    lv_obj_set_align(ui_lbVinput, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbVinput, "0V");
    lv_obj_set_style_text_color(ui_lbVinput, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbVinput, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbVinput, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbVinput, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbVcore = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbVcore, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbVcore, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbVcore, scale_x(234));
    lv_obj_set_y(ui_lbVcore, scale_y(-12));
    lv_obj_set_align(ui_lbVcore, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbVcore, "0mV");
    lv_obj_set_style_text_color(ui_lbVcore, lv_color_hex(0xDEDEDE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbVcore, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbVcore, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbVcore, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbIntensidad = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbIntensidad, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbIntensidad, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbIntensidad, scale_x(234));
    lv_obj_set_y(ui_lbIntensidad, scale_y(10));
    lv_obj_set_align(ui_lbIntensidad, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbIntensidad, "0.000mA");
    lv_obj_set_style_text_color(ui_lbIntensidad, lv_color_hex(0xDEDEDE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbIntensidad, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbIntensidad, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbIntensidad, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbPower = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbPower, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbPower, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbPower, scale_x(234));
    lv_obj_set_y(ui_lbPower, scale_y(32));
    lv_obj_set_align(ui_lbPower, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbPower, "0W");
    lv_obj_set_style_text_color(ui_lbPower, lv_color_hex(0xDEDEDE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbPower, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbPower, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbPower, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbEficiency = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbEficiency, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbEficiency, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbEficiency, scale_x(-43));
    lv_obj_set_y(ui_lbEficiency, scale_y(61));
    lv_obj_set_align(ui_lbEficiency, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbEficiency, "0.0");
    lv_obj_set_style_text_color(ui_lbEficiency, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbEficiency, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbEficiency, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbEficiency, &ui_font_DigitalNumbers16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbTemp = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbTemp, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbTemp, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbTemp, scale_x(-139));
    lv_obj_set_y(ui_lbTemp, scale_y(24));
    lv_obj_set_align(ui_lbTemp, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbTemp, "20");
    lv_obj_set_style_text_color(ui_lbTemp, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbTemp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbTemp, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbTemp, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbTime = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbTime, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbTime, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbTime, scale_x(-190));
    lv_obj_set_y(ui_lbTime, scale_y(0));
    lv_obj_set_align(ui_lbTime, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbTime, "0d 0h 0m");
    lv_obj_set_style_text_color(ui_lbTime, lv_color_hex(0xDEEE00), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbTime, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbTime, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbTime, UI_FONT_STAT_M, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbIP = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbIP, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbIP, LV_SIZE_CONTENT); /// 1
    // L'IP passe sous le logo de la pool : le bandeau blanc du haut ne fait que 77 px
    // de large (229 -> 306) et l'adresse en occupe 83 — elle debordait a gauche, sous les
    // flammes. Zone noire libre mesuree : y 145 -> 176, x 0 -> 207.
    // Axe du logo : x = 114 (mesure sur le halo, qui va de 55 a 173) ; centre vertical de la
    // bande libre : y = 160 (12 px sous le halo, 12 px avant le bandeau BD).
    lv_obj_set_x(ui_lbIP, scale_x(-84));   // 240 - 84*1.5 = 114
    lv_obj_set_y(ui_lbIP, 0);              // 160 + 0 = 160
    lv_obj_set_align(ui_lbIP, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lbIP, "0.0.0.0");
    // ecrit sur du noir desormais, plus sur le bandeau blanc : gris clair, comme la temperature
    lv_obj_set_style_text_color(ui_lbIP, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbIP, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbIP, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbIP, UI_FONT_IP, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbBestDifficulty = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbBestDifficulty, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbBestDifficulty, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbBestDifficulty, scale_x(34));
    lv_obj_set_y(ui_lbBestDifficulty, scale_y(21));
    lv_obj_set_align(ui_lbBestDifficulty, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbBestDifficulty, "0M");
    lv_obj_set_style_text_color(ui_lbBestDifficulty, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbBestDifficulty, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbBestDifficulty, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbBestDifficulty, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbHashrate = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbHashrate, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbHashrate, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbHashrate, scale_x(-208));
    lv_obj_set_y(ui_lbHashrate, scale_y(59));
    lv_obj_set_align(ui_lbHashrate, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbHashrate, "0,0");
    lv_obj_set_style_text_color(ui_lbHashrate, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbHashrate, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbHashrate, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbHashrate, &ui_font_DigitalNumbers28, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbRPM = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbRPM, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbRPM, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbRPM, scale_x(20));
    lv_obj_set_y(ui_lbRPM, scale_y(-9));
    lv_obj_set_align(ui_lbRPM, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lbRPM, "0");
    lv_obj_set_style_text_color(ui_lbRPM, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbRPM, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbRPM, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbRPM, UI_FONT_STAT_M, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbASIC = lv_label_create(ui_MiningScreen);
    lv_obj_set_width(ui_lbASIC, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbASIC, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbASIC, scale_x(111));
    lv_obj_set_y(ui_lbASIC, scale_y(-66));
    lv_obj_set_align(ui_lbASIC, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lbASIC, m_board->getAsicModel());
    lv_obj_set_style_text_color(ui_lbASIC, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbASIC, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbASIC, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbASIC, UI_FONT_STAT_L, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_MiningScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);

    ui_imgNet = lv_img_create(ui_MiningScreen);
    lv_img_set_src(ui_imgNet, &ui_img_wifi_png);  // default

    // lv_obj_set_width/height would just stretch the object's clip box, not
    // resample the image, and tiles the source pixels. Zoom actually scales
    // the pixel content; identity (256) on the default 320x170 screen.
    lv_img_set_zoom(ui_imgNet, (lv_coord_t) (256.0f * ((float) TDISPLAYS3_LCD_H_RES / 320.0f)));

    lv_obj_set_x(ui_imgNet, scale_x(41+7));
    lv_obj_set_y(ui_imgNet, scale_y(-83+7));
    lv_obj_set_align(ui_imgNet, LV_ALIGN_CENTER);

    lv_obj_clear_flag(ui_imgNet, LV_OBJ_FLAG_SCROLLABLE);

    // lv_obj_add_event_cb(ui_MiningScreen, ui_event_MiningScreen, LV_EVENT_ALL, NULL);

    // Logo de la pool en TROIS calques, mesurés et découpés :
    //   le cadre (avec ses quatre pattes de fixation) et les flammes sont FIXES ;
    //   seules les pales tournent ;
    //   le ₿ du moyeu est fixe, posé par-dessus.
    // Les versions précédentes faisaient tourner le cadre, ce qui n'existe sur aucun ventilateur.
    LV_IMG_DECLARE(ui_img_NerdQaxePlus2_pool_cadre_png);
    lv_obj_t *cadre = lv_img_create(ui_MiningScreen);
    lv_img_set_src(cadre, &ui_img_NerdQaxePlus2_pool_cadre_png);
    lv_obj_set_pos(cadre, 55, 12);   // remonté : le timer occupe y=150-170
    lv_obj_clear_flag(cadre, LV_OBJ_FLAG_SCROLLABLE);

    LV_IMG_DECLARE(ui_img_NerdQaxePlus2_pool_pales_png);
    ui_imgPoolLogo = lv_img_create(ui_MiningScreen);
    lv_img_set_src(ui_imgPoolLogo, &ui_img_NerdQaxePlus2_pool_pales_png);
    lv_img_set_pivot(ui_imgPoolLogo, 59, 72);      // centre du moyeu, à l'échelle finale
    lv_obj_set_pos(ui_imgPoolLogo, 55, 12);
    lv_obj_clear_flag(ui_imgPoolLogo, LV_OBJ_FLAG_SCROLLABLE);

    lv_anim_t rotation;
    lv_anim_init(&rotation);
    lv_anim_set_var(&rotation, ui_imgPoolLogo);
    lv_anim_set_values(&rotation, 0, 3600);        // LVGL exprime les angles en dixièmes de degré
    lv_anim_set_time(&rotation, 4000);             // un tour en 4 s
    lv_anim_set_path_cb(&rotation, lv_anim_path_linear);
    lv_anim_set_repeat_count(&rotation, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&rotation, [](void *obj, int32_t v) {
        lv_img_set_angle((lv_obj_t *) obj, (int16_t) v);
    });
    ui_animVentilo = lv_anim_start(&rotation);

    // les flammes scintillent : légère variation d'opacité du calque fixe, comme un feu
    lv_anim_t scintillement;
    lv_anim_init(&scintillement);
    lv_anim_set_var(&scintillement, cadre);
    lv_anim_set_values(&scintillement, 210, 255);
    lv_anim_set_time(&scintillement, 700);
    lv_anim_set_playback_time(&scintillement, 900);
    lv_anim_set_repeat_count(&scintillement, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&scintillement, lv_anim_path_ease_in_out);
    lv_anim_set_exec_cb(&scintillement, [](void *obj, int32_t v) {
        lv_obj_set_style_img_opa((lv_obj_t *) obj, (lv_opa_t) v, 0);
    });
    lv_anim_start(&scintillement);

    // Le ₿ du moyeu reste FIXE pendant que le ventilateur tourne : un symbole qui pivote serait
    // illisible. Il est mesuré au diamètre du moyeu (43 px) et posé au centre exact du disque,
    // donc il masque celui qui tourne dessous.
    LV_IMG_DECLARE(ui_img_NerdQaxePlus2_btc_fixe_png);
    lv_obj_t *btcFixe = lv_img_create(ui_MiningScreen);
    lv_img_set_src(btcFixe, &ui_img_NerdQaxePlus2_btc_fixe_png);
    lv_obj_set_pos(btcFixe, 97, 67);   // suit le moyeu, remonté comme les calques
    lv_obj_clear_flag(btcFixe, LV_OBJ_FLAG_SCROLLABLE);

    // le ₿ du moyeu respire lentement : pulsation d'échelle, sans changer d'image, donc sans
    // lecture de flash pendant le rafraîchissement (c'est ce qui provoquait le panic)
    lv_anim_t respiration;
    lv_anim_init(&respiration);
    lv_anim_set_var(&respiration, btcFixe);
    lv_anim_set_values(&respiration, 256, 286);      // 100 % -> 112 %
    lv_anim_set_time(&respiration, 1600);
    lv_anim_set_playback_time(&respiration, 1600);
    lv_anim_set_repeat_count(&respiration, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&respiration, lv_anim_path_ease_in_out);
    lv_anim_set_exec_cb(&respiration, [](void *obj, int32_t v) {
        lv_img_set_zoom((lv_obj_t *) obj, (uint16_t) v);
    });
    lv_anim_start(&respiration);

    addMiningScreenOverlays();
}

// Écran « pool » : ce que voit la pool pour toute l'adresse, pas seulement cette machine.
// Les valeurs viennent de POOL_STATS, alimenté en HTTPS par la machine elle-même.
// La dalle interprète les octets en BGR : le driver de flush envoie le tampon LVGL tel quel,
// sans conversion. Les images sont donc encodées en BGR, et les couleurs de code doivent l'être
// aussi — sinon l'orange 0xF7931A s'affiche bleu. Cette fonction échange rouge et bleu.
static inline lv_color_t teinte(uint32_t rvb)
{
    return lv_color_hex(((rvb & 0xFF) << 16) | (rvb & 0xFF00) | ((rvb >> 16) & 0xFF));
}

void UI::ajusterVitesseVentilateur(int rpm)
{
    if (!ui_animVentilo || rpm <= 0) {
        return;
    }
    // Un vrai ventilateur accélère avec le régime : 2 000 tr/min -> 7 s/tour, 4 000 -> 2 s.
    // On borne pour qu'un RPM aberrant ne fige pas l'animation ni ne la rende invisible.
    int duree = 12000 - (int) (rpm * 2.5);
    if (duree < 1500) {
        duree = 1500;
    }
    if (duree > 8000) {
        duree = 8000;
    }
    if (abs((int) ui_animVentilo->time - duree) > 300) {   // on ne retaille pas pour rien
        ui_animVentilo->time = (uint32_t) duree;
    }
}

void UI::poolScreenInit(void)
{
    ui_PoolScreen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(ui_PoolScreen, teinte(0x0A0B0D), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_PoolScreen, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(ui_PoolScreen, LV_OBJ_FLAG_SCROLLABLE);

    // ---------------- bandeau : logo et identité de la pool
    // image déjà réduite à 72x79 : lv_img_set_zoom agrandit autour du centre en gardant la
    // taille d'origine de l'objet, ce qui décalait le contenu de ~40 px et le sortait du coin
    LV_IMG_DECLARE(ui_img_NerdQaxePlus2_pool_logo72_png);
    lv_obj_t *logo = lv_img_create(ui_PoolScreen);
    lv_img_set_src(logo, &ui_img_NerdQaxePlus2_pool_logo72_png);
    lv_obj_set_pos(logo, 16, 6);
    lv_obj_clear_flag(logo, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *titre = lv_label_create(ui_PoolScreen);
    lv_label_set_text(titre, "LES CHAUFFAGISTES");
    lv_obj_set_style_text_color(titre, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(titre, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(titre, 100, 12);

    lv_obj_t *sous = lv_label_create(ui_PoolScreen);
    lv_label_set_text(sous, "chauffagistes-pool.fr");
    lv_obj_set_style_text_color(sous, teinte(0x96A0AC), 0);
    lv_obj_set_style_text_font(sous, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(sous, 102, 40);

    ui_lbAlerte = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbAlerte, "");
    lv_obj_set_style_text_color(ui_lbAlerte, teinte(0xE74C3C), 0);
    lv_obj_set_style_text_font(ui_lbAlerte, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(ui_lbAlerte, 360, 14);

    ui_lbPoolWorkers = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbPoolWorkers, "-- machines sur mon adresse");
    lv_obj_set_style_text_color(ui_lbPoolWorkers, teinte(0xF7931A), 0);
    lv_obj_set_style_text_font(ui_lbPoolWorkers, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(ui_lbPoolWorkers, 102, 60);

    lv_obj_t *filet = lv_obj_create(ui_PoolScreen);
    lv_obj_set_size(filet, 448, 1);
    lv_obj_set_pos(filet, 16, 86);
    lv_obj_set_style_bg_color(filet, teinte(0x2A2E34), 0);
    lv_obj_set_style_border_width(filet, 0, 0);
    lv_obj_set_style_radius(filet, 0, 0);

    // ---------------- KPI de gauche : total du parc
    lv_obj_t *lbTotal = lv_label_create(ui_PoolScreen);
    lv_label_set_text(lbTotal, "TOTAL DU PARC · 1 MINUTE");
    lv_obj_set_style_text_color(lbTotal, teinte(0xAAB2BC), 0);
    lv_obj_set_style_text_font(lbTotal, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(lbTotal, 16, 92);

    // Nombre et unité dans UN MÊME bloc de texte : l'unité suit la largeur du nombre, donc plus
    // aucun décalage quand le total passe de 3 à 4 chiffres. Deux labels séparés, avec une
    // position fixe pour l'unité, finissaient par se chevaucher.
    ui_spanPool = lv_spangroup_create(ui_PoolScreen);
    lv_obj_set_pos(ui_spanPool, 14, 104);
    lv_obj_set_size(ui_spanPool, 310, 66);
    lv_spangroup_set_mode(ui_spanPool, LV_SPAN_MODE_BREAK);

    ui_spanValeur = lv_spangroup_new_span(ui_spanPool);
    lv_span_set_text(ui_spanValeur, "--");
    lv_style_set_text_font(&ui_spanValeur->style, &ui_font_OpenSansBold45);
    lv_style_set_text_color(&ui_spanValeur->style, teinte(0xF2F3F5));

    ui_spanUnite = lv_spangroup_new_span(ui_spanPool);
    lv_span_set_text(ui_spanUnite, " TH/s");
    lv_style_set_text_font(&ui_spanUnite->style, &ui_font_OpenSansBold24);
    lv_style_set_text_color(&ui_spanUnite->style, teinte(0xF7931A));
    lv_spangroup_refr_mode(ui_spanPool);

    // ---------------- KPI de droite : record, cette machine
    lv_obj_t *lbRecord = lv_label_create(ui_PoolScreen);
    lv_label_set_text(lbRecord, "RECORD DE DIFFICULTE");
    lv_obj_set_style_text_color(lbRecord, teinte(0xAAB2BC), 0);
    lv_obj_set_style_text_font(lbRecord, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(lbRecord, 262, 92);

    ui_lbPoolRecord = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbPoolRecord, "--");
    lv_obj_set_style_text_color(ui_lbPoolRecord, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(ui_lbPoolRecord, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(ui_lbPoolRecord, 262, 108);

    ui_lbPoolLocal = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbPoolLocal, "cette machine : --");
    lv_obj_set_style_text_color(ui_lbPoolLocal, teinte(0x78C878), 0);
    lv_obj_set_style_text_font(ui_lbPoolLocal, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(ui_lbPoolLocal, 262, 144);

    // ---------------- graphique 1 : profil des cinq fenêtres, en barres
    lv_obj_t *titreProfil = lv_label_create(ui_PoolScreen);
    lv_label_set_text(titreProfil, "PROFIL DU PARC");   // raccourci : la ligne porte aussi le bloc
    lv_obj_set_style_text_color(titreProfil, teinte(0xAAB2BC), 0);
    lv_obj_set_style_text_font(titreProfil, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(titreProfil, 16, 166);

    ui_lbSats = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbSats, "--");
    lv_obj_set_style_text_color(ui_lbSats, teinte(0x78C878), 0);
    lv_obj_set_style_text_font(ui_lbSats, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(ui_lbSats, 250, 166);   // décalé à gauche : le texte du bloc est long

    ui_chartProfil = lv_chart_create(ui_PoolScreen);
    lv_obj_set_size(ui_chartProfil, 448, 42);
    lv_obj_set_pos(ui_chartProfil, 16, 182);
    lv_chart_set_type(ui_chartProfil, LV_CHART_TYPE_BAR);
    lv_chart_set_point_count(ui_chartProfil, 5);
    lv_chart_set_range(ui_chartProfil, LV_CHART_AXIS_PRIMARY_Y, 0, 400);
    // jamais 1 en premier argument : LVGL calcule h*i/(hdiv_cnt-1), donc 1 provoque une
    // division par zéro dans draw_div_lines (panic constaté, pile addr2line a tranché)
    lv_chart_set_div_line_count(ui_chartProfil, 2, 0);
    ui_serieProfil = lv_chart_add_series(ui_chartProfil, teinte(0xF7931A), LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_bg_opa(ui_chartProfil, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(ui_chartProfil, 0, LV_PART_MAIN);
    lv_obj_set_style_line_color(ui_chartProfil, teinte(0x252A30), LV_PART_MAIN);
    lv_obj_set_style_pad_all(ui_chartProfil, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(ui_chartProfil, 0, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(ui_chartProfil, teinte(0xF7931A), LV_PART_ITEMS);
    lv_obj_set_style_border_width(ui_chartProfil, 0, LV_PART_ITEMS);

    static const char *FENETRES[5] = {"1m", "5m", "1h", "1d", "7d"};
    for (int i = 0; i < 5; i++) {
        ui_lbProfil[i] = lv_label_create(ui_PoolScreen);
        lv_label_set_text(ui_lbProfil[i], FENETRES[i]);
        lv_obj_set_style_text_color(ui_lbProfil[i], teinte(0x8A929C), 0);
        lv_obj_set_style_text_font(ui_lbProfil[i], &ui_font_OpenSansBold13, 0);
        lv_obj_set_pos(ui_lbProfil[i], 22 + i * 90, 225);
    }

    // ---------------- graphique 2 : évolution dans le temps, en courbe
    lv_obj_t *titreHisto = lv_label_create(ui_PoolScreen);
    lv_label_set_text(titreHisto, "EVOLUTION · 2 HEURES");
    lv_obj_set_style_text_color(titreHisto, teinte(0xAAB2BC), 0);
    lv_obj_set_style_text_font(titreHisto, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(titreHisto, 16, 240);

    ui_chartHisto = lv_chart_create(ui_PoolScreen);
    lv_obj_set_size(ui_chartHisto, 448, 32);
    lv_obj_set_pos(ui_chartHisto, 16, 256);
    lv_chart_set_type(ui_chartHisto, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(ui_chartHisto, 120);
    lv_chart_set_range(ui_chartHisto, LV_CHART_AXIS_PRIMARY_Y, 0, 400);
    lv_chart_set_div_line_count(ui_chartHisto, 2, 3);
    ui_serieHisto = lv_chart_add_series(ui_chartHisto, teinte(0xF7931A), LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_bg_opa(ui_chartHisto, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(ui_chartHisto, 0, LV_PART_MAIN);
    lv_obj_set_style_line_color(ui_chartHisto, teinte(0x252A30), LV_PART_MAIN);
    lv_obj_set_style_pad_all(ui_chartHisto, 0, LV_PART_MAIN);
    lv_obj_set_style_size(ui_chartHisto, 2, LV_PART_INDICATOR);   // épaisseur du trait
    lv_obj_set_style_bg_opa(ui_chartHisto, 0, LV_PART_ITEMS);

    // ---------------- pied : fraîcheur de la donnée
    ui_lbPoolAge = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbPoolAge, "en attente de la pool...");
    lv_obj_set_style_text_color(ui_lbPoolAge, teinte(0x6E7681), 0);
    lv_obj_set_style_text_font(ui_lbPoolAge, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(ui_lbPoolAge, 16, 294);

    ui_lbLuck = lv_label_create(ui_PoolScreen);
    lv_label_set_text(ui_lbLuck, "");
    lv_obj_set_style_text_color(ui_lbLuck, teinte(0x96A0AC), 0);
    lv_obj_set_style_text_font(ui_lbLuck, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(ui_lbLuck, 168, 294);

    // barre de fraîcheur : elle se vide entre deux réponses, on sait ainsi quand la donnée
    // va se rafraîchir au lieu de se demander si l'écran est figé
    ui_barFraicheur = lv_bar_create(ui_PoolScreen);
    lv_obj_set_size(ui_barFraicheur, 64, 5);
    lv_obj_set_pos(ui_barFraicheur, 400, 299);
    lv_bar_set_range(ui_barFraicheur, 0, 60);
    lv_bar_set_value(ui_barFraicheur, 60, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ui_barFraicheur, teinte(0x22262B), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_barFraicheur, teinte(0xF7931A), LV_PART_INDICATOR);
    lv_obj_set_style_radius(ui_barFraicheur, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(ui_barFraicheur, 0, LV_PART_INDICATOR);

    // ---------------- éclair vert quand un share est accepté
    // créé en dernier : il passe donc au-dessus de tout
    ui_rectFlash = lv_obj_create(ui_PoolScreen);
    lv_obj_set_size(ui_rectFlash, 480, 320);
    lv_obj_set_pos(ui_rectFlash, 0, 0);
    lv_obj_set_style_bg_color(ui_rectFlash, teinte(0x2ECC71), 0);
    lv_obj_set_style_bg_opa(ui_rectFlash, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ui_rectFlash, 0, 0);
    lv_obj_set_style_radius(ui_rectFlash, 0, 0);
    lv_obj_clear_flag(ui_rectFlash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ui_rectFlash, LV_OBJ_FLAG_CLICKABLE & 0);
    lv_obj_clear_flag(ui_rectFlash, LV_OBJ_FLAG_CLICKABLE);

    // rafraîchissement : on relit POOL_STATS, jamais le réseau — pas de blocage possible ici
    ui_timerPool = lv_timer_create([](lv_timer_t *t) {
        UI *ui = (UI *) t->user_data;
        if (!ui) {
            return;
        }
        if (!POOL_STATS.valide()) {
            lv_label_set_text(ui->ui_lbPoolAge, "en attente de la pool...");
            return;
        }
        char tampon[64];

        // ---- le grand chiffre s'incrémente au lieu de sauter
        double total = POOL_STATS.totalThs();
        if (total >= 0 && fabs(total - ui->ui_dernierTotal) > 0.4) {
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, ui);
            lv_anim_set_values(&a, (int32_t) (ui->ui_dernierTotal < 0 ? 0 : ui->ui_dernierTotal),
                               (int32_t) total);
            lv_anim_set_time(&a, 650);
            lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
            lv_anim_set_exec_cb(&a, [](void *var, int32_t v) {
                UI *u = (UI *) var;
                char txt[16];
                snprintf(txt, sizeof(txt), "%d", (int) v);
                lv_span_set_text(u->ui_spanValeur, txt);
                lv_spangroup_refr_mode(u->ui_spanPool);
                lv_obj_invalidate(u->ui_spanPool);
            });
            lv_anim_start(&a);
            ui->ui_dernierTotal = total;
        }

        snprintf(tampon, sizeof(tampon), "%d machines sur mon adresse", POOL_STATS.workers());
        lv_label_set_text(ui->ui_lbPoolWorkers, tampon);

        snprintf(tampon, sizeof(tampon), "%.1f G", POOL_STATS.bestShareG());
        lv_label_set_text(ui->ui_lbPoolRecord, tampon);

        // cette machine : hashrate lu localement, et celui que la pool lui attribue
        if (POOL_STATS.workerLocalThs() > 0) {
            snprintf(tampon, sizeof(tampon), "pool %.2f / local %.2f TH/s",
                     POOL_STATS.workerLocalThs(), (double) HASHRATE_MONITOR.getHashrate() / 1000.0);
        } else {
            snprintf(tampon, sizeof(tampon), "cette machine : %.2f TH/s",
                     (double) HASHRATE_MONITOR.getHashrate() / 1000.0);
        }
        lv_label_set_text(ui->ui_lbPoolLocal, tampon);

        // ---- profil : les cinq fenêtres, barres qui poussent à l'apparition
        int cibles[5] = {(int) POOL_STATS.totalThs(), (int) POOL_STATS.ths5m(),
                         (int) POOL_STATS.ths1h(), (int) POOL_STATS.ths1d(), (int) POOL_STATS.ths7d()};
        static const char *FEN[5] = {"1m", "5m", "1h", "1d", "7d"};
        for (int i = 0; i < 5; i++) {
            snprintf(tampon, sizeof(tampon), "%s %dT", FEN[i], cibles[i] > 0 ? cibles[i] : 0);
            lv_label_set_text(ui->ui_lbProfil[i], tampon);
        }
        int hauteurMax = 10;
        for (int i = 0; i < 5; i++) {
            if (cibles[i] > hauteurMax) {
                hauteurMax = cibles[i];
            }
        }
        lv_chart_set_range(ui->ui_chartProfil, LV_CHART_AXIS_PRIMARY_Y, 0, hauteurMax + 20);
        lv_chart_set_all_value(ui->ui_chartProfil, ui->ui_serieProfil, 0);
        for (int i = 0; i < 5; i++) {
            lv_chart_set_value_by_id(ui->ui_chartProfil, ui->ui_serieProfil, i, cibles[i]);
        }
        lv_chart_refresh(ui->ui_chartProfil);

        // ---- évolution : l'anneau de mesures, remis à l'échelle
        int points = POOL_STATS.pointsHistorique();
        int sommet = 40;
        for (int i = 0; i < points; i++) {
            int v = POOL_STATS.historique(i);
            if (v > sommet) {
                sommet = v;
            }
        }
        lv_chart_set_range(ui->ui_chartHisto, LV_CHART_AXIS_PRIMARY_Y, 0, sommet + 20);
        lv_chart_set_point_count(ui->ui_chartHisto, points > 2 ? points : 2);
        for (int i = 0; i < points; i++) {
            lv_chart_set_value_by_id(ui->ui_chartHisto, ui->ui_serieHisto, i,
                                     POOL_STATS.historique(i));
        }
        lv_chart_refresh(ui->ui_chartHisto);

        // ---- éclair vert quand la somme des difficultés progresse : un share est passé
        double parts = POOL_STATS.sharesG();
        if (parts > 0 && ui->ui_dernieresParts > 0 && parts > ui->ui_dernieresParts) {
            lv_anim_t f;
            lv_anim_init(&f);
            lv_anim_set_var(&f, ui->ui_rectFlash);
            lv_anim_set_values(&f, 70, 0);
            lv_anim_set_time(&f, 420);
            lv_anim_set_exec_cb(&f, [](void *var, int32_t v) {
                lv_obj_set_style_bg_opa((lv_obj_t *) var, (lv_opa_t) v, 0);
            });
            lv_anim_start(&f);
        }
        if (parts > 0) {
            ui->ui_dernieresParts = parts;
        }

        // ---- en solo, il n'y a pas de paiement au prorata : la seule statistique qui compte
        // est le temps moyen avant un bloc, et la probabilité de le toucher. On l'exprime en
        // années (ou en jours si le parc grossit beaucoup), jamais en sats par jour.
        double difficulte = STRATUM_MANAGER ? STRATUM_MANAGER->getNetworkDifficulty() : 0;
        if (difficulte > 0 && POOL_STATS.totalThs() > 0) {
            double jours = (difficulte * 4294967296.0) / (POOL_STATS.totalThs() * 1e12 * 86400.0);
            double probaAn = 100.0 * (1.0 - exp(-365.0 / jours));
            if (jours < 900) {
                snprintf(tampon, sizeof(tampon), "1 bloc / %.0f j · %.1f %% sur 1 an", jours, probaAn);
            } else {
                snprintf(tampon, sizeof(tampon), "1 bloc / %.1f ans · %.1f %% sur 1 an",
                         jours / 365.0, probaAn);
            }
            lv_label_set_text(ui->ui_lbSats, tampon);
        } else {
            lv_label_set_text(ui->ui_lbSats, "--");
        }

        // ---- voyant : un worker de moins, ou une température qui monte
        int ouvriers = POOL_STATS.workers();
        if (ui->ui_dernierWorkers > 0 && ouvriers < ui->ui_dernierWorkers) {
            snprintf(tampon, sizeof(tampon), "WORKER PERDU (%d)", ouvriers);
            lv_label_set_text(ui->ui_lbAlerte, tampon);
        } else if (POWER_MANAGEMENT_MODULE.getChipTempMax() >= 62) {
            snprintf(tampon, sizeof(tampon), "CHAUD %.0f C",
                     (double) POWER_MANAGEMENT_MODULE.getChipTempMax());
            lv_label_set_text(ui->ui_lbAlerte, tampon);
        } else {
            lv_label_set_text(ui->ui_lbAlerte, "");
        }
        if (ouvriers > 0) {
            ui->ui_dernierWorkers = ouvriers;
        }

        // ---- luck de la pool : temps écoulé depuis son démarrage, rapporté au temps qu'il lui
        // faudrait en moyenne pour trouver un bloc. Le nombre de blocs trouvés se déduit en
        // comparant son meilleur share à la difficulté réseau : en dessous, elle n'en a aucun.
        double ptr = POOL_STATS.poolThs();
        int64_t runtimePool = POOL_STATS.poolRuntimeS();
        if (difficulte > 0 && ptr > 0 && runtimePool > 0) {
            double attendu = (difficulte * 4294967296.0) / (ptr * 1e12);
            double luck = 100.0 * (double) runtimePool / attendu;
            double recordPool = POOL_STATS.poolBestShareG();
            bool blocTrouve = recordPool > 0 && (recordPool * 1e9) >= difficulte;
            char taillePool[24];
            if (ptr >= 1000) {
                snprintf(taillePool, sizeof(taillePool), "%.2f PH/s", ptr / 1000.0);
            } else {
                snprintf(taillePool, sizeof(taillePool), "%.0f TH/s", ptr);
            }
            snprintf(tampon, sizeof(tampon), "pool %s · luck %.1f %% · %s", taillePool, luck,
                     blocTrouve ? "bloc trouve" : "0 bloc");
            lv_label_set_text(ui->ui_lbLuck, tampon);
        } else {
            lv_label_set_text(ui->ui_lbLuck, "");
        }

        // ---- âge de la donnée et barre de fraîcheur
        int64_t age = (int64_t) (esp_timer_get_time() / 1000000) - POOL_STATS.derniereMaj();
        if (age < 0) {
            age = 0;
        }
        snprintf(tampon, sizeof(tampon), "mise a jour il y a %lld s", (long long) age);
        lv_label_set_text(ui->ui_lbPoolAge, tampon);
        int reste = 60 - (int) age;
        lv_bar_set_value(ui->ui_barFraicheur, reste < 0 ? 0 : (reste > 60 ? 60 : reste), LV_ANIM_OFF);
    }, 3000, this);
}

void UI::heatScreenInit(void)
{
    ui_HeatScreen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(ui_HeatScreen, teinte(0x0A0B0D), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_HeatScreen, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_clear_flag(ui_HeatScreen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *titre = lv_label_create(ui_HeatScreen);
    lv_label_set_text(titre, "CHAUFFAGE");
    lv_obj_set_style_text_color(titre, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(titre, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(titre, 16, 12);

    lv_obj_t *sous = lv_label_create(ui_HeatScreen);
    lv_label_set_text(sous, "un mineur ne perd rien : son electricite devient de la chaleur");
    lv_obj_set_style_text_color(sous, teinte(0x96A0AC), 0);
    lv_obj_set_style_text_font(sous, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(sous, 16, 42);

    lv_obj_t *filet = lv_obj_create(ui_HeatScreen);
    lv_obj_set_size(filet, 448, 1);
    lv_obj_set_pos(filet, 16, 66);
    lv_obj_set_style_bg_color(filet, teinte(0x2A2E34), 0);
    lv_obj_set_style_border_width(filet, 0, 0);
    lv_obj_set_style_radius(filet, 0, 0);

    // ---- puissance thermique : la totalité de la puissance électrique
    ui_lbHeatW = lv_label_create(ui_HeatScreen);
    lv_label_set_text(ui_lbHeatW, "--");
    lv_obj_set_style_text_color(ui_lbHeatW, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(ui_lbHeatW, &ui_font_OpenSansBold45, 0);
    lv_obj_set_pos(ui_lbHeatW, 14, 78);

    lv_obj_t *unite = lv_label_create(ui_HeatScreen);
    lv_label_set_text(unite, "W de chaleur");
    lv_obj_set_style_text_color(unite, teinte(0xF7931A), 0);
    lv_obj_set_style_text_font(unite, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(unite, 118, 100);

    ui_lbHeatJour = lv_label_create(ui_HeatScreen);
    lv_label_set_text(ui_lbHeatJour, "-- kWh par jour");
    lv_obj_set_style_text_color(ui_lbHeatJour, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(ui_lbHeatJour, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(ui_lbHeatJour, 16, 152);

    ui_lbHeatAn = lv_label_create(ui_HeatScreen);
    lv_label_set_text(ui_lbHeatAn, "-- kWh par an");
    lv_obj_set_style_text_color(ui_lbHeatAn, teinte(0x96A0AC), 0);
    lv_obj_set_style_text_font(ui_lbHeatAn, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(ui_lbHeatAn, 16, 186);

    // ---- jauge de température : un arc dont la couleur suit la chaleur
    ui_arcTemp = lv_arc_create(ui_HeatScreen);
    lv_obj_set_size(ui_arcTemp, 140, 140);
    lv_obj_set_pos(ui_arcTemp, 324, 72);
    lv_arc_set_rotation(ui_arcTemp, 135);
    lv_arc_set_bg_angles(ui_arcTemp, 0, 270);
    lv_arc_set_range(ui_arcTemp, 0, 100);          // 0 a 100 degres
    lv_arc_set_value(ui_arcTemp, 0);
    lv_obj_set_style_arc_width(ui_arcTemp, 14, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ui_arcTemp, 14, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ui_arcTemp, teinte(0x22262B), LV_PART_MAIN);
    lv_obj_set_style_arc_color(ui_arcTemp, teinte(0x2ECC71), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ui_arcTemp, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(ui_arcTemp, 0, LV_PART_MAIN);
    lv_obj_clear_flag(ui_arcTemp, LV_OBJ_FLAG_CLICKABLE);

    ui_lbArcTemp = lv_label_create(ui_HeatScreen);
    lv_label_set_text(ui_lbArcTemp, "-- C");
    lv_obj_set_style_text_color(ui_lbArcTemp, teinte(0xF2F3F5), 0);
    lv_obj_set_style_text_font(ui_lbArcTemp, &ui_font_OpenSansBold24, 0);
    lv_obj_set_pos(ui_lbArcTemp, 366, 134);

    lv_obj_t *etiqTemp = lv_label_create(ui_HeatScreen);
    lv_label_set_text(etiqTemp, "temperature");
    lv_obj_set_style_text_color(etiqTemp, teinte(0x6E7681), 0);
    lv_obj_set_style_text_font(etiqTemp, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(etiqTemp, 362, 164);

    // ---- avancement vers un bloc : la seule mesure qui compte en solo
    lv_obj_t *titreEsperance = lv_label_create(ui_HeatScreen);
    lv_label_set_text(titreEsperance, "AVANCEMENT DE LA POOL VERS UN BLOC");
    lv_obj_set_style_text_color(titreEsperance, teinte(0xAAB2BC), 0);
    lv_obj_set_style_text_font(titreEsperance, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(titreEsperance, 16, 214);

    ui_barEsperance = lv_bar_create(ui_HeatScreen);
    lv_obj_set_size(ui_barEsperance, 448, 12);
    lv_obj_set_pos(ui_barEsperance, 16, 234);
    lv_bar_set_range(ui_barEsperance, 0, 1000);    // millièmes de pour cent
    lv_bar_set_value(ui_barEsperance, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ui_barEsperance, teinte(0x22262B), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_barEsperance, teinte(0xF7931A), LV_PART_INDICATOR);
    lv_obj_set_style_radius(ui_barEsperance, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(ui_barEsperance, 0, LV_PART_INDICATOR);

    ui_lbEsperance = lv_label_create(ui_HeatScreen);
    lv_label_set_text(ui_lbEsperance, "--");
    lv_obj_set_style_text_color(ui_lbEsperance, teinte(0x96A0AC), 0);
    lv_obj_set_style_text_font(ui_lbEsperance, &ui_font_OpenSansBold14, 0);
    lv_obj_set_pos(ui_lbEsperance, 16, 254);

    lv_obj_t *note = lv_label_create(ui_HeatScreen);
    lv_label_set_text(note, "en solo, seul le bloc compte : la barre avance vers l'esperance");
    lv_obj_set_style_text_color(note, teinte(0x6E7681), 0);
    lv_obj_set_style_text_font(note, &ui_font_OpenSansBold13, 0);
    lv_obj_set_pos(note, 16, 288);

    ui_timerHeat = lv_timer_create([](lv_timer_t *t) {
        UI *ui = (UI *) t->user_data;
        if (!ui) {
            return;
        }
        char tampon[80];

        // puissance électrique = puissance thermique : un mineur convertit tout en chaleur
        double watts = POWER_MANAGEMENT_MODULE.getPower();
        if (watts < 0) {
            watts = 0;
        }
        snprintf(tampon, sizeof(tampon), "%.0f", watts);
        lv_label_set_text(ui->ui_lbHeatW, tampon);

        double kwhJour = watts * 24.0 / 1000.0;
        snprintf(tampon, sizeof(tampon), "%.2f kWh par jour", kwhJour);
        lv_label_set_text(ui->ui_lbHeatJour, tampon);
        snprintf(tampon, sizeof(tampon), "soit %.0f kWh par an de chauffage", kwhJour * 365.0);
        lv_label_set_text(ui->ui_lbHeatAn, tampon);

        // jauge : la couleur prévient avant le chiffre
        double temp = POWER_MANAGEMENT_MODULE.getChipTempMax();
        lv_arc_set_value(ui->ui_arcTemp, (int16_t) (temp < 0 ? 0 : (temp > 100 ? 100 : temp)));
        lv_color_t couleurArc = temp >= 62 ? teinte(0xE74C3C)
                                          : (temp >= 52 ? teinte(0xF7931A) : teinte(0x2ECC71));
        lv_obj_set_style_arc_color(ui->ui_arcTemp, couleurArc, LV_PART_INDICATOR);
        snprintf(tampon, sizeof(tampon), "%.0f C", temp);
        lv_label_set_text(ui->ui_lbArcTemp, tampon);

        // avancement vers un bloc : runtime de la pool rapporté au temps attendu
        double diff = STRATUM_MANAGER ? STRATUM_MANAGER->getNetworkDifficulty() : 0;
        double ptr = POOL_STATS.poolThs();
        int64_t runtime = POOL_STATS.poolRuntimeS();
        if (diff > 0 && ptr > 0 && runtime > 0) {
            double secondes = (diff * 4294967296.0) / (ptr * 1e12);
            double pourcent = 100.0 * (double) runtime / secondes;
            int milli = (int) (pourcent * 10.0);   // 0,25 % donne 2,5 -> 2 sur une barre de 1000
            lv_bar_set_value(ui->ui_barEsperance, milli > 1000 ? 1000 : milli, LV_ANIM_OFF);
            snprintf(tampon, sizeof(tampon), "%.2f %% de l'esperance · 1 bloc tous les %.1f ans",
                     pourcent, secondes / 86400.0 / 365.0);
            lv_label_set_text(ui->ui_lbEsperance, tampon);
        } else {
            lv_label_set_text(ui->ui_lbEsperance, "--");
        }
    }, 2000, this);
}

void UI::settingsScreenInit(void)
{
    ui_SettingsScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_SettingsScreen, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_Image4 = lv_img_create(ui_SettingsScreen);
    lv_img_set_src(ui_Image4, m_theme->getSettingsscreen());
    lv_obj_set_width(ui_Image4, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_Image4, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_Image4, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image4, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_Image4, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_lbIPSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbIPSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbIPSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbIPSet, scale_x(-16));
    lv_obj_set_y(ui_lbIPSet, scale_y(-77));
    lv_obj_set_align(ui_lbIPSet, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lbIPSet, "--");
    lv_obj_set_style_text_color(ui_lbIPSet, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbIPSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbIPSet, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbIPSet, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbBestDifficultySet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbBestDifficultySet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbBestDifficultySet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbBestDifficultySet, scale_x(34));
    lv_obj_set_y(ui_lbBestDifficultySet, scale_y(21));
    lv_obj_set_align(ui_lbBestDifficultySet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbBestDifficultySet, "--");
    lv_obj_set_style_text_color(ui_lbBestDifficultySet, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbBestDifficultySet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbBestDifficultySet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbBestDifficultySet, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbPoolNr = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbPoolNr, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbPoolNr, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbPoolNr, scale_x(210));
    lv_obj_set_y(ui_lbPoolNr, scale_y(-46));
    lv_obj_set_align(ui_lbPoolNr, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbPoolNr, "");
    lv_obj_set_style_text_color(ui_lbPoolNr, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbPoolNr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbPoolNr, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbPoolNr, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbVcoreSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbVcoreSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbVcoreSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbVcoreSet, scale_x(43));
    lv_obj_set_y(ui_lbVcoreSet, scale_y(-45));
    lv_obj_set_align(ui_lbVcoreSet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbVcoreSet, "--");
    lv_obj_set_style_text_color(ui_lbVcoreSet, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbVcoreSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbVcoreSet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbVcoreSet, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbFreqSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbFreqSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbFreqSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbFreqSet, scale_x(43));
    lv_obj_set_y(ui_lbFreqSet, scale_y(-25));
    lv_obj_set_align(ui_lbFreqSet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbFreqSet, "--");
    lv_obj_set_style_text_color(ui_lbFreqSet, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbFreqSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbFreqSet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbFreqSet, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbFanSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbFanSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbFanSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbFanSet, scale_x(43));
    lv_obj_set_y(ui_lbFanSet, scale_y(-5));
    lv_obj_set_align(ui_lbFanSet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbFanSet, "AUTO");
    lv_obj_set_style_text_color(ui_lbFanSet, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbFanSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbFanSet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbFanSet, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbPoolSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbPoolSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbPoolSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbPoolSet, scale_x(169));
    lv_obj_set_y(ui_lbPoolSet, scale_y(-9));
    lv_obj_set_align(ui_lbPoolSet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbPoolSet, "--");
    lv_obj_set_style_text_color(ui_lbPoolSet, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbPoolSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbPoolSet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbPoolSet, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbHashrateSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbHashrateSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbHashrateSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbHashrateSet, scale_x(-208));
    lv_obj_set_y(ui_lbHashrateSet, scale_y(59));
    lv_obj_set_align(ui_lbHashrateSet, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbHashrateSet, "--");
    lv_obj_set_style_text_color(ui_lbHashrateSet, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbHashrateSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbHashrateSet, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbHashrateSet, &ui_font_DigitalNumbers28, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbShares = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbShares, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbShares, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbShares, scale_x(-23));
    lv_obj_set_y(ui_lbShares, scale_y(58));
    lv_obj_set_align(ui_lbShares, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lbShares, "0/0");
    lv_obj_set_style_text_color(ui_lbShares, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbShares, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbShares, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbShares, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbPortSet = lv_label_create(ui_SettingsScreen);
    lv_obj_set_width(ui_lbPortSet, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lbPortSet, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lbPortSet, scale_x(211));
    lv_obj_set_y(ui_lbPortSet, scale_y(13));
    lv_obj_set_align(ui_lbPortSet, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lbPortSet, "--");
    lv_obj_set_style_text_color(ui_lbPortSet, lv_color_hex(0xDEDADE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbPortSet, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbPortSet, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbPortSet, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_SettingsScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);
}

void UI::logScreenInit(void)
{
    ui_LogScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_LogScreen, LV_OBJ_FLAG_SCROLLABLE);

    // Create a black background
    lv_obj_set_style_bg_color(ui_LogScreen, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_LogScreen, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Create a label for the log text
    ui_LogLabel = lv_label_create(ui_LogScreen);
    lv_label_set_text(ui_LogLabel, "");
    lv_obj_set_style_text_color(ui_LogLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_LogLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_LogLabel, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_width(ui_LogLabel, lv_pct(100)); // Set label width to 100% of the parent
    lv_obj_set_style_text_align(ui_LogLabel, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(ui_LogLabel, LV_ALIGN_TOP_LEFT, 0, 0);
}

void UI::bTCScreenInit(void)
{
    ui_BTCScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_BTCScreen, LV_OBJ_FLAG_SCROLLABLE); /// Flags
    lv_obj_set_style_bg_color(ui_BTCScreen, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_BTCScreen, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_ImgBTCscreen = lv_img_create(ui_BTCScreen);
    lv_img_set_src(ui_ImgBTCscreen, m_theme->getBtcscreen());
    lv_obj_set_width(ui_ImgBTCscreen, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_ImgBTCscreen, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_ImgBTCscreen, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_ImgBTCscreen, LV_OBJ_FLAG_ADV_HITTEST);  /// Flags
    lv_obj_clear_flag(ui_ImgBTCscreen, LV_OBJ_FLAG_SCROLLABLE); /// Flags

    ui_lblBTCPrice = lv_label_create(ui_BTCScreen);
    lv_obj_set_width(ui_lblBTCPrice, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lblBTCPrice, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lblBTCPrice, scale_x(30));
    lv_obj_set_y(ui_lblBTCPrice, scale_y(47));
    lv_obj_set_align(ui_lblBTCPrice, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lblBTCPrice, "0$");
    lv_obj_set_style_text_color(ui_lblBTCPrice, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblBTCPrice, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblBTCPrice, &ui_font_OpenSansBold45, LV_PART_MAIN | LV_STATE_DEFAULT);

    /*ui_lblPriceInc = lv_label_create(ui_BTCScreen);
    lv_obj_set_width(ui_lblPriceInc, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblPriceInc, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblPriceInc, scale_x(193));
    lv_obj_set_y(ui_lblPriceInc, scale_y(49));
    lv_obj_set_align(ui_lblPriceInc, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lblPriceInc, "--");
    lv_obj_set_style_text_color(ui_lblPriceInc, lv_color_hex(0x07FF2A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblPriceInc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblPriceInc, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);*/

    ui_lblHashPrice = lv_label_create(ui_BTCScreen);
    lv_obj_set_width(ui_lblHashPrice, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lblHashPrice, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lblHashPrice, scale_x(223));
    lv_obj_set_y(ui_lblHashPrice, scale_y(-63));
    lv_obj_set_align(ui_lblHashPrice, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lblHashPrice, "500,0");
    lv_obj_set_style_text_color(ui_lblHashPrice, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblHashPrice, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblHashPrice, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblHashPrice, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblTempPrice = lv_label_create(ui_BTCScreen);
    lv_obj_set_width(ui_lblTempPrice, LV_SIZE_CONTENT);  /// 1
    lv_obj_set_height(ui_lblTempPrice, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_lblTempPrice, scale_x(261));
    lv_obj_set_y(ui_lblTempPrice, scale_y(-18));
    lv_obj_set_align(ui_lblTempPrice, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_lblTempPrice, "24");
    lv_obj_set_style_text_color(ui_lblTempPrice, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblTempPrice, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblTempPrice, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblTempPrice, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_BTCScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);
}

void UI::globalStatsScreenInit(void)
{
    ui_GlobalStats = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_GlobalStats, LV_OBJ_FLAG_SCROLLABLE);      /// Flags

    ui_Image5 = lv_img_create(ui_GlobalStats);
    lv_img_set_src(ui_Image5, m_theme->getGlobalstats());
    lv_obj_set_width(ui_Image5, LV_SIZE_CONTENT);   /// 321
    lv_obj_set_height(ui_Image5, LV_SIZE_CONTENT);    /// 170
    lv_obj_set_align(ui_Image5, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_Image5, LV_OBJ_FLAG_ADV_HITTEST);     /// Flags
    lv_obj_clear_flag(ui_Image5, LV_OBJ_FLAG_SCROLLABLE);      /// Flags

    ui_lblHalvingPercent = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblHalvingPercent, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblHalvingPercent, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblHalvingPercent, scale_x(-64));
    lv_obj_set_y(ui_lblHalvingPercent, scale_y(36));
    lv_obj_set_align(ui_lblHalvingPercent, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lblHalvingPercent, "95%");
    lv_obj_set_style_text_color(ui_lblHalvingPercent, lv_color_hex(0xC6C6C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblHalvingPercent, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblHalvingPercent, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblHalvingPercent, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblBlock = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblBlock, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblBlock, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblBlock, scale_x(-37));
    lv_obj_set_y(ui_lblBlock, scale_y(67));
    lv_obj_set_align(ui_lblBlock, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lblBlock, "881.557");
    lv_obj_set_style_text_color(ui_lblBlock, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblBlock, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblBlock, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblBlock, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblBlocksToHalving = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblBlocksToHalving, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblBlocksToHalving, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblBlocksToHalving, scale_x(-97));
    lv_obj_set_y(ui_lblBlocksToHalving, scale_y(68));
    lv_obj_set_align(ui_lblBlocksToHalving, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lblBlocksToHalving, "210.000");
    lv_obj_set_style_text_color(ui_lblBlocksToHalving, lv_color_hex(0xC6C6C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblBlocksToHalving, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblBlocksToHalving, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblBlocksToHalving, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblDifficulty = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblDifficulty, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblDifficulty, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblDifficulty, scale_x(-40));
    lv_obj_set_y(ui_lblDifficulty, scale_y(-11));
    lv_obj_set_align(ui_lblDifficulty, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lblDifficulty, "81T");
    lv_obj_set_style_text_color(ui_lblDifficulty, lv_color_hex(0xC6C6C5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblDifficulty, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblDifficulty, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblDifficulty, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblGlobalHash = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblGlobalHash, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblGlobalHash, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblGlobalHash, scale_x(-39));
    lv_obj_set_y(ui_lblGlobalHash, scale_y(30));
    lv_obj_set_align(ui_lblGlobalHash, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_lblGlobalHash, "751,45");
    lv_obj_set_style_text_color(ui_lblGlobalHash, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblGlobalHash, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblGlobalHash, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblGlobalHash, &ui_font_OpenSansBold24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lbllowFee = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lbllowFee, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lbllowFee, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lbllowFee, scale_x(47));
    lv_obj_set_y(ui_lbllowFee, scale_y(-64));
    lv_obj_set_align(ui_lbllowFee, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lbllowFee, "2");
    lv_obj_set_style_text_color(ui_lbllowFee, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lbllowFee, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lbllowFee, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lbllowFee, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblmedFee = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblmedFee, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblmedFee, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblmedFee, scale_x(89));
    lv_obj_set_y(ui_lblmedFee, scale_y(-64));
    lv_obj_set_align(ui_lblmedFee, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lblmedFee, "200");
    lv_obj_set_style_text_color(ui_lblmedFee, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblmedFee, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblmedFee, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblmedFee, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblhighFee = lv_label_create(ui_GlobalStats);
    lv_obj_set_width(ui_lblhighFee, LV_SIZE_CONTENT);   /// 1
    lv_obj_set_height(ui_lblhighFee, LV_SIZE_CONTENT);    /// 1
    lv_obj_set_x(ui_lblhighFee, scale_x(138));
    lv_obj_set_y(ui_lblhighFee, scale_y(-64));
    lv_obj_set_align(ui_lblhighFee, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lblhighFee, "1000");
    lv_obj_set_style_text_color(ui_lblhighFee, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_lblhighFee, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_lblhighFee, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_lblhighFee, &ui_font_OpenSansBold13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_event_cb(ui_GlobalStats, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);

}
void UI::createQRScreen(uint8_t *buf, int size) {
    if (!buf || size <= 0) {
        ESP_LOGE(TAG, "No QR to draw");
        return;
    }

    const int quiet = 4;
    const int max_px = 160;
    const int n     = size;                          // modules per side
    const int scale = std::max(2, max_px / (n + 2*quiet));
    const int img   = (n + 2*quiet) * scale;         // final pixels per side
    const size_t bytes = (size_t)img * img * sizeof(lv_color_t);

    // initialize once
    if (!ui_qrScreen) {
        ui_qrScreen = lv_obj_create(NULL);
        lv_obj_clear_flag(ui_qrScreen, LV_OBJ_FLAG_SCROLLABLE);

        // black background
        lv_obj_set_style_bg_color(ui_qrScreen, lv_color_hex(0x000000), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(ui_qrScreen, 255, LV_PART_MAIN);

        // create canvas for QR code
        m_qr_canvas_buf = (lv_color_t*) MALLOC(bytes);
        if (!m_qr_canvas_buf) {
            ESP_LOGE(TAG, "QR canvas alloc failed: %dx%d = %u bytes", img, img, (unsigned)bytes);
            return;
        }
        m_qr_canvas_w = img;

        m_qr_canvas = lv_canvas_create(ui_qrScreen);
        lv_canvas_set_buffer(m_qr_canvas, m_qr_canvas_buf, img, img, LV_IMG_CF_TRUE_COLOR);

        // Position QR canvas on the right side of the screen
        lv_obj_align(m_qr_canvas, LV_ALIGN_RIGHT_MID, -10, 0); // 10 px margin from right, slightly up

        // Create label with instructions (left side of the screen)
        lv_obj_t *label = lv_label_create(ui_qrScreen);
        lv_label_set_text(label,"Scan this QR code with your Authenticator App.\n\nPress any button to cancel.");
        lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
        lv_obj_set_style_text_font(label, &ui_font_OpenSansBold14, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_LEFT, 0);

        const int label_area_w = scale_x(320) / 2;

        lv_obj_set_width(label, label_area_w - scale_x(20)); // small margin inside left half
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);

        // Align label relative to the parent (screen)
        lv_obj_align(label, LV_ALIGN_LEFT_MID, 10, 0); // start in left half, 10 px margin
        lv_obj_add_event_cb(ui_qrScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);
    }

    // white background
    lv_draw_rect_dsc_t bg; lv_draw_rect_dsc_init(&bg);
    bg.bg_color = lv_color_white();
    lv_canvas_draw_rect(m_qr_canvas, 0, 0, img, img, &bg);

    // draw black modules
    lv_draw_rect_dsc_t blk; lv_draw_rect_dsc_init(&blk);
    blk.bg_color = lv_color_black();
    blk.border_opa = LV_OPA_TRANSP;

    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            if (!qrcodegen_getModule(buf, x, y)) continue;
            const int px = (quiet + x) * scale;
            const int py = (quiet + y) * scale;
            lv_canvas_draw_rect(m_qr_canvas, px, py, scale, scale, &blk);
        }
    }
}

void UI::powerOffScreenInit(void)
{
    // Create a new blank screen
    ui_PowerOffScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_PowerOffScreen, LV_OBJ_FLAG_SCROLLABLE);

    // Black background
    lv_obj_set_style_bg_color(ui_PowerOffScreen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ui_PowerOffScreen, 255, LV_PART_MAIN);

    // "It's now safe to turn off your computer" image
    LV_IMG_DECLARE(ui_img_safe_png); // Make sure your C array is declared in ui_img_safe_png.c
    lv_obj_t *img = lv_img_create(ui_PowerOffScreen);
    lv_img_set_src(img, &ui_img_safe_png);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);  // Center of screen
    lv_obj_add_event_cb(ui_PowerOffScreen, on_screen_loaded, LV_EVENT_SCREEN_LOADED, m_display);
}



void UI::destroyQRScreen() {
}


// Function to show the overlay with an error message and custom colors
void UI::showErrorOverlay(const char *error_message, uint32_t error_code)
{
    // Get the currently active screen
    lv_obj_t *current_screen = lv_scr_act();

    // Create a container for the overlay
    ui_errOverlayContainer = lv_obj_create(current_screen);
    lv_obj_set_size(ui_errOverlayContainer, scale_x(278), scale_y(80)); // Set the size of the overlay box
    lv_obj_align(ui_errOverlayContainer, LV_ALIGN_CENTER, 0, -20); // Center the overlay on the screen

    // Disable scrollbars for the container
    lv_obj_clear_flag(ui_errOverlayContainer, LV_OBJ_FLAG_SCROLLABLE);

    // Set background color and border style
    lv_obj_set_style_bg_color(ui_errOverlayContainer, lv_color_hex(0x111111), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_errOverlayContainer, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_errOverlayContainer, lv_color_hex(0xe60000), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Create the first label for the error message
    lv_obj_t *error_label = lv_label_create(ui_errOverlayContainer);
    lv_obj_set_width(error_label, LV_SIZE_CONTENT);  // Adjust width based on content
    lv_obj_set_height(error_label, LV_SIZE_CONTENT); // Adjust height based on content
    lv_obj_set_x(error_label, scale_x(0)); // Center horizontally
    lv_obj_set_y(error_label, scale_y(0)); // Align slightly below the top
    lv_obj_set_align(error_label, LV_ALIGN_TOP_MID); // Align top-middle
    lv_label_set_text(error_label, error_message); // Set the error message text
    lv_obj_set_style_text_color(error_label, lv_color_hex(0xe60000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(error_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    //lv_obj_set_style_text_font(error_label, &lv_font_unscii_16, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(error_label, &ui_font_vt323_35, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(error_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Create the second label for the Guru Meditation Error
    lv_obj_t *code_label = lv_label_create(ui_errOverlayContainer);
    lv_obj_set_width(code_label, LV_SIZE_CONTENT);  // Adjust width based on content
    lv_obj_set_height(code_label, LV_SIZE_CONTENT); // Adjust height based on content
    lv_obj_set_x(code_label, scale_x(0)); // Center horizontally
    lv_obj_set_y(code_label, scale_y(0)); // Align slightly above the bottom
    lv_obj_set_align(code_label, LV_ALIGN_BOTTOM_MID); // Align bottom-middle

    // Format the error code message
    char error_code_message[64];
    snprintf(error_code_message, sizeof(error_code_message), "Guru Meditation #%08X", (int) error_code);
    lv_label_set_text(code_label, error_code_message); // Set the error code message
    lv_obj_set_style_text_color(code_label, lv_color_hex(0xe60000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(code_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    //lv_obj_set_style_text_font(code_label, &lv_font_unscii_8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(code_label, &ui_font_vt323_21, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(code_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
}

void UI::hideErrorOverlay()
{
    if (ui_errOverlayContainer != NULL) {
        lv_obj_del(ui_errOverlayContainer); // Delete the overlay object and its children
        ui_errOverlayContainer = NULL;     // Clear the pointer to avoid dangling references
    }
}

// Function to show the overlay with a centered image
void UI::showImageOverlay(const lv_img_dsc_t *image)
{
    // Get the currently active screen
    lv_obj_t *current_screen = lv_scr_act();

    // Create a container for the overlay
    ui_imageOverlayContainer = lv_obj_create(current_screen);
    lv_obj_set_size(ui_imageOverlayContainer, LV_SIZE_CONTENT, LV_SIZE_CONTENT); // Size will fit image
    lv_obj_align(ui_imageOverlayContainer, LV_ALIGN_CENTER, 0, 0); // Center the overlay on the screen

    // Disable scrollbars for the container
    lv_obj_clear_flag(ui_imageOverlayContainer, LV_OBJ_FLAG_SCROLLABLE);

    // Optional: make background transparent or keep style minimal
    lv_obj_set_style_bg_opa(ui_imageOverlayContainer, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(ui_imageOverlayContainer, 0, LV_PART_MAIN);

    // Create an image inside the container
    lv_obj_t *img = lv_img_create(ui_imageOverlayContainer);
    lv_img_set_src(img, image);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0); // Center the image inside the container
}

void UI::hideImageOverlay()
{
    if (ui_imageOverlayContainer != NULL) {
        lv_obj_del(ui_imageOverlayContainer);
        ui_imageOverlayContainer = NULL;
    }
}

void UI::init(Board* board, DisplayDriver *display)
{
    m_board = board;
    m_theme = board->getTheme();
    m_display = display;

    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *m_theme =
        lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, m_theme);

    splash1ScreenInit();
    splash2ScreenInit();
    portalScreenInit();
    miningScreenInit();
    poolScreenInit();
    heatScreenInit();
    settingsScreenInit();
    bTCScreenInit();
    globalStatsScreenInit();
    // ui_LogScreen_init();

    lv_disp_load_scr(ui_Splash1);

    if (isGenericTheme()) {
        lv_color_t tint = lv_color_make(255, 255, 255);
        lv_opa_t opa = 100;
        tint_screen_bg(ui_Splash1, tint, opa);
        tint_screen_bg(ui_Splash2, tint, opa);
        tint_screen_bg(ui_PortalScreen, tint, opa);
        tint_screen_bg(ui_MiningScreen, tint, opa);
        tint_screen_bg(ui_SettingsScreen, tint, opa);
        tint_screen_bg(ui_BTCScreen, tint, opa);
        tint_screen_bg(ui_GlobalStats, tint, opa);
    }
}
