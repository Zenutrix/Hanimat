// =================================================================
//  DISPLAY (LVGL 8 auf ILI9341, 320x240 Querformat) - siehe display.h
//
//  Design "A" (V1.6.2): dunkler Modus (warmes Schwarz, Honig als Akzent) und heller Modus
//  (Weiss, dunkler Honig). Vorlage pixelgenau: tools/render_redesign.py (A_Nacht / A_Nacht_hell).
//
//  Aufbau:
//   - Statusleiste (oben, y 0..30) und Fusszeile (unten, y 206..240) liegen EINMAL auf
//     lv_layer_top() und gelten fuer alle Screens ("Chrome"). Jede Anzeige-Funktion stellt sie ein.
//   - Screens: Hauptscreen (Start/Guthaben/Fach-Eingabe/Fach/Code), Meldung, System
//     (Einrichtung/Update/Info), Ausgabe, Kartenzahlung, Start, Reset-Menue.
//   - Farben laufen ueber Rollen (Hintergrund, Text, Honig ...). Die Rolle jedes Objekts steht in
//     seinen user_data; ein Themenwechsel faerbt alle Objekte neu ein, ohne sie neu anzulegen.
//   - Schriften: src/fonts (Montserrat mit Umlauten und Euro, erzeugt von tools/gen_fonts.py).
// =================================================================
#include "display.h"
#include <TFT_eSPI.h> // Pixeltransport fuer LVGL, per DMA (Pins/Takt: platformio.ini)
#include <WiFi.h>
#include <WiFiManager.h>
#include <lvgl.h>
#include "state.h"
#include "i18n.h"
#include "log.h"
#include "util.h"
#include "audio.h"
#include "payment.h"  // billBlockedByCreditCap()
#include "network.h"  // networkOnline()
#include "service.h"  // Service-Menue: Fach-Zustand, laeuft gerade?

static TFT_eSPI tft;

// ─── HAL: FLUSH-CALLBACK & PUFFER ─────────────────────────────────
// Zwei Puffer im internen, DMA-faehigen RAM: Waehrend der eine per DMA zum Display laeuft,
// zeichnet LVGL schon in den anderen. Frueher blockierte jeder Bildaufbau die CPU, bis alle
// Pixel per SPI uebertragen waren. Vom Heap statt statisch (statischer RAM ist knapp).
static const size_t       LV_BUF_PIXELS = 320 * 20;   // je ~12,5 KB
static lv_color_t        *lv_buf1 = nullptr;
static lv_color_t        *lv_buf2 = nullptr;
static lv_disp_draw_buf_t lv_draw_buf;
static lv_disp_drv_t      lv_disp_drv_s;
static bool               dmaActive = false;

static void lv_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    uint32_t w = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t h = (uint32_t)(area->y2 - area->y1 + 1);
    if (dmaActive) {
        // pushImageDMA wartet selbst, bis die vorige Uebertragung fertig ist. Danach darf LVGL sofort
        // weiterzeichnen: es nutzt dafuer den anderen Puffer. LV_COLOR_16_SWAP=1 -> Bytes sind schon
        // in Display-Reihenfolge (setSwapBytes(false)).
        tft.pushImageDMA(area->x1, area->y1, w, h, (uint16_t *)color_p);
    } else {
        // Rueckfallebene ohne DMA (Puffer konnte nicht DMA-faehig angelegt werden)
        tft.startWrite();
        tft.setAddrWindow(area->x1, area->y1, w, h);
        tft.pushPixels((uint16_t *)color_p, w * h);
        tft.endWrite();
    }
    lv_disp_flush_ready(drv);
}

// ─── SCHRIFTEN (src/fonts, tools/gen_fonts.py) ─────────────────────
#define F12 (&hanimat_font_12)  // Beschriftungen, Statusleiste, Tasten-Hinweise
#define F14 (&hanimat_font_14)  // Fliesstext
#define F16 (&hanimat_font_16)  // Hinweise, Zeilen der System-Screens
#define F22 (&hanimat_font_22)  // Titel (System, Code)
#define F28 (&hanimat_font_28)  // grosse Titel (Meldungen), Start-Logo
#define N40 (&hanimat_num_40)   // Preis (nur Ziffern, Komma, Euro ...)
#define N48 (&hanimat_num_48)   // Guthaben, Fachnummer, Eingabe

// ─── FARBEN (Rollen) ────────────────────────────────────────────────
enum Role : uint8_t { R_NONE, R_BG, R_SURFACE, R_LINE, R_TEXT, R_MUTED, R_ACCENT, R_ON_ACCENT, R_SUCCESS, R_WARN };
//                                    -   BG        SURFACE   LINE      TEXT      MUTED     ACCENT    ON_ACC    OK        WARN
static const uint32_t PAL_DARK[]  = { 0, 0x0E0D0B, 0x1C1A16, 0x34312B, 0xF2EFE8, 0x928C80, 0xF5AA00, 0x141006, 0x4CC38A, 0xE84D4D };
static const uint32_t PAL_LIGHT[] = { 0, 0xFFFFFF, 0xF3F1EC, 0xDEDAD2, 0x141310, 0x6B665C, 0xA86C00, 0xFFFFFF, 0x16804E, 0xC82424 };

/** @brief Farbe einer Rolle im aktuellen Modus (displayWhiteMode = heller Modus). */
static lv_color_t _col(uint8_t role) {
    return lv_color_hex((displayWhiteMode ? PAL_LIGHT : PAL_DARK)[role]);
}

// Welche Stil-Eigenschaft eine Rolle bekommt (Bitposition in user_data, je 4 Bit)
enum Slot : uint8_t { SL_TEXT = 0, SL_BG = 4, SL_BORDER = 8, SL_IND = 12, SL_LINE = 16 };
static const uint8_t SLOTS[] = { SL_TEXT, SL_BG, SL_BORDER, SL_IND, SL_LINE };

static void _applySlot(lv_obj_t *o, uint8_t slot, uint8_t role) {
    if (role == R_NONE) return;
    lv_color_t c = _col(role);
    switch (slot) {
        case SL_TEXT:   lv_obj_set_style_text_color(o, c, 0); break;
        case SL_BG:     lv_obj_set_style_bg_color(o, c, 0); break;
        case SL_BORDER: lv_obj_set_style_border_color(o, c, 0); break;
        case SL_IND:    lv_obj_set_style_bg_color(o, c, LV_PART_INDICATOR); break;
        case SL_LINE:   lv_obj_set_style_line_color(o, c, 0); break;
    }
}

/** @brief Rolle setzen und merken; unveraendert = nichts tun (kein unnoetiges Neuzeichnen). */
static void _role(lv_obj_t *o, uint8_t slot, uint8_t role) {
    uint32_t u   = (uint32_t)(uintptr_t)lv_obj_get_user_data(o);
    uint8_t  old = (u >> slot) & 0x0F;
    if (old == role) return;
    u = (u & ~(0x0Fu << slot)) | ((uint32_t)role << slot);
    lv_obj_set_user_data(o, (void *)(uintptr_t)u);
    _applySlot(o, slot, role);
}

/** @brief Alle gemerkten Rollen eines Objekts und seiner Kinder neu anwenden (Themenwechsel). */
static void _recolor(lv_obj_t *o) {
    uint32_t u = (uint32_t)(uintptr_t)lv_obj_get_user_data(o);
    for (uint8_t s : SLOTS) _applySlot(o, s, (u >> s) & 0x0F);
    uint32_t n = lv_obj_get_child_cnt(o);
    for (uint32_t i = 0; i < n; i++) _recolor(lv_obj_get_child(o, i));
}

// ─── BAUSTEINE ──────────────────────────────────────────────────────
enum Align : uint8_t { A_L, A_C, A_R };

