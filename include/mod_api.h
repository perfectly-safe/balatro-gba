/**
 * @file mod_api.h
 *
 * @brief Public modding API bridge for GBAlatro static-library mods (`mods/<name>/`).
 *
 * Mod authors should include this header instead of wiring into internal registration
 * macros directly. If engine internals evolve, updating this bridge keeps mods compatible.
 */
#ifndef MOD_API_H
#define MOD_API_H

#include "card.h"
#include "game.h"
#include "game/round.h"
#include "game_variables.h"
#include "graphic_utils.h"
#include "hand.h"
#include "joker.h"
#include "list.h"
#include "mod.h"
#include "random.h"
#include "util.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define GBALATRO_MOD_API_VERSION 1

/**
 * @brief Declare a mod Joker description callback with the standard engine signature.
 */
#define MOD_DECLARE_DESC(fn_name) static int fn_name(Joker* joker, Rect dest_rect)

/**
 * @brief Declare a mod Joker effect callback with the standard engine signature.
 */
#define MOD_DECLARE_EFFECT(fn_name)  \
    static u32 fn_name(              \
        Joker* joker,                \
        Card* scored_card,           \
        enum JokerEvent joker_event, \
        JokerEffect** joker_effect   \
    )

/**
 * @brief Early-return helper for effects that only trigger on a specific @ref JokerEvent.
 */
#define MOD_SCORE_ON_EVENT_ONLY(restricted_event, checked_event) \
    if ((checked_event) != (restricted_event))                   \
    {                                                            \
        return JOKER_EFFECT_FLAG_NONE;                           \
    }

/**
 * @brief Early-return helper for card-scoped Joker effects.
 */
#define MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, restricted_event, checked_event) \
    if ((checked_event) != (restricted_event) || (scored_card) == NULL)                 \
    {                                                                                   \
        return JOKER_EFFECT_FLAG_NONE;                                                  \
    }

/**
 * @brief Register a shop-rollable mod Joker into the `.jokers.50_mod.*` ROM section.
 *
 * @param sym         Unique C identifier within the current translation unit.
 * @param name        Null-terminated display name shown in description panels.
 * @param rarity      @ref JokerRarity value (`COMMON_JOKER`, `UNCOMMON_JOKER`, `RARE_JOKER`,
 *                    `LEGENDARY_JOKER`).
 * @param base_value  Base shop buy price in dollars.
 * @param tiles       Pointer to grit-generated 4bpp tile array (`*Tiles`).
 * @param pal         Pointer to grit-generated 16-color palette array (`*Pal`).
 * @param sheet_idx   0-based 32x32 frame index within @p tiles.
 * @param desc_fn     Description printer callback declared with @ref MOD_DECLARE_DESC.
 * @param effect_fn   Scoring callback declared with @ref MOD_DECLARE_EFFECT.
 */
#define MOD_REGISTER_JOKER( \
    sym,                    \
    name,                   \
    rarity,                 \
    base_value,             \
    tiles,                  \
    pal,                    \
    sheet_idx,              \
    desc_fn,                \
    effect_fn               \
)                           \
    REGISTER_JOKER(sym, name, rarity, base_value, tiles, pal, sheet_idx, desc_fn, effect_fn)

/**
 * @brief Register a shop-rollable mod Joker belonging to a toggleable modpack defined with
 *        @ref MOD_DEFINE_PACK. When the pack is disabled in the Mods menu, this Joker is
 *        excluded from the 256-slot active Joker bank.
 */
#define MOD_REGISTER_PACK_JOKER( \
    pack_sym,                    \
    sym,                         \
    name,                        \
    rarity,                      \
    base_value,                  \
    tiles,                       \
    pal,                         \
    sheet_idx,                   \
    desc_fn,                     \
    effect_fn                    \
)                                \
    REGISTER_JOKER_IN_SECTION(   \
        ".jokers.50_mod." #sym,  \
        sym,                     \
        name,                    \
        rarity,                  \
        base_value,              \
        false,                   \
        true,                    \
        tiles,                   \
        pal,                     \
        sheet_idx,               \
        MOD_PACK_REF(pack_sym),  \
        desc_fn,                 \
        effect_fn                \
    )

