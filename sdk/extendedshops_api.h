/* ExtendedShops mod API - Copyright (c) 2026 iMex6K. https://github.com/iMex6K/ExtendedShops
 * This header (and only this file and sdk/example/) may be copied unchanged into another mod and shipped with it, so
 * that the mod can talk to ExtendedShops. Everything else of ExtendedShops stays under its own licence (LICENSE). */
/* ExtendedShops - the API other mods use to ask ExtendedShops about its styles.
 * Documentation: https://github.com/iMex6K/ExtendedShops/wiki/Mod-API
 *
 * ExtendedShops puts every NPC style of the game (hair, beards, brows, make-up, nails, tattoos, piercings, grillz) into
 * the shops. The game has no names for them; this API gives another mod each style's name and kind, tells whether a
 * kit is one of them and which styles a player model bought. It reads, calls nothing of the game, and changes only one
 * thing: release_slot, for a slot the player emptied in another mod's menu.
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

#include <stddef.h>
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
#define ES_API_MINOR 3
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
    0x8u /* a kit ExtendedShops makes itself (grill colours): it exists only \
                                  while ExtendedShops runs */

/* style_state() (1.1). Leave a style with ES_STATE_ACTIVE alone: ExtendedShops puts it on at its events, and a look
 * of yours that drops it gets it back where the slot is empty. */
#define ES_STATE_BOUGHT 0x1u /* the player bought it in a shop for this model (it is in bought_styles) */
#define ES_STATE_ACTIVE 0x2u /* ExtendedShops keeps it on in the save that is loaded now */
#define ES_STATE_OTHER_MODS_SLOT                                                                                       \
    0x4u /* bought, but another mod's look filled its slot with a style of its own: ExtendedShops leaves the slot to \
            that mod until the player chooses a style for it in a shop again */

typedef struct ES_StyleInfo {
    uint32_t size;      /* set by the caller: sizeof(ES_StyleInfo) */
    uint32_t kit;       /* the kit hash, as the game's kit and inventory natives take it (a style's item key) */
    uint32_t kind;      /* enum ES_Kind */
    uint32_t page;      /* the style page within the kind (docs/mod-api.md) */
    uint32_t flags;     /* ES_STYLE_* */
    uint32_t same_as;   /* see the flags; 0 = none */
    char name[96];      /* UTF-8, as the shops show it: "Wavy Lob", "Curly Goatee 3", "White Panels" */
    char kind_name[32]; /* UTF-8: "NPC Hairstyle", "NPC Hair Color", "NPC Tattoo", ... */
} ES_StyleInfo;

/* ES_GarmentInfo.flags (1.3) */
#define ES_GARMENT_IN_SHOPS 0x1u /* a clothing rack can list it; without: another one shows its look, or none can */

/* ES_GarmentInfo.body (1.3): the lead whose body the piece is made for */
#define ES_BODY_FEMALE 1u /* Lucia */
#define ES_BODY_MALE 2u   /* Jason */

/* A piece of NPC clothing (1.3): clothes, shoes, hats and accessories the clothing stores sell through ExtendedShops. */
typedef struct ES_GarmentInfo {
    uint32_t size;      /* set by the caller: sizeof(ES_GarmentInfo) */
    uint32_t kit;       /* the kit hash; also the item key in the shops and the save */
    uint32_t body;      /* ES_BODY_* */
    uint32_t flags;     /* ES_GARMENT_* */
    uint32_t game_item; /* the game's own garment it is sold and filed like (a shirt for a shirt) */
    char name[96];      /* UTF-8, as the shops show it: "Office Loafers" */
} ES_GarmentInfo;

/* look_state() (1.3) */
#define ES_LOOK_RANDOM 0x1u  /* the Random Look runs on the lead played now: what they wear is not theirs */
#define ES_LOOK_PLAY_AS 0x2u /* the lead plays as another character (played_character) */

