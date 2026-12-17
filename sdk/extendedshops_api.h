/* ExtendedShops mod API - Copyright (c) 2026 iMex6K. https://github.com/iMex6K/ExtendedShops
 * This header (and only this file and sdk/example/) may be copied unchanged into another mod and shipped with it, so
 * that the mod can talk to ExtendedShops. Everything else of ExtendedShops stays under its own licence (LICENSE). */
/* ExtendedShops - the API other mods use to ask ExtendedShops about its styles.
 * Documentation: https://github.com/iMex6K/ExtendedShops/wiki/Mod-API
 *
 * ExtendedShops puts every NPC style of the game (hair, beards, brows, make-up, nails, tattoos, piercings, grillz) into
 * the shops. The game has no names for them; this API gives another mod each style's name and kind, tells whether a
 * kit is one of them and which styles a player model bought. It only reads: it calls nothing of the game and changes
 * nothing.
 *
 * Finding it: ExtendedShops puts the address of its table into the process environment variable EXTENDEDSHOPS_API
 * (hex). es_api_get() below reads and checks it; NULL means ExtendedShops is not running (not installed, an older
 * version, or not loaded yet). The table stays valid for the rest of the game, also over a hot reload of ExtendedShops
 * (the old copy hands every call to the new one), so a mod may keep the pointer.
 *
 * Stability: functions and fields are only ever added at the end (a higher minor version). Check `size` before
 * calling a function past those of version 1.0. */
#ifndef EXTENDEDSHOPS_API_H
#define EXTENDEDSHOPS_API_H

#include <stdint.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ES_API_MAGIC 0x49504553u /* "SEPI" */
#define ES_API_MAJOR 1
#define ES_API_MINOR 0
#define ES_API_ENV "EXTENDEDSHOPS_API"

/* The kind of a style (the shops' kind of tab). */
enum ES_Kind {
    ES_KIND_HAIR = 0,        /* hairstyles; page 1: hair colours */
    ES_KIND_FACIAL_HAIR = 1, /* beards and moustaches and their colours */
    ES_KIND_BROWS = 2,
    ES_KIND_MAKEUP = 3,
    ES_KIND_NAILS = 4,
    ES_KIND_TATTOO = 5,
    ES_KIND_GRILLZ = 6,
    ES_KIND_PIERCING = 7
};

/* ES_StyleInfo.flags */
#define ES_STYLE_IN_SHOPS 0x1u /* the shops list it (a copy is not listed: its `same_as` is) */
#define ES_STYLE_COPY 0x2u     /* looks the same as `same_as`, which the shops list instead */
#define ES_STYLE_VARIANT 0x4u  /* a hairstyle with variants on one tile; `same_as` is the tile's kit */
#define ES_STYLE_MOD_MADE                                                                                              \
    0x8u /* a kit ExtendedShops makes itself (grill colours, special hairstyles): it exists only \
                                  while ExtendedShops runs */

typedef struct ES_StyleInfo {
    uint32_t size;      /* set by the caller: sizeof(ES_StyleInfo) */
    uint32_t kit;       /* the kit hash, as the game's kit and inventory natives take it (a style's item key) */
    uint32_t kind;      /* enum ES_Kind */
    uint32_t page;      /* the style page within the kind (docs/mod-api.md) */
    uint32_t flags;     /* ES_STYLE_* */
    uint32_t same_as;   /* see the flags; 0 = none */
    char name[96];      /* UTF-8, as the shops show it: "NPC Hairstyle 17", "NPC Beard 4", "White Panels" */
    char kind_name[32]; /* UTF-8: "NPC Hairstyle", "NPC Hair Color", "NPC Tattoo", ... */
} ES_StyleInfo;

typedef struct ES_Api {
    uint32_t magic;         /* ES_API_MAGIC */
    uint16_t version_major; /* ES_API_MAJOR; another major is another table */
    uint16_t version_minor;
    uint32_t size; /* sizeof(ES_Api) of the running ExtendedShops */
    uint32_t reserved;

    /* ExtendedShops' version ("1.2.2"), copied into `text` (cut to `size` bytes, always 0-terminated). Returns its
     * full length. */
    uint32_t (*mod_version)(char* text, uint32_t size);
    /* 1 once the names are there (right after ExtendedShops loaded), 0 before and after it shut down. */
    int32_t (*is_ready)(void);
    /* How many styles there are; index them 0 .. count-1 (sorted by kit). */
    uint32_t (*style_count)(void);
    /* The style at `index`: 1 and `out` filled, 0 when there is none. */
    int32_t (*style_at)(uint32_t index, ES_StyleInfo* out);
    /* The style of `kit`: 1 (and `out` filled, if not NULL) when the kit is one of ExtendedShops' styles, else 0. */
    int32_t (*find_style)(uint32_t kit, ES_StyleInfo* out);
    /* The styles the player bought in the shops for the player model `model` (the model hash, as
     * ENTITY::GET_ENTITY_MODEL gives it: Jason 0x1545B75D, Lucia 0x3F959856). Writes up to `capacity` kits into
     * `kits` (may be NULL) and returns how many there are. */
    uint32_t (*bought_styles)(uint32_t model, uint32_t* kits, uint32_t capacity);
    /* 1 while a style shop's menu is open (a barber, a tattoo studio, ...). */
    int32_t (*is_shop_open)(void);
} ES_Api;

/* The size of version 1.0's table: functions past it are there only when api->size is larger. */
#define ES_API_SIZE_1_0 ((uint32_t)(sizeof(ES_Api)))

#ifdef _WIN32
/* The running ExtendedShops' table, or NULL. Cheap enough to call each time. */
static inline const ES_Api* es_api_get(void)
{
    char text[32];
    const DWORD n = GetEnvironmentVariableA(ES_API_ENV, text, sizeof text);
    if (n == 0 || n >= sizeof text)
        return NULL;
    const ES_Api* api = (const ES_Api*)(uintptr_t)strtoull(text, NULL, 16);
    if (!api || api->magic != ES_API_MAGIC || api->version_major != ES_API_MAJOR || api->size < ES_API_SIZE_1_0)
        return NULL;
    return api;
}
#endif

#ifdef __cplusplus
}
#endif

#endif /* EXTENDEDSHOPS_API_H */
