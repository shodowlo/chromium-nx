/*
 * lang - interface language and the locale handed to Chromium. Strings are
 * looked up by their English text; translations come from
 * <dir>/lang/<name>.txt on the SD card, then romfs. Each file has one
 * "English=translation" per line, '#' starting a comment.
 */
#ifndef GX_LANG_H
#define GX_LANG_H

enum { GX_LANG_EN, GX_LANG_ZH_HANS, GX_LANG_ZH_HANT, GX_LANG_COUNT };

int gx_lang(void);
/* -1: auto, the system's language. */
void gx_lang_set(int lang);
/* The system's language; slower than gx_lang(). */
int gx_lang_auto(void);
/* A language from its name ("zh_CN"), or -1. */
int gx_lang_from_code(const char *code);
/* Its name ("zh_CN"), or how it lists itself ("简体中文"); NULL if none. */
const char *gx_lang_code(int lang);
const char *gx_lang_label(int lang);

/* The translation of an English string, or the string itself. */
const char *gx_tr(const char *en);

/* For the console's software keyboard, its shared font and Chromium. */
int gx_swkbd_type(void);
int gx_cjk_font_type(void);
const char *gx_chromium_lang(void);
const char *gx_chromium_locale(void);

#endif
