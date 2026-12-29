/*
 * נר (NER) - סינתיסייזר לימודי מעוצב בסגנון נר ואור ל-M-VAVE FM-1
 * עיצוב כהה נקי ומינימליסטי ללא מסגרות חיצוניות (קווים דקים להפרדה פנימית בלבד),
 * טקסט גדול ומעובה (BOLD), אנימציית הדלקת נר וגלי סינוס + צליל פתיחה,
 * בחירת שפה ראשונית -> מדריך סינתזה (10 שיעורים), מסך נר רוקד לפי הסאונד,
 * Piano Roll בסגנון קיובייס (אורך תו 1-4), מסך אודות, מילון, אתגר אוזן ו-6 צבעי אור.
 */

#include "fm1.h"
#include <stdint.h>
#include <string.h>
#include <math.h>

#ifndef BIT
#define BIT(n) (1u << (n))
#endif

#define BTN_OCT_DN FM1_BTN_OCT_DOWN /* 0 */
#define BTN_OCT_UP FM1_BTN_OCT_UP   /* 1 */
#define BTN_FX     2
#define BTN_SEL    3
#define BTN_ENV    4
#define BTN_LFO    5
#define BTN_EDIT   6
#define BTN_GLO    7
#define BTN_HOME   8
#define BTN_SAVE   9
#define BTN_ARP    FM1_BTN_ARP      /* 10 */
#define BTN_SEQ    11
#define BTN_PLAY   12
#define BTN_REC    13

#define SCR_W FM1_LCD_WIDTH
#define SCR_H FM1_LCD_HEIGHT
#define IDLE_DELAY_TICKS 1722u /* ~10 שניות ללא נגינה */

/* ---------------- גופן 7x9 (א,ע,ל,ז מתוקנים + גרש ') ---------------- */
static const uint8_t font7x9[79][9] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* 0:   */
    {0x00,0x08,0x08,0x08,0x08,0x08,0x00,0x08,0x00}, /* 1: ! */
    {0x00,0x32,0x34,0x08,0x08,0x16,0x26,0x00,0x00}, /* 2: % */
    {0x00,0x04,0x08,0x10,0x10,0x10,0x08,0x04,0x00}, /* 3: ( */
    {0x00,0x10,0x08,0x04,0x04,0x04,0x08,0x10,0x00}, /* 4: ) */
    {0x00,0x00,0x08,0x08,0x3E,0x08,0x08,0x00,0x00}, /* 5: + */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x08,0x10,0x00}, /* 6: , */
    {0x00,0x00,0x00,0x00,0x3E,0x00,0x00,0x00,0x00}, /* 7: - */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, /* 8: . */
    {0x00,0x02,0x04,0x08,0x08,0x10,0x20,0x00,0x00}, /* 9: / */
    {0x00,0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, /* 10: : */
    {0x00,0x04,0x08,0x10,0x20,0x10,0x08,0x04,0x00}, /* 11: < */
    {0x00,0x00,0x00,0x3E,0x00,0x3E,0x00,0x00,0x00}, /* 12: = */
    {0x00,0x10,0x08,0x04,0x02,0x04,0x08,0x10,0x00}, /* 13: > */
    {0x00,0x1C,0x22,0x04,0x08,0x08,0x00,0x08,0x00}, /* 14: ? */
    {0x00,0x1C,0x22,0x26,0x2A,0x32,0x22,0x1C,0x00}, /* 15: 0 */
    {0x00,0x08,0x18,0x08,0x08,0x08,0x08,0x1C,0x00}, /* 16: 1 */
    {0x00,0x1C,0x22,0x02,0x0C,0x10,0x20,0x3E,0x00}, /* 17: 2 */
    {0x00,0x3C,0x02,0x02,0x1C,0x02,0x02,0x3C,0x00}, /* 18: 3 */
    {0x00,0x04,0x0C,0x14,0x24,0x3E,0x04,0x04,0x00}, /* 19: 4 */
    {0x00,0x3E,0x20,0x3C,0x02,0x02,0x22,0x1C,0x00}, /* 20: 5 */
    {0x00,0x0C,0x10,0x20,0x3C,0x22,0x22,0x1C,0x00}, /* 21: 6 */
    {0x00,0x3E,0x02,0x04,0x08,0x10,0x10,0x10,0x00}, /* 22: 7 */
    {0x00,0x1C,0x22,0x22,0x1C,0x22,0x22,0x1C,0x00}, /* 23: 8 */
    {0x00,0x1C,0x22,0x22,0x1E,0x02,0x04,0x18,0x00}, /* 24: 9 */
    {0x00,0x1C,0x22,0x22,0x3E,0x22,0x22,0x22,0x00}, /* 25: A */
    {0x00,0x3C,0x22,0x22,0x3C,0x22,0x22,0x3C,0x00}, /* 26: B */
    {0x00,0x1C,0x22,0x20,0x20,0x20,0x22,0x1C,0x00}, /* 27: C */
    {0x00,0x3C,0x22,0x22,0x22,0x22,0x22,0x3C,0x00}, /* 28: D */
    {0x00,0x3E,0x20,0x20,0x3C,0x20,0x20,0x3E,0x00}, /* 29: E */
    {0x00,0x3E,0x20,0x20,0x3C,0x20,0x20,0x20,0x00}, /* 30: F */
    {0x00,0x1C,0x22,0x20,0x2E,0x22,0x22,0x1C,0x00}, /* 31: G */
    {0x00,0x22,0x22,0x22,0x3E,0x22,0x22,0x22,0x00}, /* 32: H */
    {0x00,0x1C,0x08,0x08,0x08,0x08,0x08,0x1C,0x00}, /* 33: I */
    {0x00,0x0E,0x04,0x04,0x04,0x24,0x24,0x18,0x00}, /* 34: J */
    {0x00,0x22,0x24,0x28,0x30,0x28,0x24,0x22,0x00}, /* 35: K */
    {0x00,0x20,0x20,0x20,0x20,0x20,0x20,0x3E,0x00}, /* 36: L */
    {0x00,0x22,0x36,0x2A,0x2A,0x22,0x22,0x22,0x00}, /* 37: M */
    {0x00,0x22,0x32,0x2A,0x26,0x22,0x22,0x22,0x00}, /* 38: N */
    {0x00,0x1C,0x22,0x22,0x22,0x22,0x22,0x1C,0x00}, /* 39: O */
    {0x00,0x3C,0x22,0x22,0x3C,0x20,0x20,0x20,0x00}, /* 40: P */
    {0x00,0x1C,0x22,0x22,0x22,0x2A,0x24,0x1A,0x00}, /* 41: Q */
    {0x00,0x3C,0x22,0x22,0x3C,0x28,0x24,0x22,0x00}, /* 42: R */
    {0x00,0x1E,0x20,0x20,0x1C,0x02,0x02,0x3C,0x00}, /* 43: S */
    {0x00,0x3E,0x08,0x08,0x08,0x08,0x08,0x08,0x00}, /* 44: T */
    {0x00,0x22,0x22,0x22,0x22,0x22,0x22,0x1C,0x00}, /* 45: U */
    {0x00,0x22,0x22,0x22,0x22,0x22,0x14,0x08,0x00}, /* 46: V */
    {0x00,0x22,0x22,0x22,0x2A,0x2A,0x36,0x22,0x00}, /* 47: W */
    {0x00,0x22,0x22,0x14,0x08,0x14,0x22,0x22,0x00}, /* 48: X */
    {0x00,0x22,0x22,0x14,0x08,0x08,0x08,0x08,0x00}, /* 49: Y */
    {0x00,0x3E,0x02,0x04,0x08,0x10,0x20,0x3E,0x00}, /* 50: Z */
    {0x42,0x62,0x3C,0x1C,0x26,0x43,0x41,0x41,0x00}, /* 51: א */
    {0x3E,0x02,0x02,0x02,0x02,0x02,0x02,0x3F,0x00}, /* 52: ב */
    {0x3E,0x04,0x04,0x04,0x06,0x0A,0x12,0x22,0x00}, /* 53: ג */
    {0x7F,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x00}, /* 54: ד */
    {0x3E,0x02,0x02,0x02,0x22,0x22,0x22,0x22,0x00}, /* 55: ה */
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x00}, /* 56: ו */
    {0x3E,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x00}, /* 57: ז */
    {0x3E,0x22,0x22,0x22,0x22,0x22,0x22,0x22,0x00}, /* 58: ח */
    {0x27,0x21,0x21,0x21,0x21,0x21,0x22,0x1C,0x00}, /* 59: ט */
    {0x0C,0x04,0x04,0x04,0x00,0x00,0x00,0x00,0x00}, /* 60: י */
    {0x3E,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02}, /* 61: ך */
    {0x3E,0x02,0x02,0x02,0x02,0x02,0x02,0x3E,0x00}, /* 62: כ */
    {0x20,0x20,0x3E,0x02,0x02,0x04,0x08,0x10,0x00}, /* 63: ל */
    {0x3E,0x22,0x22,0x22,0x22,0x22,0x22,0x3E,0x00}, /* 64: ם */
    {0x4E,0x71,0x21,0x21,0x21,0x21,0x21,0x27,0x00}, /* 65: מ */
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04}, /* 66: ן */
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x02,0x3E,0x00}, /* 67: נ */
    {0x3E,0x22,0x22,0x22,0x22,0x22,0x22,0x1C,0x00}, /* 68: ס */
    {0x41,0x21,0x21,0x11,0x12,0x0C,0x30,0x40,0x00}, /* 69: ע */
    {0x3E,0x22,0x32,0x02,0x02,0x02,0x02,0x02,0x02}, /* 70: ף */
    {0x3E,0x22,0x32,0x02,0x02,0x02,0x02,0x3E,0x00}, /* 71: פ */
    {0x22,0x24,0x28,0x18,0x08,0x08,0x08,0x08,0x08}, /* 72: ץ */
    {0x22,0x24,0x28,0x18,0x04,0x02,0x02,0x3E,0x00}, /* 73: צ */
    {0x3E,0x02,0x02,0x22,0x22,0x22,0x20,0x20,0x20}, /* 74: ק */
    {0x3E,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x00}, /* 75: ר */
    {0x49,0x49,0x59,0x69,0x41,0x41,0x41,0x3E,0x00}, /* 76: ש */
    {0x3E,0x22,0x22,0x22,0x22,0x22,0x22,0x62,0x00}, /* 77: ת */
    {0x00,0x08,0x08,0x10,0x00,0x00,0x00,0x00,0x00}  /* 78: ' */
};

/* ---------------- 6 ערכות צבע כהות סביב אור ונר ---------------- */
typedef struct {
    uint16_t bg, shade, div, fg, dim, flame1, flame2, acc1, acc2, acc3;
} theme_t;

static const theme_t palettes[6] = {
    { 0x0000u, 0x0841u, 0x2945u, 0xFFFFu, 0x9CD3u, 0xFFE8u, 0xFD20u, 0x07ECu, 0xFFE0u, 0x47FFu },
    { 0x0001u, 0x0843u, 0x2189u, 0xFFFFu, 0xBDF7u, 0xFFE6u, 0xFC80u, 0x45DFu, 0xFE46u, 0x97FFu },
    { 0x0801u, 0x1023u, 0x312Au, 0xFFFFu, 0xC618u, 0xFFE8u, 0xFB20u, 0xCB7Fu, 0xFE8Au, 0x679Fu },
    { 0x0800u, 0x1041u, 0x4143u, 0xFFFFu, 0xD69Au, 0xFFF0u, 0xFC00u, 0xFC62u, 0xFFE0u, 0x57F1u },
    { 0x0801u, 0x1043u, 0x4128u, 0xFFFFu, 0xCE79u, 0xFFE8u, 0xFC40u, 0xFA56u, 0xFF2Bu, 0x67BFu },
    { 0x0002u, 0x0044u, 0x194Cu, 0xFFFFu, 0xAD55u, 0xFFE6u, 0xFC80u, 0x357Fu, 0xFE87u, 0x3FF7u }
};

static int cur_lang = 0, cur_color = 0;
static const theme_t *T(void) { return &palettes[cur_color % 6]; }

/* ---------------- גרפיקה נקייה ללא מסגרות חיצוניות ---------------- */
static void fill(int x, int y, int w, int h, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)SCR_W) w = (int)SCR_W - x;
    if (y + h > (int)SCR_H) h = (int)SCR_H - y;
    if (w > 0 && h > 0) fm1_lcd_fill_rect((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c);
}

static void draw_line_i(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = x1 - x0, dy = y1 - y0;
    int sx = (dx >= 0) ? dx : -dx, sy = (dy >= 0) ? dy : -dy;
    int steps = (sx > sy) ? sx : sy;
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; i++) fill(x0 + (dx * i) / steps, y0 + (dy * i) / steps, 1, 1, c);
}

static uint8_t map_cp(uint32_t cp) {
    if (cp >= 0x05D0u && cp <= 0x05EAu) return (uint8_t)(51u + (cp - 0x05D0u));
    if (cp >= 'a' && cp <= 'z') cp -= 32u;
    if (cp >= '0' && cp <= '9') return (uint8_t)(15u + (cp - '0'));
    if (cp >= 'A' && cp <= 'Z') return (uint8_t)(25u + (cp - 'A'));
    switch (cp) {
        case '!': return 1; case '%': return 2; case '(': return 3; case ')': return 4;
        case '+': return 5; case ',': return 6; case '-': return 7; case '.': return 8;
        case '/': return 9; case ':': return 10; case '<': return 11; case '=': return 12;
        case '>': return 13; case '?': return 14; case '\'': return 78; default: return 0;
    }
}

static int is_ltr_g(uint8_t g) { return (g >= 15 && g <= 50); }
static int is_ltr_join(uint8_t g) { return (g == 0 || g == 2 || g == 5 || g == 7 || g == 8 || g == 9); }

static void draw_glyph_sz(int x, int y, uint8_t g, uint16_t fg, int sz) {
    if (g >= 79) return;
    for (int r = 0; r < 9; r++) {
        uint8_t bits = font7x9[g][r];
        if (!bits) continue;
        int y0 = (sz == 3) ? (r * 2) : ((sz == 2) ? ((r * 3) >> 1) : r);
        int y1 = (sz == 3) ? (y0 + 2) : ((sz == 2) ? (((r + 1) * 3) >> 1) : (y0 + 1));
        int h = (y1 > y0) ? (y1 - y0) : 1;
        int c = 0;
        while (c < 7) {
            if ((bits >> (6 - c)) & 1u) {
                int s = c;
                while (c < 7 && ((bits >> (6 - c)) & 1u)) c++;
                int x0 = (sz == 3) ? (s * 2) : ((sz == 2) ? ((s * 3) >> 1) : s);
                int x1 = (sz == 3) ? (c * 2) : ((sz == 2) ? ((c * 3) >> 1) : c);
                fill(x + x0, y + y0, (x1 - x0) + 1, h, fg);
            } else c++;
        }
    }
}

static int sz_adv(int sz) { return (sz == 3) ? 16 : ((sz == 2) ? 12 : 9); }

static int decode_utf8(const char *s, uint8_t *out, int max_n) {
    int n = 0;
    const uint8_t *p = (const uint8_t *)s;
    while (*p && n < max_n) {
        uint32_t cp = 0;
        if (p[0] < 0x80u) { cp = p[0]; p += 1; }
        else if ((p[0] & 0xE0u) == 0xC0u && p[1]) { cp = ((uint32_t)(p[0] & 0x1Fu) << 6) | (uint32_t)(p[1] & 0x3Fu); p += 2; }
        else if ((p[0] & 0xF0u) == 0xE0u && p[1] && p[2]) { cp = ((uint32_t)(p[0] & 0x0Fu) << 12) | ((uint32_t)(p[1] & 0x3Fu) << 6) | (uint32_t)(p[2] & 0x3Fu); p += 3; }
        else { p += 1; continue; }
        out[n++] = map_cp(cp);
    }
    return n;
}

static int to_rtl_visual(const char *s, uint8_t *out, int max_n) {
    uint8_t tmp[48];
    int n = decode_utf8(s, tmp, max_n < 48 ? max_n : 48);
    for (int i = 0; i < n; i++) {
        uint8_t g = tmp[n - 1 - i];
        if (g == 3) g = 4; else if (g == 4) g = 3;
        else if (g == 11) g = 13; else if (g == 13) g = 11;
        out[i] = g;
    }
    int i = 0;
    while (i < n) {
        if (is_ltr_g(out[i])) {
            int j = i;
            while (j < n) {
                if (is_ltr_g(out[j])) j++;
                else if (is_ltr_join(out[j]) && j + 1 < n && is_ltr_g(out[j + 1])) j++;
                else break;
            }
            for (int a = i, b = j - 1; a < b; a++, b--) { uint8_t t = out[a]; out[a] = out[b]; out[b] = t; }
            i = j;
        } else i++;
    }
    return n;
}

static void draw_text_sz(int x_left, int x_right, int y, const char *he, const char *en, uint16_t fg, int sz) {
    uint8_t g[48];
    int adv = sz_adv(sz);
    if (cur_lang == 0) {
        int n = to_rtl_visual(he, g, 48);
        int x = x_right - n * adv; if (x < 2) x = 2;
        for (int i = 0; i < n; i++) draw_glyph_sz(x + i * adv, y, g[i], fg, sz);
    } else {
        int n = decode_utf8(en, g, 48);
        for (int i = 0; i < n; i++) draw_glyph_sz(x_left + i * adv, y, g[i], fg, sz);
    }
}

static void draw_center_sz(int cx, int y, const char *he, const char *en, uint16_t fg, int sz) {
    uint8_t g[48];
    int adv = sz_adv(sz);
    int n = (cur_lang == 0) ? to_rtl_visual(he, g, 48) : decode_utf8(en, g, 48);
    int x = cx - (n * adv) / 2; if (x < 2) x = 2;
    for (int i = 0; i < n; i++) draw_glyph_sz(x + i * adv, y, g[i], fg, sz);
}

static void int_to_str(int v, char *buf) {
    char tmp[12]; int i = 0, neg = 0;
    if (v == 0) { buf[0] = '0'; buf[1] = 0; return; }
    if (v < 0) { neg = 1; v = -v; }
    while (v > 0 && i < 10) { tmp[i++] = (char)('0' + (v % 10)); v /= 10; }
    int p = 0; if (neg) buf[p++] = '-';
    while (i > 0) buf[p++] = tmp[--i];
    buf[p] = 0;
}

static int clamp_i(int v, int lo, int hi) { if (v < lo) return lo; if (v > hi) return hi; return v; }

static void draw_knobs_dividers(void) {
    const theme_t *th = T();
    /* Shared control dock: begin directly below the main content. */
    fill(0, 151, SCR_W, 1, th->div);
}

static void draw_wick_ctrl(int idx, const char *he, const char *en, const char *v_he, const char *v_en, int pct) {
    const theme_t *th = T();
    /* A taller bottom dock fills the lower screen consistently on every page. */
    int bx = idx * 60 + 2, by = 156;
    fill(bx, by, 56, SCR_H - by, th->bg);
    draw_center_sz(bx + 28, by + 6, he, en, th->dim, 1);
    draw_center_sz(bx + 28, by + 34, v_he, v_en, th->fg, 1);

    pct = clamp_i(pct, 0, 100);
    int w_fill = (pct * 46) / 100;
    fill(bx + 5, by + 75, 46, 1, th->div);
    if (w_fill > 0) fill(bx + 5, by + 75, w_fill, 1, th->flame2);
    fill(bx + 5 + w_fill, by + 74, 3, 3, th->flame1);
}

static void draw_wk_pct(int idx, const char *he, const char *en, int v, int max_v) {
    char num[12]; int_to_str(v, num);
    draw_wick_ctrl(idx, he, en, num, num, (max_v > 0) ? ((v * 100) / max_v) : 0);
}

/* הודעה מרכזית שמציגה כל שינוי בהגדרה */
static int change_popup_ticks = 0;
static char change_desc_he[64], change_desc_en[64];
static char change_name_he[48], change_name_en[48];
static char change_value_he[32], change_value_en[32];

