/**
 * @file mod_jokers.c
 *
 * @brief Minimal example modpack demonstrating linker-section Modpack and Joker registration.
 */
#include "example_joker_gfx.h"
#include "mod_api.h"

MOD_DEFINE_PACK(
    example_mod,
    "example_mod",
    "Example Mod",
    "GBAlatro",
    "1.0",
    "Adds Lucky Penny (+25 Chips, +5 Mult)",
    true
);

MOD_DECLARE_DESC(lucky_penny_desc);
MOD_DECLARE_EFFECT(lucky_penny_effect);

MOD_REGISTER_PACK_JOKER(
    example_mod,
    lucky_penny,
    "Lucky Penny",
    COMMON_JOKER,
    4,
    example_joker_gfxTiles,
    example_joker_gfxPal,
    0,
    lucky_penny_desc,
    lucky_penny_effect
);

MOD_DECLARE_DESC(lucky_penny_desc)
{
    static const char desc[] =
        TTE_BLUE_TAG "+25 " TTE_BLACK_TAG "Chips and " TTE_RED_TAG "+5 " TTE_BLACK_TAG "Mult";
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(lucky_penny_effect)
{
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event)

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->chips = 25;
    effect->mult = 5;

    return JOKER_EFFECT_FLAG_CHIPS | JOKER_EFFECT_FLAG_MULT;
}
