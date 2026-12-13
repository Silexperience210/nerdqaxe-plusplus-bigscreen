#pragma once

#include "lvgl.h"
#include "../boards/board.h"
#include "../otp/qrcodegen.h"


LV_IMG_DECLARE(ui_img_overheat_png);      // overheating screen
LV_IMG_DECLARE(ui_img_safe_png);
LV_IMG_DECLARE(ui_img_eth_png);
LV_IMG_DECLARE(ui_img_can_png);
LV_IMG_DECLARE(ui_img_wifi_png);

#define LV_FONT_CUSTOM_DECLARE
LV_FONT_DECLARE(ui_font_DigitalNumbers16);
LV_FONT_DECLARE(ui_font_DigitalNumbers28);
LV_FONT_DECLARE(ui_font_OpenSansBold13);
LV_FONT_DECLARE(ui_font_OpenSansBold14);
LV_FONT_DECLARE(ui_font_OpenSansBold45);
LV_FONT_DECLARE(ui_font_OpenSansBold24);
LV_FONT_DECLARE(ui_font_vt323_35);
LV_FONT_DECLARE(ui_font_vt323_21);

#define TDISPLAYS3_LVGL_TICK_PERIOD_MS 30

LV_IMG_DECLARE(ui_img_found_block_png);

class DisplayDriver;

