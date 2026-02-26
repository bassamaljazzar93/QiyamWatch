/*******************************************************************************
 * QiyamWatch - UI Screens Implementation
 * Arabic Quran reader - Using pre-rendered Arabic images for proper display
 ******************************************************************************/

#include "UI_Screens.h"
#include "LVGL_Driver.h"
#include "ImageLoader.h"
#include "ScrollReader.h"
#include <SD_MMC.h>

// ==================== Global Variables ====================
ScreenType currentScreen = SCREEN_SPLASH;
lv_obj_t* screenSplash = nullptr;
lv_obj_t* screenHome = nullptr;
lv_obj_t* screenIndex = nullptr;
lv_obj_t* screenReader = nullptr;
lv_obj_t* screenSettings = nullptr;

// Reader state
static uint8_t currentDisplaySurah = 1;
static lv_obj_t* lblSurahName = nullptr;

// Index elements
static lv_obj_t* indexLabels[4] = {nullptr};
static int currentIndexPage = 0;
static const int SURAHS_PER_PAGE = 4;
static const int TOTAL_PAGES = (TOTAL_SURAHS + SURAHS_PER_PAGE - 1) / SURAHS_PER_PAGE;

// Settings elements
static lv_obj_t* sliderBrightness = nullptr;
static lv_obj_t* sliderScrollSpeed = nullptr;
static lv_obj_t* sliderScreenTimeout = nullptr;
static lv_obj_t* styleButtons[3] = {nullptr};

// Timers
static lv_timer_t* splashTimer = nullptr;

// ==================== Styles ====================
static lv_style_t styleScreen;
static lv_style_t styleBtn;
static lv_style_t styleBtnPressed;
static lv_style_t styleCard;
static bool stylesInitialized = false;

static void initStyles() {
    if (stylesInitialized) return;

    // Screen style - dark blue gradient
    lv_style_init(&styleScreen);
    lv_style_set_bg_color(&styleScreen, lv_color_hex(0x0a1628));
    lv_style_set_bg_grad_color(&styleScreen, lv_color_hex(0x1a3a5c));
    lv_style_set_bg_grad_dir(&styleScreen, LV_GRAD_DIR_VER);

    // Button style - blue gradient with border
    lv_style_init(&styleBtn);
    lv_style_set_bg_color(&styleBtn, lv_color_hex(0x1e5799));
    lv_style_set_bg_grad_color(&styleBtn, lv_color_hex(0x2989d8));
    lv_style_set_bg_grad_dir(&styleBtn, LV_GRAD_DIR_VER);
    lv_style_set_border_color(&styleBtn, lv_color_hex(0x4aa3df));
    lv_style_set_border_width(&styleBtn, 2);
    lv_style_set_radius(&styleBtn, 8);
    lv_style_set_shadow_width(&styleBtn, 5);
    lv_style_set_shadow_color(&styleBtn, lv_color_hex(0x000000));
    lv_style_set_shadow_opa(&styleBtn, LV_OPA_30);
    lv_style_set_text_color(&styleBtn, lv_color_hex(0xffffff));

    lv_style_init(&styleBtnPressed);
    lv_style_set_bg_color(&styleBtnPressed, lv_color_hex(0x0d4a8a));

    // Card style for index
    lv_style_init(&styleCard);
    lv_style_set_bg_color(&styleCard, lv_color_hex(0x1a3a5c));
    lv_style_set_bg_opa(&styleCard, LV_OPA_80);
    lv_style_set_border_color(&styleCard, lv_color_hex(0x4aa3df));
    lv_style_set_border_width(&styleCard, 1);
    lv_style_set_radius(&styleCard, 10);
    lv_style_set_text_color(&styleCard, lv_color_hex(0xffffff));

    stylesInitialized = true;
}

// ==================== Arabic Image Loading ====================
// Single shared buffer - reused for each image load
static uint8_t* arabicImgBuffer = nullptr;
static lv_img_dsc_t arabicImgDsc;
static const size_t MAX_ARABIC_IMG_SIZE = 12 * 1024;  // 12KB max

// Load Arabic image and set to img object (buffer is shared/reused)
static bool loadArabicImg(const char* name, lv_obj_t* imgObj) {
    char path[64];
    snprintf(path, sizeof(path), "/ui/arabic/%s.bin", name);

    File file = SD_MMC.open(path, FILE_READ);
    if (!file) {
        DEBUG_PRINTF("Arabic img not found: %s\n", name);
        return false;
    }

    // Read header (12 bytes)
    uint8_t header[12];
    if (file.read(header, 12) != 12) {
        file.close();
        return false;
    }

    uint32_t width = header[4] | (header[5] << 8) | (header[6] << 16) | (header[7] << 24);
    uint32_t height = header[8] | (header[9] << 8) | (header[10] << 16) | (header[11] << 24);
    size_t dataSize = width * height * 2;

    if (dataSize > MAX_ARABIC_IMG_SIZE) {
        DEBUG_PRINTF("Arabic img too large: %s (%d bytes)\n", name, dataSize);
        file.close();
        return false;
    }

    // Allocate buffer if needed
    if (!arabicImgBuffer) {
        arabicImgBuffer = (uint8_t*)heap_caps_malloc(MAX_ARABIC_IMG_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!arabicImgBuffer) {
            arabicImgBuffer = (uint8_t*)malloc(MAX_ARABIC_IMG_SIZE);
        }
        if (!arabicImgBuffer) {
            DEBUG_PRINTLN("Failed to alloc Arabic img buffer");
            file.close();
            return false;
        }
    }

    // Read pixel data
    if (file.read(arabicImgBuffer, dataSize) != dataSize) {
        file.close();
        return false;
    }
    file.close();

    // Setup descriptor
    arabicImgDsc.header.cf = LV_IMG_CF_TRUE_COLOR;
    arabicImgDsc.header.w = width;
    arabicImgDsc.header.h = height;
    arabicImgDsc.data_size = dataSize;
    arabicImgDsc.data = arabicImgBuffer;

    lv_img_set_src(imgObj, &arabicImgDsc);
    return true;
}