/**
 * @brief Extended registration macro for modpack Jokers with dynamic descriptions or
 *        non-rollable token behavior (`rollable_in_shop = false`).
 */
#define MOD_REGISTER_PACK_JOKER_EX( \
    pack_sym,                       \
    sym,                            \
    name,                           \
    rarity,                         \
    base_value,                     \
    is_desc_dynamic,                \
    rollable_in_shop,               \
    tiles,                          \
    pal,                            \
    sheet_idx,                      \
    desc_fn,                        \
    effect_fn                       \
)                                   \
    REGISTER_JOKER_IN_SECTION(      \
        ".jokers.50_mod." #sym,     \
        sym,                        \
        name,                       \
        rarity,                     \
        base_value,                 \
        is_desc_dynamic,            \
        rollable_in_shop,           \
        tiles,                      \
        pal,                        \
        sheet_idx,                  \
        MOD_PACK_REF(pack_sym),     \
        desc_fn,                    \
        effect_fn                   \
    )

/**
 * @brief Extended registration macro for standalone mod Jokers with dynamic descriptions or
 *        non-rollable token behavior (e.g. `rollable_in_shop = false`).
 */
#define MOD_REGISTER_JOKER_EX(  \
    sym,                        \
    name,                       \
    rarity,                     \
    base_value,                 \
    is_desc_dynamic,            \
    rollable_in_shop,           \
    tiles,                      \
    pal,                        \
    sheet_idx,                  \
    desc_fn,                    \
    effect_fn                   \
)                               \
    REGISTER_JOKER_IN_SECTION(  \
        ".jokers.50_mod." #sym, \
        sym,                    \
        name,                   \
        rarity,                 \
        base_value,             \
        is_desc_dynamic,        \
        rollable_in_shop,       \
        tiles,                  \
        pal,                    \
        sheet_idx,              \
        NULL,                   \
        desc_fn,                \
        effect_fn               \
    )

/**
 * @brief Obtain the static @ref JokerInfo pointer for a Joker registered in the same file.
 */
#define MOD_JOKER_INFO(sym) (&sym##_joker_info)

/**
 * @brief Zero and bind the shared temporary @ref JokerEffect buffer for an effect callback.
 */
static inline JokerEffect* mod_prepare_effect(JokerEffect** out_effect)
{
    JokerEffect* effect = joker_get_shared_effect();
    if (out_effect != NULL)
    {
        *out_effect = effect;
    }
    return effect;
}

/**
 * @brief Print centered Joker description text inside @p dest_rect using standard formatting.
 */
static inline int mod_print_desc(const char* text, Rect dest_rect)
{
    return tte_printf_justified_in_rect(text, dest_rect, JUSTIFY_CENTER, SCREEN_LEFT, true);
}

/**
 * @brief Look up a mod Joker's runtime registry ID from its @ref MOD_JOKER_INFO pointer.
 */
static inline int mod_find_joker_id_by_info(const JokerInfo* info)
{
    return joker_find_id_by_info(info);
}

/**
 * @brief Look up any registered Joker's runtime ID by display name.
 */
static inline int mod_find_joker_id_by_name(const char* name)
{
    return joker_find_id_by_name(name);
}

/**
 * @brief Total number of Jokers currently active in the compacted Joker bank (`<= 256`).
 */
static inline size_t mod_get_joker_count(void)
{
    return get_joker_registry_size();
}

/**
 * @brief Total number of toggleable modpacks linked in the ROM.
 */
static inline size_t mod_get_pack_count(void)
{
    return mod_get_count();
}

/**
 * @brief Return true if a specific modpack pointer is currently enabled.
 */
static inline bool mod_is_pack_enabled(const ModInfo* pack)
{
    return mod_is_enabled_ptr(pack);
}

/**
 * @brief Retrieve a registered Joker's metadata by runtime ID.
 */
static inline const JokerInfo* mod_get_joker_info(int joker_id)
{
    return get_joker_registry_entry(joker_id);
}

/**
 * @brief Swap a live JokerObject's tiles to another frame in its spritesheet.
 */
static inline bool mod_joker_refresh_gfx(JokerObject* joker_object, u8 new_sheet_idx)
{
    return joker_object_refresh_gfx(joker_object, new_sheet_idx);
}

#endif // MOD_API_H