/** @brief Objekt ohne Theme-Reste: kein Rand, kein Padding, nicht scroll-/klickbar. */
static void _bare(lv_obj_t *o) {
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_set_style_radius(o, 0, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
}

static lv_obj_t *_mkScr() {
    lv_obj_t *s = lv_obj_create(NULL);
    _bare(s);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    _role(s, SL_BG, R_BG);
    return s;
}

/** @brief Unsichtbarer Container in voller Bildschirmgroesse (Koordinaten = Bildschirm). */
static lv_obj_t *_panel(lv_obj_t *parent) {
    lv_obj_t *p = lv_obj_create(parent);
    _bare(p);
    lv_obj_set_pos(p, 0, 0);
    lv_obj_set_size(p, 320, 240);
    lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    return p;
}

/** @brief Rechteck; bg = R_NONE -> durchsichtig (nur Rahmen). */
static lv_obj_t *_box(lv_obj_t *p, int x, int y, int w, int h, uint8_t bg, int radius = 0,
                      uint8_t border = R_NONE, int bw = 0) {
    lv_obj_t *o = lv_obj_create(p);
    _bare(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_radius(o, radius, 0);
    if (bg != R_NONE) {
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
        _role(o, SL_BG, bg);
    }
    if (border != R_NONE) {
        lv_obj_set_style_border_width(o, bw, 0);
        _role(o, SL_BORDER, border);
    }
    return o;
}

/** @brief Oberkante eines Labels, dessen Grundlinie bei 'base' liegen soll. */
static int _top(const lv_font_t *f, int base) {
    return base - (f->line_height - f->base_line);
}

/**
 * @brief Label an Grundlinie 'base'. x: linker Rand (A_L), Mitte (A_C) oder rechter Rand (A_R),
 *        bezogen auf den Parent (320 px breit). Ausrichtung bleibt bei Textaenderungen erhalten.
 */
static lv_obj_t *_txt(lv_obj_t *p, const lv_font_t *f, uint8_t role, int x, int base, Align a = A_L) {
    lv_obj_t *l = lv_label_create(p);
    lv_label_set_text(l, "");
    lv_obj_set_style_text_font(l, f, 0);
    _role(l, SL_TEXT, role);
    int y = _top(f, base);
    if (a == A_L)      lv_obj_set_pos(l, x, y);
    else if (a == A_C) lv_obj_align(l, LV_ALIGN_TOP_MID, x - 160, y);
    else               lv_obj_align(l, LV_ALIGN_TOP_RIGHT, x - 320, y);
    return l;
}

/** @brief Zentriertes Label mit fester Breite, eine Zeile, zu lang -> "..." am Ende. */
static lv_obj_t *_txtW(lv_obj_t *p, const lv_font_t *f, uint8_t role, int cx, int base, int w) {
    lv_obj_t *l = _txt(p, f, role, cx, base, A_C);
    lv_obj_set_size(l, w, f->line_height);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return l;
}

/** @brief Text nur setzen, wenn er sich aendert (vermeidet Neuzeichnen/Flackern). */
static void _set(lv_obj_t *l, const char *t) {
    if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

static void _show(lv_obj_t *o, bool on) {
    if (on) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
    else    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void _font(lv_obj_t *l, const lv_font_t *f) {
    if (lv_obj_get_style_text_font(l, 0) != f) lv_obj_set_style_text_font(l, f, 0);
}

static lv_coord_t _width(const char *t, const lv_font_t *f) {
    return lv_txt_get_width(t, strlen(t), f, 0, LV_TEXT_FLAG_NONE);
}

/** @brief Fortschrittsbalken (Werte 0..1000), Hintergrund in Linienfarbe. */
static lv_obj_t *_bar(lv_obj_t *p, int x, int y, int w, int h, uint8_t ind) {
    lv_obj_t *b = lv_bar_create(p);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_bar_set_range(b, 0, 1000);
    lv_bar_set_value(b, 0, LV_ANIM_OFF);
    lv_obj_set_style_border_width(b, 0, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(b, h / 2, LV_PART_MAIN);
    lv_obj_set_style_radius(b, h / 2, LV_PART_INDICATOR);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE);
    _role(b, SL_BG, R_LINE);
    _role(b, SL_IND, ind);
    return b;
}

static void _barSet(lv_obj_t *b, int permille) {
    permille = permille < 0 ? 0 : (permille > 1000 ? 1000 : permille);
    if (lv_bar_get_value(b) != permille) lv_bar_set_value(b, permille, LV_ANIM_OFF);
}

/** @brief Gruener Kreis mit Haken (Ausgabe, Update fertig). */
static const lv_point_t CHECK_PTS[] = { {148, 71}, {157, 80}, {173, 60} };
static void _check(lv_obj_t *p) {
    _box(p, 136, 46, 48, 48, R_NONE, LV_RADIUS_CIRCLE, R_SUCCESS, 3);
    lv_obj_t *ln = lv_line_create(p);
    lv_line_set_points(ln, CHECK_PTS, 3);
    lv_obj_set_pos(ln, 0, 0);
    lv_obj_set_style_line_width(ln, 4, 0);
    lv_obj_set_style_line_rounded(ln, true, 0);
    _role(ln, SL_LINE, R_SUCCESS);
}

static lv_obj_t *_load(lv_obj_t *s) {
    if (lv_scr_act() != s) lv_scr_load(s);
    return s;
}

/** @brief "1–16" fuer die Tasten-Hinweise. */
static const char *_slotRange() {
    static char buf[12];
    snprintf(buf, sizeof(buf), "1\xE2\x80\x93%d", activeSlots);
    return buf;
}

// ─── CHROME: STATUSLEISTE + FUSSZEILE (auf lv_layer_top) ─────────────
enum StatusMode : uint8_t { SB_HIDDEN, SB_FULL, SB_WIFI_ONLY };
static lv_obj_t *sb_cont, *sb_card_lbl, *sb_card_dot, *sb_wifi_lbl, *sb_wifi_dot;
static StatusMode sbMode  = SB_HIDDEN;
static int8_t     sbState = -1; // zuletzt gezeichneter Zustand (Bits), -1 = neu zeichnen

static lv_obj_t *bb_cont, *bb_line, *bb_footer;
static lv_obj_t *bb_cap[2], *bb_cap_lbl[2], *bb_lbl[2];

static void _initChrome() {
    lv_obj_t *top = lv_layer_top();

    sb_cont = _box(top, 0, 0, 320, 31, R_BG);
    lv_obj_t *t = _txt(sb_cont, F12, R_ACCENT, 12, 22);
    lv_label_set_text(t, "HANIMAT");
    _box(sb_cont, 0, 30, 320, 1, R_LINE);
    sb_card_lbl = _txt(sb_cont, F12, R_MUTED, 0, 21);
    sb_wifi_lbl = _txt(sb_cont, F12, R_MUTED, 0, 21);
    sb_card_dot = _box(sb_cont, 0, 13, 6, 6, R_SUCCESS, LV_RADIUS_CIRCLE);
    sb_wifi_dot = _box(sb_cont, 0, 13, 6, 6, R_SUCCESS, LV_RADIUS_CIRCLE);
    lv_obj_add_flag(sb_cont, LV_OBJ_FLAG_HIDDEN);

    bb_cont = _box(top, 0, 206, 320, 34, R_SURFACE);
    bb_line = _box(bb_cont, 0, 0, 320, 1, R_LINE);
    bb_footer = _txtW(bb_cont, F12, R_MUTED, 160, 23, 300);
    for (int i = 0; i < 2; i++) {
        bb_cap[i] = _box(bb_cont, 0, 7, 20, 20, R_NONE, 4, R_MUTED, 1);
        bb_cap_lbl[i] = lv_label_create(bb_cap[i]);
        lv_label_set_text(bb_cap_lbl[i], "");
        lv_obj_set_style_text_font(bb_cap_lbl[i], F12, 0);
        _role(bb_cap_lbl[i], SL_TEXT, R_TEXT);
        lv_obj_align(bb_cap_lbl[i], LV_ALIGN_CENTER, 0, 0);
        bb_lbl[i] = _txt(bb_cont, F12, R_MUTED, 0, 23);
    }
    lv_obj_add_flag(bb_cont, LV_OBJ_FLAG_HIDDEN);
}

/** @brief Punkte der Statusleiste nach echtem Zustand (nur bei Aenderung neu zeichnen). */
static void _statusRefresh() {
    if (sbMode == SB_HIDDEN) return;
    bool offline  = (digitalRead(OFFLINE_MODE_PIN) == LOW);
    bool wifiOk   = !offline && WiFi.status() == WL_CONNECTED;
    bool cardShow = (sbMode == SB_FULL) && sumupEnabled;
    bool cardOk   = cardShow && networkOnline();
    int8_t st = (wifiOk ? 1 : 0) | (cardShow ? 2 : 0) | (cardOk ? 4 : 0);
    if (st == sbState) return;
    sbState = st;

    // Von rechts nach links: [Punkt] Karte, [Punkt] WLAN
    int x = 308;
    _show(sb_card_lbl, cardShow);
    _show(sb_card_dot, cardShow);
    if (cardShow) {
        int wd = _width(lv_label_get_text(sb_card_lbl), F12);
        lv_obj_set_x(sb_card_lbl, x - wd);
        lv_obj_set_x(sb_card_dot, x - wd - 10);
        _role(sb_card_dot, SL_BG, cardOk ? R_SUCCESS : R_WARN);
        x -= wd + 20;
    }
    int wd = _width(lv_label_get_text(sb_wifi_lbl), F12);
    lv_obj_set_x(sb_wifi_lbl, x - wd);
    lv_obj_set_x(sb_wifi_dot, x - wd - 10);
    _role(sb_wifi_dot, SL_BG, wifiOk ? R_SUCCESS : R_WARN);
}

static void _status(StatusMode m) {
    if (m != sbMode) {
        sbMode  = m;
        sbState = -1;
        _show(sb_cont, m != SB_HIDDEN);
    }
    _statusRefresh();
}

static void _bottomNone() {
    _show(bb_cont, false);
}

/** @brief Fusszeile mit einem zentrierten Text (Linie oben, Hintergrund wie der Screen). */
static void _bottomFooter(const char *text, uint8_t role = R_MUTED) {
    if (!text || !*text) { _bottomNone(); return; }
    _show(bb_cont, true);
    _role(bb_cont, SL_BG, R_BG);
    _show(bb_footer, true);
    _set(bb_footer, text);
    _role(bb_footer, SL_TEXT, role);
    for (int i = 0; i < 2; i++) { _show(bb_cap[i], false); _show(bb_lbl[i], false); }
}

/** @brief Tasten-Hinweise: umrandete Taste + Beschriftung, 1 oder 2 Stueck, zentriert. */
static void _bottomHints(const char *k1, const char *l1, const char *k2 = nullptr, const char *l2 = nullptr) {
    _show(bb_cont, true);
    _role(bb_cont, SL_BG, R_SURFACE);
    _show(bb_footer, false);
    const char *keys[2] = { k1, k2 };
    const char *lbls[2] = { l1, l2 };
    int kw[2] = {0, 0}, pw[2] = {0, 0}, total = 0, n = 0;
    for (int i = 0; i < 2; i++) {
        if (!keys[i]) continue;
        kw[i] = _width(keys[i], F12) + 12;
        if (kw[i] < 20) kw[i] = 20;
        pw[i] = kw[i] + 6 + _width(lbls[i], F12);
        total += pw[i];
        n++;
    }
    total += (n - 1) * 20;
    int x = (320 - total) / 2;
    for (int i = 0; i < 2; i++) {
        bool on = keys[i] != nullptr;
        _show(bb_cap[i], on);
        _show(bb_lbl[i], on);
        if (!on) continue;
        _set(bb_cap_lbl[i], keys[i]);
        _set(bb_lbl[i], lbls[i]);
        lv_obj_set_x(bb_cap[i], x);
        lv_obj_set_width(bb_cap[i], kw[i]);
        lv_obj_set_x(bb_lbl[i], x + kw[i] + 6);
        x += pw[i] + 20;
    }
}

static void _bottomHint(MsgHint h) {
    switch (h) {
        case MsgHint::OTHER_SLOT:  _bottomHints(_slotRange(), tr(S_OTHER_SLOT)); break;
        case MsgHint::CHOOSE_SLOT: _bottomHints(_slotRange(), tr(S_CHOOSE_SLOT)); break;
        case MsgHint::BACK:        _bottomHints("*", tr(S_KEY_BACK)); break;
        case MsgHint::OPERATOR:    _bottomFooter(tr(S_ERR_OPERATOR)); break;
        default:                   _bottomNone(); break;
    }
}

// ─── SCREEN-ZEIGER ──────────────────────────────────────────────────
static lv_obj_t *scr_main;      // Start / Guthaben / Fach-Eingabe / Fach / Code
static lv_obj_t *scr_msg;       // Meldungen (Fehler, Fach leer/gesperrt, WLAN-Fehler, Reset-Frage)
static lv_obj_t *scr_sys;       // Einrichtung, Offline, Info, Update, Reset laeuft
static lv_obj_t *scr_dispense;  // Ausgabe
static lv_obj_t *scr_card;      // Kartenzahlung
static lv_obj_t *scr_startup;   // Start
static lv_obj_t *scr_reset;     // Reset-Menue
static lv_obj_t *scr_svc = nullptr; // Service-Menue: nur waehrend des Service angelegt (LVGL-Speicher)

// Hauptscreen: Panels
static lv_obj_t *p_idle, *p_keypad, *p_slot, *p_pin;
// Start/Guthaben
static lv_obj_t *pi_cap, *pi_val, *pi_main, *pi_sub, *pi_slogan;
// Fach-Eingabe
static lv_obj_t *pk_top, *pk_fach, *pk_input, *pk_hint;
// Fach
static lv_obj_t *ps_fach, *ps_num, *ps_rcap, *ps_price, *ps_paid;
static lv_obj_t *ps_row_l, *ps_row_r, *ps_dot, *ps_status, *ps_bar, *ps_caption;
static lv_obj_t *ps_res1, *ps_res2;
// Code-Eingabe
static const int PIN_BOXES = 6;
static lv_obj_t *pp_kicker, *pp_title, *pp_box[PIN_BOXES], *pp_dot[PIN_BOXES], *pp_caption;
// Meldung
static lv_obj_t *m_bar, *m_kicker, *m_title, *m_body, *m_accent, *m_small;
// System
static lv_obj_t *y_norm, *y_okp;                 // Unter-Panels: normal / mit Haken
static lv_obj_t *y_kicker, *y_title, *y_line[3], *y_bar, *y_pct;
static lv_obj_t *y_ok_title, *y_ok_body;
// Ausgabe
static lv_obj_t *d_title, *d_msg, *d_bar, *d_caption;
// Kartenzahlung
static lv_obj_t *c_kicker, *c_amount, *c_msg, *c_bar;
// Start
static lv_obj_t *su_sub;
// Reset-Menue
static lv_obj_t *r_title, *r_lbl[2], *r_sub[2];

// ─── SCREEN-INITIALISIERUNG ──────────────────────────────────────────

static void _initMainScr() {
    scr_main = _mkScr();

    // Start / Guthaben
    p_idle   = _panel(scr_main);
    pi_cap   = _txt(p_idle, F12, R_MUTED, 160, 55, A_C);
    pi_val   = _txt(p_idle, N48, R_TEXT, 160, 108, A_C);
    pi_main  = _txt(p_idle, F16, R_TEXT, 160, 148, A_C);
    pi_sub   = _txtW(p_idle, F14, R_MUTED, 160, 170, 300);
    pi_slogan = _txtW(p_idle, F14, R_TEXT, 160, 195, 300);

    // Fach-Eingabe
    p_keypad = _panel(scr_main);
    pk_top   = _txt(p_keypad, F12, R_MUTED, 160, 55, A_C);
    _box(p_keypad, 70, 64, 180, 90, R_SURFACE, 10, R_ACCENT, 2);
    pk_fach  = _txt(p_keypad, F12, R_MUTED, 160, 87, A_C);
    pk_input = _txt(p_keypad, N48, R_ACCENT, 160, 136, A_C);
    pk_hint  = _txtW(p_keypad, F14, R_MUTED, 160, 182, 300);

    // Fach (Kopf: Fach links, Preis rechts)
    p_slot   = _panel(scr_main);
    ps_fach  = _txt(p_slot, F12, R_MUTED, 20, 55);
    ps_num   = _txt(p_slot, N48, R_TEXT, 18, 110);
    ps_rcap  = _txt(p_slot, F12, R_MUTED, 300, 55, A_R);
    ps_price = _txt(p_slot, N40, R_ACCENT, 302, 106, A_R);
    ps_paid  = _txt(p_slot, F28, R_SUCCESS, 302, 106, A_R);
    _box(p_slot, 20, 130, 280, 1, R_LINE);
    ps_row_l   = _txt(p_slot, F14, R_MUTED, 20, 158);
    ps_row_r   = _txt(p_slot, F14, R_TEXT, 300, 158, A_R);
    ps_dot     = _box(p_slot, 20, 175, 10, 10, R_SUCCESS, LV_RADIUS_CIRCLE);
    ps_status  = _txt(p_slot, F14, R_SUCCESS, 38, 185);
    ps_bar     = _bar(p_slot, 20, 172, 280, 10, R_ACCENT);
    ps_caption = _txt(p_slot, F12, R_MUTED, 20, 200);
    ps_res1    = _txt(p_slot, F14, R_TEXT, 20, 160);
    ps_res2    = _txt(p_slot, F14, R_MUTED, 20, 184);

    // Code-Eingabe
    p_pin      = _panel(scr_main);
    pp_kicker  = _txt(p_pin, F12, R_MUTED, 160, 55, A_C);
    pp_title   = _txt(p_pin, F22, R_TEXT, 160, 84, A_C);
    for (int i = 0; i < PIN_BOXES; i++) {
        pp_box[i] = _box(p_pin, 0, 106, 46, 56, R_SURFACE, 8, R_LINE, 2);
        pp_dot[i] = _box(pp_box[i], 0, 0, 12, 12, R_TEXT, LV_RADIUS_CIRCLE);
        lv_obj_align(pp_dot[i], LV_ALIGN_CENTER, 0, 0);
    }
    pp_caption = _txt(p_pin, F12, R_MUTED, 160, 188, A_C);
}

static void _initMsgScr() {
    scr_msg  = _mkScr();
    m_bar    = _box(scr_msg, 20, 51, 4, 100, R_WARN, 2);
    m_kicker = _txt(scr_msg, F12, R_MUTED, 38, 66);
    m_title  = _txt(scr_msg, F28, R_TEXT, 36, 99);
    m_body   = lv_label_create(scr_msg);
    lv_label_set_text(m_body, "");
    lv_obj_set_style_text_font(m_body, F14, 0);
    lv_obj_set_style_text_line_space(m_body, 6, 0);   // 16 px Zeile + 6 = 22 px Abstand
    lv_label_set_long_mode(m_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(m_body, 268);
    _role(m_body, SL_TEXT, R_MUTED);
    m_accent = _txt(scr_msg, F14, R_ACCENT, 38, 0);
    lv_obj_set_size(m_accent, 268, F14->line_height);
    lv_label_set_long_mode(m_accent, LV_LABEL_LONG_DOT);
    m_small = _txt(scr_msg, F12, R_MUTED, 38, 0);   // kleine Zusatzzeile unter dem Balken (Service-Menue)
    lv_obj_set_size(m_small, 268, F12->line_height);
    lv_label_set_long_mode(m_small, LV_LABEL_LONG_DOT);
    _show(m_small, false);
}

static void _initSysScr() {
    scr_sys  = _mkScr();
    y_norm   = _panel(scr_sys);
    y_kicker = _txtW(y_norm, F12, R_MUTED, 160, 60, 300);
    y_title  = _txtW(y_norm, F22, R_TEXT, 160, 91, 300);
    for (int i = 0; i < 3; i++) y_line[i] = _txtW(y_norm, F16, R_TEXT, 160, 119, 300);
    y_bar    = _bar(y_norm, 40, 168, 240, 8, R_ACCENT);
    y_pct    = _txt(y_norm, F12, R_MUTED, 160, 195, A_C);

    y_okp      = _panel(scr_sys);
    _check(y_okp);
    y_ok_title = _txtW(y_okp, F22, R_TEXT, 160, 132, 300);
    y_ok_body  = lv_label_create(y_okp);
    lv_label_set_text(y_ok_body, "");
    lv_obj_set_style_text_font(y_ok_body, F14, 0);
    lv_obj_set_style_text_line_space(y_ok_body, 6, 0);
    lv_obj_set_style_text_align(y_ok_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(y_ok_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(y_ok_body, 300);
    lv_obj_align(y_ok_body, LV_ALIGN_TOP_MID, 0, _top(F14, 156));
    _role(y_ok_body, SL_TEXT, R_MUTED);
}

static void _initDispenseScr() {
    scr_dispense = _mkScr();
    lv_obj_t *p = _panel(scr_dispense);
    _show(p, true);
    _check(p);
    d_title   = _txt(p, F22, R_TEXT, 160, 132, A_C);
    d_msg     = _txtW(p, F14, R_MUTED, 160, 158, 300);
    d_bar     = _bar(p, 40, 180, 240, 8, R_SUCCESS);
    d_caption = _txt(p, F12, R_MUTED, 160, 206, A_C);
}

static void _initCardScr() {
    scr_card = _mkScr();
    c_kicker = _txt(scr_card, F12, R_MUTED, 160, 55, A_C);
    c_amount = _txt(scr_card, N48, R_TEXT, 160, 108, A_C);
    c_msg    = lv_label_create(scr_card);
    lv_label_set_text(c_msg, "");
    lv_obj_set_style_text_font(c_msg, F16, 0);
    lv_obj_set_style_text_line_space(c_msg, 4, 0);    // 18 px Zeile + 4 = 22 px Abstand
    lv_obj_set_style_text_align(c_msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(c_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(c_msg, 230);
    lv_obj_align(c_msg, LV_ALIGN_TOP_MID, 0, _top(F16, 146));
    _role(c_msg, SL_TEXT, R_TEXT);
    c_bar = _bar(scr_card, 40, 184, 240, 6, R_ACCENT);
}

static void _initStartupScr() {
    scr_startup = _mkScr();
    lv_obj_t *t = _txt(scr_startup, F28, R_ACCENT, 160, 116, A_C);
    lv_label_set_text(t, "HANIMAT");
    su_sub = _txt(scr_startup, F16, R_TEXT, 160, 144, A_C);
    lv_obj_t *b = _bar(scr_startup, 110, 160, 100, 4, R_ACCENT);
    lv_bar_set_value(b, 350, LV_ANIM_OFF);
    lv_obj_t *v = _txt(scr_startup, F12, R_MUTED, 160, 226, A_C);
    lv_label_set_text(v, FIRMWARE_VERSION);
}

static void _initResetScr() {
    scr_reset = _mkScr();
    r_title = _txt(scr_reset, F22, R_TEXT, 160, 70, A_C);
    for (int i = 0; i < 2; i++) {
        int y = 86 + i * 56;
        _box(scr_reset, 20, y, 280, 48, R_SURFACE, 8);
        lv_obj_t *cap = _box(scr_reset, 32, y + 12, 24, 24, R_NONE, 5, R_MUTED, 1);
        lv_obj_t *k = lv_label_create(cap);
        lv_label_set_text(k, i == 0 ? "1" : "2");
        lv_obj_set_style_text_font(k, F14, 0);
        _role(k, SL_TEXT, R_TEXT);
        lv_obj_align(k, LV_ALIGN_CENTER, 0, 0);
        r_lbl[i] = _txt(scr_reset, F14, R_TEXT, 70, y + 23);
        r_sub[i] = _txt(scr_reset, F12, i ? R_WARN : R_MUTED, 70, y + 40);
    }
}

// ─── LAYOUT-HILFEN FUER MELDUNG UND SYSTEM ───────────────────────────

/** @brief Groesste Schrift aus der Liste, in die der Text in 'maxw' passt (sonst die letzte). */
static const lv_font_t *_fit(const char *t, int maxw, const lv_font_t *a, const lv_font_t *b, const lv_font_t *c = nullptr) {
    if (_width(t, a) <= maxw) return a;
    if (!c || _width(t, b) <= maxw) return b;
    return c;
}

/**
 * @brief Meldungs-Screen: farbiger Balken links, Kicker, Titel, Text (umbrechend), optional eine
 *        Zeile in Honig. Layout wie message() in tools/render_redesign.py.
 */
static void _showMsg(const char *kicker, const char *title, const String &body, const char *accentLine,
                     uint8_t barRole, StatusMode sb, const char *smallLine = nullptr) {
    const int y0 = 51; // Statusleiste (31) + 20
    const lv_font_t *tf = _fit(title, 268, F28, F22, F16);
    int ts = (tf == F28) ? 28 : (tf == F22 ? 22 : 16);

    _set(m_kicker, kicker);
    lv_obj_set_y(m_kicker, _top(F12, y0 + 2 + 13));
    _font(m_title, tf);
    _set(m_title, title);
    lv_obj_set_y(m_title, _top(tf, y0 + 20 + ts));

    int y = y0 + 30 + ts;   // Oberkante der ersten Textzeile (Mockup-Koordinate)
    int lines = 0;
    _set(m_body, body.c_str());
    _show(m_body, body.length() > 0);
    if (body.length() > 0) {
        lv_point_t sz;
        lv_txt_get_size(&sz, body.c_str(), F14, 0, 6, 268, LV_TEXT_FLAG_NONE);
        lines = (sz.y + 6) / 22;
        if (lines < 1) lines = 1;
        lv_obj_set_pos(m_body, 38, _top(F14, y + 14));
    }
    bool acc = accentLine && *accentLine;
    _show(m_accent, acc);
    if (acc) {
        _set(m_accent, accentLine);
        lv_obj_set_y(m_accent, _top(F14, y + 22 * lines + 14));
        lines++;
    }
    lv_obj_set_height(m_bar, 34 + ts + 22 * lines);
    _role(m_bar, SL_BG, barRole);
    bool small = smallLine && *smallLine;
    _show(m_small, small);
    if (small) {
        _set(m_small, smallLine);
        lv_obj_set_y(m_small, _top(F12, y0 + 34 + ts + 22 * lines + 20));
    }

    _status(sb);
    _load(scr_msg);
}

/** @brief System-Screen (zentriert): Kicker, Titel, bis zu 3 Zeilen; big = 16 px Text, sonst 12 px grau. */
static void _sysLine(int i, int &y, const char *t, bool big) {
    if (!t || !*t) { _show(y_line[i], false); return; }
    // Grosse Zeile zu breit (z.B. langer Netzwerkname) -> kleinere Schrift statt abgeschnitten
    const lv_font_t *f = big ? _fit(t, 300, F16, F12) : F12;
    int size = big ? 16 : 13;
    _show(y_line[i], true);
    _font(y_line[i], f);
    lv_obj_set_height(y_line[i], f->line_height);
    _role(y_line[i], SL_TEXT, big ? R_TEXT : R_MUTED);
    _set(y_line[i], t);
    lv_obj_set_y(y_line[i], _top(f, y + size));
    y += size + 10;
}

static void _showSys(const char *kicker, const char *title, uint8_t titleRole,
                     const char *l1, bool big1, const char *l2, bool big2, const char *l3, bool big3,
                     StatusMode sb) {
    _show(y_okp, false);
    _show(y_norm, true);
    _set(y_kicker, kicker);
    const lv_font_t *tf = _fit(title, 300, F22, F16);
    _font(y_title, tf);
    lv_obj_set_height(y_title, tf->line_height);
    lv_obj_set_y(y_title, _top(tf, 91));
    _set(y_title, title);
    _role(y_title, SL_TEXT, titleRole);
    int y = 103;
    _sysLine(0, y, l1, big1);
    _sysLine(1, y, l2, big2);
    _sysLine(2, y, l3, big3);
    _show(y_bar, false);
    _show(y_pct, false);
    _status(sb);
    _load(scr_sys);
}

static void _showSysOk(const char *title, const String &body) {
    _show(y_norm, false);
    _show(y_okp, true);
    _set(y_ok_title, title);
    _set(y_ok_body, body.c_str());
    _status(SB_FULL);
    _load(scr_sys);
}

// ─── TIMER: STATUSLEISTE + COUNTDOWN KARTENZAHLUNG ───────────────────
static void _statusTimerCb(lv_timer_t *) {
    _statusRefresh();
}

static void _cardTimerCb(lv_timer_t *) {
    if (lv_scr_act() != scr_card || !isSumUpTransactionActive || sumupTimeout == 0) return;
    unsigned long el = millis() - sumUpStartTime;
    if (el > sumupTimeout) el = sumupTimeout;
    // Restzeit als schrumpfender Balken
    _barSet(c_bar, 1000 - (int)((uint64_t)el * 1000ULL / sumupTimeout));
}

// ─── TEXTE, DIE SICH NUR MIT DER SPRACHE AENDERN ─────────────────────
static void _staticTexts() {
    _set(pi_cap,  tr(S_CREDIT));
    _set(pk_fach, tr(S_SLOT));
    _set(ps_fach, tr(S_SLOT));
    _set(pp_title, tr(S_ENTER_CODE));
    _set(d_title, tr(S_THANKS));
    _set(c_kicker, tr(S_CARD_PAYMENT));
    _set(su_sub,  tr(S_STARTING));
    _set(r_title, tr(S_RESET_WHAT));
    _set(r_lbl[0], tr(S_RESET_OPT_WIFI));
    _set(r_sub[0], tr(S_RESET_OPT_WIFI_SUB));
    _set(r_lbl[1], tr(S_RESET_OPT_FACTORY));
    _set(r_sub[1], tr(S_RESET_OPT_FACTORY_SUB));
    _set(sb_card_lbl, tr(S_SB_CARD));
    _set(sb_wifi_lbl, tr(S_SB_WIFI));
    sbState = -1; // Breiten der Beschriftungen geaendert -> Statusleiste neu anordnen
    _statusRefresh();
}

// ─── ÖFFENTLICH: INITIALISIERUNG ─────────────────────────────────────
static void initLVGL() {
    lv_init();
    lv_buf1 = (lv_color_t *)heap_caps_malloc(LV_BUF_PIXELS * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_buf2 = (lv_color_t *)heap_caps_malloc(LV_BUF_PIXELS * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (lv_buf2 == nullptr) {
        dmaActive = false; // nur ein Puffer -> ohne DMA, sonst wuerde LVGL in den laufenden Transfer zeichnen
    }
    lv_disp_draw_buf_init(&lv_draw_buf, lv_buf1, lv_buf2, LV_BUF_PIXELS);
    lv_disp_drv_init(&lv_disp_drv_s);
    lv_disp_drv_s.hor_res  = 320;
    lv_disp_drv_s.ver_res  = 240;
    lv_disp_drv_s.flush_cb = lv_flush_cb;
    lv_disp_drv_s.draw_buf = &lv_draw_buf;
    lv_disp_drv_register(&lv_disp_drv_s);

    _initChrome();
    _initMainScr();
    _initMsgScr();
    _initSysScr();
    _initDispenseScr();
    _initCardScr();
    _initStartupScr();
    _initResetScr();
    _staticTexts();

    lv_timer_create(_statusTimerCb, 1000, nullptr);
    lv_timer_create(_cardTimerCb, 250, nullptr);
}

void initDisplay() {
    tft.init();
    tft.setRotation(1);
    tft.setSwapBytes(false);
    dmaActive = tft.initDMA();
    if (dmaActive) tft.startWrite(); // SPI-Transaktion bleibt offen: einziges Geraet am Bus, spart Zeit je Bild
    initLVGL();
}

void displayTick() {
    lv_timer_handler();
}

// ─── ÖFFENTLICH: THEME ANWENDEN ──────────────────────────────────────
// Nach Aenderung von displayWhiteMode (true = heller Modus) aufrufen: faerbt alle Objekte neu ein.
void applyLVGLTheme() {
    lv_obj_t *screens[] = { scr_main, scr_msg, scr_sys, scr_dispense, scr_card, scr_startup, scr_reset,
                            lv_layer_top() };
    for (lv_obj_t *s : screens) _recolor(s);
    if (scr_svc) _recolor(scr_svc);
    lv_obj_invalidate(lv_scr_act());
    lv_obj_invalidate(lv_layer_top());
    lastDrawnMode = DrawnMode::NONE;
    displayNeedsUpdate = true;
}

// ─── ÖFFENTLICH: SPRACHE ANWENDEN ────────────────────────────────────
// Nach Aenderung von currentLang aufrufen: setzt die festen Beschriftungen neu.
// Alle uebrigen Texte holen die Anzeige-Funktionen bei jedem Zeichnen per tr().
void applyLanguage() {
    _staticTexts();
    lastDrawnMode = DrawnMode::NONE;
    displayNeedsUpdate = true;
}

// ─── ÖFFENTLICH: STARTUP-SCREEN ───────────────────────────────────────
void displayStartupScreen() {
    _status(SB_HIDDEN);
    _bottomNone();
    _load(scr_startup);
    lv_timer_handler();
}

// ─── ÖFFENTLICH: OFFLINE-MODUS-SCREEN ──────────────────────────────────
void displayOfflineModeScreen(const String &ip) {
    char ap[48], web[48];
    snprintf(ap, sizeof(ap), tr(S_WIFI_SSID_FMT), "HANIMAT-Offline");
    snprintf(web, sizeof(web), tr(S_WEBIF_FMT), ip.c_str());
    _showSys(tr(S_OFFLINE_MODE), tr(S_OFFLINE_TITLE), R_TEXT, ap, true, web, true, tr(S_OFFLINE_CASH), false,
             SB_WIFI_ONLY);
    _bottomFooter(tr(S_OFFLINE_SWITCH));
    lv_timer_handler();
}

// ─── ÖFFENTLICH: WLAN-VERBUNDEN-INFO-SCREEN ───────────────────────────
void displayWifiConnectedScreen(const String &ip, const String &version) {
    // Adresse ueber den Namen (mDNS) gross, die IP klein darunter als Rueckfallebene
    // (manche aeltere Android-Handys loesen ".local" nicht auf)
    char web[64], ipb[48], fw[48];
    snprintf(web, sizeof(web), tr(S_WEB_ADDR_FMT), deviceHostname.c_str());
    snprintf(ipb, sizeof(ipb), tr(S_IP_FMT), ip.c_str());
    snprintf(fw, sizeof(fw), tr(S_FIRMWARE_FMT), version.c_str());
    _showSys(tr(S_INFO), tr(S_WIFI_CONNECTED), R_SUCCESS, web, true, ipb, false, fw, false, SB_FULL);
    _bottomFooter("hanimat.at \xC2\xB7 Thomas Sch\xC3\xB6pf");
    lv_timer_handler();
}

// ─── ÖFFENTLICH: RESET-SCREEN ─────────────────────────────────────
// Modi: 0=Auswahl-Menue, 1=WLAN-Reset bestaetigen, 2=Werksreset bestaetigen,
//       3=WLAN-Reset laeuft, 4=Werksreset laeuft
void displayResetScreen(int mode) {
    switch (mode) {
        case 0:
            _status(SB_FULL);
            _load(scr_reset);
            _bottomHints("*", tr(S_KEY_CANCEL));
            break;
        case 1:
        case 2:
            _showMsg(tr(S_RESET_WHAT), tr(mode == 1 ? S_RESET_WIFI_Q : S_RESET_FACTORY_Q),
                     tr(mode == 1 ? S_RESET_KEPT : S_RESET_LOST), nullptr,
                     mode == 1 ? R_ACCENT : R_WARN, SB_FULL);
            _bottomHints("#", tr(S_KEY_CONFIRM), "*", tr(S_KEY_CANCEL));
            break;
        case 3:
            _showSys(tr(S_RESET_WHAT), tr(S_RESET_WIFI_RUN), R_TEXT, tr(S_RESET_HOTSPOT), true,
                     tr(S_RESET_AFTER_RESTART), true, nullptr, false, SB_FULL);
            _bottomFooter(tr(S_UPD_DONT_SWITCH_OFF), R_ACCENT);
            break;
        case 4:
            _showSys(tr(S_RESET_WHAT), tr(S_RESET_FACTORY_RUN), R_WARN, nullptr, false, nullptr, false,
                     nullptr, false, SB_FULL);
            _bottomFooter(tr(S_UPD_DONT_SWITCH_OFF), R_ACCENT);
            break;
    }
    lv_timer_handler();
}

// ─── ÖFFENTLICH: WIFIMANAGER-CALLBACK ─────────────────────────────────
void configModeCallback(WiFiManager *myWiFiManager) {
    logMessage("WLAN: Kein Netz gefunden, Setup-Portal gestartet.");
    lastDrawnMode = DrawnMode::NONE;
    char ssid[64], pw[48], ip[48];
    snprintf(ssid, sizeof(ssid), tr(S_WIFI_SSID_FMT), myWiFiManager->getConfigPortalSSID().c_str());
    snprintf(pw, sizeof(pw), tr(S_PW_FMT), SETUP_AP_PASSWORD);
    snprintf(ip, sizeof(ip), tr(S_SETUP_BROWSER_FMT), "192.168.4.1");
    _showSys(tr(S_SETUP_TITLE), tr(S_WIFI_NOT_CONFIGURED), R_TEXT, ssid, true, pw, true, tr(S_SETUP_HINT), false,
             SB_WIFI_ONLY);
    _bottomFooter(ip);
    lv_timer_handler();
    if (soundEnabled) ledcWriteTone(0, 1500);
    delay(200);
    ledcWriteTone(0, 0);
}

void displayWifiSetupStatus(const char *title, const char *l1, const char *l2, const char *l3, bool error) {
    lastDrawnMode = DrawnMode::NONE;
    if (error) {
        // Fehler: Meldungs-Layout (Kicker = Netzname, Titel, Grund + Hinweis)
        String body = l2;
        if (l3 && *l3) body += String("\n") + l3;
        _showMsg(l1, title, body, nullptr, R_WARN, SB_WIFI_ONLY);
        char foot[64], ssid[40];
        snprintf(ssid, sizeof(ssid), tr(S_WIFI_SSID_FMT), "HANIMAT-Setup");
        snprintf(foot, sizeof(foot), "%s \xC2\xB7 %s", ssid, SETUP_AP_PASSWORD);
        _bottomFooter(foot);
    } else {
        _showSys(l1, title, R_TEXT, l2, false, l3, false, nullptr, false, SB_WIFI_ONLY);
        _bottomNone();
    }
    lv_timer_handler();
}

// ─── ÖFFENTLICH: OTA-SCREEN ───────────────────────────────────────────
// Aufrufe aus web_update.cpp: (System-Update, Schritt, Version) oder (Titel, Zeile, Zeile).
void displayOTAMessageTFT(const String &line1, const String &line2, const String &line3) {
    lastDrawnMode = DrawnMode::NONE;
    String title, a, b;
    if (line1 == tr(S_SYSTEM_UPDATE)) { title = line2; a = line3; }
    else                              { title = line1; a = line2; b = line3; }
    // "Bitte nicht ausschalten" steht in der Fusszeile - nicht doppelt anzeigen
    String dont = tr(S_UPD_DONT_SWITCH_OFF);
    if (a == dont) { a = b; b = ""; }
    if (b == dont) b = "";

    bool ok   = (title == tr(S_UPD_OK) || title == tr(S_UPD_DONE) || a == tr(S_UPD_SUCCESS));
    bool fail = (title == tr(S_UPD_FAILED) || title == tr(S_UPD_WEBIF_FAILED));
    if (ok) {
        String body = a;
        if (b.length()) body += "\n" + b;
        _showSysOk(title.c_str(), body);
        _bottomFooter(FIRMWARE_VERSION);
    } else {
        _showSys(tr(S_SYSTEM_UPDATE), title.c_str(), fail ? R_WARN : R_TEXT, a.c_str(), !fail, b.c_str(), false,
                 nullptr, false, SB_FULL);
        if (fail) _bottomNone();
        else      _bottomFooter(dont.c_str(), R_ACCENT);
    }
    lv_timer_handler();
}

void displayOTAProgressTFT(int pct) {
    pct = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
    _barSet(y_bar, pct * 10);
    _show(y_bar, true);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d %%", pct);
    _set(y_pct, buf);
    _show(y_pct, true);
    lv_timer_handler();
}

// ─── ÖFFENTLICH: KARTENZAHLUNG-SCREEN ─────────────────────────────────
// Betrag gross aus pendingSumUpAmountCents (line1 "Zu zahlen: ..." wird dafuer nicht gebraucht),
// line2 als Hinweis darunter, Balken zeigt die Restzeit bis zum Timeout.
void displayCardPaymentScreen(const String &line1, const String &line2) {
    (void)line1;
    lastDrawnMode = DrawnMode::NONE;
    _set(c_amount, moneyStr(pendingSumUpAmountCents).c_str());
    _set(c_msg, line2.c_str());
    lv_bar_set_value(c_bar, 1000, LV_ANIM_OFF);
    _status(SB_FULL);
    _bottomHints("*", tr(S_KEY_CANCEL));
    _load(scr_card);
    lv_timer_handler();
}

// ─── ÖFFENTLICH: FEHLER-/MELDUNGS-SCREEN ───────────────────────────────
void displayErrorMessage(const String &title, const String &line1, const String &kicker,
                         const String &line2, uint8_t style, MsgHint hint) {
    logMessage("Display-Fehler: " + title + (line1.length() > 0 ? " | " + line1 : ""));
    // Im Service-Menue nichts darueber zeichnen (z.B. verspaetete Kartenzahlung) - steht nur im Log
    if (serviceMenuActive()) return;
    // Waehrend der Ausgabe bleibt "Vielen Dank" stehen (Meldung steht nur im Log)
    if (dispenseJob.active) return;
    currentSystemState = CurrentSystemState::ERROR_DISPLAY;

    static const uint8_t BAR[] = { R_WARN, R_SUCCESS, R_MUTED, R_ACCENT };
    uint8_t bar = BAR[(style & 0x0F) < 4 ? (style & 0x0F) : 0];
    bool lastAccent = (style & MSG_LAST_ACCENT) != 0;
    String body = line1;
    if (line2.length() > 0 && !lastAccent) body += (body.length() ? "\n" : "") + line2;
    _showMsg(kicker.length() ? kicker.c_str() : tr(S_NOTICE), title.c_str(), body,
             lastAccent ? line2.c_str() : nullptr, bar, SB_FULL);
    _bottomHint(hint);
    lv_timer_handler();

    playErrorSound();
    displayNeedsUpdate = false;
    lastDrawnMode      = DrawnMode::NONE;
    errorDisplayActive = true;
    errorDisplayStart  = millis();
}

void displayFaultMessage() {
    String credit = creditCents > 0 ? trf(S_CREDIT_SAVED_FMT, moneyStr(creditCents).c_str()) : String();
    displayErrorMessage(tr(S_ERR_RELAY), String(tr(S_ERR_OUT_OF_ORDER)) + "\n" + tr(S_ERR_LATER),
                        tr(S_ERR_MACHINE), credit, MSG_WARN | MSG_LAST_ACCENT, MsgHint::OPERATOR);
}

// ─── HAUPTSCREEN: TEILANSICHTEN ────────────────────────────────────────
static void _mainPanel(lv_obj_t *p) {
    _show(p_idle,   p == p_idle);
    _show(p_keypad, p == p_keypad);
    _show(p_slot,   p == p_slot);
    _show(p_pin,    p == p_pin);
    _status(SB_FULL);
    _load(scr_main);
}

/** @brief Gewaehltes Fach ist leer oder gesperrt: Meldungs-Layout (kein Fehler-Timeout). */
static void _slotMessage(int slot, bool locked) {
    char kick[24];
    snprintf(kick, sizeof(kick), tr(S_SLOT_FMT), slot + 1);
    String body = tr(locked ? S_LOCKED_INFO : S_EMPTY_INFO);
    if (!locked && creditCents > 0) body += String("\n") + tr(S_CREDIT_KEPT);
    _showMsg(kick, tr(locked ? S_LOCKED : S_EMPTY), body, nullptr, R_WARN, SB_FULL);
    _bottomHint(MsgHint::OTHER_SLOT);
}

static void _slotHead(int slot) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", slot + 1);
    _set(ps_num, buf);
}

static void _showPickup(int slot) {
    _mainPanel(p_slot);
    _slotHead(slot);
    _set(ps_rcap, tr(S_PICKUP_SLOT));
    _show(ps_price, false);
    _show(ps_paid, true);
    _set(ps_paid, tr(S_PICKUP_PAID));
    _show(ps_row_l, false); _show(ps_row_r, false);
    _show(ps_dot, false);   _show(ps_status, false);
    _show(ps_bar, false);   _show(ps_caption, false);
    _show(ps_res1, true);   _show(ps_res2, true);
    _set(ps_res1, tr(S_PICKUP_RESERVED));
    _set(ps_res2, tr(S_PICKUP_HINT));
    _bottomHints("#", tr(S_ENTER_CODE), "*", tr(S_KEY_BACK));
}

static void _showPin(int slot) {
    _mainPanel(p_pin);
    char buf[40];
    snprintf(buf, sizeof(buf), tr(S_PICKUP_SLOT_FMT), slot + 1);
    _set(pp_kicker, buf);
    int total = strlen(slotPinCode[slot]);
    if (total < 1) total = 4;
    if (total > PIN_BOXES) total = PIN_BOXES;
    int entered = pinEntryBuffer.length();
    int bw  = total > 4 ? 40 : 46;
    int gap = total > 4 ? 8 : 12;
    int x0  = (320 - (total * bw + (total - 1) * gap)) / 2;
    for (int i = 0; i < PIN_BOXES; i++) {
        bool on = i < total;
        _show(pp_box[i], on);
        if (!on) continue;
        lv_obj_set_x(pp_box[i], x0 + i * (bw + gap));
        lv_obj_set_width(pp_box[i], bw);
        _role(pp_box[i], SL_BORDER, i == entered ? R_ACCENT : R_LINE);
        _show(pp_dot[i], i < entered);
    }
    snprintf(buf, sizeof(buf), tr(S_CODE_DIGITS_FMT), total);
    _set(pp_caption, buf);
    _bottomHints("#", tr(S_KEY_OPEN), "*", tr(S_KEY_DELETE));
}

static void _showSlotPrice(int slot) {
    _mainPanel(p_slot);
    _slotHead(slot);
    int price = slotPriceCents[slot];
    _set(ps_rcap, tr(S_PRICE));
    _show(ps_paid, false);
    _show(ps_price, true);
    _set(ps_price, moneyStr(price).c_str());
    _show(ps_res1, false);
    _show(ps_res2, false);
    _show(ps_row_l, true);
    _show(ps_row_r, true);

    if (creditCents >= price) {
        // Guthaben reicht
        _set(ps_row_l, tr(S_CREDIT));
        _set(ps_row_r, moneyStr(creditCents).c_str());
        _show(ps_bar, false);
        _show(ps_caption, false);
        _show(ps_dot, true);
        _show(ps_status, true);
        _set(ps_status, tr(S_READY));
        _bottomHints("#", tr(S_KEY_BUY_NOW), "*", tr(S_KEY_BACK));
        return;
    }
    // Es fehlt noch Geld: Restbetrag, Balken, Hinweis
    _set(ps_row_l, tr(S_MISSING));
    _set(ps_row_r, moneyStr(price - creditCents).c_str());
    _show(ps_dot, false);
    _show(ps_status, false);
    _show(ps_bar, true);
    _barSet(ps_bar, price > 0 ? (int)((int64_t)creditCents * 1000 / price) : 0);
    _show(ps_caption, true);
    if (billBlockedByCreditCap() && !coinAcceptorEnabled) {
        // Scheinpruefer wegen Guthaben-Obergrenze gesperrt, Muenzen aus -> nur noch Karte
        _set(ps_caption, tr(S_MAX_CREDIT_REACHED));
        _role(ps_caption, SL_TEXT, R_WARN);
    } else if (billBlockedByCreditCap()) {
        // Scheinpruefer gesperrt -> Kunde soll mit Muenzen ergaenzen
        _set(ps_caption, tr(S_COINS_ONLY));
        _role(ps_caption, SL_TEXT, R_ACCENT);
    } else {
        char buf[64];
        snprintf(buf, sizeof(buf), tr(S_INSERTED_FMT), moneyStr(creditCents).c_str(), moneyStr(price).c_str());
        _set(ps_caption, buf);
        _role(ps_caption, SL_TEXT, R_MUTED);
    }
    _bottomHints("*", tr(S_KEY_BACK));
}

static void _showKeypad() {
    _mainPanel(p_keypad);
    char buf[40];
    snprintf(buf, sizeof(buf), tr(S_CREDIT_INLINE_FMT), moneyStr(creditCents).c_str());
    _set(pk_top, buf);
    snprintf(buf, sizeof(buf), "%s_", keypadInputBuffer.c_str());
    _set(pk_input, buf);
    _set(pk_hint, tr(activeSlots > 99 ? S_NEXT_DIGIT : S_SECOND_DIGIT));
    _bottomHints("#", tr(S_KEY_CONFIRM), "*", tr(S_KEY_DELETE));
}

static void _showIdle() {
    _mainPanel(p_idle);
    _set(pi_val, moneyStr(creditCents).c_str());
    _role(pi_val, SL_TEXT, creditCents > 0 ? R_ACCENT : R_TEXT);

    if (creditCents > 0 && billBlockedByCreditCap()) {
        // Scheinpruefer wegen Guthaben-Obergrenze gesperrt: Kunde soll erst kaufen
        _set(pi_main, tr(S_MAX_CREDIT_REACHED));
        lv_obj_set_y(pi_main, _top(F16, 148));
        _show(pi_sub, true);
        _set(pi_sub, tr(S_CHOOSE_AND_BUY));
        _show(pi_slogan, false);
        _bottomHints(_slotRange(), tr(S_CHOOSE_SLOT));
    } else if (creditCents > 0) {
        _set(pi_main, tr(S_CHOOSE_SLOT));
        lv_obj_set_y(pi_main, _top(F16, 154));
        _show(pi_sub, false);
        _show(pi_slogan, false);
        _bottomHints(_slotRange(), tr(S_CHOOSE_SLOT), "#", tr(S_KEY_BUY));
    } else {
        char buf[64];
        _set(pi_main, tr(S_INSERT_MONEY));
        lv_obj_set_y(pi_main, _top(F16, 148));
        snprintf(buf, sizeof(buf), tr(S_OR_CHOOSE_SLOT_FMT), activeSlots);
        _show(pi_sub, true);
        _set(pi_sub, buf);
        // Slogan (vom Betreiber) ueber der Fusszeile, Fusszeile = Footer-Text
        _show(pi_slogan, displaySlogan.length() > 0);
        _set(pi_slogan, displaySlogan.c_str());
        _bottomFooter(displayFooter.c_str());
    }
}

// ─── ÖFFENTLICH: HAUPT-UPDATE ──────────────────────────────────────────
/** @brief Zeichnet die Anzeige je nach Systemzustand; aufgerufen aus loop() wenn displayNeedsUpdate==true. */
void updateDisplayScreen() {
    char buf[64];

    // ── Ausgabe: eigener Screen ─────────────────────────────────────
    if (currentSystemState == CurrentSystemState::DISPENSING) {
        if (lastDrawnMode != DrawnMode::DISPENSING) {
            snprintf(buf, sizeof(buf), tr(S_TAKE_PRODUCT_FMT), dispenseJob.slot + 1);
            _set(d_msg, buf);
            if (dispenseJob.method == PaymentMethod::PICKUP) {
                _set(d_caption, tr(S_PICKUP));
            } else {
                snprintf(buf, sizeof(buf), tr(S_PAID_FMT), moneyStr(dispenseJob.priceCents).c_str());
                _set(d_caption, buf);
            }
            lv_bar_set_value(d_bar, 0, LV_ANIM_OFF);
            _status(SB_FULL);
            _bottomNone();
            _load(scr_dispense);
            lastDrawnMode = DrawnMode::DISPENSING;
        }
        // Vor dem Einschalten des Relais (Wartezeit auf eine laufende Schein-Impulsfolge) bleibt der
        // Balken leer: startTime ist bis dahin der Zeitpunkt des Einplanens und wird beim Einschalten
        // neu gesetzt - sonst liefe der Balken an und spraenge dann zurueck.
        unsigned long elapsed = dispenseJob.relayActivated ? millis() - dispenseJob.startTime : 0;
        if (elapsed > (unsigned long)DISPENSE_RELAY_ON_TIME) elapsed = (unsigned long)DISPENSE_RELAY_ON_TIME;
        _barSet(d_bar, DISPENSE_RELAY_ON_TIME ? (int)(elapsed * 1000UL / (unsigned long)DISPENSE_RELAY_ON_TIME) : 1000);
        return;
    }

    if (currentSystemState == CurrentSystemState::ERROR_DISPLAY) {
        _load(scr_main);
        return;
    }
    lastDrawnMode = DrawnMode::NORMAL;

    // ── Fach gewaehlt ───────────────────────────────────────────────
    if (selectedSlot != -1) {
        int  s           = selectedSlot;
        bool pickupEmpty = isPickupSlotEmpty(s);
        if (slotLocked[s])                    { _slotMessage(s, true);  return; }
        if (!slotAvailable[s] || pickupEmpty) { _slotMessage(s, false); return; }
        if (slotIsPickup[s]) {
            if (currentSystemState == CurrentSystemState::PICKUP_PIN_ENTRY) _showPin(s);
            else                                                            _showPickup(s);
            return;
        }
        _showSlotPrice(s);
        return;
    }

    // ── Teilweise Eingabe der Fachnummer ────────────────────────────
    if (keypadInputBuffer.length() > 0) {
        _showKeypad();
        return;
    }

    // ── Start / Guthaben ────────────────────────────────────────────
    _showIdle();
}

void displayMemUsage(uint32_t &used, uint32_t &peak, uint32_t &total) {
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    total = mon.total_size;
    used  = mon.total_size - mon.free_size;
    peak  = mon.max_used;
}

// ═══ SERVICE-MENUE ═══════════════════════════════════════════════════
// Ein eigener Screen, der nur
// waehrend des Service existiert: jede Ansicht baut ihre Objekte neu auf (lv_obj_clean), damit
// nie mehr als eine Ansicht im LVGL-Speicher liegt (Uebersicht: hoechstens 32 Kacheln).
enum SvcView : uint8_t { SV_NONE, SV_PIN, SV_MENU, SV_INPUT, SV_DONE, SV_OPEN, SV_OPEN_MULTI, SV_LOCK,
                         SV_TILES, SV_PROBLEMS, SV_CODE };
static uint8_t   svcView = SV_NONE;
static int       svcViewArg = -1;
// Bewegliche Teile der aktuellen Ansicht (gueltig, solange svcView gleich bleibt)
static lv_obj_t *sv_a, *sv_b, *sv_c, *sv_bar;
static lv_obj_t *sv_box[4], *sv_dot[4];

static uint8_t _styleRole(uint8_t style) {
    static const uint8_t R[] = { R_WARN, R_SUCCESS, R_MUTED, R_ACCENT, R_TEXT };
    return R[style < 5 ? style : 0];
}

/** @brief Service-Screen fuer eine Ansicht holen; true = neu aufbauen (Objekte anlegen). */
static bool _svc(uint8_t view, int arg = -1) {
    if (!scr_svc) {
        scr_svc = _mkScr();
        svcView = SV_NONE;
    }
    bool fresh = (view != svcView || arg != svcViewArg);
    if (fresh) {
        lv_obj_clean(scr_svc);
        svcView    = view;
        svcViewArg = arg;
        sv_a = sv_b = sv_c = sv_bar = nullptr;
    }
    _status(SB_FULL);
    _load(scr_svc);
    return fresh;
}

/** @brief Umrandete Taste mit Ziffer (Menue). */
static void _svcKey(lv_obj_t *p, int x, int y, int size, const char *k) {
    lv_obj_t *cap = _box(p, x, y, size, size, R_NONE, 5, R_MUTED, 1);
    lv_obj_t *l = lv_label_create(cap);
    lv_label_set_text(l, k);
    lv_obj_set_style_text_font(l, F14, 0);
    _role(l, SL_TEXT, R_TEXT);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, 0);
}

/** @brief Meldung fuer ERROR_DISPLAY_MS (wie displayErrorMessage, aber ohne Fehlerton). */
static void _svcTimed() {
    lv_timer_handler();
    currentSystemState = CurrentSystemState::ERROR_DISPLAY;
    displayNeedsUpdate = false;
    lastDrawnMode      = DrawnMode::NONE;
    errorDisplayActive = true;
    errorDisplayStart  = millis();
}

void displayServiceDisabled() {
    _showMsg(tr(S_SVC), tr(S_SVC_DISABLED), tr(S_SVC_DISABLED_INFO), nullptr, R_MUTED, SB_FULL);
    _bottomFooter(tr(S_SVC_HOLD_RESET));
    _svcTimed();
}

void displayServicePinLocked(int minutes) {
    String body = String(tr(S_ERR_TOO_MANY)) + "\n" +
                  (minutes <= 1 ? String(tr(S_ERR_WAIT_1MIN)) : trf(S_ERR_WAIT_MIN_FMT, minutes));
    _showMsg(tr(S_SVC), tr(S_SVC_PIN_LOCKED), body, nullptr, R_WARN, SB_FULL);
    _bottomNone();
    _svcTimed();
}

void displayServicePin(int entered, const char *caption, bool warn) {
    const int bw = 46, gap = 12, x0 = (320 - (4 * bw + 3 * gap)) / 2;
    if (_svc(SV_PIN)) {
        _set(_txt(scr_svc, F12, R_MUTED, 160, 55, A_C), tr(S_SVC));
        _set(_txt(scr_svc, F22, R_TEXT, 160, 84, A_C), tr(S_SVC_PIN_TITLE));
        for (int i = 0; i < 4; i++) {
            sv_box[i] = _box(scr_svc, x0 + i * (bw + gap), 106, bw, 56, R_SURFACE, 8, R_LINE, 2);
            sv_dot[i] = _box(sv_box[i], 0, 0, 12, 12, R_TEXT, LV_RADIUS_CIRCLE);
            lv_obj_align(sv_dot[i], LV_ALIGN_CENTER, 0, 0);
        }
        sv_a = _txtW(scr_svc, F12, R_MUTED, 160, 188, 300);
    }
    for (int i = 0; i < 4; i++) {
        _role(sv_box[i], SL_BORDER, i == entered ? R_ACCENT : R_LINE);
        _show(sv_dot[i], i < entered);
    }
    _set(sv_a, caption);
    _role(sv_a, SL_TEXT, warn ? R_WARN : R_MUTED);
    _bottomHints("#", tr(S_KEY_OK), "*", tr(S_KEY_CANCEL));
    lv_timer_handler();
}

/**
 * @brief Abhol-Code im Service: 4 Kaesten mit SICHTBAREN Ziffern (die Vertretung gibt den Code weiter).
 *        active = Kasten mit Rahmen in Akzentfarbe (-1 = keiner, fertig).
 */
void displayServiceCode(const char *kicker, const char *title, const char *digits, int active,
                        const char *line1, uint8_t style1, const char *line2,
                        const char *k1, const char *l1, const char *k2, const char *l2) {
    const int bw = 46, gap = 12, x0 = (320 - (4 * bw + 3 * gap)) / 2;
    if (_svc(SV_CODE)) {
        sv_a = _txt(scr_svc, F12, R_MUTED, 160, 55, A_C);
        sv_b = _txtW(scr_svc, F22, R_TEXT, 160, 84, 300);
        for (int i = 0; i < 4; i++) {
            sv_box[i] = _box(scr_svc, x0 + i * (bw + gap), 100, bw, 56, R_SURFACE, 8, R_LINE, 2);
            sv_dot[i] = lv_label_create(sv_box[i]);
            lv_obj_set_style_text_font(sv_dot[i], F28, 0);
            _role(sv_dot[i], SL_TEXT, R_TEXT);
            lv_obj_align(sv_dot[i], LV_ALIGN_CENTER, 0, 0);
        }
        sv_c   = _txtW(scr_svc, F14, R_TEXT, 160, 182, 300);
        sv_bar = _txtW(scr_svc, F12, R_MUTED, 160, 200, 300);
    }
    _set(sv_a, kicker);
    _set(sv_b, title);
    size_t n = digits ? strlen(digits) : 0;
    for (int i = 0; i < 4; i++) {
        char d[2] = { (size_t)i < n ? digits[i] : '\0', '\0' };
        lv_label_set_text(sv_dot[i], d);
        _role(sv_box[i], SL_BORDER, i == active ? R_ACCENT : R_LINE);
    }
    _set(sv_c, line1 ? line1 : "");
    _role(sv_c, SL_TEXT, _styleRole(style1));
    _set(sv_bar, line2 ? line2 : "");
    _bottomHints(k1, l1, k2, l2);
    lv_timer_handler();
}

/** @brief Zaehler fuer Menue/Uebersicht: bereit, leer, gesperrt (ohne Geld- und Abholfaecher). */
static void _svcCounts(int &ready, int &empty, int &locked) {
    ready = empty = locked = 0;
    for (int i = 0; i < activeSlots; i++) {
        switch (serviceSlotState(i)) {
            case SvcSlot::READY:  ready++;  break;
            case SvcSlot::EMPTY:  empty++;  break;
            case SvcSlot::LOCKED: locked++; break;
            default: break;
        }
    }
}

static void _svcHeader(const char *title, const char *right) {
    _set(_txt(scr_svc, F22, R_TEXT, 20, 62), title);
    _set(_txt(scr_svc, F12, R_MUTED, 300, 60, A_R), right);
}

void displayServiceMenu(bool cashItem) {
    int ready, empty, locked;
    _svcCounts(ready, empty, locked);
    char buf[64];
    snprintf(buf, sizeof(buf), tr(S_SVC_COUNTS_FMT), ready, empty, locked);
    _svc(SV_MENU, 0);
    lv_obj_clean(scr_svc); // Zaehler koennen sich geaendert haben (Webif) - Menue ist klein
    _svcHeader(tr(S_SVC), buf);
    _box(scr_svc, 20, 72, 280, 1, R_LINE);
    static const StrId ITEMS[] = { S_SVC_M_REFILL, S_SVC_M_REFILL_ALL, S_SVC_M_OPEN, S_SVC_M_OPEN_EMPTY,
                                   S_SVC_M_LOCK, S_SVC_M_CASH };
    char note[24] = "";
    if (empty == 1) strlcpy(note, tr(S_SVC_ONE_SLOT), sizeof(note));
    else if (empty > 1) snprintf(note, sizeof(note), tr(S_SVC_N_SLOTS_FMT), empty);
    int n = cashItem ? 6 : 5;
    for (int i = 0; i < n; i++) {
        int y = 79 + i * 20;
        char k[2] = { (char)('1' + i), 0 };
        _svcKey(scr_svc, 22, y, 18, k);
        _set(_txt(scr_svc, F14, R_TEXT, 50, y + 14), tr(ITEMS[i]));
        if ((i == 1 || i == 3) && note[0]) _set(_txt(scr_svc, F12, R_MUTED, 300, y + 14, A_R), note);
    }
    _bottomHints("0", tr(S_KEY_OVERVIEW), "*", tr(S_KEY_EXIT));
    lv_timer_handler();
}

void displayServiceInput(const char *kicker, const char *digits, const char *status, uint8_t style,
                         const char *action, bool hasDigits) {
    if (_svc(SV_INPUT)) {
        sv_a = _txtW(scr_svc, F12, R_MUTED, 160, 55, 300);
        _box(scr_svc, 70, 64, 180, 90, R_SURFACE, 10, R_ACCENT, 2);
        _set(_txt(scr_svc, F12, R_MUTED, 160, 87, A_C), tr(S_SLOT));
        sv_b = _txt(scr_svc, N48, R_ACCENT, 160, 136, A_C);
        sv_c = _txtW(scr_svc, F14, R_MUTED, 160, 182, 300);
    }
    char buf[8];
    snprintf(buf, sizeof(buf), "%s_", digits);
    _set(sv_a, kicker);
    _set(sv_b, buf);
    _set(sv_c, status);
    _role(sv_c, SL_TEXT, _styleRole(style));
    _bottomHints("#", action, "*", tr(hasDigits ? S_KEY_DELETE : S_KEY_BACK));
    lv_timer_handler();
}

void displayServiceDone(const char *title, const char *line1, uint8_t style1, const char *line2,
                        const char *k1, const char *l1, const char *k2, const char *l2) {
    _svc(SV_DONE);
    lv_obj_clean(scr_svc);
    _check(scr_svc);
    lv_obj_t *t = _txtW(scr_svc, F22, R_TEXT, 160, 132, 300);
    _font(t, _fit(title, 300, F22, F16));
    _set(t, title);
    if (line1 && *line1) _set(_txtW(scr_svc, F14, _styleRole(style1), 160, 156, 300), line1);
    if (line2 && *line2) _set(_txtW(scr_svc, F14, R_MUTED, 160, 182, 300), line2);
    if (k1) _bottomHints(k1, l1, k2, l2);
    else    _bottomNone();
    lv_timer_handler();
}

void displayServiceMessage(const char *kicker, const char *title, const String &body, const char *accent,
                           const char *small, uint8_t style, const char *k1, const char *l1,
                           const char *k2, const char *l2) {
    _showMsg(kicker, title, body, accent, _styleRole(style), SB_FULL, small);
    if (k1) _bottomHints(k1, l1, k2, l2);
    else    _bottomNone();
    lv_timer_handler();
}

void displayServiceOpen(const char *kicker, const char *big, bool multi, const char *line, const char *caption) {
    if (_svc(multi ? SV_OPEN_MULTI : SV_OPEN)) {
        sv_a = _txtW(scr_svc, F12, R_MUTED, 160, 55, 300);
        if (multi) {
            sv_b   = _txtW(scr_svc, F28, R_TEXT, 160, 104, 300);
            sv_c   = _txtW(scr_svc, F16, R_TEXT, 160, 136, 300);
            sv_bar = _bar(scr_svc, 40, 156, 240, 8, R_ACCENT);
        } else {
            // Fachnummer gross (Zahlen-Schrift), beim Geldfach Text
            sv_b   = _txt(scr_svc, F28, R_TEXT, 160, 120, A_C);
            sv_c   = _txtW(scr_svc, F16, R_TEXT, 160, 152, 300);
            sv_bar = _bar(scr_svc, 40, 172, 240, 8, R_ACCENT);
        }
        lv_obj_t *cap = _txtW(scr_svc, F12, R_MUTED, 160, multi ? 190 : 200, 300);
        _set(cap, caption);
    }
    bool digitsOnly = true;
    for (const char *p = big; *p; p++) if (*p < '0' || *p > '9') digitsOnly = false;
    if (!multi) {
        _font(sv_b, digitsOnly ? N48 : F28);
        lv_obj_set_y(sv_b, _top(digitsOnly ? N48 : F28, 120));
    }
    _set(sv_a, kicker);
    _set(sv_b, big);
    _set(sv_c, line);
    _barSet(sv_bar, 0);
    if (multi) _bottomHints("*", tr(S_KEY_CANCEL));
    else       _bottomNone();
    lv_timer_handler();
}

void displayServiceProgress(int permille, const char *line, const char *big) {
    if ((svcView != SV_OPEN && svcView != SV_OPEN_MULTI) || !sv_bar) return;
    _barSet(sv_bar, permille);
    if (line) _set(sv_c, line);
    if (big)  _set(sv_b, big);
}

void displayServiceLock(int slot) {
    if (slot < 0 || slot >= activeSlots) return;
    _svc(SV_LOCK, slot);
    lv_obj_clean(scr_svc);
    bool locked = slotLocked[slot];
    char buf[64];
    snprintf(buf, sizeof(buf), tr(S_SVC_KICK_FMT), tr(S_SVC_M_LOCK));
    _set(_txt(scr_svc, F12, R_MUTED, 20, 55), buf);
    snprintf(buf, sizeof(buf), "%d", slot + 1);
    _set(_txt(scr_svc, N48, R_TEXT, 18, 110), buf);
    _set(_txt(scr_svc, F12, R_MUTED, 300, 55, A_R), tr(S_SVC_STATUS));
    uint8_t role = locked ? R_WARN : (slotAvailable[slot] ? R_SUCCESS : R_MUTED);
    StrId st = locked ? S_LOCKED : (slotAvailable[slot] ? S_SVC_ST_READY : S_SVC_ST_EMPTY);
    _set(_txt(scr_svc, F28, role, 302, 106, A_R), tr(st));
    _box(scr_svc, 20, 130, 280, 1, R_LINE);
    _set(_txt(scr_svc, F14, R_TEXT, 20, 160), tr(locked ? S_SVC_LOCK_INFO_LOCKED : S_SVC_LOCK_INFO_OPEN));
    _set(_txt(scr_svc, F14, R_MUTED, 20, 184), tr(S_SVC_PRICE_KEPT));
    _bottomHints("#", tr(locked ? S_KEY_UNLOCK : S_KEY_LOCK), "*", tr(S_KEY_BACK));
    lv_timer_handler();
}

/** @brief Kleine Kachel (Seiten mit 32 Faechern): ein Label mit Hintergrund, Rahmen und Nummer. */
static lv_obj_t *_svcTile(int x, int y, int w, int h, const char *txt, uint8_t border, int bw, uint8_t text) {
    lv_obj_t *l = lv_label_create(scr_svc);
    lv_label_set_text(l, txt);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, h);
    lv_obj_set_style_text_font(l, F12, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(l, (h - F12->line_height) / 2 - bw, 0);
    lv_obj_set_style_radius(l, 5, 0);
    lv_obj_set_style_bg_opa(l, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(l, bw, 0);
    _role(l, SL_BG, R_SURFACE);
    _role(l, SL_BORDER, border);
    _role(l, SL_TEXT, text);
    return l;
}

void displayServiceTiles(int page) {
    _svc(SV_TILES, page);
    lv_obj_clean(scr_svc);
    char buf[64];
    const int cols = 8, w = 31, gx = 5;
    const int x0 = (320 - (cols * w + (cols - 1) * gx)) / 2;

    if (activeSlots <= 16) {
        // Grosse Kacheln mit Zustand als Wort (nicht nur Farbe): leer / zu / Euro
        int ready, empty, locked;
        _svcCounts(ready, empty, locked);
        snprintf(buf, sizeof(buf), tr(S_SVC_COUNTS_FMT), ready, empty, locked);
        _svcHeader(tr(S_SVC_SLOTS), buf);
        const int h = 50, gy = 8;
        for (int i = 0; i < activeSlots; i++) {
            int r = i / cols, c = i % cols;
            int x = x0 + c * (w + gx), y = 80 + r * (h + gy);
            SvcSlot s = serviceSlotState(i);
            uint8_t col = R_SUCCESS;
            const char *tag = "";
            switch (s) {
                case SvcSlot::EMPTY:  col = R_WARN;   tag = tr(S_SVC_TAG_EMPTY);  break;
                case SvcSlot::LOCKED: col = R_MUTED;  tag = tr(S_SVC_TAG_LOCKED); break;
                case SvcSlot::CASH:   col = R_ACCENT; tag = "\xE2\x82\xAC";       break;
                case SvcSlot::PICKUP: col = R_LINE;   break;  // Abholfach: neutral (bleibt beim Betreiber)
                default: break;
            }
            int bw = (s == SvcSlot::READY || s == SvcSlot::PICKUP) ? 1 : 2;
            _box(scr_svc, x, y, w, h, R_SURFACE, 6, col, bw);
            snprintf(buf, sizeof(buf), "%d", i + 1);
            lv_obj_t *n = _txt(scr_svc, F14, R_TEXT, x + w / 2, y + 25, A_C);
            _set(n, buf);
            if (*tag) _set(_txt(scr_svc, F12, col, x + w / 2, y + 42, A_C), tag);
        }
        _bottomHints("*", tr(S_KEY_BACK));
    } else {
        // Seiten mit je 32 kleinen Kacheln; gesperrt = grauer Rahmen + Strich (nicht nur Farbe)
        const int per = 32, h = 26, gy = 6;
        int pages = (activeSlots + per - 1) / per;
        if (page < 0 || page >= pages) page = 0;
        int first = page * per;
        int last  = first + per < activeSlots ? first + per : activeSlots;
        _set(_txt(scr_svc, F22, R_TEXT, 20, 62), tr(S_SVC_SLOTS));
        snprintf(buf, sizeof(buf), tr(S_SVC_PAGE_FMT), first + 1, last, page + 1, pages);
        _set(_txt(scr_svc, F12, R_MUTED, 300, 60, A_R), buf);
        for (int i = first; i < last; i++) {
            int k = i - first, r = k / cols, c = k % cols;
            int x = x0 + c * (w + gx), y = 76 + r * (h + gy);
            SvcSlot s = serviceSlotState(i);
            uint8_t border = R_LINE, text = R_MUTED;
            int bw = 1;
            switch (s) {
                case SvcSlot::EMPTY:  border = R_WARN;   text = R_WARN;   bw = 2; break;
                case SvcSlot::LOCKED: border = R_MUTED;  text = R_MUTED;  bw = 2; break;
                case SvcSlot::CASH:   border = R_ACCENT; text = R_ACCENT; bw = 2; break;
                default: break;
            }
            snprintf(buf, sizeof(buf), "%d", i + 1);
            _svcTile(x, y, w, h, buf, border, bw, text);
            if (s == SvcSlot::LOCKED) _box(scr_svc, x + 5, y + h - 6, w - 10, 2, R_MUTED, 1);
        }
        if (pages > 1) _bottomHints("#", tr(S_KEY_NEXT_PAGE), "*", tr(S_KEY_BACK));
        else           _bottomHints("*", tr(S_KEY_BACK));
    }
    lv_timer_handler();
    uint32_t used, peak, total;
    displayMemUsage(used, peak, total);
    logf("Service: Uebersicht Seite %d, LVGL %u von %u B (Spitze %u B).", page + 1,
         (unsigned)used, (unsigned)total, (unsigned)peak);
}

/**
 * @brief Fachnummern zeilenweise (F14, 280 px breit) ab Grundlinie y, hoechstens maxLines Zeilen.
 *        Passt nicht alles, wird die letzte Zeile zu "... und N weitere".
 *        draw = false: nur zaehlen, wie viele Zeilen alle Nummern braeuchten.
 * @return Anzahl Zeilen
 */
static int _svcNumberLines(SvcSlot want, int count, int maxLines, int y, bool draw) {
    char line[96];
    int  shown = 0, lines = 0, scan = 0;
    while (lines < maxLines && shown < count) {
        line[0] = 0;
        int inLine = 0;
        while (scan < activeSlots) {
            if (serviceSlotState(scan) != want) { scan++; continue; }
            char test[96];
            snprintf(test, sizeof(test), "%s%s%d", line, inLine ? ", " : "", scan + 1);
            if (inLine > 0 && _width(test, F14) > 280) break;
            strlcpy(line, test, sizeof(line));
            inLine++;
            scan++;
        }
        if (lines == maxLines - 1 && shown + inLine < count) {
            snprintf(line, sizeof(line), tr(S_SVC_MORE_FMT), count - shown);
            inLine = count - shown;
        }
        if (draw) _set(_txt(scr_svc, F14, R_TEXT, 20, y + lines * 19), line);
        lines++;
        shown += inLine;
    }
    return lines;
}

void displayServiceProblems() {
    _svc(SV_PROBLEMS);
    lv_obj_clean(scr_svc);
    int ready, empty, locked;
    _svcCounts(ready, empty, locked);
    char buf[48];
    snprintf(buf, sizeof(buf), tr(S_SVC_READY_OF_FMT), ready, ready + empty + locked);
    _svcHeader(tr(S_SVC_SLOTS), buf);
    _box(scr_svc, 20, 72, 280, 1, R_LINE);

    // Platz bis zur Fusszeile: beide Listen zusammen 4 Zeilen (eine Liste allein: 5), je Liste max. 4
    int linesE = empty  ? _svcNumberLines(SvcSlot::EMPTY,  empty,  99, 0, false) : 0;
    int linesL = locked ? _svcNumberLines(SvcSlot::LOCKED, locked, 99, 0, false) : 0;
    int budget = (empty && locked) ? 4 : 5;
    if (linesE > 4) linesE = 4;
    if (linesL > 4) linesL = 4;
    while (linesE + linesL > budget) {
        if (linesE >= linesL) linesE--;
        else                  linesL--;
    }
    int y = 94;
    if (!empty && !locked) _set(_txt(scr_svc, F16, R_SUCCESS, 20, y + 6), tr(S_SVC_ALL_READY));
    if (empty) {
        snprintf(buf, sizeof(buf), tr(S_SVC_EMPTY_N_FMT), empty);
        _set(_txt(scr_svc, F14, R_WARN, 20, y), buf);
        y += 20 + 19 * _svcNumberLines(SvcSlot::EMPTY, empty, linesE, y + 20, true) + 8;
    }
    if (locked) {
        snprintf(buf, sizeof(buf), tr(S_SVC_LOCKED_N_FMT), locked);
        _set(_txt(scr_svc, F14, R_MUTED, 20, y), buf);
        _svcNumberLines(SvcSlot::LOCKED, locked, linesL, y + 20, true);
    }
    _bottomHints("#", tr(S_KEY_ALL_SLOTS), "*", tr(S_KEY_BACK));
    lv_timer_handler();
}

void displayServiceClose() {
    if (!scr_svc) return;
    if (lv_scr_act() == scr_svc) _load(scr_main); // aktiven Screen nie loeschen
    lv_obj_del(scr_svc);
    scr_svc = nullptr;
    svcView = SV_NONE;
    svcViewArg = -1;
    sv_a = sv_b = sv_c = sv_bar = nullptr;
}

void displayServiceEnded(const String &body) {
    _showSysOk(tr(S_SVC_ENDED), body);
    _bottomNone();
    displayServiceClose();
    _svcTimed();
}