class UI {
protected:
    lv_obj_t *ui_Splash1 = nullptr;
    lv_obj_t *ui_Splash2 = nullptr;
    lv_obj_t *ui_PortalScreen = nullptr;
    lv_obj_t *ui_MiningScreen = nullptr;
    // écran « pool » : les statistiques de l'adresse sur Les Chauffagistes, alterné avec le minage
    lv_obj_t *ui_PoolScreen = nullptr;
    lv_obj_t *ui_lbPoolTotal = nullptr;
    lv_obj_t *ui_spanPool = nullptr;       // nombre + unité dans un même bloc : alignement garanti
    lv_span_t *ui_spanValeur = nullptr;
    lv_span_t *ui_spanUnite = nullptr;
    lv_obj_t *ui_lbPoolUnit = nullptr;
    lv_obj_t *ui_lbPoolWorkers = nullptr;
    lv_obj_t *ui_lbPoolRecord = nullptr;
    lv_obj_t *ui_lbPoolTrend = nullptr;
    lv_obj_t *ui_lbPoolLocal = nullptr;
    lv_obj_t *ui_lbPoolAge = nullptr;
    lv_timer_t *ui_timerPool = nullptr;
    // graphiques de la tuile : profil des cinq fenêtres et évolution dans le temps
    lv_obj_t *ui_chartProfil = nullptr;
    lv_obj_t *ui_chartHisto = nullptr;
    lv_chart_series_t *ui_serieProfil = nullptr;
    lv_chart_series_t *ui_serieHisto = nullptr;
    lv_obj_t *ui_lbProfil[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    lv_obj_t *ui_barFraicheur = nullptr;
    lv_obj_t *ui_lbSats = nullptr;         // sats/jour estimés, calculés depuis la difficulté réseau
    lv_obj_t *ui_lbLuck = nullptr;         // luck de la pool et blocs trouvés
    lv_obj_t *ui_lbAlerte = nullptr;       // voyant : température ou worker perdu

    // écran Chauffage : toute l'électricité d'un mineur finit en chaleur
    lv_obj_t *ui_HeatScreen = nullptr;
    lv_obj_t *ui_lbHeatW = nullptr;
    lv_obj_t *ui_lbHeatJour = nullptr;
    lv_obj_t *ui_lbHeatAn = nullptr;
    lv_obj_t *ui_arcTemp = nullptr;
    lv_obj_t *ui_lbArcTemp = nullptr;
    lv_obj_t *ui_barEsperance = nullptr;
    lv_obj_t *ui_lbEsperance = nullptr;
    lv_timer_t *ui_timerHeat = nullptr;
    int ui_dernierWorkers = -1;
    lv_obj_t *ui_rectFlash = nullptr;      // éclair vert quand un share est accepté
    double ui_dernierTotal = -1;           // pour animer le compteur au lieu de le faire sauter
    double ui_dernieresParts = -1;
    lv_obj_t *ui_SettingsScreen = nullptr;
    lv_obj_t *ui_lbSSID = nullptr;
    lv_obj_t *ui_imgSplash1 = nullptr;
    lv_obj_t *ui_Image1 = nullptr;
    lv_obj_t *ui_imgEmbleme = nullptr;   // logo de l'atelier, sur l'écran splash2
    lv_obj_t *ui_imgPoolLogo = nullptr;  // logo de la pool, sur l'écran de minage
    lv_anim_t *ui_animVentilo = nullptr; // rotation des pales, pour la caler sur le RPM réel
    lv_obj_t *ui_lbConnect = nullptr;
    lv_obj_t *ui_Image2 = nullptr;
    lv_obj_t *ui_lbVinput = nullptr;
    lv_obj_t *ui_lbVcore = nullptr;
    lv_obj_t *ui_lbIntensidad = nullptr;
    lv_obj_t *ui_lbPower = nullptr;
    lv_obj_t *ui_lbEficiency = nullptr;
    lv_obj_t *ui_lbTemp = nullptr;
    lv_obj_t *ui_lbTime = nullptr;
    lv_obj_t *ui_lbIP = nullptr;
    lv_obj_t *ui_lbBestDifficulty = nullptr;
    lv_obj_t *ui_lbBestDifficultySet = nullptr;
    lv_obj_t *ui_lbHashrate = nullptr;
    lv_obj_t *ui_lbRPM = nullptr;
    lv_obj_t *ui_lbASIC = nullptr;
    lv_obj_t *ui_Image4 = nullptr;
    lv_obj_t *ui_lbIPSet = nullptr;
    lv_obj_t *ui_lbVcoreSet = nullptr;
    lv_obj_t *ui_lbPoolNr = nullptr;
    lv_obj_t *ui_lbFreqSet = nullptr;
    lv_obj_t *ui_lbFanSet = nullptr;
    lv_obj_t *ui_lbPoolSet = nullptr;
    lv_obj_t *ui_lbHashrateSet = nullptr;
    lv_obj_t *ui_lbShares = nullptr;
    lv_obj_t *ui_lbPortSet = nullptr;
    lv_obj_t *ui_LogScreen = nullptr;
    lv_obj_t *ui_LogLabel = nullptr;
    lv_obj_t *ui_BTCScreen = nullptr;
    lv_obj_t *ui_ImgBTCscreen = nullptr;
    lv_obj_t *ui_lblBTCPrice = nullptr;
    lv_obj_t *ui_lblPriceInc = nullptr;
    lv_obj_t *ui_lblHashPrice = nullptr;
    lv_obj_t *ui_lblTempPrice = nullptr;
    lv_obj_t *ui_errOverlayContainer = nullptr;
    lv_obj_t *ui_imageOverlayContainer = nullptr;
    lv_obj_t *ui_GlobalStats = nullptr;
    lv_obj_t *ui_Image5 = nullptr;
    lv_obj_t *ui_lblHalvingPercent = nullptr;
    lv_obj_t *ui_lblBlock = nullptr;
    lv_obj_t *ui_lblBlocksToHalving = nullptr;
    lv_obj_t *ui_lblDifficulty = nullptr;
    lv_obj_t *ui_lblGlobalHash = nullptr;
    lv_obj_t *ui_lbllowFee = nullptr;
    lv_obj_t *ui_lblmedFee = nullptr;
    lv_obj_t *ui_lblhighFee = nullptr;
    lv_obj_t *ui_qrScreen = nullptr;
    lv_obj_t *ui_PowerOffScreen = nullptr;
    lv_obj_t* ui_imgNet = nullptr;

    Board* m_board;
    Theme* m_theme;
    DisplayDriver *m_display;

    lv_color_t* m_qr_canvas_buf = nullptr;
    int         m_qr_canvas_w   = 0;   // == height
    lv_obj_t*   m_qr_canvas     = nullptr;

    int64_t m_last_screen_change_time;

    void changeScreen(void);
    void manual_lvgl_update();

    void showImageOverlay(const lv_img_dsc_t *img);
    void hideImageOverlay();

    // QR
    void createQRScreen(uint8_t *buf, int size);
    void destroyQRScreen();

    // Generic theme overlays (device name, credits, donation QR)
    lv_color_t* m_splash_qr_buf = nullptr;
    bool isGenericTheme() const;
    void addInitScreenOverlays();
    void addMiningScreenOverlays();
    void addSplash2Overlays();
public:
    UI();

    void init(Board* board, DisplayDriver* display);

    void miningScreenInit(void);
    void poolScreenInit(void);
    void heatScreenInit(void);             // chaleur produite, température, avancement du bloc
    void ajusterVitesseVentilateur(int rpm);   // cale la rotation des pales sur le régime réel
    void settingsScreenInit(void);
    void splash1ScreenInit(void);
    void splash2ScreenInit(void);
    void portalScreenInit(void);
    void logScreenInit(void);
    void bTCScreenInit(void);
    void globalStatsScreenInit(void);
    void powerOffScreenInit(void);

    void showErrorOverlay(const char *error_message, uint32_t error_code);
    void hideErrorOverlay();

    friend class DisplayDriver;
};