static void show_setting_change(const char *desc_he, const char *desc_en,
                                const char *name_he, const char *name_en,
                                const char *value_he, const char *value_en) {
    strcpy(change_desc_he, desc_he); strcpy(change_desc_en, desc_en);
    strcpy(change_name_he, name_he); strcpy(change_name_en, name_en);
    strcpy(change_value_he, value_he); strcpy(change_value_en, value_en);
    change_popup_ticks = 120;
}

static void show_setting_change_num(const char *desc_he, const char *desc_en,
                                    const char *name_he, const char *name_en, int value) {
    char num[12]; int_to_str(value, num);
    show_setting_change(desc_he, desc_en, name_he, name_en, num, num);
}

static void draw_setting_change_popup(void) {
    if (change_popup_ticks <= 0) return;
    const theme_t *th = T();
    fill(8, 61, 224, 112, th->bg);
    fill(8, 61, 224, 2, th->flame1);
    fill(8, 171, 224, 1, th->div);
    draw_center_sz(120, 76, change_desc_he, change_desc_en, th->dim, 1);
    draw_center_sz(120, 105, change_name_he, change_name_en, th->flame1, 3);
    draw_center_sz(120, 143, change_value_he, change_value_en, th->fg, 3);
}

/* ---------------- מבני נתונים: שיר Piano Roll ופריסטים ---------------- */
#define NUM_TRACKS 6
#define NUM_STEPS  16

typedef struct {
    uint8_t wave, fm_ratio, fm_depth, cutoff, res, flt_mode;
    uint8_t atk, dec, sus, rel;
    uint8_t lfo_rate, lfo_depth, lfo_tgt, chord;
    uint8_t level, glide;
} patch_t;

typedef struct { char name[12]; patch_t p; } preset_rec_t;
typedef struct { uint8_t note; uint8_t pack; } step_ev_t;
typedef struct {
    char name[12];
    uint8_t bpm, swing, mute_mask;
    uint8_t track_preset[NUM_TRACKS];
    step_ev_t steps[NUM_TRACKS][NUM_STEPS];
} song_rec_t;

/* set_step() accesses this object, so its declaration must come first. */
static song_rec_t cur_song;

static int step_len(step_ev_t ev) { int l = (int)(ev.pack & 7u); return (l < 1) ? 1 : ((l > 4) ? 4 : l); }
static void set_step(int t, int s, uint8_t note, uint8_t len) {
    if (t < 0 || t >= NUM_TRACKS || s < 0 || s >= NUM_STEPS) return;
    cur_song.steps[t][s].note = note;
    cur_song.steps[t][s].pack = (uint8_t)((25u << 3) | (clamp_i((int)len, 1, 4) & 7u));
}

/* ---------------- מנוע DSP מדויק + צליל פתיחה ---------------- */
#define SINE_N 256
static float sine_lut[SINE_N + 1];

static inline float lut_sin(float ph) {
    ph -= floorf(ph);
    float fidx = ph * (float)SINE_N;
    int i = (int)fidx;
    float frac = fidx - (float)i;
    return sine_lut[i & (SINE_N - 1)] + (sine_lut[(i + 1) & (SINE_N - 1)] - sine_lut[i & (SINE_N - 1)]) * frac;
}

static inline float poly_blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    else if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

#define MAX_VOICES 8
#define MAX_DRUMS  4
enum { E_IDLE = 0, E_ATK, E_DEC, E_SUS, E_REL };

typedef struct {
    uint8_t active, track, note, stage, fast_kill;
    uint32_t age;
    float phase, phase2, mod_phase, dt, target_dt, env, lp, bp;
} voice_t;

typedef struct {
    uint8_t active, kind, key_off, fast_kill;
    float phase, env, pitch_env;
    uint32_t lfsr;
} drum_t;

static voice_t voices[MAX_VOICES];
static drum_t drums[MAX_DRUMS];
static float last_track_dt[NUM_TRACKS];
static uint8_t track_gate_left[NUM_TRACKS];
static uint32_t v_seq = 1;

static patch_t track_patches[NUM_TRACKS];

static volatile int fx_chorus = 35, fx_dly_mix = 30, fx_dly_time = 52, fx_dly_fb = 42, fx_reverb = 28;

#define CHOR_LEN 1024
#define DLY_LEN  15360
#define REV_LEN  2048
static float chor_l[CHOR_LEN], chor_r[CHOR_LEN];
static int chor_w = 0;
static int16_t dly_l[DLY_LEN], dly_r[DLY_LEN];
static int dly_w = 0;
static float dly_lp_l = 0.0f, dly_lp_r = 0.0f;
static int16_t rev_l[REV_LEN], rev_r[REV_LEN];
static int rev_w = 0;
static uint8_t fx_clear_active = 0;
static uint32_t fx_clear_pos = 0;

static volatile int32_t scope_buf[120];
static volatile uint32_t scope_seq = 0;
static volatile int32_t live_env_stage = 0, live_lfo_vis = 0, live_rms = 0;
static volatile int ui_cur_track = 0, ui_octave = 0;
static volatile uint32_t sel_key_mask = 0, oth_key_mask = 0;
static volatile uint32_t seq_play_step = 0;
static volatile int seq_playing = 0;
static volatile int boot_sound_on = 1;
static volatile uint32_t boot_audio_samples = 0;

static const float fm_ratio_vals[6] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f };

#define NQ 256u
static uint32_t nq_buf[NQ];
static volatile uint32_t nq_w = 0, nq_r = 0, nq_overflow = 0;

static void push_ev(uint8_t type, uint8_t trk, uint8_t note) {
    uint32_t w = nq_w;
    if ((uint32_t)(w - nq_r) < NQ) {
        nq_buf[w & (NQ - 1u)] = ((uint32_t)type << 16) | ((uint32_t)trk << 8) | (uint32_t)note;
        nq_w = w + 1u;
    } else {
        nq_overflow = 1u;
    }
}

static float env_step_from_pct(int pct) {
    float s = 0.002f + ((float)pct * (float)pct) * 0.00022f;
    return 1.0f / (s * (float)FM1_AUDIO_RATE);
}

static void trigger_drum(uint8_t kind, uint8_t key_off) {
    int slot = 0; float min_e = 9.0f;
    for (int i = 0; i < MAX_DRUMS; i++) {
        if (!drums[i].active) { slot = i; break; }
        if (drums[i].env < min_e) { min_e = drums[i].env; slot = i; }
    }
    drums[slot].active = 1; drums[slot].kind = kind % 6u; drums[slot].key_off = key_off; drums[slot].fast_kill = 0;
    drums[slot].phase = 0.0f; drums[slot].env = 1.0f; drums[slot].pitch_env = 1.0f;
    if (drums[slot].lfsr == 0) drums[slot].lfsr = 0xACE1u + (uint32_t)slot * 97u;
}

static const uint8_t chord_offs[5][4] = { {0,0,0,0}, {0,4,7,0}, {0,3,7,0}, {0,5,7,0}, {0,4,7,10} };
static const uint8_t chord_cnts[5] = {1, 3, 3, 3, 4};

static void spawn_voice(uint8_t trk, uint8_t note) {
    int pick = -1; uint32_t oldest = 0xFFFFFFFFu;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].active) { pick = i; break; }
        if (voices[i].age < oldest) { oldest = voices[i].age; pick = i; }
    }
    if (pick < 0) return;
    float freq = 440.0f * powf(2.0f, ((float)note - 69.0f) / 12.0f);
    float target_dt = freq / (float)FM1_AUDIO_RATE;
    int t_idx = (trk < NUM_TRACKS) ? trk : 0;
    float start_dt = (track_patches[t_idx].glide > 0 && last_track_dt[t_idx] > 0.0f) ? last_track_dt[t_idx] : target_dt;
    last_track_dt[t_idx] = target_dt;

    voices[pick].active = 1; voices[pick].track = trk; voices[pick].note = note;
    voices[pick].stage = E_ATK; voices[pick].fast_kill = 0; voices[pick].age = v_seq++;
    voices[pick].phase = 0.0f; voices[pick].phase2 = 0.23f; voices[pick].mod_phase = 0.0f;
    voices[pick].dt = start_dt; voices[pick].target_dt = target_dt;
    voices[pick].env = 0.0f; voices[pick].lp = 0.0f; voices[pick].bp = 0.0f;
}

static const preset_rec_t factory_presets[8] = {
    {"PIANO FM",  {4, 1, 36, 78, 12, 0,  1, 52, 22, 42, 22, 10, 1, 0, 82, 0}},
    {"ACID BASS", {2, 0,  0, 32, 58, 0,  1, 38, 45, 18, 15,  0, 0, 0, 85, 25}},
    {"WARM PAD",  {5, 1, 20, 56, 22, 0, 26, 48, 80, 68, 25, 22, 1, 2, 72, 10}},
    {"FM PLUCK",  {4, 2, 55, 84, 18, 0,  1, 28,  0, 26, 30,  0, 0, 0, 78, 0}},
    {"LEAD SAW",  {2, 0,  0, 72, 35, 0,  2, 35, 85, 28, 40, 18, 1, 0, 80, 15}},
    {"BELL CHI",  {4, 4, 82, 95,  8, 0,  1, 74,  8, 72, 18,  0, 0, 0, 75, 0}},
    {"HOLLOW SQ", {3, 0,  0, 62, 28, 0,  3, 40, 72, 32, 32, 28, 2, 0, 76, 0}},
    {"PURE SIN",  {0, 0,  0, 98,  0, 0,  2, 20, 95, 25, 15,  0, 0, 0, 85, 0}},
};

#define MAX_SAVED_PRESETS 24
#define MAX_SAVED_SONGS   15 /* store slot 15 is reserved for the preset bank */
#define FLASH_TOTAL_BYTES ((int)FM1_STORE_SLOTS * (int)FM1_STORE_MAX)
#define NER_STORE_MAGIC 0x4E455231u
#define NER_STORE_VERSION 1u
#define NER_PRESET_STORE_SLOT 15u

static preset_rec_t saved_presets[MAX_SAVED_PRESETS];
static uint8_t saved_preset_used[MAX_SAVED_PRESETS];
static song_rec_t saved_songs[MAX_SAVED_SONGS];
static uint8_t saved_song_used[MAX_SAVED_SONGS];
static int storage_error = 0;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    preset_rec_t presets[MAX_SAVED_PRESETS];
    uint8_t used[MAX_SAVED_PRESETS];
} ner_preset_store_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    song_rec_t song;
} ner_song_store_t;

static void load_persistent_data(void) {
    ner_preset_store_t preset_data;
    int n = fm1_store_load(NER_PRESET_STORE_SLOT, &preset_data, (uint32_t)sizeof(preset_data));
    if (n == (int)sizeof(preset_data) &&
        preset_data.magic == NER_STORE_MAGIC &&
        preset_data.version == NER_STORE_VERSION) {
        memcpy(saved_presets, preset_data.presets, sizeof(saved_presets));
        memcpy(saved_preset_used, preset_data.used, sizeof(saved_preset_used));
        for (int i = 0; i < MAX_SAVED_PRESETS; i++) saved_preset_used[i] = saved_preset_used[i] ? 1u : 0u;
    }

    for (int i = 0; i < MAX_SAVED_SONGS; i++) {
        ner_song_store_t song_data;
        n = fm1_store_load((uint32_t)i, &song_data, (uint32_t)sizeof(song_data));
        if (n == (int)sizeof(song_data) &&
            song_data.magic == NER_STORE_MAGIC &&
            song_data.version == NER_STORE_VERSION &&
            song_data.song.bpm >= 30u && song_data.song.bpm <= 240u &&
            song_data.song.swing <= 60u) {
            saved_songs[i] = song_data.song;
            saved_song_used[i] = 1u;
        }
    }

    if (saved_song_used[0]) {
        cur_song = saved_songs[0];
        for (int t = 0; t < NUM_TRACKS; t++) {
            uint8_t pi = cur_song.track_preset[t];
            if (pi < MAX_SAVED_PRESETS && saved_preset_used[pi]) track_patches[t] = saved_presets[pi].p;
        }
    }
}

static int persist_song_slot(int slot) {
    ner_song_store_t data;
    data.magic = NER_STORE_MAGIC;
    data.version = NER_STORE_VERSION;
    data.reserved = 0;
    data.song = saved_songs[slot];
    return fm1_store_save((uint32_t)slot, &data, (uint32_t)sizeof(data));
}

static int persist_preset_bank(void) {
    ner_preset_store_t data;
    data.magic = NER_STORE_MAGIC;
    data.version = NER_STORE_VERSION;
    data.reserved = 0;
    memcpy(data.presets, saved_presets, sizeof(saved_presets));
    memcpy(data.used, saved_preset_used, sizeof(saved_preset_used));
    return fm1_store_save(NER_PRESET_STORE_SLOT, &data, (uint32_t)sizeof(data));
}

static void init_demo_song(void) {
    memset(&cur_song, 0, sizeof(cur_song));
    strcpy(cur_song.name, "NER DEMO");
    cur_song.bpm = 118; cur_song.swing = 15;
    cur_song.track_preset[0] = 4; cur_song.track_preset[1] = 1;
    cur_song.track_preset[2] = 5; cur_song.track_preset[3] = 3;
    cur_song.track_preset[4] = 0; cur_song.track_preset[5] = 2;

    for (int t = 0; t < NUM_TRACKS; t++) track_patches[t] = factory_presets[cur_song.track_preset[t]].p;
    track_patches[5].chord = 2;

    static const uint8_t ld[16] = {72,0,75,0, 79,0,75,72, 70,0,74,0, 75,0,79,0};
    static const uint8_t ldl[16]= { 2,0, 2,0,  2,0, 1, 1,  2,0, 2,0,  2,0, 2,0};
    static const uint8_t bs[16] = {36,0,36,0, 43,0,36,0, 34,0,34,0, 39,0,41,0};
    static const uint8_t bl[16] = {0,0,0,84, 0,0,79,0, 0,0,0,82, 0,0,79,0};
    static const uint8_t pk[16] = {60,67,63,67, 60,67,63,67, 58,65,62,65, 63,67,62,67};
    static const uint8_t dr[16] = {53,57,55,57, 53,57,55,59, 53,57,55,57, 53,60,55,59};
    static const uint8_t ch[16] = {48,0,0,0, 0,0,0,0, 46,0,0,0, 51,0,0,0};

    for (int s = 0; s < 16; s++) {
        if (ld[s]) set_step(0, s, ld[s], ldl[s]);
        if (bs[s]) set_step(1, s, bs[s], 2);
        if (bl[s]) set_step(2, s, bl[s], 2);
        if (pk[s]) set_step(3, s, pk[s], 1);
        if (dr[s]) set_step(4, s, dr[s], 1);
        if (ch[s]) set_step(5, s, ch[s], 4);
    }
}

void setup(void) {
    for (int i = 0; i <= SINE_N; i++) sine_lut[i] = sinf(6.2831853f * (float)i / (float)SINE_N);
    for (int i = 0; i < 8; i++) { saved_presets[i] = factory_presets[i]; saved_preset_used[i] = 1; }
    init_demo_song();
    saved_songs[0] = cur_song;
    saved_song_used[0] = 1;
    load_persistent_data();
}

static int fold_note_to_key(int midi_note, int oct) {
    int k = midi_note - 53 - oct * 12;
    while (k < 0) k += 12;
    while (k >= (int)FM1_NOTE_KEYS) k -= 12;
    return k;
}