// ==================== Forward Declarations ====================
static void btnContinue_cb(lv_event_t* e);
static void btnIndex_cb(lv_event_t* e);
static void btnSettings_cb(lv_event_t* e);
static void btnBack_cb(lv_event_t* e);
static void btnSave_cb(lv_event_t* e);
static void indexGesture_cb(lv_event_t* e);
static void indexCell_cb(lv_event_t* e);
static void readerTap_cb(lv_event_t* e);
static void readerGesture_cb(lv_event_t* e);
static void splashTimer_cb(lv_timer_t* timer);

// Forward declaration for loadHomeImage
static bool loadHomeImage(const char* name, lv_obj_t* imgObj, uint8_t** bufPtr, lv_img_dsc_t* dsc);

// ==================== Initialization ====================
void UI_Init() {
    DEBUG_PRINTLN("UI_Init: Starting...");

    initStyles();

    // Create all screens
    UI_CreateSplashScreen();
    UI_CreateHomeScreen();
    UI_CreateIndexScreen();
    UI_CreateReaderScreen();
    UI_CreateSettingsScreen();

    lv_scr_load(screenSplash);
    currentScreen = SCREEN_SPLASH;

    // Timer to switch from splash to home
    splashTimer = lv_timer_create(splashTimer_cb, 2500, NULL);
    lv_timer_set_repeat_count(splashTimer, 1);

    DEBUG_PRINTLN("UI_Init: Done!");
}

// ==================== Splash Screen ====================
// Splash Arabic images
static lv_obj_t* splashImgTitle = nullptr;
static lv_obj_t* splashImgSubtitle = nullptr;
static uint8_t* splashTitleBuf = nullptr;
static uint8_t* splashSubtitleBuf = nullptr;
static lv_img_dsc_t splashTitleDsc, splashSubtitleDsc;

void UI_CreateSplashScreen() {
    screenSplash = lv_obj_create(NULL);
    lv_obj_add_style(screenSplash, &styleScreen, 0);
    lv_obj_clear_flag(screenSplash, LV_OBJ_FLAG_SCROLLABLE);

    // Title - Arabic "ساعة القيام"
    splashImgTitle = lv_img_create(screenSplash);
    if (!loadHomeImage("title", splashImgTitle, &splashTitleBuf, &splashTitleDsc)) {
        lv_obj_del(splashImgTitle);
        splashImgTitle = nullptr;
        // Fallback
        lv_obj_t* lblTitle = lv_label_create(screenSplash);
        lv_label_set_text(lblTitle, "QiyamWatch");
        lv_obj_set_style_text_font(lblTitle, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lblTitle, lv_color_hex(0xffffff), 0);
        lv_obj_align(lblTitle, LV_ALIGN_CENTER, 0, -20);
    } else {
        lv_obj_align(splashImgTitle, LV_ALIGN_CENTER, 0, -20);
    }

    // Subtitle - Arabic "قارئ القرآن"
    splashImgSubtitle = lv_img_create(screenSplash);
    if (!loadHomeImage("subtitle", splashImgSubtitle, &splashSubtitleBuf, &splashSubtitleDsc)) {
        lv_obj_del(splashImgSubtitle);
        splashImgSubtitle = nullptr;
        // Fallback
        lv_obj_t* lblSub = lv_label_create(screenSplash);
        lv_label_set_text(lblSub, "Quran Reader");
        lv_obj_set_style_text_font(lblSub, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lblSub, lv_color_hex(0x88bbff), 0);
        lv_obj_align(lblSub, LV_ALIGN_CENTER, 0, 15);
    } else {
        lv_obj_align(splashImgSubtitle, LV_ALIGN_CENTER, 0, 15);
    }

    DEBUG_PRINTLN("UI: Splash screen created");
}