/* bought_garments() (1.3): not read yet, ask again when change_count changed */
#define ES_NOT_KNOWN 0xFFFFFFFFu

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
    /* 1 while a shop's menu is open (a barber, a tattoo studio, a clothing rack, ...), from the first tile it shows. */
    int32_t (*is_shop_open)(void);

    /* Version 1.1: check api->size >= ES_API_SIZE_1_1 before calling these. */

    /* The bought styles ExtendedShops puts on the player model `model` in the save that is loaded now: bought_styles
     * without the ones this save does not hold and the ones whose slot another mod's look took. These are the styles
     * to leave alone. Same arguments and answer as bought_styles. */
    uint32_t (*active_styles)(uint32_t model, uint32_t* kits, uint32_t capacity);
    /* ES_STATE_* of `kit` for the player model `model`; 0 when ExtendedShops has nothing to do with it there. */
    uint32_t (*style_state)(uint32_t model, uint32_t kit);
    /* 1 when the kits `a` and `b` take the same place on the body, so that one replaces the other: any two
     * hairstyles, or two styles of the same kind and page (a beard and a beard, two make-ups of one category). Kits
     * of the game work too. Tattoos and piercings take no place of their own (they stack): 0. */
    int32_t (*same_slot)(uint32_t a, uint32_t b);
    /* Goes up whenever bought_styles, active_styles, a style_state or (1.3) bought_garments, look_state or
     * played_character may have changed (a purchase, a removal, a slot
     * given to or taken back from another mod, a loaded save, a character switch). Read it every few seconds or at
     * your own events and read the lists again only when it differs from the last value; it starts at 0 again when
     * ExtendedShops is reloaded, so compare for "not equal", not "greater". */
    uint32_t (*change_count)(void);
    /* Only when the player, in your mod's own menu, emptied or replaced the slot of a bought style on purpose: the
     * bought styles of `model` in the slot of `kit` (a bought style itself, or any kit of that slot, also one of the
     * game's) go to your mod. ExtendedShops takes them off at its next tick and leaves the slot to your mod (also
     * after loading) until the player chooses a style for it in a shop again; they stay owned. Returns how many bought
     * styles that are. The only call that changes anything; it calls the game later, on the game's script thread. */
    uint32_t (*release_slot)(uint32_t model, uint32_t kit);

    /* Version 1.2: check api->size >= ES_API_SIZE_1_2 before calling it. */

    /* A piece fitted to the lead's body is worn under a hash of ExtendedShops' own, which exists only while it runs.
     * Gives the game's kit that hash stands for, or `kit` itself for every other kit. Pass each kit you read off a
     * ped or a look through it before you ask about it, compare it or save it. */
    uint32_t (*original_kit)(uint32_t kit);

    /* Version 1.3: check api->size >= ES_API_SIZE_1_3 before calling these. */

    /* The NPC clothing, as style_count, style_at and find_style are for the styles (clothing is in none of those). It
     * answers also while the player has NPC clothing switched off: a bought piece stays an item. */
    uint32_t (*garment_count)(void);
    int32_t (*garment_at)(uint32_t index, ES_GarmentInfo* out);
    int32_t (*find_garment)(uint32_t kit, ES_GarmentInfo* out);
    /* The NPC clothing the lead of `model` owns in the save that is loaded now, worn or not. Arguments as for
     * bought_styles. ES_NOT_KNOWN (and nothing written) until it is read: the first call asks for that, which takes
     * some seconds of play; change_count goes up when the answer is there and when it changed. */
    uint32_t (*bought_garments)(uint32_t model, uint32_t* kits, uint32_t capacity);
    /* ES_LOOK_* of the lead `model`; 0: their own look. change_count goes up when it changes. */
    uint32_t (*look_state)(uint32_t model);
    /* Who the lead `model` plays as (Play as): the character's 64-bit model hash, 0 when they are themselves. The
     * character's name goes into `name` (may be NULL; cut to `size` bytes, always 0-terminated). The ped keeps the
     * lead's model, inventory and bought styles. */
    uint64_t (*played_character)(uint32_t model, char* name, uint32_t size);
} ES_Api;

/* The size of version 1.0's table: functions past it are there only when api->size is larger. */
#define ES_API_SIZE_1_0 ((uint32_t)(offsetof(ES_Api, active_styles)))
/* The size of version 1.1's table. */
#define ES_API_SIZE_1_1 ((uint32_t)(offsetof(ES_Api, release_slot) + sizeof(void*)))
/* The size of version 1.2's table. */
#define ES_API_SIZE_1_2 ((uint32_t)(offsetof(ES_Api, original_kit) + sizeof(void*)))
/* The size of version 1.3's table. */
#define ES_API_SIZE_1_3 ((uint32_t)(offsetof(ES_Api, played_character) + sizeof(void*)))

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