void audio(int32_t *out, int frames) {
    static uint32_t f_cnt = 0;
    static float lfo_ph = 0.0f, chor_ph = 0.0f, seq_acc = 0.0f;
    static uint32_t boot_lfsr = 0x5A3Cu;

    if (seq_playing) {
        float sw = (float)cur_song.swing * 0.0045f;
        float base_sp = ((float)FM1_AUDIO_RATE * 15.0f) / (float)cur_song.bpm;
        float sp_step = base_sp * ((seq_play_step & 1u) ? (1.0f - sw) : (1.0f + sw));
        seq_acc += (float)frames;
        if (seq_acc >= sp_step) {
            seq_acc -= sp_step;
            uint32_t st = seq_play_step & 15u;
            for (int t = 0; t < NUM_TRACKS; t++) {
                if (track_gate_left[t] > 0) {
                    track_gate_left[t]--;
                    if (track_gate_left[t] == 0) {
                        for (int v = 0; v < MAX_VOICES; v++) {
                            if (voices[v].active && voices[v].track == (uint8_t)t && voices[v].stage != E_REL) voices[v].stage = E_REL;
                        }
                    }
                }
                if ((cur_song.mute_mask >> t) & 1u) continue;
                uint8_t nt = cur_song.steps[t][st].note;
                if (nt == 0) continue;
                if (t == 4) trigger_drum((uint8_t)((nt - 53) % 6), (uint8_t)((nt - 53) % 27));
                else {
                    for (int v = 0; v < MAX_VOICES; v++) {
                        if (voices[v].active && voices[v].track == (uint8_t)t && voices[v].stage != E_REL) voices[v].stage = E_REL;
                    }
                    int ch = track_patches[t].chord;
                    int cnt = (ch > 0 && ch < 5) ? chord_cnts[ch] : 1;
                    for (int c = 0; c < cnt; c++) spawn_voice((uint8_t)t, (uint8_t)(nt + chord_offs[ch][c]));
                    track_gate_left[t] = (uint8_t)step_len(cur_song.steps[t][st]);
                }
            }
            seq_play_step = (st + 1u) & 15u;
        }
    } else seq_acc = 0.0f;

    if (nq_overflow) {
        /* A full queue can lose a note-off. Stop all active voices safely. */
        for (int i = 0; i < MAX_VOICES; i++)
            if (voices[i].active) { voices[i].stage = E_REL; voices[i].fast_kill = 1; }
        for (int d = 0; d < MAX_DRUMS; d++)
            if (drums[d].active) drums[d].fast_kill = 1;
        for (int t = 0; t < NUM_TRACKS; t++) track_gate_left[t] = 0;
        nq_r = nq_w;
        nq_overflow = 0u;
    }

    while (nq_r != nq_w) {
        uint32_t ev = nq_buf[nq_r & (NQ - 1u)]; nq_r++;
        uint8_t tp = (uint8_t)(ev >> 16), trk = (uint8_t)((ev >> 8) & 0xFFu), nt = (uint8_t)(ev & 0x7Fu);
        if (tp == 2) {
            for (int i = 0; i < MAX_VOICES; i++) if (voices[i].active) { voices[i].stage = E_REL; voices[i].fast_kill = 1; }
            for (int d = 0; d < MAX_DRUMS; d++) if (drums[d].active) drums[d].fast_kill = 1;
            for (int t = 0; t < NUM_TRACKS; t++) track_gate_left[t] = 0;
            /* Clear effect buffers over successive audio blocks, not in one
               long interrupt-sized memset. The effect path stays bypassed
               until every old sample has been cleared. */
            fx_clear_active = 1;
            fx_clear_pos = 0;
            dly_lp_l = 0.0f; dly_lp_r = 0.0f;
        } else if (tp == 1) {
            if (trk == 4) trigger_drum((uint8_t)((nt - 53) % 6), (uint8_t)((nt - 53) % 27));
            else spawn_voice(trk, nt);
        } else {
            for (int i = 0; i < MAX_VOICES; i++) {
                if (voices[i].active && voices[i].track == trk && voices[i].note == nt && voices[i].stage != E_REL) voices[i].stage = E_REL;
            }
        }
    }

    if (fx_clear_active) {
        uint32_t end = fx_clear_pos + 128u;
        if (end > DLY_LEN) end = DLY_LEN;
        for (uint32_t i = fx_clear_pos; i < end; i++) {
            dly_l[i] = 0;
            dly_r[i] = 0;
            if (i < REV_LEN) { rev_l[i] = 0; rev_r[i] = 0; }
        }
        fx_clear_pos = end;
        if (fx_clear_pos >= DLY_LEN) { fx_clear_active = 0; fx_clear_pos = 0; }
    }

    float lfo_hz = 0.25f + (float)track_patches[0].lfo_rate * 0.11f;
    lfo_ph += (lfo_hz / (float)FM1_AUDIO_RATE) * (float)frames;
    lfo_ph -= floorf(lfo_ph);
    float lfo_s = lut_sin(lfo_ph);
    live_lfo_vis = (int32_t)(lfo_s * 100.0f);

    float chor_mix = (float)fx_chorus * 0.006f;
    float dly_mix = (float)fx_dly_mix * 0.007f;
    int dly_samp = 1764 + fx_dly_time * 135;
    float dly_fb = (float)fx_dly_fb * 0.009f;
    float rev_mix = (float)fx_reverb * 0.0055f;

    int32_t top_st = 0;
    float energy_acc = 0.0f;
    int cap_sc = ((f_cnt & 3u) == 0u);
    f_cnt++;

    for (int s = 0; s < frames; s++) {
        float mix_l = 0.0f, mix_r = 0.0f;

        if (boot_sound_on) {
            uint32_t bs = boot_audio_samples++;
            if (bs < 6000u) {
                boot_lfsr = (boot_lfsr >> 1) ^ (-(boot_lfsr & 1u) & 0xB400u);
                float nz = ((float)(boot_lfsr & 0xFFu) / 128.0f) - 1.0f;
                float env = 1.0f - (float)bs / 6000.0f;
                float sp = nz * env * env * 0.18f;
                mix_l += sp; mix_r += sp;
            }
            if (bs == 4500u) spawn_voice(0, 60);
            if (bs == 11000u) spawn_voice(0, 67);
            if (bs == 17500u) spawn_voice(0, 74);
            if (bs == 24000u) spawn_voice(0, 76);
            if (bs == 65000u) {
                for (int i = 0; i < MAX_VOICES; i++) if (voices[i].active) voices[i].stage = E_REL;
                boot_sound_on = 0;
            }
        }

        for (int v = 0; v < MAX_VOICES; v++) {
            voice_t *vc = &voices[v];
            if (!vc->active) continue;
            const patch_t *pt = &track_patches[vc->track < NUM_TRACKS ? vc->track : 0];
            if (vc->stage > top_st) top_st = vc->stage;

            if (vc->stage == E_ATK) {
                vc->env += env_step_from_pct(pt->atk);
                if (vc->env >= 1.0f) { vc->env = 1.0f; vc->stage = E_DEC; }
            } else if (vc->stage == E_DEC) {
                float sus = (float)pt->sus * 0.01f;
                vc->env -= env_step_from_pct(pt->dec);
                if (vc->env <= sus) { vc->env = sus; vc->stage = E_SUS; }
            } else if (vc->stage == E_REL) {
                vc->env -= vc->fast_kill ? 0.006f : env_step_from_pct(pt->rel);
                if (vc->env <= 0.0005f) { vc->env = 0.0f; vc->stage = E_IDLE; vc->active = 0; vc->fast_kill = 0; continue; }
            }

            if (pt->glide > 0) {
                float gr = 0.004f / (0.05f + (float)pt->glide * 0.08f);
                vc->dt += (vc->target_dt - vc->dt) * gr;
            }
            float dt = vc->dt, lfo_amt = (float)pt->lfo_depth * 0.01f;
            if (pt->lfo_tgt == 1) dt *= (1.0f + lfo_s * lfo_amt * 0.03f);
            vc->phase += dt; if (vc->phase >= 1.0f) vc->phase -= 1.0f;

            float sig = 0.0f;
            if (pt->wave == 0) sig = lut_sin(vc->phase);
            else if (pt->wave == 1) sig = (vc->phase < 0.5f) ? (4.0f * vc->phase - 1.0f) : (3.0f - 4.0f * vc->phase);
            else if (pt->wave == 2) sig = (2.0f * vc->phase - 1.0f) - poly_blep(vc->phase, dt);
            else if (pt->wave == 3) {
                sig = (vc->phase < 0.5f ? 1.0f : -1.0f) + poly_blep(vc->phase, dt);
                float t2 = vc->phase + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f;
                sig = (sig - poly_blep(t2, dt)) * 0.8f;
            } else if (pt->wave == 4) {
                float r = fm_ratio_vals[pt->fm_ratio < 6 ? pt->fm_ratio : 1];
                vc->mod_phase += dt * r; if (vc->mod_phase >= 1.0f) vc->mod_phase -= 1.0f;
                float mod = lut_sin(vc->mod_phase);
                float idx = ((float)pt->fm_depth * 0.01f) * (0.25f + 0.75f * vc->env) * 0.85f;
                if (pt->lfo_tgt == 3) idx *= (1.0f + lfo_s * lfo_amt * 0.5f);
                sig = lut_sin(vc->phase + mod * idx);
            } else {
                vc->phase2 += dt * 1.006f; if (vc->phase2 >= 1.0f) vc->phase2 -= 1.0f;
                float a = (2.0f * vc->phase - 1.0f) - poly_blep(vc->phase, dt);
                float b = (2.0f * vc->phase2 - 1.0f) - poly_blep(vc->phase2, dt * 1.006f);
                sig = (a + b) * 0.55f;
            }
            sig *= vc->env * ((float)pt->level * 0.0022f);

            float cut_n = (float)pt->cutoff * 0.01f;
            if (pt->lfo_tgt == 2) cut_n += lfo_s * lfo_amt * 0.35f;
            if (cut_n < 0.02f) cut_n = 0.02f; else if (cut_n > 0.99f) cut_n = 0.99f;
            float f_coef = 0.012f + cut_n * cut_n * 0.78f;
            float q_damp = 1.0f - (float)pt->res * 0.0095f; if (q_damp < 0.12f) q_damp = 0.12f;

            float hp = sig - vc->lp - q_damp * vc->bp;
            vc->bp += f_coef * hp; vc->lp += f_coef * vc->bp;
            float f_out = (pt->flt_mode == 0) ? vc->lp : ((pt->flt_mode == 1) ? vc->bp : hp);
            mix_l += f_out; mix_r += f_out;
        }

        for (int d = 0; d < MAX_DRUMS; d++) {
            drum_t *dm = &drums[d];
            if (!dm->active) continue;
            dm->lfsr = (dm->lfsr >> 1) ^ (-(dm->lfsr & 1u) & 0xB400u);
            float noise = ((float)(dm->lfsr & 0xFFu) / 128.0f) - 1.0f, d_out = 0.0f;
            if (dm->kind == 0) {
                /* Kick: strong low sine with a fast downward pitch sweep. */
                dm->phase += (42.0f + 165.0f * dm->pitch_env) / (float)FM1_AUDIO_RATE;
                d_out = lut_sin(dm->phase) * dm->env * 0.52f;
                dm->pitch_env *= 0.9925f;
                dm->env *= 0.99915f;
            } else if (dm->kind == 1) {
                /* Snare: sharp noise burst over a short low drum tone. */
                dm->phase += 190.0f / (float)FM1_AUDIO_RATE;
                d_out = (noise * 0.82f + lut_sin(dm->phase) * 0.38f) * dm->env * 0.42f;
                dm->env *= 0.9974f;
            } else if (dm->kind == 2) {
                /* Closed hi-hat: bright metallic partials and a very short tail. */
                dm->phase += 1.0f / (float)FM1_AUDIO_RATE;
                d_out = (noise * 0.42f
                       + lut_sin(dm->phase * 6100.0f) * 0.22f
                       + lut_sin(dm->phase * 8170.0f) * 0.18f
                       + lut_sin(dm->phase * 10300.0f) * 0.12f) * dm->env * 0.34f;
                dm->env *= 0.9885f;
            } else if (dm->kind == 3) {
                /* Open hi-hat: same metallic character as the closed hat, longer decay. */
                dm->phase += 1.0f / (float)FM1_AUDIO_RATE;
                d_out = (noise * 0.48f
                       + lut_sin(dm->phase * 6100.0f) * 0.20f
                       + lut_sin(dm->phase * 8170.0f) * 0.17f
                       + lut_sin(dm->phase * 10300.0f) * 0.13f) * dm->env * 0.34f;
                dm->env *= 0.99935f;
            } else if (dm->kind == 4) {
                /* Hand clap: several short noise bursts in quick succession. */
                dm->phase += 1.0f / (float)FM1_AUDIO_RATE;
                {
                    float t = dm->phase;
                    float burst = ((t < 0.0045f) || (t > 0.010f && t < 0.014f)
                                || (t > 0.020f && t < 0.024f) || (t > 0.030f && t < 0.034f)) ? 1.0f : 0.0f;
                    d_out = noise * burst * dm->env * 0.48f;
                }
                dm->env *= 0.9970f;
            } else {
                /* Tom: rounded mid-low tone with a noticeable downward pitch bend. */
                dm->phase += (92.0f + 155.0f * dm->pitch_env) / (float)FM1_AUDIO_RATE;
                d_out = (lut_sin(dm->phase) * 0.82f + noise * 0.08f) * dm->env * 0.42f;
                dm->pitch_env *= 0.9940f;
                dm->env *= 0.9990f;
            }
            if (dm->fast_kill) dm->env -= 0.008f;
            if (dm->env < 0.002f) { dm->active = 0; dm->fast_kill = 0; }
            mix_l += d_out; mix_r += d_out;
        }

        chor_l[chor_w] = mix_l; chor_r[chor_w] = mix_r;
        chor_ph += 0.55f / (float)FM1_AUDIO_RATE; if (chor_ph >= 1.0f) chor_ph -= 1.0f;
        float mod_c = lut_sin(chor_ph);
        float cl = chor_l[(chor_w - (320 + (int)(mod_c * 140.0f))) & (CHOR_LEN - 1)];
        float cr = chor_r[(chor_w - (320 - (int)(mod_c * 140.0f))) & (CHOR_LEN - 1)];
        chor_w = (chor_w + 1) & (CHOR_LEN - 1);
        mix_l += cl * chor_mix; mix_r += cr * chor_mix;

        if (fx_clear_active) {
            dly_l[dly_w] = 0; dly_r[dly_w] = 0;
            dly_w++; if (dly_w >= DLY_LEN) dly_w = 0;
            rev_l[rev_w] = 0; rev_r[rev_w] = 0;
            rev_w = (rev_w + 1) & (REV_LEN - 1);
        } else {
            int rd = dly_w - dly_samp; if (rd < 0) rd += DLY_LEN;
            float dl = (float)dly_l[rd] * (1.0f / 32767.0f), dr = (float)dly_r[rd] * (1.0f / 32767.0f);
            dly_lp_l += 0.35f * (dl - dly_lp_l); dly_lp_r += 0.35f * (dr - dly_lp_r);
            float w_l = mix_l + dly_lp_r * dly_fb, w_r = (mix_r * 0.5f) + dly_lp_l * dly_fb;
            if (w_l > 1.0f) w_l = 1.0f; else if (w_l < -1.0f) w_l = -1.0f;
            if (w_r > 1.0f) w_r = 1.0f; else if (w_r < -1.0f) w_r = -1.0f;
            dly_l[dly_w] = (int16_t)(w_l * 32767.0f); dly_r[dly_w] = (int16_t)(w_r * 32767.0f);
            dly_w++; if (dly_w >= DLY_LEN) dly_w = 0;
            mix_l += dl * dly_mix; mix_r += dr * dly_mix;

            float rl = ((float)rev_l[(rev_w - 743) & (REV_LEN - 1)] + (float)rev_l[(rev_w - 1399) & (REV_LEN - 1)]) * (0.5f / 32767.0f);
            float rr = ((float)rev_r[(rev_w - 911) & (REV_LEN - 1)] + (float)rev_r[(rev_w - 1613) & (REV_LEN - 1)]) * (0.5f / 32767.0f);
            float rvl = mix_l + rr * 0.48f, rvr = mix_r + rl * 0.48f;
            if (rvl > 1.0f) rvl = 1.0f; else if (rvl < -1.0f) rvl = -1.0f;
            if (rvr > 1.0f) rvr = 1.0f; else if (rvr < -1.0f) rvr = -1.0f;
            rev_l[rev_w] = (int16_t)(rvl * 32767.0f); rev_r[rev_w] = (int16_t)(rvr * 32767.0f);
            rev_w = (rev_w + 1) & (REV_LEN - 1);
            mix_l += rl * rev_mix; mix_r += rr * rev_mix;
        }

        mix_l = mix_l / (1.0f + 0.28f * fabsf(mix_l));
        mix_r = mix_r / (1.0f + 0.28f * fabsf(mix_r));
        if (mix_l > 0.94f) mix_l = 0.94f; else if (mix_l < -0.94f) mix_l = -0.94f;
        if (mix_r > 0.94f) mix_r = 0.94f; else if (mix_r < -0.94f) mix_r = -0.94f;

        energy_acc += fabsf(mix_l);
        out[2 * s] = (int32_t)(mix_l * (float)FM1_AUDIO_MAX);
        out[2 * s + 1] = (int32_t)(mix_r * (float)FM1_AUDIO_MAX);

        if (cap_sc && (s & 1) == 0 && (s >> 1) < 120) {
            int32_t sc = (int32_t)(mix_l * 64.0f);
            if (sc > 31) sc = 31; else if (sc < -31) sc = -31;
            scope_buf[s >> 1] = sc;
        }
    }

    int32_t rms = (int32_t)((energy_acc / (float)frames) * 260.0f);
    if (rms > 100) rms = 100;
    live_rms = rms;

    uint32_t sel_m = 0, oth_m = 0;
    int ct = ui_cur_track, oct = ui_octave;
    for (int v = 0; v < MAX_VOICES; v++) {
        if (!voices[v].active || voices[v].fast_kill) continue;
        int k = fold_note_to_key((int)voices[v].note, oct);
        if ((int)voices[v].track == ct) sel_m |= BIT((uint32_t)k);
        else oth_m |= BIT((uint32_t)k);
    }
    for (int d = 0; d < MAX_DRUMS; d++) {
        if (!drums[d].active || drums[d].fast_kill || drums[d].env < 0.25f) continue;
        int k = (int)drums[d].key_off % (int)FM1_NOTE_KEYS;
        if (ct == 4) sel_m |= BIT((uint32_t)k);
        else oth_m |= BIT((uint32_t)k);
    }
    sel_key_mask = sel_m; oth_key_mask = oth_m;
    live_env_stage = top_st;
    if (cap_sc) scope_seq++;
}

/* ---------------- מסכים, מדריך סינתזה (10 שיעורים), מילון ואודות ---------------- */
enum {
    SCR_BOOT = 0, SCR_LANG_PICK, SCR_GUIDE, SCR_CANDLE, SCR_MIXER,
    SCR_GLOSSARY, SCR_ABOUT, SCR_QUIZ, SCR_EDIT, SCR_ENV,
    SCR_LFO, SCR_FX, SCR_SEQ, SCR_SAVE, SCR_GLO, SCR_ARP
};

typedef struct {
    const char *t_he, *l1_he, *l2_he, *l3_he, *l4_he;
    const char *t_en, *l1_en, *l2_en, *l3_en, *l4_en;
    uint8_t jump_scr, demo_wave, demo_cut, demo_fm;
} lesson_t;

static const lesson_t synth_guide[10] = {
    {"1. מה זה סינתזה?", "צליל הוא גל רועד", "בקצב קבוע בשניה.", "המתנד VCO יוצר גל", "וממנו מעצבים הכל!",
     "1. WHAT IS SYNTH?", "SOUND COMES FROM A", "VIBRATING WAVEFORM", "CREATED BY THE VCO", "THEN SHAPED BY YOU", SCR_EDIT, 0, 90, 0},
    {"2. צורות גל VCO", "סינוס: רך ונקי.", "משולש: חם ועדין.", "מסור: עשיר וחד.", "ריבוע: אלקטרוני.",
     "2. VCO WAVEFORMS", "SINE: PURE + SOFT.", "TRI: WARM + ROUND.", "SAW: RICH + BRIGHT", "SQUARE: HOLLOW!", SCR_EDIT, 2, 95, 0},
    {"3. אפנון תדר FM", "גל מאפנן מזיז את", "מהירות הגל הנושא.", "יחס שלם נותן חום,", "גבוה יוצר פעמון!",
     "3. FM SYNTHESIS", "MODULATOR BENDS", "CARRIER SPEED.", "LOW RATIO = WARM,", "HIGH RATIO = BELL!", SCR_EDIT, 4, 92, 80},
    {"4. מסנן תדרים VCF", "חותך צלילים גבוהים", "לגוון חם ועמום.", "תהודה RES מדגישה", "את נקודת החיתוך!",
     "4. FILTER VCF", "CUTS HIGH TONES", "FOR WARMTH.", "RESONANCE BOOSTS", "THE CUTOFF POINT!", SCR_EDIT, 2, 30, 0},
    {"5. מעטפת זמן ADSR", "A כניסה, D דעיכה,", "S החזקה בלחיצה,", "R זנב בשחרור.", "קובע אופי הצליל!",
     "5. ENVELOPE ADSR", "A: RISE. D: DROP.", "S: HOLD LEVEL.", "R: FADE OUT TAIL.", "SHAPES DYNAMICS!", SCR_ENV, 5, 70, 0},
    {"6. מתנד איטי LFO", "גל איטי שמנדנד", "כפתור אחר לבד:", "ויברטו גובה, או", "גלי פילטר חיים!",
     "6. SLOW WAVE LFO", "SLOW OSCILLATOR", "MOVING A KNOB:", "PITCH VIBRATO OR", "FILTER WOBBLE!", SCR_LFO, 2, 55, 0},
    {"7. החלקה ואקורד", "GLIDE מחליק גובה", "בחיבור בין תווים.", "CHORD בונה אקורד", "שלם מקליד אחד!",
     "7. GLIDE + CHORD", "GLIDE SLIDES PITCH", "BETWEEN TWO NOTES.", "CHORD PLAYS FULL", "HARMONY ON 1 KEY!", SCR_EDIT, 5, 75, 0},
    {"8. אפקטים סטריאו", "קורוס: מכפיל רוחב", "דיליי: הדים חיים", "ריוורב: תחושה של", "חלל ואולם עמוק!",
     "8. STEREO FX", "CHORUS: WIDE MIX.", "DELAY: PING-PONG.", "REVERB: NATURAL", "ROOM AND DEPTH!", SCR_FX, 4, 80, 45},
    {"9. שיר PIANO ROLL", "ב-SEQ רואים תווים", "בציר זמן וגובה,", "עם אורך תו 1-4", "ממש כמו בקיובייס!",
     "9. PIANO ROLL DAW", "EDIT NOTES BY TIME", "AND PITCH LIKE A", "DAW WITH LEN 1-4", "ACROSS 6 TRACKS!", SCR_SEQ, 2, 75, 0},
    {"10. סדנת מתכונים", "באס: מסור+חיתוך30", "פד: סופר+כניסה 35", "פעמון: FM יחס 4,", "עומק 80 ודיליי!",
     "10. SOUND RECIPES", "BASS: SAW + CUT30.", "PAD: SUP + ATK 35.", "BELL: FM RATIO 4,", "DEPTH 80 + DELAY!", SCR_CANDLE, 4, 85, 80},
};

typedef struct {
    const char *t_he, *l1_he, *l2_he;
    const char *t_en, *l1_en, *l2_en;
    uint8_t jump_scr;
} gloss_item_t;