static void splashTimer_cb(lv_timer_t* timer) {
    DEBUG_PRINTLN("UI: Switching to Home...");
    lv_scr_load_anim(screenHome, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
    currentScreen = SCREEN_HOME;
}

// ==================== Home Screen ====================
// Store image objects for Home screen Arabic labels
static lv_obj_t* homeImgTitle = nullptr;
static lv_obj_t* homeImgContinue = nullptr;
static lv_obj_t* homeImgIndex = nullptr;
static lv_obj_t* homeImgSettings = nullptr;

// Dedicated buffers for Home screen (always visible)
static uint8_t* homeTitleBuf = nullptr;
static uint8_t* homeContinueBuf = nullptr;
static uint8_t* homeIndexBuf = nullptr;
static uint8_t* homeSettingsBuf = nullptr;
static lv_img_dsc_t homeTitleDsc, homeContinueDsc, homeIndexDsc, homeSettingsDsc;

static bool loadHomeImage(const char* name, lv_obj_t* imgObj, uint8_t** bufPtr, lv_img_dsc_t* dsc) {
    char path[64];
    snprintf(path, sizeof(path), "/ui/arabic/%s.bin", name);

    File file = SD_MMC.open(path, FILE_READ);
    if (!file) return false;

    uint8_t header[12];
    if (file.read(header, 12) != 12) { file.close(); return false; }

    uint32_t w = header[4] | (header[5] << 8) | (header[6] << 16) | (header[7] << 24);
    uint32_t h = header[8] | (header[9] << 8) | (header[10] << 16) | (header[11] << 24);
    size_t sz = w * h * 2;

    if (sz > MAX_ARABIC_IMG_SIZE) { file.close(); return false; }

    // Try PSRAM first, then regular RAM
    *bufPtr = (uint8_t*)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!(*bufPtr)) *bufPtr = (uint8_t*)malloc(sz);
    if (!(*bufPtr)) { file.close(); return false; }

    if (file.read(*bufPtr, sz) != sz) { free(*bufPtr); *bufPtr = nullptr; file.close(); return false; }
    file.close();

    dsc->header.cf = LV_IMG_CF_TRUE_COLOR;
    dsc->header.w = w;
    dsc->header.h = h;
    dsc->data_size = sz;
    dsc->data = *bufPtr;

    lv_img_set_src(imgObj, dsc);
    DEBUG_PRINTF("Loaded: %s (%dx%d)\n", name, w, h);
    return true;
}

void UI_CreateHomeScreen() {
    screenHome = lv_obj_create(NULL);
    lv_obj_add_style(screenHome, &styleScreen, 0);
    lv_obj_clear_flag(screenHome, LV_OBJ_FLAG_SCROLLABLE);

    // Title - Arabic image "ساعة القيام"
    homeImgTitle = lv_img_create(screenHome);
    if (!loadHomeImage("title", homeImgTitle, &homeTitleBuf, &homeTitleDsc)) {
        lv_obj_del(homeImgTitle);
        homeImgTitle = nullptr;
        lv_obj_t* lbl = lv_label_create(screenHome);
        lv_label_set_text(lbl, "QiyamWatch");
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xffffff), 0);
        lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, 15);
    } else {
        lv_obj_align(homeImgTitle, LV_ALIGN_TOP_MID, 0, 10);
    }

    // Continue Reading button
    lv_obj_t* btnContinue = lv_btn_create(screenHome);
    lv_obj_set_size(btnContinue, 220, 55);
    lv_obj_align(btnContinue, LV_ALIGN_CENTER, 0, 5);
    lv_obj_add_style(btnContinue, &styleBtn, 0);
    lv_obj_add_style(btnContinue, &styleBtnPressed, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btnContinue, btnContinue_cb, LV_EVENT_CLICKED, NULL);

    homeImgContinue = lv_img_create(btnContinue);
    if (!loadHomeImage("btn_continue", homeImgContinue, &homeContinueBuf, &homeContinueDsc)) {
        lv_obj_del(homeImgContinue);
        homeImgContinue = nullptr;
        lv_obj_t* lbl = lv_label_create(btnContinue);
        lv_label_set_text(lbl, LV_SYMBOL_PLAY " Continue");
        lv_obj_center(lbl);
    } else {
        lv_obj_center(homeImgContinue);
    }

    // Index button
    lv_obj_t* btnIndex = lv_btn_create(screenHome);
    lv_obj_set_size(btnIndex, 135, 48);
    lv_obj_align(btnIndex, LV_ALIGN_BOTTOM_LEFT, 12, -15);
    lv_obj_add_style(btnIndex, &styleBtn, 0);
    lv_obj_add_style(btnIndex, &styleBtnPressed, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btnIndex, btnIndex_cb, LV_EVENT_CLICKED, NULL);

    homeImgIndex = lv_img_create(btnIndex);
    if (!loadHomeImage("btn_index", homeImgIndex, &homeIndexBuf, &homeIndexDsc)) {
        lv_obj_del(homeImgIndex);
        homeImgIndex = nullptr;
        lv_obj_t* lbl = lv_label_create(btnIndex);
        lv_label_set_text(lbl, LV_SYMBOL_LIST " Index");
        lv_obj_center(lbl);
    } else {
        lv_obj_center(homeImgIndex);
    }

    // Settings button
    lv_obj_t* btnSettings = lv_btn_create(screenHome);
    lv_obj_set_size(btnSettings, 135, 48);
    lv_obj_align(btnSettings, LV_ALIGN_BOTTOM_RIGHT, -12, -15);
    lv_obj_add_style(btnSettings, &styleBtn, 0);
    lv_obj_add_style(btnSettings, &styleBtnPressed, LV_STATE_PRESSED);
    lv_obj_add_event_cb(btnSettings, btnSettings_cb, LV_EVENT_CLICKED, NULL);

    homeImgSettings = lv_img_create(btnSettings);
    if (!loadHomeImage("btn_settings", homeImgSettings, &homeSettingsBuf, &homeSettingsDsc)) {
        lv_obj_del(homeImgSettings);
        homeImgSettings = nullptr;
        lv_obj_t* lbl = lv_label_create(btnSettings);
        lv_label_set_text(lbl, LV_SYMBOL_SETTINGS " Settings");
        lv_obj_center(lbl);
    } else {
        lv_obj_center(homeImgSettings);
    }

    DEBUG_PRINTLN("UI: Home screen created");
}

