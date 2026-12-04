/* lang - see lang.h. An untranslated string passes through as its key. */
#include "lang.h"

#ifdef __SWITCH__
#include <switch.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int current = -1;

#ifndef __SWITCH__
/* The console's values, which the PC build only passes along. */
enum { SwkbdType_ZhHans = 5, SwkbdType_ZhHant = 6 };
enum { PlSharedFontType_ChineseSimplified = 1, PlSharedFontType_ChineseTraditional = 3 };
#endif

/* What each language is called and handed to things that take a language. A
 * new language is a line here, a name in lang.h and a lang/<name>.txt. */
static const struct {
	const char *name;   /* lang/<name>.txt */
	const char *label;  /* how the settings list it, in its own script */
	const char *chromium, *locale;   /* --lang, LANG */
	int swkbd, font;    /* SwkbdType_*, PlSharedFontType_* */
} languages[] = {
	[GX_LANG_EN]      = { "en", "English", NULL, NULL, 0, 0 },
	[GX_LANG_ZH_HANS] = { "zh_CN", "简体中文", "zh-CN", "zh_CN.UTF-8",
			      SwkbdType_ZhHans, PlSharedFontType_ChineseSimplified },
	[GX_LANG_ZH_HANT] = { "zh_TW", "繁體中文", "zh-TW", "zh_TW.UTF-8",
			      SwkbdType_ZhHant, PlSharedFontType_ChineseTraditional },
};

/* Out of step with lang.h's enum: a language added there but not here. */
_Static_assert(sizeof(languages) / sizeof(languages[0]) == GX_LANG_COUNT, "languages");

static int valid(int lang)
{
	return lang >= 0 && lang < GX_LANG_COUNT;
}

/* An override from a text file: the English key and its translation. */
struct override {
	char *en, *to;
};
static struct override *overrides;
static int override_count, override_room;

static const char *lang_name(void)
{
	return languages[valid(current) ? current : GX_LANG_EN].name;
}

static void add_override(char *en, char *to)
{
	if (override_count == override_room) {
		int room = override_room ? override_room * 2 : 128;
		struct override *more = realloc(overrides, (size_t)room * sizeof(*more));

		if (!more)
			return;
		overrides = more;
		override_room = room;
	}
	overrides[override_count].en = en;
	overrides[override_count].to = to;
	override_count++;
}

/* One "key=translation" per line; a leading '#' comments it out. */
static void read_overrides(const char *path)
{
	FILE *f = fopen(path, "r");
	char line[2048];

	if (!f)
		return;
	while (fgets(line, sizeof(line), f)) {
		char *p = line, *eq, *end;

		if (!*p || *p == '#')
			continue;
		eq = strchr(p, '=');
		if (!eq)
			continue;
		*eq++ = 0;
		end = eq + strcspn(eq, "\r\n");
		*end = 0;
		if (!*p)
			continue;
		char *key = malloc(strlen(p) + 1), *value = malloc(strlen(eq) + 1);

		if (!key || !value) {
			free(key);
			free(value);
			continue;
		}
		strcpy(key, p);
		strcpy(value, eq);
		add_override(key, value);
	}
	fclose(f);
}

static void load_overrides(void)
{
	char path[256];

	for (int i = 0; i < override_count; i++) {
		free(overrides[i].en);
		free(overrides[i].to);
	}
	override_count = 0;
	/* The SD card's file wins: read first, found first. */
	snprintf(path, sizeof(path), "sdmc:/switch/chromium-nx/lang/%s.txt", lang_name());
	read_overrides(path);
#ifdef __SWITCH__
	romfsInit();
#endif
	snprintf(path, sizeof(path), "romfs:/lang/%s.txt", lang_name());
	read_overrides(path);
}

int gx_lang_from_code(const char *code)
{
	for (int lang = 0; lang < GX_LANG_COUNT; lang++)
		if (!strcmp(code, languages[lang].name))
			return lang;
	return -1;
}

const char *gx_lang_code(int lang)
{
	return valid(lang) ? languages[lang].name : NULL;
}

const char *gx_lang_label(int lang)
{
	return valid(lang) ? languages[lang].label : NULL;
}

/* The console's language, as GX_LANG_*; English if none match. */
int gx_lang_auto(void)
{
	int lang = GX_LANG_EN;
#ifdef __SWITCH__
	Result rc = setInitialize();
	u64 code = 0;
	SetLanguage set = SetLanguage_ENGB;

	if (R_SUCCEEDED(rc)) {
		if (R_SUCCEEDED(setGetSystemLanguage(&code)))
			rc = setMakeLanguage(code, &set);
		setExit();
	}
	if (R_FAILED(rc))
		return lang;
	switch (set) {
	case SetLanguage_ZHCN:
	case SetLanguage_ZHHANS:
		lang = GX_LANG_ZH_HANS;
		break;
	case SetLanguage_ZHTW:
	case SetLanguage_ZHHANT:
		lang = GX_LANG_ZH_HANT;
		break;
	default:
		lang = GX_LANG_EN;   /* the rest are not translated yet */
		break;
	}
#endif
	return lang;
}

static void init(void)
{
	if (current >= 0)
		return;
	current = gx_lang_auto();
#ifdef __SWITCH__
	{
		FILE *f = fopen("sdmc:/switch/chromium-nx/settings.ini", "r");
		char line[256];

		while (f && fgets(line, sizeof(line), f)) {
			char *v = strchr(line, '=');
			int lang;

			if (!v)
				continue;
			*v++ = 0;
			v[strcspn(v, "\r\n")] = 0;
			/* "auto" (or anything else) keeps the system's. */
			if (!strcmp(line, "language") && (lang = gx_lang_from_code(v)) >= 0)
				current = lang;
		}
		if (f)
			fclose(f);
	}
#endif
	load_overrides();
}

int gx_lang(void)
{
	init();
	return current;
}

void gx_lang_set(int lang)
{
	init();
	current = lang < 0 ? gx_lang_auto() : lang;   /* -1: auto */
	load_overrides();
}

const char *gx_tr(const char *en)
{
	init();
	if (!en)
		return en;
	/* The SD card's overrides come first; the first match wins. An empty
	 * value hides the string, leaving the key. */
	for (int i = 0; i < override_count; i++)
		if (!strcmp(overrides[i].en, en))
			return overrides[i].to[0] ? overrides[i].to : en;
	return en;
}

int gx_swkbd_type(void)
{
	init();
	/* English is SwkbdType_Normal (0). */
	return valid(current) ? languages[current].swkbd : 0;
}

const char *gx_chromium_lang(void)
{
	init();
	return valid(current) ? languages[current].chromium : NULL;
}

const char *gx_chromium_locale(void)
{
	init();
	return valid(current) ? languages[current].locale : NULL;
}

/* The shared font with this language's characters, for plGetSharedFontByType. */
int gx_cjk_font_type(void)
{
	init();
	return valid(current) ? languages[current].font : 0;
}