static const gloss_item_t glossary[12] = {
    {"1. מתנד VCO", "מנוע שמייצר את גל", "הקול הראשוני.", "1. VCO WAVE", "MAIN SOURCE CREATING", "THE RAW SOUND WAVE.", SCR_EDIT},
    {"2. אפנון FM", "גל מאפנן משנה את", "מהירות הגל הנושא.", "2. FM SYNTH", "MODULATOR BENDS THE", "CARRIER FREQUENCY.", SCR_EDIT},
    {"3. מסנן VCF", "חותך תדרים גבוהים", "לעיצוב בהירות וחום.", "3. FILTER VCF", "CUTS HIGH TONES FOR", "WARMTH AND CLARITY.", SCR_EDIT},
    {"4. תהודה RES", "מדגישה את נקודת", "החיתוך לצליל חד.", "4. RESONANCE", "BOOSTS FREQUENCIES", "AT FILTER CUTOFF.", SCR_EDIT},
    {"5. מעטפת ADSR", "מעצבת עוצמה בזמן:", "כניסה, דעיכה, שחרור", "5. ENV ADSR", "SHAPES VOLUME OVER", "TIME: ATK DEC SUS REL", SCR_ENV},
    {"6. מתנד LFO", "גל איטי שמנדנד", "כפתור אחר בקצב.", "6. LFO MOTION", "SLOW WAVE MOVING A", "KNOB AUTOMATICALLY.", SCR_LFO},
    {"7. קורוס", "מכפיל צליל ברוחב", "בין ימין ושמאל.", "7. CHORUS", "DOUBLES SOUND WITH", "WIDE STEREO SHIFT.", SCR_FX},
    {"8. דיליי", "מקליט צליל ומחזיר", "הדים סטריאופונים.", "8. DELAY", "RECORDS SOUND AND", "BOUNCES STEREO ECHO.", SCR_FX},
    {"9. ריוורב", "מדמה החזרי קול", "מחדר או אולם.", "9. REVERB", "SIMULATES ROOM SIZE", "AND NATURAL SPACE.", SCR_FX},
    {"10. החלקה", "מחליקה גובה צליל", "במעבר בין תווים.", "10. GLIDE", "SLIDES PITCH SMOOTH", "FROM NOTE TO NOTE.", SCR_EDIT},
    {"11. פיאנו רול", "עורך תווים ואורך", "בציר זמן וגובה.", "11. PIANO ROLL", "EDITS NOTES BY TIME", "PITCH AND LENGTH.", SCR_SEQ},
    {"12. POLYBLEP", "החלקה לקצוות גל", "למניעת רעש דיגיטלי", "12. POLYBLEP", "SMOOTHS WAVE EDGES", "FOR CLEAN HIGHS.", SCR_EDIT},
};

static int cur_screen = SCR_BOOT;
static uint32_t boot_tick = 0;
static int lang_cursor = 0;
static int guide_page = 0, gloss_idx = 0, about_page = 0;
static int edit_subpage = 0, glo_subpage = 0, seq_subpage = 0;
static int cur_track = 0, seq_edit_step = 0, roll_cursor_note = 60, roll_base_note = 55;
static int save_type = 0, save_slot = 0, cur_preset_idx = 0;
static int octave = 0, arp_mode = 0, cur_scale = 0, arp_bpm = 120, rec_armed = 0;

static int quiz_q = 0, quiz_ans = 0, quiz_pick = 0, quiz_score = 0, quiz_active = 0;
static patch_t quiz_saved_patch;
static int quiz_saved_dly = 30, quiz_play_timer = 0;

static int led_press_mode = 1, led_idle_anim = 0, led_base_dim = 0;
static uint8_t key_trail[27], idle_spark[27];
static int ripple_pos = -1;
static uint32_t ripple_age = 99, last_key_act_tick = 0, prev_sel_mask = 0;

static int slide_dir = 0, slide_step = 0;
static int dirty_all = 1, dirty_body = 1;
static uint32_t prev_hw_notes = 0, shown_btn_leds = 0xFFFFFFFFu, shown_note_leds = 0xFFFFFFFFu;
static uint8_t key_ch_notes[27][4], key_ch_cnt[27], key_ch_track[27];
static uint8_t midi_note_tracks[16][128];
static uint32_t last_scope_seq = 0, last_step_drawn = 99, loop_ticks = 0;
static int arp_step = 0, arp_last_midi = -1;
static uint8_t last_rnd_midi = 60, last_played_midi = 60;
static uint32_t prng_state = 0x13572468u;