// ==================== Index Screen ====================
// Index Arabic images
static lv_obj_t* indexImgTitle = nullptr;
static uint8_t* indexTitleBuf = nullptr;
static lv_img_dsc_t indexTitleDsc;
static lv_obj_t* indexSlider = nullptr;
static lv_obj_t* indexList = nullptr;

// Scrollbar callback
static void indexSlider_cb(lv_event_t* e) {
    int32_t val = lv_slider_get_value(indexSlider);
    currentIndexPage = val;
    UI_UpdateIndexPage();
    Power.onUserActivity();
}

void UI_CreateIndexScreen() {
    screenIndex = lv_obj_create(NULL);
    lv_obj_add_style(screenIndex, &styleScreen, 0);
    lv_obj_clear_flag(screenIndex, LV_OBJ_FLAG_SCROLLABLE);

    // Back button - right side for RTL
    lv_obj_t* btnBack = lv_btn_create(screenIndex);
    lv_obj_set_size(btnBack, 40, 32);
    lv_obj_align(btnBack, LV_ALIGN_TOP_RIGHT, -5, 5);
    lv_obj_add_style(btnBack, &styleBtn, 0);
    lv_obj_add_event_cb(btnBack, btnBack_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblBack = lv_label_create(btnBack);
    lv_label_set_text(lblBack, LV_SYMBOL_RIGHT);  // Arrow right for RTL back
    lv_obj_center(lblBack);

    // Title - Arabic "فهرس السور"
    indexImgTitle = lv_img_create(screenIndex);
    if (!loadHomeImage("title_index", indexImgTitle, &indexTitleBuf, &indexTitleDsc)) {
        lv_obj_del(indexImgTitle);
        indexImgTitle = nullptr;
        // Fallback
        lv_obj_t* lblTitle = lv_label_create(screenIndex);
        lv_label_set_text(lblTitle, "Index");
        lv_obj_set_style_text_font(lblTitle, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lblTitle, lv_color_hex(0xffffff), 0);
        lv_obj_align(lblTitle, LV_ALIGN_TOP_MID, 0, 10);
    } else {
        lv_obj_align(indexImgTitle, LV_ALIGN_TOP_MID, 0, 5);
    }

    // Vertical slider on the left side
    indexSlider = lv_slider_create(screenIndex);
    lv_obj_set_size(indexSlider, 12, 160);
    lv_obj_align(indexSlider, LV_ALIGN_LEFT_MID, 8, 10);
    lv_slider_set_range(indexSlider, 0, TOTAL_PAGES - 1);
    lv_slider_set_value(indexSlider, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(indexSlider, lv_color_hex(0x1a3a5c), 0);
    lv_obj_set_style_bg_color(indexSlider, lv_color_hex(0x4aa3df), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(indexSlider, lv_color_hex(0xffffff), LV_PART_KNOB);
    lv_obj_set_style_pad_all(indexSlider, 4, LV_PART_KNOB);
    lv_obj_add_event_cb(indexSlider, indexSlider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Create 4 surah cards - shifted right to make room for slider
    int cardY = 42;
    int cardH = 40;
    int cardSpacing = 45;
    int cardW = 275;  // Narrower to fit slider

    for (int i = 0; i < 4; i++) {
        lv_obj_t* card = lv_btn_create(screenIndex);
        lv_obj_set_size(card, cardW, cardH);
        lv_obj_align(card, LV_ALIGN_TOP_RIGHT, -10, cardY + i * cardSpacing);
        lv_obj_add_style(card, &styleCard, 0);
        lv_obj_set_user_data(card, (void*)(intptr_t)i);
        lv_obj_add_event_cb(card, indexCell_cb, LV_EVENT_CLICKED, NULL);

        indexLabels[i] = lv_label_create(card);
        lv_obj_set_style_text_font(indexLabels[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(indexLabels[i], lv_color_hex(0xffffff), 0);
        lv_obj_center(indexLabels[i]);
    }

    // Page indicator at bottom
    lv_obj_t* lblPage = lv_label_create(screenIndex);
    lv_obj_set_style_text_color(lblPage, lv_color_hex(0x88bbff), 0);
    lv_obj_set_style_text_font(lblPage, &lv_font_montserrat_12, 0);
    lv_obj_align(lblPage, LV_ALIGN_BOTTOM_MID, 0, -5);
    lv_obj_set_user_data(screenIndex, lblPage);

    currentIndexPage = 0;
    UI_UpdateIndexPage();

    DEBUG_PRINTLN("UI: Index screen created");
}

void UI_UpdateIndexPage() {
    int startSurah = currentIndexPage * SURAHS_PER_PAGE + 1;

    for (int i = 0; i < 4; i++) {
        int surahNum = startSurah + i;
        lv_obj_t* card = lv_obj_get_parent(indexLabels[i]);

        if (surahNum >= 1 && surahNum <= TOTAL_SURAHS) {
            lv_obj_clear_flag(card, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_user_data(card, (void*)(intptr_t)surahNum);

            // Use Arabic surah name
            char text[64];
            const char* arName = Surahs.getSurahNameArabic(surahNum);
            snprintf(text, sizeof(text), "%s  %d", arName, surahNum);  // Arabic RTL: name then number
            lv_label_set_text(indexLabels[i], text);
        } else {
            lv_obj_add_flag(card, LV_OBJ_FLAG_HIDDEN);
        }
    }

    // Update slider position
    if (indexSlider) {
        lv_slider_set_value(indexSlider, currentIndexPage, LV_ANIM_OFF);
    }

    lv_obj_t* lblPage = (lv_obj_t*)lv_obj_get_user_data(screenIndex);
    if (lblPage) {
        char pageText[16];
        snprintf(pageText, sizeof(pageText), "%d / %d", currentIndexPage + 1, TOTAL_PAGES);
        lv_label_set_text(lblPage, pageText);
    }
}

static void indexGesture_cb(lv_event_t* e) {
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());

    if (dir == LV_DIR_TOP && currentIndexPage < TOTAL_PAGES - 1) {
        currentIndexPage++;
        UI_UpdateIndexPage();
    } else if (dir == LV_DIR_BOTTOM && currentIndexPage > 0) {
        currentIndexPage--;
        UI_UpdateIndexPage();
    }
    Power.onUserActivity();
}

static void indexCell_cb(lv_event_t* e) {
    lv_obj_t* card = lv_event_get_target(e);
    int surahNum = (int)(intptr_t)lv_obj_get_user_data(card);

    if (surahNum >= 1 && surahNum <= TOTAL_SURAHS) {
        UI_LoadSurah(surahNum);
    }
}

// ==================== Reader Screen ====================
static lv_obj_t* readerBtnBack = nullptr;
static lv_obj_t* readerBtnSave = nullptr;
static lv_obj_t* readerTopBar = nullptr;

void UI_CreateReaderScreen() {
    screenReader = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screenReader, lv_color_hex(0x000000), 0);
    lv_obj_clear_flag(screenReader, LV_OBJ_FLAG_SCROLLABLE);

    // Top bar with buttons and surah name - ALWAYS VISIBLE
    readerTopBar = lv_obj_create(screenReader);
    lv_obj_set_size(readerTopBar, 320, 36);
    lv_obj_align(readerTopBar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(readerTopBar, lv_color_hex(0x0a1628), 0);
    lv_obj_set_style_bg_opa(readerTopBar, LV_OPA_90, 0);
    lv_obj_set_style_border_width(readerTopBar, 0, 0);
    lv_obj_set_style_radius(readerTopBar, 0, 0);
    lv_obj_set_style_pad_all(readerTopBar, 0, 0);
    lv_obj_clear_flag(readerTopBar, LV_OBJ_FLAG_SCROLLABLE);

    // Back button - RIGHT side for RTL (Arabic)
    readerBtnBack = lv_btn_create(readerTopBar);
    lv_obj_set_size(readerBtnBack, 45, 30);
    lv_obj_align(readerBtnBack, LV_ALIGN_RIGHT_MID, -5, 0);
    lv_obj_add_style(readerBtnBack, &styleBtn, 0);
    lv_obj_add_event_cb(readerBtnBack, btnBack_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblBackR = lv_label_create(readerBtnBack);
    lv_label_set_text(lblBackR, LV_SYMBOL_RIGHT);  // Arrow right for RTL
    lv_obj_center(lblBackR);

    // Save button - LEFT side for RTL - green
    readerBtnSave = lv_btn_create(readerTopBar);
    lv_obj_set_size(readerBtnSave, 45, 30);
    lv_obj_align(readerBtnSave, LV_ALIGN_LEFT_MID, 5, 0);
    lv_obj_set_style_bg_color(readerBtnSave, lv_color_hex(0x2e7d32), 0);
    lv_obj_set_style_bg_grad_color(readerBtnSave, lv_color_hex(0x4caf50), 0);
    lv_obj_set_style_bg_grad_dir(readerBtnSave, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_radius(readerBtnSave, 6, 0);
    lv_obj_add_event_cb(readerBtnSave, btnSave_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblSave = lv_label_create(readerBtnSave);
    lv_label_set_text(lblSave, LV_SYMBOL_SAVE);
    lv_obj_set_style_text_color(lblSave, lv_color_hex(0xffffff), 0);
    lv_obj_center(lblSave);

    // Surah name - center between buttons
    lblSurahName = lv_label_create(readerTopBar);
    lv_obj_set_style_text_font(lblSurahName, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lblSurahName, lv_color_hex(0x88bbff), 0);
    lv_obj_align(lblSurahName, LV_ALIGN_CENTER, 0, 0);

    // Touch events on screen
    lv_obj_add_flag(screenReader, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(screenReader, readerTap_cb, LV_EVENT_SHORT_CLICKED, NULL);
    lv_obj_add_event_cb(screenReader, readerGesture_cb, LV_EVENT_GESTURE, NULL);

    DEBUG_PRINTLN("UI: Reader screen created");
}

static bool isSwiping = false;

static void readerTap_cb(lv_event_t* e) {
    if (isSwiping) {
        isSwiping = false;
        return;
    }
    ScrollReader.toggleAutoScroll();
    Power.onUserActivity();
}

static void readerGesture_cb(lv_event_t* e) {
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());

    if (ScrollReader.isAutoScrolling()) {
        ScrollReader.stopAutoScroll();
    }

    isSwiping = true;
    Power.onUserActivity();

    if (dir == LV_DIR_TOP) {
        ScrollReader.scrollUp(80);
    } else if (dir == LV_DIR_BOTTOM) {
        ScrollReader.scrollDown(80);
    }
}

static void btnSave_cb(lv_event_t* e) {
    uint8_t surah = ScrollReader.getCurrentSurah();
    uint32_t pos = ScrollReader.getScrollPosition();

    State.saveLastSurah(surah);
    State.saveScrollPosition(surah, pos);

    // Visual feedback - bright green flash
    lv_obj_t* btn = lv_event_get_target(e);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x00ff00), 0);

    lv_timer_create([](lv_timer_t* timer) {
        lv_obj_t* b = (lv_obj_t*)timer->user_data;
        lv_obj_set_style_bg_color(b, lv_color_hex(0x2e7d32), 0);
        lv_timer_del(timer);
    }, 400, btn);

    DEBUG_PRINTLN("UI: Position saved");
}

// ==================== Settings Screen ====================
// Settings Arabic images
static lv_obj_t* settingsImgTitle = nullptr;
static lv_obj_t* settingsImgBright = nullptr;
static lv_obj_t* settingsImgSpeed = nullptr;
static lv_obj_t* settingsImgSleep = nullptr;
static lv_obj_t* settingsImgStyle = nullptr;
static uint8_t* settingsTitleBuf = nullptr;
static uint8_t* settingsBrightBuf = nullptr;
static uint8_t* settingsSpeedBuf = nullptr;
static uint8_t* settingsSleepBuf = nullptr;
static uint8_t* settingsStyleBuf = nullptr;
static lv_img_dsc_t settingsTitleDsc, settingsBrightDsc, settingsSpeedDsc, settingsSleepDsc, settingsStyleDsc;

// Style button images
static lv_obj_t* styleImgs[3] = {nullptr};
static uint8_t* styleBufs[3] = {nullptr};
static lv_img_dsc_t styleDscs[3];

void UI_CreateSettingsScreen() {
    screenSettings = lv_obj_create(NULL);
    lv_obj_add_style(screenSettings, &styleScreen, 0);
    lv_obj_clear_flag(screenSettings, LV_OBJ_FLAG_SCROLLABLE);

    // Back button - RIGHT side for RTL
    lv_obj_t* btnBack = lv_btn_create(screenSettings);
    lv_obj_set_size(btnBack, 40, 32);
    lv_obj_align(btnBack, LV_ALIGN_TOP_RIGHT, -5, 5);
    lv_obj_add_style(btnBack, &styleBtn, 0);
    lv_obj_add_event_cb(btnBack, btnBack_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblBack = lv_label_create(btnBack);
    lv_label_set_text(lblBack, LV_SYMBOL_RIGHT);  // Arrow right for RTL
    lv_obj_center(lblBack);

    // Title - Arabic "الإعدادات"
    settingsImgTitle = lv_img_create(screenSettings);
    if (!loadHomeImage("title_settings", settingsImgTitle, &settingsTitleBuf, &settingsTitleDsc)) {
        lv_obj_del(settingsImgTitle);
        settingsImgTitle = nullptr;
        lv_obj_t* lblTitle = lv_label_create(screenSettings);
        lv_label_set_text(lblTitle, "Settings");
        lv_obj_set_style_text_font(lblTitle, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lblTitle, lv_color_hex(0xffffff), 0);
        lv_obj_align(lblTitle, LV_ALIGN_TOP_MID, 0, 10);
    } else {
        lv_obj_align(settingsImgTitle, LV_ALIGN_TOP_MID, 0, 5);
    }

    int yPos = 45;
    int sliderX = 12;
    int sliderW = 200;
    int labelX = 220;

    // Brightness - Arabic "السطوع" on RIGHT (RTL)
    settingsImgBright = lv_img_create(screenSettings);
    if (!loadHomeImage("lbl_brightness", settingsImgBright, &settingsBrightBuf, &settingsBrightDsc)) {
        lv_obj_del(settingsImgBright);
        settingsImgBright = nullptr;
        lv_obj_t* lblBright = lv_label_create(screenSettings);
        lv_label_set_text(lblBright, LV_SYMBOL_IMAGE);
        lv_obj_set_style_text_color(lblBright, lv_color_hex(0xffffff), 0);
        lv_obj_set_pos(lblBright, labelX, yPos);
    } else {
        lv_obj_set_pos(settingsImgBright, labelX, yPos);
    }

    sliderBrightness = lv_slider_create(screenSettings);
    lv_obj_set_size(sliderBrightness, sliderW, 10);
    lv_obj_set_pos(sliderBrightness, sliderX, yPos + 5);
    lv_slider_set_range(sliderBrightness, BRIGHTNESS_MIN, BRIGHTNESS_MAX);
    lv_slider_set_value(sliderBrightness, State.getBrightness(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(sliderBrightness, lv_color_hex(0x1a3a5c), 0);
    lv_obj_set_style_bg_color(sliderBrightness, lv_color_hex(0x4aa3df), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sliderBrightness, lv_color_hex(0xffffff), LV_PART_KNOB);
    lv_obj_add_event_cb(sliderBrightness, [](lv_event_t* e) {
        uint8_t val = (uint8_t)lv_slider_get_value(sliderBrightness);
        Power.setBrightness(val);
        State.saveBrightness(val);
    }, LV_EVENT_VALUE_CHANGED, NULL);

    yPos += 38;

    // Scroll Speed - Arabic "السرعة" on RIGHT
    settingsImgSpeed = lv_img_create(screenSettings);
    if (!loadHomeImage("lbl_speed", settingsImgSpeed, &settingsSpeedBuf, &settingsSpeedDsc)) {
        lv_obj_del(settingsImgSpeed);
        settingsImgSpeed = nullptr;
        lv_obj_t* lblScroll = lv_label_create(screenSettings);
        lv_label_set_text(lblScroll, LV_SYMBOL_REFRESH);
        lv_obj_set_style_text_color(lblScroll, lv_color_hex(0xffffff), 0);
        lv_obj_set_pos(lblScroll, labelX, yPos);
    } else {
        lv_obj_set_pos(settingsImgSpeed, labelX, yPos);
    }

    sliderScrollSpeed = lv_slider_create(screenSettings);
    lv_obj_set_size(sliderScrollSpeed, sliderW, 10);
    lv_obj_set_pos(sliderScrollSpeed, sliderX, yPos + 5);
    lv_slider_set_range(sliderScrollSpeed, SCROLL_SPEED_MIN, SCROLL_SPEED_MAX);
    lv_slider_set_value(sliderScrollSpeed, State.getScrollSpeed(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(sliderScrollSpeed, lv_color_hex(0x1a3a5c), 0);
    lv_obj_set_style_bg_color(sliderScrollSpeed, lv_color_hex(0x4aa3df), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sliderScrollSpeed, lv_color_hex(0xffffff), LV_PART_KNOB);
    lv_obj_add_event_cb(sliderScrollSpeed, [](lv_event_t* e) {
        uint8_t val = (uint8_t)lv_slider_get_value(sliderScrollSpeed);
        State.saveScrollSpeed(val);
        ScrollReader.setScrollSpeed(val);
    }, LV_EVENT_VALUE_CHANGED, NULL);

    yPos += 38;

    // Screen Timeout - Arabic "السكون" on RIGHT
    settingsImgSleep = lv_img_create(screenSettings);
    if (!loadHomeImage("lbl_sleep", settingsImgSleep, &settingsSleepBuf, &settingsSleepDsc)) {
        lv_obj_del(settingsImgSleep);
        settingsImgSleep = nullptr;
        lv_obj_t* lblSleep = lv_label_create(screenSettings);
        lv_label_set_text(lblSleep, LV_SYMBOL_EYE_CLOSE);
        lv_obj_set_style_text_color(lblSleep, lv_color_hex(0xffffff), 0);
        lv_obj_set_pos(lblSleep, labelX, yPos);
    } else {
        lv_obj_set_pos(settingsImgSleep, labelX, yPos);
    }

    sliderScreenTimeout = lv_slider_create(screenSettings);
    lv_obj_set_size(sliderScreenTimeout, sliderW, 10);
    lv_obj_set_pos(sliderScreenTimeout, sliderX, yPos + 5);
    lv_slider_set_range(sliderScreenTimeout, 0, 5);
    lv_slider_set_value(sliderScreenTimeout, State.getScreenTimeout(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(sliderScreenTimeout, lv_color_hex(0x1a3a5c), 0);
    lv_obj_set_style_bg_color(sliderScreenTimeout, lv_color_hex(0x4aa3df), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sliderScreenTimeout, lv_color_hex(0xffffff), LV_PART_KNOB);
    lv_obj_add_event_cb(sliderScreenTimeout, [](lv_event_t* e) {
        uint8_t val = (uint8_t)lv_slider_get_value(sliderScreenTimeout);
        State.saveScreenTimeout(val);
        Power.setScreenTimeout(val);
    }, LV_EVENT_VALUE_CHANGED, NULL);

    yPos += 40;

    // Style label - Arabic "نمط القرآن" on RIGHT
    settingsImgStyle = lv_img_create(screenSettings);
    if (!loadHomeImage("lbl_style", settingsImgStyle, &settingsStyleBuf, &settingsStyleDsc)) {
        lv_obj_del(settingsImgStyle);
        settingsImgStyle = nullptr;
        lv_obj_t* lblStyle = lv_label_create(screenSettings);
        lv_label_set_text(lblStyle, "Style:");
        lv_obj_set_style_text_color(lblStyle, lv_color_hex(0xffffff), 0);
        lv_obj_align(lblStyle, LV_ALIGN_TOP_RIGHT, -10, yPos);
    } else {
        lv_obj_align(settingsImgStyle, LV_ALIGN_TOP_RIGHT, -10, yPos);
    }

    yPos += 25;

    // Style buttons - Arabic names
    const char* styleImgNames[] = {"style_dark", "style_tajweed", "style_wasat"};
    const char* styleFallback[] = {"Dark", "Tajweed", "Wasat"};
    uint8_t currentStyleVal = State.getQuranStyle();
    int btnW = 95;
    int btnSpacing = 100;

    for (int i = 0; i < 3; i++) {
        styleButtons[i] = lv_btn_create(screenSettings);
        lv_obj_set_size(styleButtons[i], btnW, 32);
        // RTL: buttons from right to left
        lv_obj_set_pos(styleButtons[i], 305 - (i + 1) * btnSpacing, yPos);
        lv_obj_set_user_data(styleButtons[i], (void*)(intptr_t)(i + 1));

        if ((i + 1) == currentStyleVal) {
            lv_obj_set_style_bg_color(styleButtons[i], lv_color_hex(0x00aa44), 0);
        } else {
            lv_obj_set_style_bg_color(styleButtons[i], lv_color_hex(0x333366), 0);
        }
        lv_obj_set_style_radius(styleButtons[i], 6, 0);

        // Try to load Arabic style image
        styleImgs[i] = lv_img_create(styleButtons[i]);
        if (!loadHomeImage(styleImgNames[i], styleImgs[i], &styleBufs[i], &styleDscs[i])) {
            lv_obj_del(styleImgs[i]);
            styleImgs[i] = nullptr;
            // Fallback to English
            lv_obj_t* lbl = lv_label_create(styleButtons[i]);
            lv_label_set_text(lbl, styleFallback[i]);
            lv_obj_set_style_text_color(lbl, lv_color_hex(0xffffff), 0);
            lv_obj_center(lbl);
        } else {
            lv_obj_center(styleImgs[i]);
        }

        lv_obj_add_event_cb(styleButtons[i], [](lv_event_t* e) {
            lv_obj_t* btn = lv_event_get_target(e);
            uint8_t style = (uint8_t)(intptr_t)lv_obj_get_user_data(btn);
            State.saveQuranStyle(style);

            for (int j = 0; j < 3; j++) {
                if (styleButtons[j]) {
                    if ((j + 1) == style) {
                        lv_obj_set_style_bg_color(styleButtons[j], lv_color_hex(0x00aa44), 0);
                    } else {
                        lv_obj_set_style_bg_color(styleButtons[j], lv_color_hex(0x333366), 0);
                    }
                }
            }
        }, LV_EVENT_CLICKED, NULL);
    }

    DEBUG_PRINTLN("UI: Settings screen created");
}

// ==================== Navigation ====================
void UI_ShowScreen(ScreenType screen) {
    currentScreen = screen;

    switch (screen) {
        case SCREEN_HOME:
            lv_scr_load_anim(screenHome, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, false);
            break;
        case SCREEN_INDEX:
            lv_scr_load_anim(screenIndex, LV_SCR_LOAD_ANIM_MOVE_LEFT, 150, 0, false);
            break;
        case SCREEN_READER:
            lv_scr_load_anim(screenReader, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, false);
            break;
        case SCREEN_SETTINGS:
            lv_scr_load_anim(screenSettings, LV_SCR_LOAD_ANIM_MOVE_LEFT, 150, 0, false);
            break;
        default:
            break;
    }
    Power.onUserActivity();
}

void UI_ShowHome() { UI_ShowScreen(SCREEN_HOME); }
void UI_ShowIndex() { UI_ShowScreen(SCREEN_INDEX); }
void UI_ShowReader() { UI_ShowScreen(SCREEN_READER); }
void UI_ShowSettings() { UI_ShowScreen(SCREEN_SETTINGS); }
ScreenType UI_GetCurrentScreen() { return currentScreen; }

// ==================== Reader Functions ====================
void UI_LoadSurah(uint8_t surahNum) {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) return;

    currentDisplaySurah = surahNum;

    // Use Arabic surah name
    char text[64];
    const char* arName = Surahs.getSurahNameArabic(surahNum);
    snprintf(text, sizeof(text), "%s  %d", arName, surahNum);  // Arabic RTL
    lv_label_set_text(lblSurahName, text);

    if (ScrollReader.loadSurah(surahNum)) {
        uint32_t savedPos = State.getScrollPosition(surahNum);
        if (savedPos > 0) {
            ScrollReader.scrollTo(savedPos);
        }
    }

    UI_ShowReader();
}

void UI_ContinueReading() {
    uint8_t lastSurah = State.getLastSurah();
    if (lastSurah < 1 || lastSurah > TOTAL_SURAHS) lastSurah = 1;
    UI_LoadSurah(lastSurah);
}

void UI_UpdateReaderDisplay() {}

void UI_UpdateScrollReader() {
    if (currentScreen == SCREEN_READER) {
        ScrollReader.update();
    }
}

// ==================== Callbacks ====================
static void btnContinue_cb(lv_event_t* e) { UI_ContinueReading(); }
static void btnIndex_cb(lv_event_t* e) { UI_ShowIndex(); }
static void btnSettings_cb(lv_event_t* e) { UI_ShowSettings(); }

static void btnBack_cb(lv_event_t* e) {
    if (currentScreen == SCREEN_READER) {
        State.saveLastSurah(ScrollReader.getCurrentSurah());
    }
    UI_ShowHome();
}

// ==================== External Button ====================
void UI_OnExternalButtonPress() {
    if (currentScreen == SCREEN_READER) {
        ScrollReader.toggleAutoScroll();
    } else if (currentScreen == SCREEN_HOME) {
        UI_ContinueReading();
    }
    Power.onUserActivity();
}

void UI_OnButtonHold(bool pressed) {
    if (currentScreen == SCREEN_READER) {
        if (pressed) ScrollReader.onButtonPressed();
        else ScrollReader.onButtonReleased();
    }
}

// ==================== Utility ====================
void UI_UpdateBatteryIndicator() {}
void UI_RefreshCurrentScreen() {}

// Legacy
void UI_StartAutoNext() {}
void UI_StopAutoNext() {}
void UI_ResetAutoNextTimer() {}
void UI_ApplyTheme() {}
void UI_ToggleTheme() {}
void UI_ShowNextContent() {}
void UI_ShowPrevContent() {}
void UI_StartAutoScroll() { ScrollReader.startAutoScroll(); }
void UI_StopAutoScroll() { ScrollReader.stopAutoScroll(); }
void UI_ToggleAutoScroll() { ScrollReader.toggleAutoScroll(); }