static uint32_t rng_next(void) {
    uint32_t x = prng_state ^ (loop_ticks * 2654435761u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    prng_state = x ? x : 0x9E3779B9u;
    return prng_state;
}

static void start_slide(int dir) { (void)dir; slide_dir = 0; slide_step = 0; dirty_all = 1; }

static const uint8_t scales[6][8] = {
    {0, 2, 3, 5, 7, 8, 10, 12}, {0, 2, 4, 5, 7, 9, 11, 12},
    {0, 3, 5, 7, 10, 12, 15, 17}, {0, 3, 5, 6, 7, 10, 12, 15},
    {0, 1, 4, 5, 7, 8, 10, 12}, {0, 2, 3, 5, 7, 9, 10, 12}
};

static void leave_quiz_if_needed(void) {
    if (quiz_active) { track_patches[0] = quiz_saved_patch; fx_dly_mix = quiz_saved_dly; quiz_active = 0; }
}

static void play_quiz_sound(void) {
    if (!quiz_active) { quiz_saved_patch = track_patches[0]; quiz_saved_dly = fx_dly_mix; quiz_active = 1; }
    patch_t p = factory_presets[7].p;
    p.cutoff = 90; p.res = 10; p.atk = 2; p.dec = 35; p.sus = 70; p.rel = 30;
    p.chord = 0; p.glide = 0; p.lfo_tgt = 0; fx_dly_mix = 0;
    if (quiz_q == 0) p.wave = (quiz_ans == 0) ? 0 : ((quiz_ans == 1) ? 2 : 3);
    else if (quiz_q == 1) { p.wave = 2; p.cutoff = (quiz_ans == 0) ? 22 : 92; p.res = 35; }
    else if (quiz_q == 2) { p.wave = 2; p.cutoff = 68; if (quiz_ans == 0) { p.atk = 1; p.dec = 28; p.sus = 0; p.rel = 18; } else { p.atk = 36; p.dec = 40; p.sus = 85; p.rel = 55; } }
    else if (quiz_q == 3) { p.wave = 1; p.cutoff = 72; p.chord = (quiz_ans == 0) ? 1 : 2; }
    else if (quiz_q == 4) { if (quiz_ans == 0) { p.wave = 0; p.fm_depth = 0; } else { p.wave = 4; p.fm_ratio = 4; p.fm_depth = 80; p.sus = 15; p.rel = 65; } }
    else { p.wave = 4; p.fm_ratio = 1; p.fm_depth = 40; p.sus = 0; p.dec = 25; fx_dly_mix = (quiz_ans == 0) ? 0 : 72; }
    track_patches[0] = p;
    int cnt = (p.chord > 0) ? chord_cnts[p.chord] : 1;
    for (int c = 0; c < cnt; c++) push_ev(1, 0, (uint8_t)(60 + chord_offs[p.chord][c]));
    quiz_play_timer = 75;
    last_key_act_tick = loop_ticks;
}

static void start_quiz_question(int q) {
    quiz_q = (q + 6) % 6;
    quiz_ans = (int)(rng_next() % (uint32_t)((quiz_q == 0) ? 3 : 2));
    quiz_pick = 0;
    play_quiz_sound();
    dirty_body = 1;
}

static void randomize_synth(void) {
    patch_t *pt = &track_patches[cur_track];
    int archetype = (int)(rng_next() & 3u);
    pt->wave = (uint8_t)((rng_next() >> 4) % 6u);
    if (archetype == 1) pt->wave = 4;
    if (archetype == 2 && pt->wave == 0) pt->wave = 5;
    pt->fm_ratio = (uint8_t)((rng_next() >> 3) % 6u);
    pt->fm_depth = (uint8_t)((pt->wave == 4) ? (22u + (rng_next() % 72u)) : (rng_next() % 30u));
    pt->flt_mode = (uint8_t)((rng_next() % 5u == 0u) ? 1 : 0);
    pt->cutoff = (uint8_t)(28u + (rng_next() % 68u));
    pt->res = (uint8_t)(10u + (rng_next() % 62u));
    if (archetype == 0) { pt->atk = (uint8_t)(1u + (rng_next() % 4u)); pt->dec = (uint8_t)(22u + (rng_next() % 38u)); pt->sus = (uint8_t)(rng_next() % 30u); pt->rel = (uint8_t)(20u + (rng_next() % 40u)); }
    else if (archetype == 2) { pt->atk = (uint8_t)(18u + (rng_next() % 40u)); pt->dec = (uint8_t)(35u + (rng_next() % 40u)); pt->sus = (uint8_t)(60u + (rng_next() % 35u)); pt->rel = (uint8_t)(45u + (rng_next() % 45u)); }
    else { pt->atk = (uint8_t)(1u + (rng_next() % 8u)); pt->dec = (uint8_t)(35u + (rng_next() % 50u)); pt->sus = (uint8_t)(20u + (rng_next() % 65u)); pt->rel = (uint8_t)(25u + (rng_next() % 50u)); }
    pt->lfo_rate = (uint8_t)(15u + (rng_next() % 65u)); pt->lfo_depth = (uint8_t)(rng_next() % 45u);
    pt->lfo_tgt = (uint8_t)((rng_next() % 3u) ? (1u + (rng_next() % 3u)) : 0u);
    pt->glide = (uint8_t)((archetype == 3 && (rng_next() & 1u)) ? (10u + (rng_next() % 35u)) : 0u);
    fx_chorus = (int)(15u + (rng_next() % 55u)); fx_dly_mix = (int)(15u + (rng_next() % 45u)); fx_reverb = (int)(15u + (rng_next() % 50u));
    dirty_body = 1;
}

static void gen_drum_pattern(void) {
    for (int s = 0; s < 16; s++) {
        uint8_t n = 0;
        if ((s & 3) == 0 || ((s == 10 || s == 14) && (rng_next() % 3u == 0u))) n = 53; /* kick */
        else if (s == 4 || s == 12) n = (rng_next() % 4u == 0u) ? 58 : 54; /* tom / snare */
        else if (s & 1) n = (rng_next() % 4u == 0u) ? 56 : 55; /* open / closed hat */
        else if (rng_next() % 4u == 0u) n = (rng_next() & 1u) ? 57 : 58; /* clap / tom */
        if (n) set_step(4, s, n, 1); else cur_song.steps[4][s].note = 0;
    }
    dirty_body = 1;
}

static void gen_track_melody(void) {
    if (cur_track == 4) { gen_drum_pattern(); return; }
    int base = (cur_track == 1) ? 36 : 60;
    for (int s = 0; s < 16; s++) {
        if ((s % 2 == 0) || (rng_next() % 3u != 0u)) {
            set_step(cur_track, s, (uint8_t)(base + scales[cur_scale][rng_next() & 7u]), (uint8_t)(1 + (rng_next() % 2u)));
        } else cur_song.steps[cur_track][s].note = 0;
    }
    dirty_body = 1;
}

static void calc_storage_bytes(int *used_b, int *songs_cnt, int *presets_cnt) {
    int sc = 0, pc = 0;
    for (int i = 0; i < MAX_SAVED_SONGS; i++) if (saved_song_used[i]) sc++;
    for (int i = 0; i < MAX_SAVED_PRESETS; i++) if (saved_preset_used[i]) pc++;
    *songs_cnt = sc; *presets_cnt = pc;
    *used_b = sc * (int)sizeof(song_rec_t) + pc * (int)sizeof(preset_rec_t);
}

static void do_save_action(void) {
    if (save_type == 0) {
        int slot = clamp_i(save_slot, 0, MAX_SAVED_SONGS - 1);
        cur_song.track_preset[cur_track] = (uint8_t)cur_preset_idx;
        saved_songs[slot] = cur_song;
        saved_song_used[slot] = 1;
        storage_error = (persist_song_slot(slot) != 0);
    } else {
        int slot = clamp_i(save_slot, 0, MAX_SAVED_PRESETS - 1);
        saved_presets[slot].p = track_patches[cur_track];
        strcpy(saved_presets[slot].name, "NER SND");
        saved_preset_used[slot] = 1;
        storage_error = (persist_preset_bank() != 0);
    }
    dirty_body = 1;
}

static void do_load_action(void) {
    if (save_type == 0) {
        int slot = clamp_i(save_slot, 0, MAX_SAVED_SONGS - 1);
        if (!saved_song_used[slot]) return;
        cur_song = saved_songs[slot];
        for (int t = 0; t < NUM_TRACKS; t++) {
            uint8_t pi = cur_song.track_preset[t];
            if (pi < MAX_SAVED_PRESETS && saved_preset_used[pi]) track_patches[t] = saved_presets[pi].p;
        }
    } else {
        int slot = clamp_i(save_slot, 0, MAX_SAVED_PRESETS - 1);
        if (!saved_preset_used[slot]) return;
        track_patches[cur_track] = saved_presets[slot].p;
    }
    dirty_body = 1;
}

static void note_name(uint8_t m, char *out) {
    static const char *nm[12] = {"C","C+","D","D+","E","F","F+","G","G+","A","A+","B"};
    if (m == 0) { strcpy(out, "--"); return; }
    strcpy(out, nm[m % 12]);
    int p = (int)strlen(out);
    out[p++] = (char)('0' + (m / 12) - 1);
    out[p] = 0;
}

/* ---------------- ציורי הנר, הלהבה המגיבה ואייקונים ---------------- */
static void draw_candle_body(int cx, int top_y, int h, int w) {
    const theme_t *th = T();
    int x0 = cx - w / 2;
    fill(x0, top_y, w, h, th->fg);
    fill(x0 + w - 4, top_y, 4, h, th->dim);
    fill(x0 + 2, top_y - 2, w - 4, 2, th->flame1);
    fill(x0 + 3, top_y + 2, 4, 10, th->fg);
    fill(cx - 1, top_y - 7, 2, 6, th->div);
}

static void draw_dancing_flame(int cx, int base_y, int amp, int sway, int wave_type, int phase_t) {
    const theme_t *th = T();
    int fh = 22 + (amp * 32) / 100;
    int fw = 8 + (amp * 6) / 100;
    int tip_x = cx + sway;
    uint16_t outer_c = (wave_type == 3 || wave_type == 4) ? th->acc3 : th->flame2;

    int halo_r = 22 + (amp * 24) / 100;
    for (int i = 0; i < 36; i++) {
        float a = (float)i * 0.02777f;
        float mod = lut_sin((float)i * 0.166f + (float)phase_t * 0.06f);
        int rr = halo_r + (int)(mod * (3.0f + (float)amp * 0.08f));
        int hx = cx + (int)(lut_sin(a) * (float)rr);
        int hy = (base_y - fh / 2) + (int)(lut_sin(a + 0.25f) * (float)(rr * 3 / 4));
        fill(hx, hy, 2, 2, (i & 1) ? outer_c : th->flame1);
    }

    for (int dy = 0; dy < fh; dy++) {
        int frac = (dy * 100) / fh;
        int w_row = (frac < 30) ? ((fw * (frac + 15)) / 45) : ((fw * (100 - frac)) / 70);
        if (w_row < 1) w_row = 1;
        int rx = cx + ((tip_x - cx) * frac) / 100;
        fill(rx - w_row, base_y - dy, w_row * 2 + 1, 1, outer_c);
        if (dy > 2 && dy < (fh * 7) / 10) {
            int iw = (w_row * 2) / 3;
            if (iw >= 1) fill(rx - iw, base_y - dy, iw * 2 + 1, 1, th->flame1);
        }
        if (dy > 3 && dy < fh / 2) {
            int cw = w_row / 3;
            fill(rx - cw, base_y - dy, cw * 2 + 1, 1, th->fg);
        }
    }

    if (amp > 12) {
        for (int sp = 0; sp < 3; sp++) {
            int sy = base_y - fh - 6 - ((phase_t * 2 + sp * 13) % 24);
            int sx = tip_x + (int)(lut_sin((float)(phase_t + sp * 7) * 0.1f) * 8.0f);
            fill(sx, sy, 2, 2, th->flame1);
        }
    }
}

static void draw_boot_screen(void) {
    const theme_t *th = T();
    fill(0, 0, SCR_W, SCR_H, th->bg);

    if (boot_tick < 110u) {
        draw_candle_body(120, 148, 56, 22);
        int amp = (boot_tick > 30u) ? (int)((boot_tick - 30u) / 2u) : 5;
        draw_dancing_flame(120, 140, amp, 0, 0, (int)boot_tick);
    } else if (boot_tick < 250u) {
        draw_candle_body(120, 142, 46, 20);
        draw_dancing_flame(120, 134, 60, 0, 0, (int)boot_tick);
        int rad = (int)((boot_tick - 110u) * 9u) / 10;
        for (int dir = 0; dir < 8; dir++) {
            float ba = (float)dir * 0.125f;
            for (int r = 18; r < rad && r < 115; r += 3) {
                float w = lut_sin((float)r * 0.04f - (float)boot_tick * 0.05f) * 0.08f;
                int px = 120 + (int)(lut_sin(ba + w) * (float)r);
                int py = 112 + (int)(lut_sin(ba + 0.25f + w) * (float)r);
                fill(px, py, 2, 2, (dir & 1) ? th->acc3 : th->flame1);
            }
        }
    } else {
        draw_candle_body(120, 82, 34, 16);
        draw_dancing_flame(120, 74, 48, (int)(lut_sin((float)boot_tick * 0.06f) * 2.0f), 0, (int)boot_tick);
        for (int i = 0; i < 48; i++) {
            float a = (float)i / 48.0f;
            float r = 38.0f + lut_sin(a * 6.0f + (float)boot_tick * 0.08f) * 4.5f;
            int px = 120 + (int)(lut_sin(a) * r);
            int py = 66 + (int)(lut_sin(a + 0.25f) * r);
            fill(px, py, 2, 2, (i & 1) ? th->flame1 : th->acc3);
        }
        draw_center_sz(120, 134, "נר", "נר", th->flame1, 3);
        draw_center_sz(120, 164, "NER", "NER", th->acc3, 3);
        draw_center_sz(120, 198, "אור הסינתזה", "SYNTH OF LIGHT", th->dim, 2);
    }
}

static void draw_header_emblem(int bat) {
    const theme_t *th = T();
    /* Keep the candle on the outside edge: left in Hebrew, right in English. */
    int candle_x = (cur_lang == 0) ? 8 : 226;
    int flame_x = candle_x + 2;
    int bars_x = (cur_lang == 0) ? 18 : 214;

    fill(candle_x, 12, 6, 11, th->fg);
    fill(flame_x, 6, 2, 5, th->flame2);
    fill(flame_x, 8, 2, 3, th->flame1);
    int bars = (bat == 4) ? 3 : ((bat < 0) ? 3 : clamp_i(bat + 1, 1, 3));
    for (int i = 0; i < 3; i++)
        fill(bars_x + i * 3, 18, 2, 5,
             (i < bars) ? ((bat == 4) ? th->acc3 : th->acc1) : th->div);
}

static void draw_scope_clean(int x, int y, int w, int h) {
    const theme_t *th = T();
    fill(x, y, w, h, th->bg);
    int cy = y + h / 2;
    int cols = w / 2; if (cols > 120) cols = 120;
    int lim = h / 2 - 2;
    for (int i = 0; i < cols; i++) {
        int yo = scope_buf[i];
        if (yo > lim) yo = lim; else if (yo < -lim) yo = -lim;
        fill(x + i * 2, cy - yo, 2, 2, th->acc3);
    }
}

static void draw_piano_roll(void) {
    const theme_t *th = T();
    static const int is_blk[12] = {0,1,0,1,0,0,1,0,1,0,1,0};
    int py0 = 39, row_h = 9, gx0 = 28, cw = 13;

    fill(0, 28, SCR_W, 11, th->bg);
    char info[24], num[8];
    strcpy(info, "T"); int_to_str(cur_track + 1, num); strcat(info, num);
    strcat(info, rec_armed ? " REC " : (seq_playing ? " PLAY " : " STOP "));
    note_name((uint8_t)roll_cursor_note, num); strcat(info, num);
    draw_text_sz(6, 234, 29, info, info, rec_armed ? th->flame2 : th->acc1, 1);

    for (int r = 0; r < 12; r++) {
        int midi = roll_base_note + (11 - r);
        int yy = py0 + r * row_h;
        int blk = is_blk[midi % 12];
        int is_cur_row = (midi == roll_cursor_note);

        fill(2, yy, 22, row_h - 1, is_cur_row ? th->flame1 : (blk ? th->shade : th->fg));
        if (blk && !is_cur_row) fill(14, yy, 10, row_h - 1, th->bg);
        fill(gx0, yy, 16 * cw, row_h - 1, is_cur_row ? th->shade : (blk ? th->bg : th->shade));
        if (!blk && !is_cur_row) fill(gx0, yy + row_h - 1, 16 * cw, 1, th->div);
        for (int b = 0; b < 16; b += 4) fill(gx0 + b * cw, yy, 1, row_h, th->div);
    }

    for (int s = 0; s < 16; s++) {
        uint8_t nt = cur_song.steps[cur_track][s].note;
        if (nt == 0 || nt < roll_base_note || nt > roll_base_note + 11) continue;
        int r = 11 - ((int)nt - roll_base_note);
        int len = step_len(cur_song.steps[cur_track][s]);
        if (s + len > 16) len = 16 - s;
        int yy = py0 + r * row_h + 1, xx = gx0 + s * cw + 1, bw = len * cw - 2;
        fill(xx, yy, bw, row_h - 3, (s == seq_edit_step) ? th->flame1 : th->acc1);
        fill(xx, yy, 3, row_h - 3, th->fg);
    }

    int cur_r = clamp_i(11 - (roll_cursor_note - roll_base_note), 0, 11);
    int cx = gx0 + seq_edit_step * cw, cy = py0 + cur_r * row_h;
    fill(cx, cy, cw, 1, th->flame2);
    fill(cx, cy + row_h - 2, cw, 1, th->flame2);
    fill(cx, cy, 1, row_h - 1, th->flame2);
    fill(cx + cw - 1, cy, 1, row_h - 1, th->flame2);

    if (seq_playing) fill(gx0 + (int)(seq_play_step & 15u) * cw, py0, 2, 12 * row_h, th->acc3);
}

static void draw_screen(void) {
    const theme_t *th = T();

    if (cur_screen == SCR_BOOT) { draw_boot_screen(); return; }

    if (dirty_all) {
        fill(0, 0, SCR_W, SCR_H, th->bg);
        if (cur_screen != SCR_LANG_PICK) {
            draw_header_emblem(fm1_battery());
            fill(0, 27, SCR_W, 1, th->div);
            static const char *t_he[16] = {
                "נר", "שפה", "מדריך סינתזה", "נר האור", "מיקסר 6",
                "מילון", "אודות נר", "אתגר אוזן", "עריכה", "מעטפת ADSR",
                "תנועה LFO", "אפקטים FX", "פיאנו רול", "שמירה", "הגדרות", "סולמות ARP"
            };
            static const char *t_en[16] = {
                "NER", "LANGUAGE", "SYNTH GUIDE", "LIVE CANDLE", "6-TRK MIXER",
                "GLOSSARY", "ABOUT NER", "EAR QUIZ", "EDIT SYNTH", "ENV ADSR",
                "LFO MOTION", "STEREO FX", "PIANO ROLL", "SAVE BANK", "SETTINGS", "SCALES ARP"
            };
            draw_text_sz(30, 232, 5, t_he[cur_screen], t_en[cur_screen], th->flame1, 3);
        }
    }

    if (dirty_all || dirty_body) {
        if (cur_screen != SCR_LANG_PICK && cur_screen != SCR_CANDLE) {
            fill(0, 28, SCR_W, 124, th->bg);
        }

        if (cur_screen == SCR_LANG_PICK) {
            fill(0, 0, SCR_W, SCR_H, th->bg);
            draw_candle_body(120, 44, 24, 12);
            draw_dancing_flame(120, 36, 35, 0, 0, (int)loop_ticks);
            draw_center_sz(120, 78, "נר - NER", "נר - NER", th->flame1, 3);
            draw_center_sz(120, 106, "בחר שפה / LANG", "CHOOSE LANGUAGE", th->fg, 2);
            fill(14, 128, 212, 1, th->div);
            fill(120, 134, 1, 66, th->div);

            fill(12, 194, 96, 2, lang_cursor == 0 ? th->flame1 : th->div);
            draw_center_sz(60, 158, "עברית", "עברית", lang_cursor == 0 ? th->flame1 : th->dim, 3);

            fill(132, 194, 96, 2, lang_cursor == 1 ? th->acc3 : th->div);
            draw_center_sz(180, 158, "ENGLISH", "ENGLISH", lang_cursor == 1 ? th->acc3 : th->dim, 2);

            draw_center_sz(120, 214, "PLAY לאישור", "PLAY TO START", th->acc1, 2);
        } else if (cur_screen == SCR_GUIDE) {
            const lesson_t *ls = &synth_guide[guide_page];
            draw_text_sz(8, 232, 34, ls->t_he, ls->t_en, th->flame1, 2);
            fill(12, 50, 216, 1, th->div);
            draw_text_sz(8, 232, 56, ls->l1_he, ls->l1_en, th->fg, 2);
            draw_text_sz(8, 232, 76, ls->l2_he, ls->l2_en, th->fg, 2);
            draw_text_sz(8, 232, 96, ls->l3_he, ls->l3_en, th->acc3, 2);
            draw_text_sz(8, 232, 116, ls->l4_he, ls->l4_en, th->acc1, 2);
            for (int p = 0; p < 10; p++) fill(40 + p * 16, 140, 10, (p == guide_page) ? 4 : 2, (p == guide_page) ? th->flame1 : th->div);

            draw_knobs_dividers();
            draw_wk_pct(0, "שיעור", "LESSON", guide_page + 1, 10);
            draw_wick_ctrl(1, "הדגמה", "DEMO", "שמע!", "HEAR!", 100);
            draw_wick_ctrl(2, "תרגול", "TRY", "עבור", "OPEN", 50);
            draw_wick_ctrl(3, "סיום", "DONE", "לבית", "HOME", 100);
        } else if (cur_screen == SCR_CANDLE) {
            /* Clear the complete content area so expired popups cannot leave
               fragments at the sides of the candle screen. */
            fill(0, 28, SCR_W, SCR_H - 28, th->bg);

            /* Larger candle and a flame that remains clearly visible even
               when the input level is quiet. */
            draw_candle_body(120, 130, 58, 30);
            int sway = (scope_buf[0] / 3) + (live_lfo_vis / 25);
            int flame_amp = live_rms < 45 ? 45 : live_rms;
            draw_dancing_flame(120, 128, flame_amp, sway, track_patches[cur_track].wave, (int)loop_ticks);
            fill(12, 192, 216, 1, th->div);
            fill(0, 195, SCR_W, 45, th->bg);

            static const char *wv_he[6] = {"סינוס", "משולש", "מסור", "ריבוע", "FM", "סופר"};
            static const char *wv_en[6] = {"SINE", "TRI", "SAW", "SQR", "FM", "SUPER"};
            char info[24], nb[8];
            strcpy(info, "T"); int_to_str(cur_track + 1, nb); strcat(info, nb);
            strcat(info, " "); note_name(last_played_midi, nb); strcat(info, nb);
            draw_text_sz(8, 114, 198, info, info, th->acc3, 2);
            draw_text_sz(124, 232, 198, wv_he[track_patches[cur_track].wave], wv_en[track_patches[cur_track].wave], th->flame1, 2);
            draw_center_sz(120, 218, "HOME: תצוגה הבאה", "HOME: NEXT VIEW", th->dim, 2);
        } else if (cur_screen == SCR_MIXER) {
            draw_scope_clean(0, 29, 240, 60);
            fill(8, 91, 224, 1, th->div);
            for (int t = 0; t < NUM_TRACKS; t++) {
                int bx = 4 + t * 39, sel = (t == cur_track), muted = (cur_song.mute_mask >> t) & 1u;
                if (t > 0) fill(bx - 1, 96, 1, 52, th->div);
                char tn[4]; tn[0] = (t == 4) ? 'D' : 'T'; tn[1] = (char)('1' + t); tn[2] = 0;
                if (sel) fill(bx + 15, 95, 6, 2, th->flame1);
                draw_center_sz(bx + 18, 99, tn, tn, sel ? th->flame1 : th->dim, 2);
                fill(bx + 17, 119, 2, 25, th->div);
                int lv = (t == 4) ? 20 : ((track_patches[t].level * 24) / 100);
                int cy = 143 - lv;
                if (!muted) fill(bx + 16, cy, 4, 144 - cy, sel ? th->flame2 : th->acc1);
                fill(bx + 13, cy - 2, 10, 4, muted ? th->div : th->flame1);
            }
            draw_knobs_dividers();
            draw_wk_pct(0, "ערוץ", "TRK", cur_track + 1, 6);
            {
                char bpm_num[12]; int_to_str(cur_song.bpm, bpm_num);
                int bpm_pct = clamp_i(((int)cur_song.bpm - 60) * 100 / 120, 0, 100);
                draw_wick_ctrl(1, "קצב", "BPM", bpm_num, bpm_num, bpm_pct);
            }
            draw_wk_pct(2, "חיתוך", "CUT", track_patches[cur_track].cutoff, 100);
            draw_wk_pct(3, "הד", "DLY", fx_dly_mix, 100);
        } else if (cur_screen == SCR_GLOSSARY) {
            const gloss_item_t *gi = &glossary[gloss_idx];
            draw_text_sz(8, 232, 36, gi->t_he, gi->t_en, th->flame1, 3);
            fill(12, 60, 216, 1, th->div);
            draw_text_sz(8, 232, 70, gi->l1_he, gi->l1_en, th->fg, 2);
            draw_text_sz(8, 232, 92, gi->l2_he, gi->l2_en, th->acc3, 2);
            draw_text_sz(8, 232, 122, "סובב KNOB 3 לתרגול!", "TURN KNOB 3 TO TRY!", th->acc1, 2);

            draw_knobs_dividers();
            draw_wk_pct(0, "מושג", "ITEM", gloss_idx + 1, 12);
            draw_wick_ctrl(1, "שפה", "LANG", cur_lang == 0 ? "עברית" : "EN", cur_lang == 0 ? "HE" : "EN", cur_lang ? 100 : 0);
            draw_wick_ctrl(2, "תרגל", "TRY", "עבור", "OPEN", 50);
            draw_wick_ctrl(3, "חידון", "QUIZ", "שחק", "PLAY", 100);
        } else if (cur_screen == SCR_ABOUT) {
            if (about_page == 0) {
                draw_text_sz(8, 232, 34, "אודות קושחת נר", "ABOUT NER SYNTH", th->flame1, 2);
                fill(12, 52, 216, 1, th->div);
                draw_text_sz(8, 232, 60, "מטרה: להדליק אור", "GOAL: LIGHT UP THE", th->fg, 2);
                draw_text_sz(8, 232, 82, "ולהפוך סינתזה", "ART OF SYNTHESIS", th->fg, 2);
                draw_text_sz(8, 232, 104, "ליצירה קלה ונגישה", "IN AN EASY VISUAL", th->acc3, 2);
                draw_text_sz(8, 232, 126, "בעברית ובאנגלית!", "HEBREW + ENG TOOL!", th->acc1, 2);
            } else {
                draw_text_sz(8, 232, 34, "יכולות המערכת:", "SYSTEM FEATURES:", th->flame1, 2);
                fill(12, 52, 216, 1, th->div);
                draw_text_sz(8, 232, 60, "6 ערוצים + רול DAW", "6-TRK PIANO ROLL", th->fg, 2);
                draw_text_sz(8, 232, 82, "8 קולות POLYBLEP", "8-VOICES+FM+SVF", th->acc3, 2);
                draw_text_sz(8, 232, 104, "אפקטים סטריאו 32B", "STEREO FX ENGINE", th->acc1, 2);
                draw_text_sz(8, 232, 126, "גרסה 2.0 נר", "NER FIRMWARE V2.0", th->dim, 2);
            }
            draw_knobs_dividers();
            draw_wk_pct(0, "דף", "PAGE", about_page + 1, 2);
            draw_wick_ctrl(1, "מדריך", "GUIDE", "פתח", "OPEN", 50);
            draw_wick_ctrl(2, "נר חי", "CANDLE", "עבור", "VIEW", 100);
            draw_wick_ctrl(3, "שפה", "LANG", cur_lang == 0 ? "עברית" : "EN", cur_lang == 0 ? "HE" : "EN", cur_lang ? 100 : 0);
        } else if (cur_screen == SCR_QUIZ) {
            static const char *q_he[6] = {
                "איזה גל נשמע?", "מה מצב הפילטר?", "איזו מעטפת זו?",
                "איזה אקורד זה?", "האם FM פעיל?", "האם דיליי פועל?"
            };
            static const char *q_en[6] = {
                "WHICH WAVEFORM?", "HOW IS THE FILTER?", "WHICH ENVELOPE?",
                "WHICH CHORD?", "IS FM ACTIVE?", "IS DELAY ON?"
            };
            static const char *ans_he[6][3] = {
                {"סינוס", "מסור", "ריבוע"}, {"סגור", "פתוח", ""}, {"נקישה", "פד", ""},
                {"מג'ור", "מינור", ""}, {"נקי", "פעמון", ""}, {"יבש", "עם הד", ""}
            };
            static const char *ans_en[6][3] = {
                {"SINE", "SAW", "SQR"}, {"LOW", "HIGH", ""}, {"PLUCK", "PAD", ""},
                {"MAJ", "MIN", ""}, {"CLEAN", "FM", ""}, {"DRY", "DELAY", ""}
            };
            char sb[20], nb[8];
            strcpy(sb, cur_lang == 0 ? "ניקוד:" : "SCORE:"); int_to_str(quiz_score, nb); strcat(sb, nb);
            draw_text_sz(8, 232, 34, sb, sb, th->acc3, 2);
            draw_text_sz(8, 232, 60, q_he[quiz_q], q_en[quiz_q], th->flame1, 2);
            fill(14, 86, 212, 1, th->div);
            draw_center_sz(120, 102, cur_lang == 0 ? ans_he[quiz_q][quiz_pick] : ans_en[quiz_q][quiz_pick],
                           ans_en[quiz_q][quiz_pick], th->fg, 3);

            draw_knobs_dividers();
            draw_wick_ctrl(0, "שמע", "HEAR", "נגן", "PLAY", 100);
            draw_wick_ctrl(1, "תשובה", "ANS", cur_lang == 0 ? ans_he[quiz_q][quiz_pick] : ans_en[quiz_q][quiz_pick], ans_en[quiz_q][quiz_pick], (quiz_pick + 1) * 33);
            draw_wick_ctrl(2, "בדיקה", "CHK", "בדוק!", "CHK!", 50);
            draw_wick_ctrl(3, "שאלה", "NEXT", "הבא", "NEXT", 100);
        } else if (cur_screen == SCR_EDIT) {
            patch_t *pt = &track_patches[cur_track];
            static const char *wv_he[6] = {"סינוס", "משולש", "מסור", "ריבוע", "FM", "סופר"};
            static const char *wv_en[6] = {"SINE", "TRI", "SAW", "SQR", "FM", "SUPER"};
            static const char *fm_names[3] = {"LP", "BP", "HP"};
            static const char *ch_he[5] = {"כבוי", "מג'ור", "מינור", "SUS4", "7TH"};
            static const char *ch_en[5] = {"OFF", "MAJ", "MIN", "SUS4", "7TH"};

            if (edit_subpage == 0) {
                draw_scope_clean(4, 29, 232, 46);
                fill(12, 78, 216, 1, th->div);
                draw_text_sz(8, 232, 84, wv_he[pt->wave], wv_en[pt->wave], th->flame1, 3);
                draw_text_sz(10, 232, 114, "EDIT X2: אפנון FM", "EDIT X2: FM + CHORD", th->dim, 2);
                for (int i = 0; i < 64; i++) {
                    float ph = (float)i * 0.04f;
                    int yv = (pt->wave == 0 || pt->wave == 4) ? (int)(lut_sin(ph) * 14.0f) :
                             ((pt->wave == 2 || pt->wave == 5) ? (int)(((ph - floorf(ph)) * 2.0f - 1.0f) * 14.0f) :
                             (((ph - floorf(ph)) < 0.5f) ? 13 : -13));
                    fill(14 + i, 126 - yv, 2, 2, th->acc3);
                }
                draw_knobs_dividers();
                draw_wick_ctrl(0, "צורה", "WAVE", wv_he[pt->wave], wv_en[pt->wave], (pt->wave * 100) / 5);
                draw_wk_pct(1, "החלקה", "GLIDE", pt->glide, 100);
                draw_wk_pct(2, "עוצמה", "LEVEL", pt->level, 100);
                draw_wick_ctrl(3, "צליל", "RND", "אקראי!", "RND!", 100);
            } else if (edit_subpage == 1) {
                draw_text_sz(8, 232, 34, "אפנון FM ואקורד", "FM AND CHORD", th->flame1, 2);
                fill(12, 54, 216, 1, th->div);
                draw_center_sz(56, 72, "MOD", "MOD", th->flame2, 2);
                draw_line_i(86, 80, 146, 80, th->acc3);
                draw_center_sz(184, 72, "CAR", "CAR", th->acc1, 2);
                for (int i = 0; i < 84; i++) {
                    float m = lut_sin((float)i * 0.04f * fm_ratio_vals[pt->fm_ratio < 6 ? pt->fm_ratio : 1]);
                    float c = lut_sin((float)i * 0.04f + m * ((float)pt->fm_depth * 0.008f));
                    fill(36 + i * 2, 118 - (int)(c * 20.0f), 2, 2, th->flame1);
                }
                draw_knobs_dividers();
                static const uint8_t r_int[6] = {1,2,3,4,5,7};
                draw_wk_pct(0, "יחסFM", "RATIO", r_int[pt->fm_ratio < 6 ? pt->fm_ratio : 1], 7);
                draw_wk_pct(1, "עומקFM", "DEPTH", pt->fm_depth, 100);
                draw_wick_ctrl(2, "אקורד", "CHORD", ch_he[pt->chord], ch_en[pt->chord], (pt->chord * 100) / 4);
                draw_wick_ctrl(3, "צליל", "RND", "אקראי!", "RND!", 100);
            } else {
                draw_text_sz(8, 232, 34, "מסנן תדרים VCF", "FILTER VCF", th->acc3, 2);
                draw_text_sz(8, 60, 34, fm_names[pt->flt_mode], fm_names[pt->flt_mode], th->flame1, 2);
                fill(12, 54, 216, 1, th->div);
                int cx = 44 + (pt->cutoff * 136) / 100;
                int rh = (pt->res * 38) / 100;
                if (pt->flt_mode == 0) {
                    draw_line_i(20, 112, cx, 112, th->acc3);
                    draw_line_i(cx, 112, cx, 112 - rh, th->flame1);
                    draw_line_i(cx, 112 - rh, cx + 30, 140, th->flame2);
                } else if (pt->flt_mode == 1) {
                    draw_line_i(20, 140, cx, 108 - rh, th->acc3);
                    draw_line_i(cx, 108 - rh, 220, 140, th->flame2);
                } else {
                    draw_line_i(cx - 30, 140, cx, 112 - rh, th->flame2);
                    draw_line_i(cx, 112 - rh, 220, 112, th->acc3);
                }
                fill(cx - 3, 112 - rh - 3, 6, 6, th->flame1);
                draw_knobs_dividers();
                draw_wick_ctrl(0, "סוג", "MODE", fm_names[pt->flt_mode], fm_names[pt->flt_mode], (pt->flt_mode * 100) / 2);
                draw_wk_pct(1, "חיתוך", "CUT", pt->cutoff, 100);
                draw_wk_pct(2, "תהודה", "RES", pt->res, 90);
                draw_wk_pct(3, "ערוץ", "TRK", cur_track + 1, 6);
            }
        } else if (cur_screen == SCR_ENV) {
            patch_t *pt = &track_patches[cur_track];
            fill(14, 90, 212, 1, th->div);
            int x0 = 16, yb = 138, yt = 42;
            int ax = x0 + 10 + (pt->atk * 40) / 100, dx = ax + 10 + (pt->dec * 40) / 100;
            int sy = yb - ((pt->sus * (yb - yt)) / 100), sx = dx + 44, rx = sx + 10 + (pt->rel * 44) / 100;
            for (int i = 0; i <= 32; i++) {
                int p1x = x0 + ((ax - x0) * i) / 32, p1y = yb - (((yb - yt) * i) / 32);
                int p2x = ax + ((dx - ax) * i) / 32, p2y = yt + (((sy - yt) * i) / 32);
                int p3x = sx + ((rx - sx) * i) / 32, p3y = sy + (((yb - sy) * i) / 32);
                fill(p1x, p1y, 1, yb - p1y, th->shade);
                fill(p2x, p2y, 1, yb - p2y, th->shade);
                fill(p3x, p3y, 1, yb - p3y, th->shade);
                fill(p1x, p1y, 3, 3, live_env_stage == E_ATK ? th->flame1 : th->acc3);
                fill(p2x, p2y, 3, 3, live_env_stage == E_DEC ? th->flame1 : th->acc1);
                fill(p3x, p3y, 3, 3, live_env_stage == E_REL ? th->flame1 : th->acc3);
            }
            fill(dx, sy, sx - dx, yb - sy, th->shade);
            fill(dx, sy, sx - dx, 3, live_env_stage == E_SUS ? th->flame1 : th->fg);
            fill(ax - 3, yt - 3, 7, 7, th->flame1);
            fill(dx - 3, sy - 3, 7, 7, th->acc1);
            fill(sx - 3, sy - 3, 7, 7, th->fg);
            draw_knobs_dividers();
            draw_wk_pct(0, "כניסה", "ATK", pt->atk, 100); draw_wk_pct(1, "דעיכה", "DEC", pt->dec, 100);
            draw_wk_pct(2, "החזקה", "SUS", pt->sus, 100); draw_wk_pct(3, "שחרור", "REL", pt->rel, 100);
        } else if (cur_screen == SCR_LFO) {
            patch_t *pt = &track_patches[cur_track];
            static const char *lt_he[4] = {"כבוי", "גובה", "פילטר", "FM"};
            static const char *lt_en[4] = {"OFF", "PITCH", "CUT", "FM"};
            fill(14, 90, 212, 1, th->div);
            for (int i = 0; i < 104; i++) {
                int yv = (int)(lut_sin((float)i * 0.03f) * 34.0f);
                fill(16 + i * 2, 90 - yv, 2, 2, th->acc3);
            }
            int bx = 120 + (live_lfo_vis * 84) / 100;
            int by = 90 - (int)(lut_sin((float)(bx - 16) * 0.015f) * 34.0f);
            fill(bx - 5, by - 5, 10, 10, th->flame1);
            draw_knobs_dividers();
            draw_wk_pct(0, "מהירות", "RATE", pt->lfo_rate, 100);
            draw_wk_pct(1, "עומק", "DEPTH", pt->lfo_depth, 100);
            draw_wick_ctrl(2, "יעד", "TGT", cur_lang == 0 ? lt_he[pt->lfo_tgt] : lt_en[pt->lfo_tgt], lt_en[pt->lfo_tgt], (pt->lfo_tgt * 100) / 3);
            draw_wk_pct(3, "חיתוך", "CUT", pt->cutoff, 100);
        } else if (cur_screen == SCR_FX) {
            draw_center_sz(40, 38, "CHORUS", "CHORUS", th->acc3, 2);
            for (int i = 0; i < 20; i++) {
                fill(20 + i * 2, 88 - (int)(lut_sin((float)i * 0.1f) * 14.0f), 2, 2, th->acc3);
                fill(20 + i * 2, 94 - (int)(lut_sin((float)i * 0.1f + 0.3f) * 14.0f), 2, 2, th->acc1);
            }
            fill(80, 36, 1, 106, th->div);
            draw_center_sz(120, 38, "DELAY", "DELAY", th->flame1, 2);
            for (int e = 0; e < 4; e++) { int h = 44 - e * 9; fill(96 + e * 12, 120 - h, 7, h, (e & 1) ? th->acc3 : th->flame1); }
            fill(160, 36, 1, 106, th->div);
            draw_center_sz(200, 38, "REVERB", "REVERB", th->acc1, 2);
            for (int r = 10; r <= 28; r += 9) {
                fill(200 - r, 96 - r, r * 2, 1, th->acc1);
                fill(200 - r, 96 + r, r * 2, 1, th->acc1);
            }
            draw_knobs_dividers();
            draw_wk_pct(0, "קורוס", "CHOR", fx_chorus, 100); draw_wk_pct(1, "הד", "DLY", fx_dly_mix, 100);
            draw_wk_pct(2, "חזרות", "FB", fx_dly_fb, 85); draw_wk_pct(3, "חלל", "REV", fx_reverb, 100);
        } else if (cur_screen == SCR_SEQ) {
            draw_piano_roll();
            draw_knobs_dividers();
            if (seq_subpage == 0) {
                char nb[12]; note_name((uint8_t)roll_cursor_note, nb);
                int has = (cur_song.steps[cur_track][seq_edit_step].note == (uint8_t)roll_cursor_note);
                int len = has ? step_len(cur_song.steps[cur_track][seq_edit_step]) : 0;
                char lb[10]; if (len == 0) strcpy(lb, "OFF"); else { strcpy(lb, "L:"); lb[2] = (char)('0' + len); lb[3] = 0; }
                draw_wk_pct(0, "צעד X", "STEP X", seq_edit_step + 1, 16);
                draw_wick_ctrl(1, "גובה Y", "NOTE Y", nb, nb, ((roll_cursor_note - 36) * 100) / 48);
                draw_wick_ctrl(2, "אורך", "LEN", lb, lb, len * 25);
                draw_wk_pct(3, "ערוץ", "TRK", cur_track + 1, 6);
            } else {
                draw_wk_pct(0, "קצב", "BPM", cur_song.bpm, 180);
                draw_wk_pct(1, "סווינג", "SWING", cur_song.swing, 60);
                draw_wick_ctrl(2, "יצירה", "GEN", cur_track == 4 ? "תופים" : "מנגינה", cur_track == 4 ? "DRUMS" : "MEL", 100);
                draw_wick_ctrl(3, "מצב", "STATE", ((cur_song.mute_mask >> cur_track) & 1u) ? "מושתק" : "פעיל",
                               ((cur_song.mute_mask >> cur_track) & 1u) ? "MUTE" : "ON", ((cur_song.mute_mask >> cur_track) & 1u) ? 0 : 100);
            }
        } else if (cur_screen == SCR_SAVE) {
            int used_b = 0, sc = 0, pc = 0;
            calc_storage_bytes(&used_b, &sc, &pc);
            int free_b = FLASH_TOTAL_BYTES - used_b;
            char line1[28], num[12];
            strcpy(line1, cur_lang == 0 ? "תפוס:" : "USED:"); int_to_str(used_b, num); strcat(line1, num); strcat(line1, " B");
            draw_text_sz(10, 230, 36, line1, line1, th->fg, 2);
            strcpy(line1, cur_lang == 0 ? "פנוי:" : "FREE:"); int_to_str(free_b, num); strcat(line1, num); strcat(line1, " B");
            draw_text_sz(10, 230, 60, line1, line1, th->acc1, 2);
            fill(12, 86, 216, 1, th->div);
            int segs = (used_b * 20) / FLASH_TOTAL_BYTES; if (segs < 1) segs = 1;
            for (int g = 0; g < 20; g++) fill(14 + g * 10, 92, 8, 8, (g < segs) ? th->flame1 : th->shade);
            draw_text_sz(10, 230, 114, save_type == 0 ? "שיר: 214B" : "פריסט: 28B",
                         save_type == 0 ? "SONG: 214B" : "PRST: 28B", th->acc3, 2);
            if (storage_error) draw_text_sz(10, 230, 132, "שמירה נכשלה", "SAVE FAILED", th->flame2, 1);

            draw_knobs_dividers();
            draw_wick_ctrl(0, "סוג", "TYPE", save_type == 0 ? "שיר" : "פריסט", save_type == 0 ? "SONG" : "PRST", save_type ? 100 : 0);
            draw_wk_pct(1, "תא", "SLOT", save_slot + 1, save_type ? MAX_SAVED_PRESETS : MAX_SAVED_SONGS);
            draw_wick_ctrl(2, "שמור", "SAVE", "סובב", "TURN", 100);
            draw_wick_ctrl(3, "טען", "LOAD", "סובב", "TURN", 50);
        } else if (cur_screen == SCR_GLO) {
            static const char *cl_he[6] = {"זהב", "תכלת", "סגול", "אש", "מגנטה", "נייבי"};
            static const char *cl_en[6] = {"GOLD", "CYAN", "PURPLE", "FIRE", "PINK", "NAVY"};
            static const char *kp_he[4] = {"נקודה", "גל", "אוקטבה", "זנב"};
            static const char *kp_en[4] = {"DOT", "RIPPLE", "OCT", "TRAIL"};
            static const char *ia_he[5] = {"נושם", "ניצוץ", "סורק", "פעימה", "גשם"};
            static const char *ia_en[5] = {"WAVE", "SPARK", "SCAN", "PULSE", "RAIN"};
            static const char *dm_he[3] = {"כבוי", "חלש", "בינוני"};
            static const char *dm_en[3] = {"OFF", "LOW", "MED"};
            draw_candle_body(34, 92, 34, 16);
            draw_dancing_flame(34, 84, 42, 0, 0, (int)loop_ticks);
            if (glo_subpage == 0) {
                draw_text_sz(68, 230, 40, "שפה וצבע", "LANG + COLOR", th->flame1, 2);
                draw_text_sz(68, 230, 68, "6 צבעי אור", "6 LIGHT THEMES", th->fg, 2);
                draw_text_sz(68, 230, 100, "GLO X2: לדים", "GLO X2: LEDS", th->acc3, 2);
                draw_knobs_dividers();
                draw_wick_ctrl(0, "שפה", "LANG", cur_lang == 0 ? "עברית" : "EN", cur_lang == 0 ? "HE" : "EN", cur_lang ? 100 : 0);
                draw_wick_ctrl(1, "צבע", "COLOR", cur_lang == 0 ? cl_he[cur_color] : cl_en[cur_color], cl_en[cur_color], (cur_color * 100) / 5);
                draw_wick_ctrl(2, "אודות", "ABOUT", "פתח", "OPEN", 50);
                draw_wick_ctrl(3, "מדריך", "GUIDE", "הפעל", "RUN", 100);
            } else {
                draw_text_sz(68, 230, 40, "אנימציית לדים", "KEY LED FX", th->flame1, 2);
                draw_text_sz(68, 230, 68, "המתנה: 10 ש'", "IDLE: 10 SEC", th->acc3, 2);
                draw_text_sz(68, 230, 100, "GLO X2: ראשי", "GLO X2: MAIN", th->acc1, 2);
                draw_knobs_dividers();
                draw_wick_ctrl(0, "מקשים", "KEYS", cur_lang == 0 ? kp_he[led_press_mode] : kp_en[led_press_mode], kp_en[led_press_mode], (led_press_mode * 100) / 3);
                draw_wick_ctrl(1, "המתנה", "IDLE", cur_lang == 0 ? ia_he[led_idle_anim] : ia_en[led_idle_anim], ia_en[led_idle_anim], (led_idle_anim * 100) / 4);
                draw_wick_ctrl(2, "רקע", "DIM", cur_lang == 0 ? dm_he[led_base_dim] : dm_en[led_base_dim], dm_en[led_base_dim], (led_base_dim * 100) / 2);
                draw_wk_pct(3, "עוצמה", "LEVEL", track_patches[cur_track].level, 100);
            }
        } else if (cur_screen == SCR_ARP) {
            static const char *md_he[3] = {"כבוי", "ארפג'יו", "רנדום"};
            static const char *md_en[3] = {"OFF", "ARP", "RND"};
            static const char *sc_he[6] = {"מינור", "מג'ור", "פנט'", "בלוז", "חיג'אז", "דורי"};
            static const char *sc_en[6] = {"MINOR", "MAJOR", "PENTA", "BLUES", "HIJAZ", "DORIAN"};
            draw_text_sz(10, 230, 34, arp_mode == 2 ? "רנדום בסולם!" : (arp_mode == 1 ? "ארפג'יו!" : "בחר סולם"),
                         arp_mode == 2 ? "RND SCALE!" : (arp_mode == 1 ? "ARP ON!" : "PICK SCALE"), th->flame1, 2);
            fill(12, 54, 216, 1, th->div);
            static const int is_blk[12] = {0,1,0,1,0,0,1,0,1,0,1,0};
            static const int w_slot[12] = {0,0,1,1,2,3,3,4,4,5,5,6};
            uint16_t in_sc = 0; for (int i = 0; i < 8; i++) in_sc |= BIT((uint32_t)(scales[cur_scale][i] % 12u));
            int act_s = last_rnd_midi % 12;
            for (int s = 0; s < 12; s++) if (!is_blk[s]) {
                int kx = 58 + w_slot[s] * 18;
                fill(kx, 68, 16, 68, (arp_mode > 0 && s == act_s) ? th->flame1 : (((in_sc >> s) & 1u) ? th->acc3 : th->fg));
            }
            for (int s = 0; s < 12; s++) if (is_blk[s]) {
                int kx = 58 + w_slot[s] * 18 + 11;
                fill(kx, 68, 10, 38, (arp_mode > 0 && s == act_s) ? th->flame1 : (((in_sc >> s) & 1u) ? th->acc1 : th->bg));
            }
            draw_knobs_dividers();
            draw_wick_ctrl(0, "מצב", "MODE", cur_lang == 0 ? md_he[arp_mode] : md_en[arp_mode], md_en[arp_mode], (arp_mode * 100) / 2);
            draw_wick_ctrl(1, "סולם", "SCALE", cur_lang == 0 ? sc_he[cur_scale] : sc_en[cur_scale], sc_en[cur_scale], (cur_scale * 100) / 5);
            draw_wk_pct(2, "קצב", "BPM", arp_bpm, 200);
            draw_wick_ctrl(3, "צליל", "RND", "אקראי!", "RND!", 100);
        }
    }

    draw_setting_change_popup();
    dirty_all = 0; dirty_body = 0;
}

/* ---------------- ניהול תאורת מקלדת ---------------- */
static void update_keyboard_leds(void) {
    uint8_t bri[27];
    uint32_t sel_m = sel_key_mask | fm1_in.notes;
    uint32_t oth_m = oth_key_mask;

    uint32_t new_sel = sel_m & ~prev_sel_mask;
    if (new_sel) {
        for (int i = 0; i < (int)FM1_NOTE_KEYS; i++) {
            if (new_sel & BIT((uint32_t)i)) { ripple_pos = i; ripple_age = 0; break; }
        }
    }
    prev_sel_mask = sel_m;

    if (sel_m != 0u || oth_m != 0u || seq_playing || arp_mode > 0 || cur_screen == SCR_BOOT) {
        last_key_act_tick = loop_ticks;
    }

    for (int i = 0; i < (int)FM1_NOTE_KEYS; i++) {
        if (sel_m & BIT((uint32_t)i)) key_trail[i] = 15;
        else if ((loop_ticks & 3u) == 0u && key_trail[i] > 0) key_trail[i]--;
        bri[i] = (uint8_t)led_base_dim;
    }
    if (ripple_age < 24u && (loop_ticks % 2u == 0u)) ripple_age++;

    if ((uint32_t)(loop_ticks - last_key_act_tick) > IDLE_DELAY_TICKS) {
        if (led_idle_anim == 0) {
            float ph0 = (float)((loop_ticks >> 1) & 255u) / 256.0f;
            for (int i = 0; i < 27; i++) {
                float s = lut_sin(ph0 + (float)i * 0.06f);
                int lv = (s > 0.35f) ? 2 : ((s > -0.30f) ? 1 : 0);
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        } else if (led_idle_anim == 1) {
            if ((loop_ticks % 24u) == 0u) idle_spark[rng_next() % 27u] = 12;
            for (int i = 0; i < 27; i++) {
                if ((loop_ticks % 3u) == 0u && idle_spark[i] > 0) idle_spark[i]--;
                int lv = (idle_spark[i] >= 7) ? 2 : ((idle_spark[i] >= 2) ? 1 : 0);
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        } else if (led_idle_anim == 2) {
            int cyc = (int)((loop_ticks >> 3) % 52u), pos = (cyc < 27) ? cyc : (52 - cyc);
            for (int i = 0; i < 27; i++) {
                int d = (i > pos) ? (i - pos) : (pos - i);
                int lv = (d <= 1) ? 2 : ((d == 2) ? 1 : 0);
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        } else if (led_idle_anim == 3) {
            int rad = (int)((loop_ticks >> 3) % 16u);
            for (int i = 0; i < 27; i++) {
                int dist = (i > 13) ? (i - 13) : (13 - i), diff = (dist > rad) ? (dist - rad) : (rad - dist);
                int lv = (diff == 0) ? 2 : ((diff == 1) ? 1 : 0);
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        } else {
            if ((loop_ticks % 28u) == 0u) {
                int c = (int)(rng_next() % 27u); idle_spark[c] = 10;
                if (c > 0) idle_spark[c - 1] = 5;
                if (c < 26) idle_spark[c + 1] = 5;
            }
            for (int i = 0; i < 27; i++) {
                if ((loop_ticks % 4u) == 0u && idle_spark[i] > 0) idle_spark[i]--;
                int lv = (idle_spark[i] >= 6) ? 2 : ((idle_spark[i] >= 2) ? 1 : 0);
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        }
    } else {
        for (int i = 0; i < 27; i++) if ((oth_m & BIT((uint32_t)i)) && bri[i] < 1) bri[i] = 1;
        for (int i = 0; i < 27; i++) {
            int held = (fm1_in.notes >> i) & 1u, active_sel = (sel_m >> i) & 1u;
            if (led_press_mode == 0) { if (held || active_sel) bri[i] = 3; }
            else if (led_press_mode == 1) {
                if (held || active_sel) bri[i] = 3;
                if (ripple_pos >= 0 && ripple_age < 14u) {
                    int dist = (i > ripple_pos) ? (i - ripple_pos) : (ripple_pos - i), rad = (int)(ripple_age >> 1);
                    if (dist == rad && bri[i] < 2) bri[i] = 2;
                    else if (dist == rad - 1 && bri[i] < 1) bri[i] = 1;
                }
            } else if (led_press_mode == 2) {
                if (held || active_sel) { bri[i] = 3; if (i + 12 < 27 && bri[i + 12] < 2) bri[i + 12] = 2; if (i - 12 >= 0 && bri[i - 12] < 2) bri[i - 12] = 2; }
            } else {
                int lv = (key_trail[i] >= 11) ? 3 : ((key_trail[i] >= 6) ? 2 : ((key_trail[i] >= 1) ? 1 : 0));
                if (lv > bri[i]) bri[i] = (uint8_t)lv;
            }
        }
    }

    uint32_t ph = loop_ticks % 3u, nleds = 0;
    for (uint32_t i = 0; i < FM1_NOTE_KEYS; i++) {
        uint8_t b = bri[i];
        if ((b == 3) || (b == 2 && ph != 2u) || (b == 1 && ph == 0u)) nleds |= BIT(i);
    }
    if (nleds != shown_note_leds) {
        for (uint32_t i = 0; i < FM1_NOTE_KEYS; i++) {
            if (((nleds ^ shown_note_leds) >> i) & 1u) fm1_led_key(FM1_KEY_NOTE0 + i, (nleds >> i) & 1u);
        }
        shown_note_leds = nleds;
    }
}

static void show_knob_change(int screen, int subpage, int k) {
    patch_t *pt = &track_patches[cur_track];
    static const char *wv_he[6] = {"סינוס", "משולש", "מסור", "ריבוע", "FM", "סופר"};
    static const char *wv_en[6] = {"SINE", "TRI", "SAW", "SQR", "FM", "SUPER"};
    static const char *fm_names[3] = {"LP", "BP", "HP"};
    static const char *ch_he[5] = {"כבוי", "מג'ור", "מינור", "SUS4", "7TH"};
    static const char *ch_en[5] = {"OFF", "MAJ", "MIN", "SUS4", "7TH"};
    static const char *cl_he[6] = {"זהב", "תכלת", "סגול", "אש", "מגנטה", "נייבי"};
    static const char *cl_en[6] = {"GOLD", "CYAN", "PURPLE", "FIRE", "MAGENTA", "NAVY"};
    static const char *kp_he[4] = {"נקודה", "גל", "אוקטבה", "זנב"};
    static const char *kp_en[4] = {"DOT", "WAVE", "OCTAVE", "TRAIL"};
    static const char *ia_he[5] = {"כבוי", "ניצוץ", "סריקה", "פעימה", "אקראי"};
    static const char *ia_en[5] = {"OFF", "SPARK", "SCAN", "PULSE", "RANDOM"};
    static const char *dm_he[3] = {"כהה", "בינוני", "בהיר"};
    static const char *dm_en[3] = {"DARK", "MID", "BRIGHT"};
    static const char *md_he[3] = {"כבוי", "ארפג'יו", "רנדום"};
    static const char *md_en[3] = {"OFF", "ARPEGGIO", "RANDOM"};
    static const char *sc_he[6] = {"מינור", "מג'ור", "פנט'", "בלוז", "חיג'אז", "דורי"};
    static const char *sc_en[6] = {"MINOR", "MAJOR", "PENTA", "BLUES", "HIJAZ", "DORIAN"};
    static const char *lt_he[4] = {"כבוי", "גובה", "פילטר", "FM"};
    static const char *lt_en[4] = {"OFF", "PITCH", "FILTER", "FM"};
    static const char *lang_he[2] = {"עברית", "אנגלית"};
    static const char *lang_en[2] = {"HEBREW", "ENGLISH"};
    char label[24];

    switch (screen) {
    case SCR_LANG_PICK:
        show_setting_change("שפת התצוגה שנבחרה", "SELECTED DISPLAY LANGUAGE", "שפה", "LANGUAGE", lang_he[cur_lang ? 1 : 0], lang_en[cur_lang ? 1 : 0]);
        break;
    case SCR_CANDLE:
        if (k == 0) show_setting_change_num("בחירת ערוץ הנגינה", "SELECTS THE ACTIVE TRACK", "ערוץ", "TRACK", cur_track + 1);
        else if (k == 1) show_setting_change("צורת הגל של הצליל", "SHAPE OF THE SOUND WAVE", "צורת גל", "WAVEFORM", wv_he[pt->wave], wv_en[pt->wave]);
        else if (k == 2) show_setting_change_num("קובע את בהירות הצליל", "SETS THE SOUND BRIGHTNESS", "חיתוך פילטר", "FILTER CUTOFF", pt->cutoff);
        else show_setting_change("ערכת הצבעים של המסך", "SCREEN COLOR PALETTE", "צבע", "COLOR", cl_he[cur_color], cl_en[cur_color]);
        break;
    case SCR_MIXER:
        if (k == 0) show_setting_change_num("בחירת ערוץ לעריכה", "SELECTS THE ACTIVE TRACK", "ערוץ", "TRACK", cur_track + 1);
        else if (k == 1) show_setting_change_num("קובע את מהירות השיר", "SETS THE SONG TEMPO", "קצב BPM", "TEMPO BPM", cur_song.bpm);
        else if (k == 2) show_setting_change_num("קובע את בהירות הצליל", "SETS THE SOUND BRIGHTNESS", "חיתוך פילטר", "FILTER CUTOFF", pt->cutoff);
        else show_setting_change_num("עוצמת ההד של הצליל", "SETS THE DELAY AMOUNT", "עוצמת הד", "DELAY MIX", fx_dly_mix);
        break;
    case SCR_EDIT:
        if (subpage == 0) {
            if (k == 0) show_setting_change("צורת הגל של הצליל", "SHAPE OF THE SOUND WAVE", "צורת גל", "WAVEFORM", wv_he[pt->wave], wv_en[pt->wave]);
            else if (k == 1) show_setting_change_num("זמן ההחלקה בין תווים", "TIME TO SLIDE BETWEEN NOTES", "החלקה", "GLIDE", pt->glide);
            else if (k == 2) show_setting_change_num("עוצמת הצליל של הערוץ", "OUTPUT LEVEL OF THE TRACK", "עוצמה", "LEVEL", pt->level);
            else show_setting_change("יוצר שילוב פרמטרים חדש", "GENERATES A NEW SOUND", "צליל אקראי", "RANDOM SOUND", "נוצר", "CREATED");
        } else if (subpage == 1) {
            if (k == 0) show_setting_change_num("יחס התדר בין המפעיל לנושא", "RATIO BETWEEN FM OSCILLATORS", "יחס FM", "FM RATIO", (int[]){1,2,3,4,5,7}[pt->fm_ratio < 6 ? pt->fm_ratio : 1]);
            else if (k == 1) show_setting_change_num("עומק אפנון התדר", "DEPTH OF FREQUENCY MODULATION", "עומק FM", "FM DEPTH", pt->fm_depth);
            else if (k == 2) show_setting_change("סוג האקורד שמתווסף לצליל", "CHORD ADDED TO THE SOUND", "אקורד", "CHORD", ch_he[pt->chord], ch_en[pt->chord]);
            else show_setting_change("יוצר שילוב פרמטרים חדש", "GENERATES A NEW SOUND", "צליל אקראי", "RANDOM SOUND", "נוצר", "CREATED");
        } else {
            if (k == 0) show_setting_change("סוג מסנן התדרים", "TYPE OF FREQUENCY FILTER", "סוג מסנן", "FILTER TYPE", fm_names[pt->flt_mode], fm_names[pt->flt_mode]);
            else if (k == 1) show_setting_change_num("התדר שממנו המסנן פועל", "FREQUENCY WHERE FILTER ACTS", "חיתוך", "CUTOFF", pt->cutoff);
            else if (k == 2) show_setting_change_num("הדגשת התדר סביב החיתוך", "RESONANCE AROUND CUTOFF", "תהודה", "RESONANCE", pt->res);
            else show_setting_change_num("בחירת ערוץ הנגינה", "SELECTS THE ACTIVE TRACK", "ערוץ", "TRACK", cur_track + 1);
        }
        break;
    case SCR_ENV:
        if (k == 0) show_setting_change_num("משך העלייה לעוצמה מלאה", "TIME TO REACH FULL LEVEL", "כניסה", "ATTACK", pt->atk);
        else if (k == 1) show_setting_change_num("משך הירידה לאחר הכניסה", "TIME AFTER THE ATTACK", "דעיכה", "DECAY", pt->dec);
        else if (k == 2) show_setting_change_num("העוצמה שנשמרת בזמן הלחיצה", "LEVEL HELD WHILE KEY IS DOWN", "החזקה", "SUSTAIN", pt->sus);
        else show_setting_change_num("משך דעיכת הצליל לאחר שחרור", "TIME SOUND FADES AFTER RELEASE", "שחרור", "RELEASE", pt->rel);
        break;
    case SCR_LFO:
        if (k == 0) show_setting_change_num("מהירות התנועה המחזורית", "SPEED OF CYCLIC MODULATION", "מהירות LFO", "LFO RATE", pt->lfo_rate);
        else if (k == 1) show_setting_change_num("עומק השינוי המחזורי", "DEPTH OF CYCLIC MODULATION", "עומק LFO", "LFO DEPTH", pt->lfo_depth);
        else if (k == 2) show_setting_change("הפרמטר שעליו התנועה משפיעה", "PARAMETER AFFECTED BY LFO", "יעד LFO", "LFO TARGET", lt_he[pt->lfo_tgt], lt_en[pt->lfo_tgt]);
        else show_setting_change_num("תדר החיתוך של המסנן", "FILTER CUTOFF FREQUENCY", "חיתוך", "CUTOFF", pt->cutoff);
        break;
    case SCR_FX:
        if (k == 0) show_setting_change_num("עוצמת אפקט המקהלה", "AMOUNT OF CHORUS EFFECT", "קורוס", "CHORUS", fx_chorus);
        else if (k == 1) show_setting_change_num("עוצמת ההד של הצליל", "SETS THE DELAY AMOUNT", "עוצמת הד", "DELAY MIX", fx_dly_mix);
        else if (k == 2) show_setting_change_num("מספר החזרות של ההד", "NUMBER OF DELAY REPEATS", "משוב הד", "DELAY FEEDBACK", fx_dly_fb);
        else show_setting_change_num("עוצמת אפקט החלל", "AMOUNT OF REVERB EFFECT", "ריוורב", "REVERB", fx_reverb);
        break;
    case SCR_SEQ:
        if (subpage == 0) {
            if (k == 0) show_setting_change_num("בחירת צעד ברצף", "SELECTS THE SEQUENCER STEP", "צעד", "STEP", seq_edit_step + 1);
            else if (k == 1) { note_name((uint8_t)roll_cursor_note, label); show_setting_change("גובה התו בצעד הנבחר", "PITCH OF THE SELECTED STEP", "גובה תו", "NOTE PITCH", label, label); }
            else if (k == 2) show_setting_change_num("משך התו בצעד הנבחר", "LENGTH OF THE SELECTED NOTE", "אורך תו", "NOTE LENGTH", step_len(cur_song.steps[cur_track][seq_edit_step]));
            else show_setting_change_num("בחירת ערוץ ברצף", "SELECTS THE SEQUENCER TRACK", "ערוץ", "TRACK", cur_track + 1);
        } else {
            if (k == 0) show_setting_change_num("קובע את מהירות הרצף", "SETS THE SEQUENCER TEMPO", "קצב BPM", "TEMPO BPM", cur_song.bpm);
            else if (k == 1) show_setting_change_num("מידת ההשהיה בין פעימות", "AMOUNT OF TIMING SWING", "סווינג", "SWING", cur_song.swing);
            else if (k == 2) show_setting_change("יוצר רצף תווים אוטומטי", "GENERATES A NEW NOTE SEQUENCE", "יצירת רצף", "GENERATE SEQUENCE", "נוצר", "CREATED");
            else show_setting_change("השתקה או הפעלה של הערוץ", "MUTES OR UNMUTES THE TRACK", "מצב ערוץ", "TRACK MUTE", ((cur_song.mute_mask >> cur_track) & 1u) ? "מושתק" : "פעיל", ((cur_song.mute_mask >> cur_track) & 1u) ? "MUTED" : "ACTIVE");
        }
        break;
    case SCR_SAVE:
        if (k == 0) show_setting_change("בחירת סוג הנתון לשמירה", "CHOOSES WHAT TO SAVE", "סוג שמירה", "SAVE TYPE", save_type ? "פריסט" : "שיר", save_type ? "PRESET" : "SONG");
        else if (k == 1) show_setting_change_num("בחירת מקום השמירה", "SELECTS THE SAVE SLOT", "משבצת", "SAVE SLOT", save_slot + 1);
        else if (k == 2) show_setting_change("שמירת הנתונים שנבחרו", "SAVES THE SELECTED DATA", "שמירה", "SAVE", "בוצע", "DONE");
        else show_setting_change("טעינת הנתונים שנבחרו", "LOADS THE SELECTED DATA", "טעינה", "LOAD", "בוצע", "DONE");
        break;
    case SCR_GLO:
        if (subpage == 0) {
            if (k == 0) show_setting_change("שפת התצוגה שנבחרה", "SELECTED DISPLAY LANGUAGE", "שפה", "LANGUAGE", lang_he[cur_lang ? 1 : 0], lang_en[cur_lang ? 1 : 0]);
            else if (k == 1) show_setting_change("ערכת הצבעים של המסך", "SCREEN COLOR PALETTE", "צבע", "COLOR", cl_he[cur_color], cl_en[cur_color]);
            else show_setting_change("מעבר למסך מידע", "OPENING THE INFORMATION SCREEN", "מסך מידע", "INFO SCREEN", "נפתח", "OPENED");
        } else {
            if (k == 0) show_setting_change("אופן הדלקת נורות המקשים", "HOW KEY LIGHTS RESPOND", "תאורת מקשים", "KEY LIGHT MODE", kp_he[led_press_mode], kp_en[led_press_mode]);
            else if (k == 1) show_setting_change("האנימציה בזמן חוסר פעילות", "ANIMATION WHEN IDLE", "אנימציית המתנה", "IDLE ANIMATION", ia_he[led_idle_anim], ia_en[led_idle_anim]);
            else if (k == 2) show_setting_change("בהירות תאורת הרקע", "BACKGROUND LIGHT BRIGHTNESS", "בהירות רקע", "BACKGROUND DIM", dm_he[led_base_dim], dm_en[led_base_dim]);
            else show_setting_change_num("עוצמת הצליל הכללית של הערוץ", "OVERALL TRACK OUTPUT LEVEL", "עוצמת ערוץ", "TRACK LEVEL", pt->level);
        }
        break;
    case SCR_ARP:
        if (k == 0) show_setting_change("צורת הנגינה האוטומטית", "AUTOMATIC PLAYING MODE", "מצב ארפג'יו", "ARPEGGIATOR MODE", md_he[arp_mode], md_en[arp_mode]);
        else if (k == 1) show_setting_change("סולם התווים של הנגינה", "NOTE SCALE USED FOR PLAYBACK", "סולם", "SCALE", sc_he[cur_scale], sc_en[cur_scale]);
        else if (k == 2) show_setting_change_num("מהירות הנגינה האוטומטית", "SPEED OF AUTOMATIC PLAYBACK", "קצב BPM", "TEMPO BPM", arp_bpm);
        else show_setting_change("יוצר צליל חדש באקראי", "GENERATES A RANDOM SOUND", "צליל אקראי", "RANDOM SOUND", "נוצר", "CREATED");
        break;
    case SCR_GLOSSARY:
        if (k == 1) show_setting_change("שפת התצוגה שנבחרה", "SELECTED DISPLAY LANGUAGE", "שפה", "LANGUAGE", lang_he[cur_lang ? 1 : 0], lang_en[cur_lang ? 1 : 0]);
        else show_setting_change("הבחירה עודכנה", "SELECTION UPDATED", "בחירה", "SELECTION", "עודכן", "UPDATED");
        break;
    case SCR_GUIDE:
        if (k == 0) show_setting_change_num("בחירת שיעור במדריך", "SELECTS A GUIDE LESSON", "שיעור", "LESSON", guide_page + 1);
        else if (k == 1) show_setting_change("ניגון צליל ההדגמה", "PLAYS THE DEMONSTRATION SOUND", "הדגמה", "DEMO", "נוגן", "PLAYED");
        else show_setting_change("המעבר בוצע", "SCREEN CHANGED", "מעבר מסך", "SCREEN CHANGE", "בוצע", "DONE");
        break;
    case SCR_QUIZ:
        if (k == 1) show_setting_change_num("בחירת תשובה לחידון", "SELECTS A QUIZ ANSWER", "תשובה", "ANSWER", quiz_pick + 1);
        else show_setting_change("פעולת החידון בוצעה", "QUIZ ACTION COMPLETED", "חידון", "QUIZ", "בוצע", "DONE");
        break;
    case SCR_ABOUT:
        show_setting_change("הבחירה במסך עודכנה", "SCREEN SELECTION UPDATED", "בחירה", "SELECTION", "עודכן", "UPDATED");
        break;
    default:
        break;
    }
}

void loop(void) {
    ui_cur_track = cur_track;
    ui_octave = octave;

    if (cur_screen == SCR_BOOT) {
        boot_tick++;
        if ((boot_tick & 3u) == 0u) draw_boot_screen();
        if (boot_tick > 460u || fm1_input_edges(0) || fm1_in.notes) {
            boot_sound_on = 0; push_ev(2, 0, 0);
            cur_screen = SCR_LANG_PICK; start_slide(4);
        }
        update_keyboard_leds();
        loop_ticks++;
        return;
    }

    if (quiz_play_timer > 0) {
        quiz_play_timer--;
        if (quiz_play_timer == 0) push_ev(2, 0, 0);
    }

    int d_sel = fm1_enc_take(FM1_ENC_SELECT);
    if (d_sel != 0) {
        if (cur_screen == SCR_LANG_PICK) {
            lang_cursor = !lang_cursor; cur_lang = lang_cursor; dirty_body = 1;
            show_setting_change("שפת התצוגה שנבחרה", "SELECTED DISPLAY LANGUAGE", "שפה", "LANGUAGE",
                                cur_lang ? "אנגלית" : "עברית", cur_lang ? "ENGLISH" : "HEBREW");
        } else if (cur_screen == SCR_GUIDE) { guide_page = clamp_i(guide_page + d_sel, 0, 9); start_slide(d_sel > 0 ? 3 : 4); }
        else if (cur_screen == SCR_GLOSSARY) { gloss_idx = (gloss_idx + d_sel + 12) % 12; dirty_body = 1; }
        else if (cur_screen == SCR_QUIZ) { start_quiz_question(quiz_q + d_sel); }
        else if (cur_screen == SCR_FX) {
            fx_dly_time = clamp_i(fx_dly_time + d_sel * 4, 5, 100);
            show_setting_change_num("משך הזמן עד חזרת ההד", "TIME BEFORE THE DELAY REPEATS", "זמן הד", "DELAY TIME", fx_dly_time);
        } else {
            cur_track = (cur_track + d_sel + NUM_TRACKS) % NUM_TRACKS; dirty_body = 1;
            show_setting_change_num("בחירת ערוץ הנגינה", "SELECTS THE ACTIVE TRACK", "ערוץ", "TRACK", cur_track + 1);
        }
    }

    int d_alg = fm1_enc_take(FM1_ENC_ALGORITHM);
    if (d_alg != 0 && cur_screen == SCR_EDIT) {
        track_patches[cur_track].flt_mode = (uint8_t)((track_patches[cur_track].flt_mode + d_alg + 3) % 3);
        show_setting_change("סוג מסנן התדרים", "TYPE OF FREQUENCY FILTER", "סוג מסנן", "FILTER TYPE",
                            ((const char *[]) {"LP", "BP", "HP"})[track_patches[cur_track].flt_mode],
                            ((const char *[]) {"LP", "BP", "HP"})[track_patches[cur_track].flt_mode]);
        dirty_body = 1;
    }

    int d_pre = fm1_enc_take(FM1_ENC_PRESETS);
    if (d_pre != 0) {
        cur_preset_idx = clamp_i(cur_preset_idx + d_pre, 0, MAX_SAVED_PRESETS - 1);
        if (saved_preset_used[cur_preset_idx]) {
            track_patches[cur_track] = saved_presets[cur_preset_idx].p;
            cur_song.track_preset[cur_track] = (uint8_t)cur_preset_idx;
            show_setting_change_num("הפריסט שנבחר נטען לערוץ", "SELECTED PRESET LOADED TO TRACK", "פריסט", "PRESET", cur_preset_idx + 1);
            dirty_body = 1;
        }
    }

    for (int k = 0; k < 4; k++) {
        int d = fm1_enc_take(FM1_ENC_KNOB1 + k);
        if (d == 0) continue;
        int change_screen = cur_screen;
        int change_subpage = (cur_screen == SCR_EDIT) ? edit_subpage :
                             ((cur_screen == SCR_SEQ) ? seq_subpage :
                             ((cur_screen == SCR_GLO) ? glo_subpage : 0));
        patch_t *pt = &track_patches[cur_track];
        if (cur_screen == SCR_LANG_PICK) {
            lang_cursor = (k < 2) ? 0 : 1; cur_lang = lang_cursor; dirty_body = 1;
        } else if (cur_screen == SCR_GUIDE) {
            if (k == 0) { guide_page = clamp_i(guide_page + d, 0, 9); start_slide(d > 0 ? 3 : 4); }
            if (k == 1) {
                pt->wave = synth_guide[guide_page].demo_wave; pt->cutoff = synth_guide[guide_page].demo_cut;
                pt->fm_depth = synth_guide[guide_page].demo_fm;
                push_ev(1, (uint8_t)cur_track, 60); quiz_play_timer = 55;
            }
            if (k == 2) { cur_screen = synth_guide[guide_page].jump_scr; start_slide(2); }
            if (k == 3) { cur_screen = SCR_CANDLE; start_slide(2); }
        } else if (cur_screen == SCR_CANDLE) {
            if (k == 0) cur_track = clamp_i(cur_track + d, 0, NUM_TRACKS - 1);
            if (k == 1) pt->wave = (uint8_t)clamp_i(pt->wave + d, 0, 5);
            if (k == 2) pt->cutoff = (uint8_t)clamp_i(pt->cutoff + d * 4, 0, 100);
            if (k == 3) cur_color = (cur_color + d + 6) % 6;
            dirty_all = 1;
        } else if (cur_screen == SCR_MIXER) {
            if (k == 0) cur_track = clamp_i(cur_track + d, 0, NUM_TRACKS - 1);
            if (k == 1) cur_song.bpm = (uint8_t)clamp_i(cur_song.bpm + d * 2, 60, 180);
            if (k == 2) pt->cutoff = (uint8_t)clamp_i(pt->cutoff + d * 4, 0, 100);
            if (k == 3) fx_dly_mix = clamp_i(fx_dly_mix + d * 4, 0, 100);
            dirty_body = 1;
        } else if (cur_screen == SCR_GLOSSARY) {
            if (k == 0) { gloss_idx = (gloss_idx + d + 12) % 12; dirty_body = 1; }
            if (k == 1) { cur_lang = !cur_lang; dirty_all = 1; }
            if (k == 2) { cur_screen = glossary[gloss_idx].jump_scr; start_slide(2); }
            if (k == 3) { cur_screen = SCR_QUIZ; start_slide(2); start_quiz_question(0); }
        } else if (cur_screen == SCR_ABOUT) {
            if (k == 0) { about_page = !about_page; start_slide(3); }
            if (k == 1) { cur_screen = SCR_GUIDE; start_slide(1); }
            if (k == 2) { cur_screen = SCR_CANDLE; start_slide(1); }
            if (k == 3) { cur_lang = !cur_lang; dirty_all = 1; }
        } else if (cur_screen == SCR_QUIZ) {
            if (k == 0) play_quiz_sound();
            if (k == 1) { int n_opts = (quiz_q == 0) ? 3 : 2; quiz_pick = (quiz_pick + d + n_opts) % n_opts; dirty_body = 1; }
            if (k == 2) { if (quiz_pick == quiz_ans) quiz_score++; dirty_body = 1; }
            if (k == 3) start_quiz_question(quiz_q + 1);
        } else if (cur_screen == SCR_EDIT) {
            if (edit_subpage == 0) {
                if (k == 0) pt->wave = (uint8_t)clamp_i(pt->wave + d, 0, 5);
                if (k == 1) pt->glide = (uint8_t)clamp_i(pt->glide + d * 4, 0, 100);
                if (k == 2) pt->level = (uint8_t)clamp_i(pt->level + d * 4, 10, 100);
                if (k == 3) randomize_synth();
            } else if (edit_subpage == 1) {
                if (k == 0) pt->fm_ratio = (uint8_t)clamp_i(pt->fm_ratio + d, 0, 5);
                if (k == 1) { pt->fm_depth = (uint8_t)clamp_i(pt->fm_depth + d * 4, 0, 100); if (pt->fm_depth > 0 && pt->wave < 4) pt->wave = 4; }
                if (k == 2) pt->chord = (uint8_t)clamp_i(pt->chord + d, 0, 4);
                if (k == 3) randomize_synth();
            } else {
                if (k == 0) pt->flt_mode = (uint8_t)((pt->flt_mode + d + 3) % 3);
                if (k == 1) pt->cutoff = (uint8_t)clamp_i(pt->cutoff + d * 4, 0, 100);
                if (k == 2) pt->res = (uint8_t)clamp_i(pt->res + d * 4, 0, 90);
                if (k == 3) cur_track = (cur_track + d + NUM_TRACKS) % NUM_TRACKS;
            }
            dirty_body = 1;
        } else if (cur_screen == SCR_ENV) {
            if (k == 0) pt->atk = (uint8_t)clamp_i(pt->atk + d * 4, 0, 100);
            if (k == 1) pt->dec = (uint8_t)clamp_i(pt->dec + d * 4, 0, 100);
            if (k == 2) pt->sus = (uint8_t)clamp_i(pt->sus + d * 4, 0, 100);
            if (k == 3) pt->rel = (uint8_t)clamp_i(pt->rel + d * 4, 0, 100);
            dirty_body = 1;
        } else if (cur_screen == SCR_LFO) {
            if (k == 0) pt->lfo_rate = (uint8_t)clamp_i(pt->lfo_rate + d * 4, 0, 100);
            if (k == 1) pt->lfo_depth = (uint8_t)clamp_i(pt->lfo_depth + d * 4, 0, 100);
            if (k == 2) pt->lfo_tgt = (uint8_t)clamp_i(pt->lfo_tgt + d, 0, 3);
            if (k == 3) pt->cutoff = (uint8_t)clamp_i(pt->cutoff + d * 4, 0, 100);
            dirty_body = 1;
        } else if (cur_screen == SCR_FX) {
            if (k == 0) fx_chorus = clamp_i(fx_chorus + d * 4, 0, 100);
            if (k == 1) fx_dly_mix = clamp_i(fx_dly_mix + d * 4, 0, 100);
            if (k == 2) fx_dly_fb = clamp_i(fx_dly_fb + d * 4, 0, 85);
            if (k == 3) fx_reverb = clamp_i(fx_reverb + d * 4, 0, 100);
            dirty_body = 1;
        } else if (cur_screen == SCR_SEQ) {
            if (seq_subpage == 0) {
                if (k == 0) seq_edit_step = (seq_edit_step + d + 16) % 16;
                if (k == 1) {
                    roll_cursor_note = clamp_i(roll_cursor_note + d, 36, 84);
                    if (roll_cursor_note < roll_base_note) roll_base_note = roll_cursor_note;
                    if (roll_cursor_note > roll_base_note + 11) roll_base_note = roll_cursor_note - 11;
                }
                if (k == 2) {
                    step_ev_t *se = &cur_song.steps[cur_track][seq_edit_step];
                    int cur_l = (se->note == (uint8_t)roll_cursor_note) ? step_len(*se) : 0;
                    int nl = clamp_i(cur_l + d, 0, 4);
                    if (nl == 0) se->note = 0; else set_step(cur_track, seq_edit_step, (uint8_t)roll_cursor_note, (uint8_t)nl);
                }
                if (k == 3) cur_track = (cur_track + d + NUM_TRACKS) % NUM_TRACKS;
            } else {
                if (k == 0) cur_song.bpm = (uint8_t)clamp_i(cur_song.bpm + d * 2, 60, 180);
                if (k == 1) cur_song.swing = (uint8_t)clamp_i(cur_song.swing + d * 5, 0, 60);
                if (k == 2) gen_track_melody();
                if (k == 3) cur_song.mute_mask ^= BIT((uint32_t)cur_track);
            }
            dirty_body = 1;
        } else if (cur_screen == SCR_SAVE) {
            if (k == 0) { save_type = !save_type; save_slot = 0; }
            if (k == 1) save_slot = clamp_i(save_slot + d, 0, save_type == 0 ? MAX_SAVED_SONGS - 1 : MAX_SAVED_PRESETS - 1);
            if (k == 2) do_save_action();
            if (k == 3) do_load_action();
            dirty_body = 1;
        } else if (cur_screen == SCR_GLO) {
            if (glo_subpage == 0) {
                if (k == 0) { cur_lang = !cur_lang; dirty_all = 1; }
                if (k == 1) { cur_color = (cur_color + d + 6) % 6; dirty_all = 1; }
                if (k == 2) { cur_screen = SCR_ABOUT; start_slide(2); }
                if (k == 3) { cur_screen = SCR_GUIDE; guide_page = 0; start_slide(2); }
            } else {
                if (k == 0) led_press_mode = (led_press_mode + d + 4) % 4;
                if (k == 1) led_idle_anim = (led_idle_anim + d + 5) % 5;
                if (k == 2) led_base_dim = clamp_i(led_base_dim + d, 0, 2);
                if (k == 3) pt->level = (uint8_t)clamp_i(pt->level + d * 4, 10, 100);
                dirty_body = 1;
            }
        } else if (cur_screen == SCR_ARP) {
            if (k == 0) { arp_mode = (arp_mode + d + 3) % 3; if (arp_mode == 0) { arp_last_midi = -1; if (!seq_playing) push_ev(2, 0, 0); } }
            if (k == 1) cur_scale = (cur_scale + d + 6) % 6;
            if (k == 2) arp_bpm = clamp_i(arp_bpm + d * 4, 60, 200);
            if (k == 3) randomize_synth();
            dirty_body = 1;
        }
        show_knob_change(change_screen, change_subpage, k);
    }

    uint32_t pressed = fm1_input_edges(0);
    if (cur_screen == SCR_LANG_PICK && pressed) {
        cur_lang = lang_cursor;
        cur_screen = SCR_GUIDE; guide_page = 0;
        start_slide(2);
        pressed = 0;
    }

    if (pressed & BIT(BTN_HOME)) {
        leave_quiz_if_needed();
        if (cur_screen == SCR_CANDLE) { cur_screen = SCR_MIXER; start_slide(2); }
        else if (cur_screen == SCR_MIXER) { cur_screen = SCR_GLOSSARY; start_slide(2); }
        else if (cur_screen == SCR_GLOSSARY) { cur_screen = SCR_ABOUT; start_slide(2); }
        else if (cur_screen == SCR_ABOUT) { cur_screen = SCR_QUIZ; start_quiz_question(0); start_slide(2); }
        else { cur_screen = SCR_CANDLE; start_slide(1); }
    }
    if (pressed & BIT(BTN_EDIT)) { leave_quiz_if_needed(); if (cur_screen == SCR_EDIT) { edit_subpage = (edit_subpage + 1) % 3; start_slide(3); } else { cur_screen = SCR_EDIT; start_slide(2); } }
    if (pressed & BIT(BTN_ENV))  { leave_quiz_if_needed(); cur_screen = SCR_ENV;  start_slide(2); }
    if (pressed & BIT(BTN_LFO))  { leave_quiz_if_needed(); cur_screen = SCR_LFO;  start_slide(2); }
    if (pressed & BIT(BTN_FX))   { leave_quiz_if_needed(); cur_screen = SCR_FX;   start_slide(2); }
    if (pressed & BIT(BTN_SEQ))  { leave_quiz_if_needed(); if (cur_screen == SCR_SEQ) { seq_subpage = !seq_subpage; start_slide(3); } else { cur_screen = SCR_SEQ; start_slide(2); } }
    if (pressed & BIT(BTN_SAVE)) { leave_quiz_if_needed(); cur_screen = SCR_SAVE; start_slide(2); }
    if (pressed & BIT(BTN_GLO))  { leave_quiz_if_needed(); if (cur_screen == SCR_GLO) { glo_subpage = !glo_subpage; start_slide(3); } else { cur_screen = SCR_GLO; start_slide(2); } }
    if (pressed & BIT(BTN_SEL))  { cur_track = (cur_track + 1) % NUM_TRACKS; dirty_body = 1; }
    if (pressed & BIT(BTN_OCT_DN)) {
        octave = clamp_i(octave - 1, -2, 2);
        show_setting_change_num("הזזת גובה הנגינה באוקטבה", "TRANSPOSES PLAYING BY OCTAVES", "אוקטבה", "OCTAVE", octave);
    }
    if (pressed & BIT(BTN_OCT_UP)) {
        octave = clamp_i(octave + 1, -2, 2);
        show_setting_change_num("הזזת גובה הנגינה באוקטבה", "TRANSPOSES PLAYING BY OCTAVES", "אוקטבה", "OCTAVE", octave);
    }
    if (pressed & BIT(BTN_ARP)) {
        leave_quiz_if_needed();
        if (cur_screen != SCR_ARP) { cur_screen = SCR_ARP; start_slide(2); }
        else { arp_mode = (arp_mode + 1) % 3; if (arp_mode == 0) { arp_last_midi = -1; if (!seq_playing) push_ev(2, 0, 0); } dirty_body = 1; }
    }
    if (pressed & BIT(BTN_PLAY)) {
        if (cur_screen == SCR_GUIDE) { cur_screen = SCR_CANDLE; start_slide(2); }
        else if (cur_screen == SCR_QUIZ) { play_quiz_sound(); }
        else {
            seq_playing = !seq_playing;
            if (!seq_playing) {
                push_ev(2, 0, 0);
                last_key_act_tick = loop_ticks;
                for (int i = 0; i < 27; i++) key_trail[i] = 0;
            } else {
                last_key_act_tick = loop_ticks;
            }
            dirty_body = 1;
        }
    }
    if (pressed & BIT(BTN_REC)) {
        leave_quiz_if_needed();
        rec_armed = !rec_armed;
        if (rec_armed && cur_screen != SCR_SEQ) { cur_screen = SCR_SEQ; start_slide(2); }
        else dirty_body = 1;
    }

    uint32_t hw = fm1_in.notes, diff = hw ^ prev_hw_notes;
    if (diff) {
        for (int i = 0; i < (int)FM1_NOTE_KEYS; i++) {
            if (!(diff & BIT((uint32_t)i))) continue;
            if (hw & BIT((uint32_t)i)) {
                ripple_pos = i; ripple_age = 0; last_key_act_tick = loop_ticks;
                int base = clamp_i(53 + i + octave * 12, 24, 108);
                last_played_midi = (uint8_t)base;
                if (rec_armed) {
                    int w_step = seq_playing ? (int)seq_play_step : seq_edit_step;
                    set_step(cur_track, w_step, (uint8_t)base, 1);
                    roll_cursor_note = base;
                    if (roll_cursor_note < roll_base_note) roll_base_note = roll_cursor_note;
                    if (roll_cursor_note > roll_base_note + 11) roll_base_note = roll_cursor_note - 11;
                    if (!seq_playing) seq_edit_step = (seq_edit_step + 1) & 15;
                    dirty_body = 1;
                }
                int ch = (cur_track == 4) ? 0 : track_patches[cur_track].chord;
                int cnt = (ch > 0 && ch < 5) ? chord_cnts[ch] : 1;
                key_ch_cnt[i] = (uint8_t)cnt;
                key_ch_track[i] = (uint8_t)cur_track;
                for (int c = 0; c < cnt; c++) {
                    int mn = clamp_i(base + chord_offs[ch][c], 12, 119);
                    key_ch_notes[i][c] = (uint8_t)mn;
                    push_ev(1, (uint8_t)cur_track, (uint8_t)mn);
                }
            } else {
                for (int c = 0; c < key_ch_cnt[i]; c++) push_ev(0, key_ch_track[i], key_ch_notes[i][c]);
                key_ch_cnt[i] = 0;
            }
        }
        prev_hw_notes = hw;
    }

    uint32_t pkt;
    while (fm1_midi_take(&pkt)) {
        uint32_t status = FM1_MIDI_STATUS(pkt);
        uint32_t st = status & 0xF0u;
        uint32_t channel = status & 0x0Fu;
        uint8_t d1 = (uint8_t)FM1_MIDI_DATA1(pkt), d2 = (uint8_t)FM1_MIDI_DATA2(pkt);
        if (st == 0x90u && d2 > 0) {
            if (cur_track >= 0 && cur_track < NUM_TRACKS)
                midi_note_tracks[channel][d1] |= (uint8_t)(1u << cur_track);
            last_key_act_tick = loop_ticks; last_played_midi = d1;
            push_ev(1, (uint8_t)cur_track, d1);
        } else if (st == 0x80u || (st == 0x90u && d2 == 0)) {
            uint8_t tracks = midi_note_tracks[channel][d1];
            if (tracks) {
                for (uint8_t t = 0; t < NUM_TRACKS; t++)
                    if (tracks & (uint8_t)(1u << t)) push_ev(0, t, d1);
                midi_note_tracks[channel][d1] = 0;
            } else push_ev(0, (uint8_t)cur_track, d1);
        }
    }

    if (arp_mode > 0 && (loop_ticks % (uint32_t)(2800 / arp_bpm + 4) == 0u)) {
        if (arp_last_midi >= 0) push_ev(0, (uint8_t)cur_track, (uint8_t)arp_last_midi);
        int mn = 60 + octave * 12;
        if (arp_mode == 1) {
            int ch = track_patches[cur_track].chord;
            int cnt = (ch > 0 && ch < 5) ? chord_cnts[ch] : 4;
            static const uint8_t def_arp[4] = {0, 4, 7, 12};
            mn += (ch > 0 && ch < 5) ? chord_offs[ch][arp_step % cnt] : def_arp[arp_step & 3];
        } else {
            mn += (int)scales[cur_scale][rng_next() & 7u];
            if ((rng_next() % 5u) == 0u) mn += 12;
        }
        mn = clamp_i(mn, 12, 119);
        push_ev(1, (uint8_t)cur_track, (uint8_t)mn);
        arp_last_midi = mn; last_rnd_midi = (uint8_t)mn; last_played_midi = (uint8_t)mn; last_key_act_tick = loop_ticks;
        arp_step++;
        if (cur_screen == SCR_ARP) dirty_body = 1;
    }

    uint32_t bleds = BIT(BTN_HOME) | BIT(BTN_EDIT) | BIT(BTN_ENV) | BIT(BTN_LFO) |
                     BIT(BTN_FX) | BIT(BTN_SEQ) | BIT(BTN_SAVE) | BIT(BTN_GLO) |
                     BIT(BTN_SEL) | BIT(BTN_OCT_DN) | BIT(BTN_OCT_UP) | BIT(BTN_ARP) | BIT(BTN_PLAY);
    if (rec_armed) bleds |= BIT(BTN_REC);
    if (seq_playing && ((loop_ticks >> 3) & 1u)) bleds &= ~BIT(BTN_PLAY);
    if (arp_mode > 0 && ((loop_ticks >> 3) & 1u)) bleds &= ~BIT(BTN_ARP);
    if (bleds != shown_btn_leds) {
        for (uint32_t id = 0; id < FM1_KEY_NOTE0; id++) {
            if (((bleds ^ shown_btn_leds) >> id) & 1u) fm1_led_key(id, (bleds >> id) & 1u);
        }
        shown_btn_leds = bleds;
    }

    update_keyboard_leds();

    if (change_popup_ticks > 0) {
        change_popup_ticks--;
        /* Keep the popup on the LCD without repainting the entire screen.
           Redraw the underlying page only once, when the popup expires. */
        if (change_popup_ticks == 0) dirty_body = 1;
    }

    if (slide_step > 0 || dirty_all || dirty_body) {
        draw_screen();
    } else if (cur_screen == SCR_CANDLE && (loop_ticks & 7u) == 0u) {
        dirty_body = 1; draw_screen();
    } else if (cur_screen == SCR_SEQ && seq_playing && seq_play_step != last_step_drawn) {
        last_step_drawn = seq_play_step;
        dirty_body = 1; draw_screen();
    } else if (cur_screen == SCR_MIXER && scope_seq != last_scope_seq && (loop_ticks & 7u) == 0u) {
        last_scope_seq = scope_seq;
        draw_scope_clean(0, 29, 240, 60);
    } else if (cur_screen == SCR_EDIT && edit_subpage == 0 && scope_seq != last_scope_seq && (loop_ticks & 7u) == 0u) {
        last_scope_seq = scope_seq;
        draw_scope_clean(4, 29, 232, 46);
    }

    loop_ticks++;
}
