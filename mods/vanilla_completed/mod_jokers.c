/**
 * @file mod_jokers.c
 *
 * @brief "Vanilla Completed" modpack — 42 vanilla Balatro Jokers (excluding Tarot, Planet,
 *        Spectral, and Card Enhancement dependencies) with custom user-drawn pixel art.
 *
 * Build with: `make MODS=vanilla_completed` or `make MODS=all`
 */
#include "game/shop.h"
#include "mod_api.h"
#include "vc_arrowhead.h"
#include "vc_baron.h"
#include "vc_blood_stone.h"
#include "vc_burglar.h"
#include "vc_card_sharp.h"
#include "vc_castle.h"
#include "vc_cavendish.h"
#include "vc_ceremonial_dagger.h"
#include "vc_chaos_the_clown.h"
#include "vc_cloud_9.h"
#include "vc_credit_card.h"
#include "vc_delayed_gratification.h"
#include "vc_faceless.h"
#include "vc_flash_card.h"
#include "vc_gift_card.h"
#include "vc_golden_joker.h"
#include "vc_green_joker.h"
#include "vc_gros_michel.h"
#include "vc_hit_the_road.h"
#include "vc_ice_cream.h"
#include "vc_idol.h"
#include "vc_invisible_joker.h"
#include "vc_juggler.h"
#include "vc_madness.h"
#include "vc_merry_andy.h"
#include "vc_mime.h"
#include "vc_mr_bones.h"
#include "vc_obelisk.h"
#include "vc_onyx_agate.h"
#include "vc_opps_all_6.h"
#include "vc_riff_raff.h"
#include "vc_rough_gem.h"
#include "vc_runner.h"
#include "vc_showman.h"
#include "vc_smeared_joker.h"
#include "vc_splash.h"
#include "vc_square_joker.h"
#include "vc_supernova.h"
#include "vc_swashbuckler.h"
#include "vc_troubadour.h"
#include "vc_turtle_bean.h"
#include "vc_wee_joker.h"

// Forward-declare Cavendish and Chaos the Clown JokerInfos
static const JokerInfo vc_02_cavendish_joker_info;
static const JokerInfo vc_36_chaos_the_clown_joker_info;
static int s_chaos_saved_reroll_cost = 0;

enum VanillaCompletedConfigIdx
{
    VC_CFG_BANANA_ODDS = 0,
    VC_CFG_CAVENDISH_POOL,
    VC_CFG_MADNESS_SAFE,
    VC_CFG_COUNT
};

static const char* const VC_BANANA_ODDS_LABELS[] = {"1 in 6", "1 in 4", "1 in 8", "Never"};
static const char* const VC_CAVENDISH_POOL_LABELS[] = {"Normal", "Unlocked"};

static const ModConfigOption vc_config_options[VC_CFG_COUNT] = {
    [VC_CFG_BANANA_ODDS] = MOD_CONFIG_OPTION_CHOICE(
        "banana_odds",
        "Banana Odds",
        "Gros Michel extinct odds at round end",
        0,
        VC_BANANA_ODDS_LABELS
    ),
    [VC_CFG_CAVENDISH_POOL] = MOD_CONFIG_OPTION_CHOICE(
        "cavendish_pool",
        "Cavendish",
        "Normal waits for extinct, Unlocked opens shop",
        0,
        VC_CAVENDISH_POOL_LABELS
    ),
    [VC_CFG_MADNESS_SAFE] = MOD_CONFIG_OPTION_BOOL(
        "madness_safe",
        "Madness Safe",
        "Madness scales X0.5 without destroying Jokers",
        false
    ),
};

static void vc_on_run_reset(const ModInfo* mod)
{
    s_chaos_saved_reroll_cost = 0;
    if (mod_get_cfg_int(mod, VC_CFG_CAVENDISH_POOL) == 1)
    {
        int cavendish_id = mod_find_joker_id_by_info(&vc_02_cavendish_joker_info);
        if (cavendish_id != UNDEFINED)
        {
            mod_unlock_joker_in_shop(cavendish_id);
        }
    }
}

MOD_DEFINE_PACK_EX(
    vanilla_completed,
    "vanilla_completed",
    "Vanilla Completed",
    "Ludere",
    "1.3",
    "42 vanilla Balatro Jokers with custom pixel art",
    true,
    GBALATRO_GAME_VERSION,
    vc_config_options,
    VC_CFG_COUNT,
    vc_on_run_reset
);

static u32 vc_get_gros_michel_denom(void)
{
    static const u32 DENOMS[] = {6, 4, 8, 0};
    s8 choice = mod_get_cfg_int(MOD_PACK_REF(vanilla_completed), VC_CFG_BANANA_ODDS);
    if (choice < 0 || choice >= (s8)(sizeof(DENOMS) / sizeof(DENOMS[0])))
    {
        return 6;
    }
    return DENOMS[choice];
}

static void format_xmult_tenths(char* buf, size_t buf_len, s32 tenths)
{
    if (tenths < 10)
    {
        tenths = 10;
    }

    s32 whole = tenths / 10;
    s32 frac = tenths % 10;
    if (frac == 0)
    {
        snprintf(buf, buf_len, "X%ld", (long)whole);
    }
    else
    {
        snprintf(buf, buf_len, "X%ld.%ld", (long)whole, (long)frac);
    }
}

static int swashbuckler_sum_other_sell_values(const Joker* self)
{
    int total = 0;
    List* jokers = get_jokers_list();
    if (jokers == NULL)
    {
        return 0;
    }

    ListItr itr = list_itr_create(jokers);
    JokerObject* obj;
    while ((obj = list_itr_next(&itr)))
    {
        if (obj->joker != NULL && obj->joker != self)
        {
            int sell_val = joker_get_sell_value(obj->joker);
            if (sell_val > 0)
            {
                total += sell_val;
            }
        }
    }

    return total;
}

/*******************************************************************************
 * 1. Golden Joker (Common, $6) — Earn $4 at end of round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_golden_joker_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Earn " TTE_YELLOW_TAG "$4" TTE_BLACK_TAG " at end of round",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_golden_joker_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_ROUND_END, joker_event);

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->money = 4;
    return JOKER_EFFECT_FLAG_MONEY;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_00_golden_joker,
    "Golden Joker",
    COMMON_JOKER,
    6,
    vc_golden_jokerTiles,
    vc_golden_jokerPal,
    0,
    vc_golden_joker_desc,
    vc_golden_joker_effect
);

/*******************************************************************************
 * 2. Gros Michel (Common, $5) — +15 Mult; 1 in 6 chance destroyed at round end
 ******************************************************************************/
MOD_DECLARE_DESC(vc_gros_michel_desc)
{
    (void)joker;
    u32 denom = vc_get_gros_michel_denom();
    if (denom == 0)
    {
        return mod_print_desc(
            TTE_RED_TAG "+15 " TTE_BLACK_TAG "Mult\n" TTE_GREEN_TAG "Never" TTE_BLACK_TAG
                        " destroyed at end of round",
            dest_rect
        );
    }

    char desc[160];
    snprintf(
        desc,
        sizeof(desc),
        TTE_RED_TAG "+15 " TTE_BLACK_TAG "Mult\n" TTE_GREEN_TAG "%lu in %lu" TTE_BLACK_TAG
                    " chance destroyed at end of round",
        (unsigned long)mod_get_probability_numerator(1),
        (unsigned long)denom
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_gros_michel_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = 15;
        return JOKER_EFFECT_FLAG_MULT;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END)
    {
        u32 denom = vc_get_gros_michel_denom();
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        if (denom > 0 && mod_roll_probability(1, denom, RNG_SEQ_MOD_JOKERS))
        {
            mod_ban_joker_in_shop(joker->id);
            int cavendish_id = mod_find_joker_id_by_info(&vc_02_cavendish_joker_info);
            if (cavendish_id != UNDEFINED)
            {
                mod_unlock_joker_in_shop(cavendish_id);
            }
            effect->expire = true;
            effect->message = "Extinct!";
            return JOKER_EFFECT_FLAG_EXPIRE | JOKER_EFFECT_FLAG_MESSAGE;
        }

        effect->message = "Safe!";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_01_gros_michel,
    "Gros Michel",
    COMMON_JOKER,
    5,
    vc_gros_michelTiles,
    vc_gros_michelPal,
    0,
    vc_gros_michel_desc,
    vc_gros_michel_effect
);

/*******************************************************************************
 * 3. Cavendish (Common, $4) — X3 Mult; 1 in 1000 chance destroyed at round end
 *    Locked in shop until Gros Michel goes extinct during the current run.
 ******************************************************************************/
MOD_DECLARE_DESC(vc_cavendish_desc)
{
    (void)joker;
    char desc[160];
    snprintf(
        desc,
        sizeof(desc),
        TTE_RED_TAG "X3 " TTE_BLACK_TAG "Mult\n" TTE_GREEN_TAG "%lu in 1000" TTE_BLACK_TAG
                    " chance destroyed at end of round",
        (unsigned long)mod_get_probability_numerator(1)
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_cavendish_effect)
{
    (void)joker;
    (void)scored_card;

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult = 3;
        return JOKER_EFFECT_FLAG_XMULT;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        if (mod_roll_probability(1, 1000, RNG_SEQ_MOD_JOKERS))
        {
            effect->expire = true;
            effect->message = "Extinct!";
            return JOKER_EFFECT_FLAG_EXPIRE | JOKER_EFFECT_FLAG_MESSAGE;
        }

        effect->message = "Safe!";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_02_cavendish,
    "Cavendish",
    COMMON_JOKER,
    4,
    false,
    false,
    vc_cavendishTiles,
    vc_cavendishPal,
    0,
    vc_cavendish_desc,
    vc_cavendish_effect
);

/*******************************************************************************
 * 4. Supernova (Common, $5) — Adds times poker hand has been played this run
 ******************************************************************************/
MOD_DECLARE_DESC(vc_supernova_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Adds the number of times " TTE_YELLOW_TAG "poker hand" TTE_BLACK_TAG
                      " has been played this run to " TTE_RED_TAG "Mult",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_supernova_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    int hand_idx = (int)get_hand_type() - 1;
    if (hand_idx < 0 || hand_idx >= HAND_TYPE_MAX)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    u32 times_played = g_game_vars.nb_played_hands[hand_idx];
    if (times_played == 0)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->mult = times_played;
    return JOKER_EFFECT_FLAG_MULT;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_03_supernova,
    "Supernova",
    COMMON_JOKER,
    5,
    vc_supernovaTiles,
    vc_supernovaPal,
    0,
    vc_supernova_desc,
    vc_supernova_effect
);

/*******************************************************************************
 * 5. Green Joker (Common, $4) — +1 Mult per hand played, -1 Mult per discard
 ******************************************************************************/
MOD_DECLARE_DESC(vc_green_joker_desc)
{
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_RED_TAG "+1 " TTE_BLACK_TAG "Mult per hand played, " TTE_RED_TAG "-1 " TTE_BLACK_TAG
                    "Mult per discard\n(Currently " TTE_RED_TAG "+%ld " TTE_BLACK_TAG "Mult)",
        (long)joker->persistent_state
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_green_joker_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
        joker->persistent_state++;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "+1 Mult";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    if (joker_event == JOKER_EVENT_ON_HAND_DISCARDED)
    {
        if (mod_is_copy_joker(joker) || joker->persistent_state <= 0)
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
        joker->persistent_state--;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "-1 Mult";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_04_green_joker,
    "Green Joker",
    COMMON_JOKER,
    4,
    vc_green_jokerTiles,
    vc_green_jokerPal,
    0,
    vc_green_joker_desc,
    vc_green_joker_effect
);

/*******************************************************************************
 * 6. Square Joker (Common, $4) — Gains +4 Chips if played hand has 4 cards
 ******************************************************************************/
MOD_DECLARE_DESC(vc_square_joker_desc)
{
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_BLUE_TAG "+4 " TTE_BLACK_TAG
                      "Chips if played hand has exactly " TTE_YELLOW_TAG "4" TTE_BLACK_TAG
                      " cards\n(Currently " TTE_BLUE_TAG "+%ld " TTE_BLACK_TAG "Chips)",
        (long)joker->persistent_state
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_square_joker_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        if (!mod_is_copy_joker(joker) && get_played_size() == 4)
        {
            joker->persistent_state += 4;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+4 Chips";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->chips = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_CHIPS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_05_square_joker,
    "Square Joker",
    COMMON_JOKER,
    4,
    vc_square_jokerTiles,
    vc_square_jokerPal,
    0,
    vc_square_joker_desc,
    vc_square_joker_effect
);

/*******************************************************************************
 * 7. Smeared Joker (Uncommon, $7) — Hearts/Diamonds and Spades/Clubs match
 ******************************************************************************/
MOD_DECLARE_DESC(vc_smeared_joker_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_RED_TAG "Hearts" TTE_BLACK_TAG " and " TTE_YELLOW_TAG "Diamonds" TTE_BLACK_TAG
                    " count as same suit, " TTE_DARK_BLUE_TAG "Spades" TTE_BLACK_TAG
                    " and " TTE_DARK_GREEN_TAG "Clubs" TTE_BLACK_TAG " count as same suit",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_smeared_joker_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_smeared_suits_source(1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_smeared_suits_source(-1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_06_smeared_joker,
    "Smeared Joker",
    UNCOMMON_JOKER,
    7,
    vc_smeared_jokerTiles,
    vc_smeared_jokerPal,
    0,
    vc_smeared_joker_desc,
    vc_smeared_joker_effect
);

/*******************************************************************************
 * 8. Flash Card (Uncommon, $5) — Gains +2 Mult per reroll in the shop
 ******************************************************************************/
MOD_DECLARE_DESC(vc_flash_card_desc)
{
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_RED_TAG "+2 " TTE_BLACK_TAG
                      "Mult per reroll in the shop\n(Currently " TTE_RED_TAG "+%ld " TTE_BLACK_TAG
                      "Mult)",
        (long)joker->persistent_state
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_flash_card_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_SHOP_REROLL)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
        joker->persistent_state += 2;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "+2 Mult";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_07_flash_card,
    "Flash Card",
    UNCOMMON_JOKER,
    5,
    vc_flash_cardTiles,
    vc_flash_cardPal,
    0,
    vc_flash_card_desc,
    vc_flash_card_effect
);

/*******************************************************************************
 * 9. Card Sharp (Uncommon, $6) — X3 Mult if hand already played this round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_card_sharp_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_RED_TAG "X3 " TTE_BLACK_TAG "Mult if played " TTE_YELLOW_TAG "poker hand" TTE_BLACK_TAG
                    " has already been played this round",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_card_sharp_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    if (mod_get_round_hand_played_count(get_hand_type()) >= 2)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult = 3;
        return JOKER_EFFECT_FLAG_XMULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_08_card_sharp,
    "Card Sharp",
    UNCOMMON_JOKER,
    6,
    vc_card_sharpTiles,
    vc_card_sharpPal,
    0,
    vc_card_sharp_desc,
    vc_card_sharp_effect
);

/*******************************************************************************
 * 10. Hit the Road (Rare, $8) — Gains X0.5 Mult per Jack discarded this round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_hit_the_road_desc)
{
    char xmult_str[16];
    char desc[256];
    format_xmult_tenths(xmult_str, sizeof(xmult_str), 10 + joker->persistent_state);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_RED_TAG "X0.5 " TTE_BLACK_TAG "Mult per " TTE_YELLOW_TAG
                      "Jack" TTE_BLACK_TAG " discarded this round\n(Currently " TTE_RED_TAG
                      "%s " TTE_BLACK_TAG "Mult)",
        xmult_str
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_hit_the_road_effect)
{
    if (joker_event == JOKER_EVENT_ON_CARD_DISCARDED && scored_card != NULL)
    {
        if (!mod_is_copy_joker(joker) && scored_card->rank == JACK)
        {
            joker->persistent_state += 5;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+X0.5";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult_tenths = (u32)(10 + joker->persistent_state);
        return JOKER_EFFECT_FLAG_XMULT_TENTHS;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && joker->persistent_state > 0)
    {
        joker->persistent_state = 0;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "Reset!";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_09_hit_the_road,
    "Hit the Road",
    RARE_JOKER,
    8,
    vc_hit_the_roadTiles,
    vc_hit_the_roadPal,
    0,
    vc_hit_the_road_desc,
    vc_hit_the_road_effect
);

/*******************************************************************************
 * 11. Mime (Uncommon, $5) — Retrigger all card held in hand abilities
 ******************************************************************************/
MOD_DECLARE_DESC(vc_mime_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Retrigger all card " TTE_YELLOW_TAG "held in hand" TTE_BLACK_TAG
                      " abilities",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_mime_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        // Held cards iterate downward from hand_top to 0, so initialize strictly above max index
        joker->scoring_state = MAX_HAND_SIZE;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_HELD_END)
    {
        int held_idx = get_scored_card_index();
        if (mod_did_held_card_trigger() && joker->scoring_state > held_idx)
        {
            joker->scoring_state = held_idx;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->retrigger = true;
            effect->message = "Again!";
            return JOKER_EFFECT_FLAG_RETRIGGER | JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_10_mime,
    "Mime",
    UNCOMMON_JOKER,
    5,
    vc_mimeTiles,
    vc_mimePal,
    0,
    vc_mime_desc,
    vc_mime_effect
);

/*******************************************************************************
 * 12. Baron (Rare, $8) — Each King held in hand gives X1.5 Mult
 ******************************************************************************/
MOD_DECLARE_DESC(vc_baron_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Each " TTE_YELLOW_TAG "King" TTE_BLACK_TAG " held in hand gives " TTE_RED_TAG
                      "X1.5 " TTE_BLACK_TAG "Mult",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_baron_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_HELD, joker_event);

    if (scored_card->rank == KING)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult_tenths = 15;
        return JOKER_EFFECT_FLAG_XMULT_TENTHS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_11_baron,
    "Baron",
    RARE_JOKER,
    8,
    vc_baronTiles,
    vc_baronPal,
    0,
    vc_baron_desc,
    vc_baron_effect
);

/*******************************************************************************
 * 13. Wee Joker (Rare, $8) — Gains +8 Chips when each played 2 is scored
 ******************************************************************************/
MOD_DECLARE_DESC(vc_wee_joker_desc)
{
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_BLUE_TAG "+8 " TTE_BLACK_TAG
                      "Chips when each played " TTE_YELLOW_TAG "2" TTE_BLACK_TAG
                      " is scored\n(Currently " TTE_BLUE_TAG "+%ld " TTE_BLACK_TAG "Chips)",
        (long)joker->persistent_state
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_wee_joker_effect)
{
    if (joker_event == JOKER_EVENT_ON_CARD_SCORED && scored_card != NULL)
    {
        if (!mod_is_copy_joker(joker) && scored_card->rank == TWO)
        {
            joker->persistent_state += 8;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+8 Chips";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->chips = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_CHIPS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_12_wee_joker,
    "Wee Joker",
    RARE_JOKER,
    8,
    vc_wee_jokerTiles,
    vc_wee_jokerPal,
    0,
    vc_wee_joker_desc,
    vc_wee_joker_effect
);

/*******************************************************************************
 * 14. Invisible Joker (Rare, $8) — After 2 rounds, sell to duplicate a Joker
 ******************************************************************************/
MOD_DECLARE_DESC(vc_invisible_joker_desc)
{
    char desc[256];
    s32 rounds = joker->persistent_state;
    if (rounds > 2)
    {
        rounds = 2;
    }
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "After " TTE_YELLOW_TAG "2" TTE_BLACK_TAG
                      " rounds, sell this card to Duplicate a random " TTE_YELLOW_TAG
                      "Joker" TTE_BLACK_TAG "\n(Currently " TTE_YELLOW_TAG "%ld/2" TTE_BLACK_TAG
                      ")",
        (long)rounds
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_invisible_joker_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_ROUND_END)
    {
        if (joker->persistent_state < 2)
        {
            joker->persistent_state++;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = (joker->persistent_state >= 2) ? "Active!" : "1/2";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_SOLD && joker->persistent_state >= 2)
    {
        mod_duplicate_random_other_joker(joker, RNG_SEQ_MOD_JOKERS);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_13_invisible_joker,
    "Invisible Joker",
    RARE_JOKER,
    8,
    vc_invisible_jokerTiles,
    vc_invisible_jokerPal,
    0,
    vc_invisible_joker_desc,
    vc_invisible_joker_effect
);

/*******************************************************************************
 * 15. Runner (Common, $5) — Gains +15 Chips if played hand contains a Straight
 ******************************************************************************/
MOD_DECLARE_DESC(vc_runner_desc)
{
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_BLUE_TAG "+15 " TTE_BLACK_TAG
                      "Chips if played hand contains a " TTE_YELLOW_TAG "Straight" TTE_BLACK_TAG
                      "\n(Currently " TTE_BLUE_TAG "+%ld " TTE_BLACK_TAG "Chips)",
        (long)joker->persistent_state
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_runner_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        if (!mod_is_copy_joker(joker) && get_contained_hands()->STRAIGHT)
        {
            joker->persistent_state += 15;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+15 Chips";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->chips = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_CHIPS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_14_runner,
    "Runner",
    COMMON_JOKER,
    5,
    vc_runnerTiles,
    vc_runnerPal,
    0,
    vc_runner_desc,
    vc_runner_effect
);

/*******************************************************************************
 * 16. Burglar (Uncommon, $6) — On Blind select: +3 Hands, lose all discards
 ******************************************************************************/
MOD_DECLARE_DESC(vc_burglar_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "When " TTE_YELLOW_TAG "Blind" TTE_BLACK_TAG
                      " is selected, gain " TTE_BLUE_TAG "+3 " TTE_BLACK_TAG
                      "Hands and lose all " TTE_RED_TAG "discards",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_burglar_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_BLIND_SELECTED, joker_event);

    g_game_vars.hands += 3;
    g_game_vars.discards = 0;
    display_hands();
    display_discards();

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->message = "+3 Hands";
    return JOKER_EFFECT_FLAG_MESSAGE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_15_burglar,
    "Burglar",
    UNCOMMON_JOKER,
    6,
    vc_burglarTiles,
    vc_burglarPal,
    0,
    vc_burglar_desc,
    vc_burglar_effect
);

/*******************************************************************************
 * 17. Swashbuckler (Common, $4) — Adds sell value of all other Jokers to Mult
 ******************************************************************************/
MOD_DECLARE_DESC(vc_swashbuckler_desc)
{
    char desc[256];
    int bonus = swashbuckler_sum_other_sell_values(joker);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Adds sell value of all other owned " TTE_YELLOW_TAG "Jokers" TTE_BLACK_TAG
                      " to Mult\n(Currently " TTE_RED_TAG "+%d " TTE_BLACK_TAG "Mult)",
        bonus
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_swashbuckler_effect)
{
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    int bonus = swashbuckler_sum_other_sell_values(joker);
    if (bonus <= 0)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->mult = (u32)bonus;
    return JOKER_EFFECT_FLAG_MULT;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_16_swashbuckler,
    "Swashbuckler",
    COMMON_JOKER,
    4,
    vc_swashbucklerTiles,
    vc_swashbucklerPal,
    0,
    vc_swashbuckler_desc,
    vc_swashbuckler_effect
);

/*******************************************************************************
 * 18. Juggler (Common, $4) — +1 hand size
 ******************************************************************************/
MOD_DECLARE_DESC(vc_juggler_desc)
{
    (void)joker;
    return mod_print_desc(TTE_YELLOW_TAG "+1 " TTE_BLACK_TAG "hand size", dest_rect);
}

MOD_DECLARE_EFFECT(vc_juggler_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_hand_size_bonus(1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_hand_size_bonus(-1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_17_juggler,
    "Juggler",
    COMMON_JOKER,
    4,
    vc_jugglerTiles,
    vc_jugglerPal,
    0,
    vc_juggler_desc,
    vc_juggler_effect
);

/*******************************************************************************
 * 19. Madness (Uncommon, $7) — On Small/Big Blind: +X0.5 Mult & destroy a Joker
 ******************************************************************************/
MOD_DECLARE_DESC(vc_madness_desc)
{
    char xmult_str[16];
    char desc[256];
    s32 tenths = (joker->persistent_state >= 10) ? joker->persistent_state : 10;
    format_xmult_tenths(xmult_str, sizeof(xmult_str), tenths);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "On Small or Big Blind, gain " TTE_RED_TAG "X0.5 " TTE_BLACK_TAG
                      "Mult and destroy a random " TTE_YELLOW_TAG "Joker" TTE_BLACK_TAG
                      "\n(Currently " TTE_RED_TAG "%s" TTE_BLACK_TAG ")",
        xmult_str
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_madness_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 10; // X1.0 in tenths
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
        if (g_game_vars.current_blind == BLIND_TYPE_SMALL ||
            g_game_vars.current_blind == BLIND_TYPE_BIG)
        {
            if (joker->persistent_state < 10)
            {
                joker->persistent_state = 10;
            }
            joker->persistent_state += 5;
            if (!mod_get_cfg_bool(MOD_PACK_REF(vanilla_completed), VC_CFG_MADNESS_SAFE))
            {
                mod_destroy_random_other_joker(joker, RNG_SEQ_MOD_JOKERS);
            }

            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+X0.5";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 10)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult_tenths = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_XMULT_TENTHS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_18_madness,
    "Madness",
    UNCOMMON_JOKER,
    7,
    vc_madnessTiles,
    vc_madnessPal,
    0,
    vc_madness_desc,
    vc_madness_effect
);

/*******************************************************************************
 * 20. Showman (Uncommon, $5) — Joker cards may appear multiple times
 ******************************************************************************/
MOD_DECLARE_DESC(vc_showman_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_YELLOW_TAG "Joker" TTE_BLACK_TAG " cards may appear multiple times",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_showman_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_allow_duplicates_source(1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_allow_duplicates_source(-1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_19_showman,
    "Showman",
    UNCOMMON_JOKER,
    5,
    vc_showmanTiles,
    vc_showmanPal,
    0,
    vc_showman_desc,
    vc_showman_effect
);

/*******************************************************************************
 * 21. Obelisk (Rare, $8) — +X0.2 Mult per consecutive hand without most played
 ******************************************************************************/
MOD_DECLARE_DESC(vc_obelisk_desc)
{
    char xmult_str[16];
    char desc[256];
    s32 tenths = (joker->persistent_state >= 10) ? joker->persistent_state : 10;
    format_xmult_tenths(xmult_str, sizeof(xmult_str), tenths);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Gains " TTE_RED_TAG "X0.2 " TTE_BLACK_TAG
                      "Mult per hand without your most played " TTE_YELLOW_TAG
                      "poker hand" TTE_BLACK_TAG "\n(Currently " TTE_RED_TAG "%s" TTE_BLACK_TAG ")",
        xmult_str
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_obelisk_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 10; // X1.0 in tenths
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
        if (joker->persistent_state < 10)
        {
            joker->persistent_state = 10;
        }

        if (mod_was_played_hand_most_played())
        {
            if (joker->persistent_state > 10)
            {
                joker->persistent_state = 10;
                JokerEffect* effect = mod_prepare_effect(joker_effect);
                effect->message = "Reset!";
                return JOKER_EFFECT_FLAG_MESSAGE;
            }
            return JOKER_EFFECT_FLAG_NONE;
        }

        joker->persistent_state += 2;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "+X0.2";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 10)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult_tenths = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_XMULT_TENTHS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_20_obelisk,
    "Obelisk",
    RARE_JOKER,
    8,
    vc_obeliskTiles,
    vc_obeliskPal,
    0,
    vc_obelisk_desc,
    vc_obelisk_effect
);

/*******************************************************************************
 * 22. Credit Card (Common, $1) — Go up to -$20 in debt
 ******************************************************************************/
MOD_DECLARE_DESC(vc_credit_card_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Go up to " TTE_RED_TAG "-$20" TTE_BLACK_TAG " in debt",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_credit_card_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_debt_limit(20);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_debt_limit(-20);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_21_credit_card,
    "Credit Card",
    COMMON_JOKER,
    1,
    vc_credit_cardTiles,
    vc_credit_cardPal,
    0,
    vc_credit_card_desc,
    vc_credit_card_effect
);

/*******************************************************************************
 * 23. Ceremonial Dagger (Uncommon, $6) — On Blind select, destroy right Joker
 *     and permanently add double its sell value to this Mult
 ******************************************************************************/
MOD_DECLARE_DESC(vc_ceremonial_dagger_desc)
{
    char desc[256];
    s32 bonus = (joker->persistent_state > 0) ? joker->persistent_state : 0;
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "On Blind select, destroy right " TTE_YELLOW_TAG "Joker" TTE_BLACK_TAG
                      ", gain 2X sell value Mult\n(Currently " TTE_RED_TAG "+%ld" TTE_BLACK_TAG ")",
        (long)bonus
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_ceremonial_dagger_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 0;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }

        int sell_val = 0;
        if (mod_destroy_joker_to_right(joker, &sell_val))
        {
            int mult_gain = sell_val * 2;
            joker->persistent_state += mult_gain;

            static char s_dagger_msg[24];
            snprintf(s_dagger_msg, sizeof(s_dagger_msg), "+%d Mult", mult_gain);
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = s_dagger_msg;
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_22_ceremonial_dagger,
    "Ceremonial Dagger",
    UNCOMMON_JOKER,
    6,
    vc_ceremonial_daggerTiles,
    vc_ceremonial_daggerPal,
    0,
    vc_ceremonial_dagger_desc,
    vc_ceremonial_dagger_effect
);

/*******************************************************************************
 * 24. Faceless Joker (Common, $4) — Earn $5 if 3+ face cards discarded at once
 ******************************************************************************/
MOD_DECLARE_DESC(vc_faceless_joker_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Earn " TTE_YELLOW_TAG "$5" TTE_BLACK_TAG " if " TTE_YELLOW_TAG
                      "3" TTE_BLACK_TAG " or more " TTE_YELLOW_TAG "face" TTE_BLACK_TAG
                      " cards are discarded at the same time",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_faceless_joker_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_HAND_DISCARDED, joker_event);

    if (mod_get_discarded_face_count() >= 3)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = 5;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_23_faceless_joker,
    "Faceless Joker",
    COMMON_JOKER,
    4,
    vc_facelessTiles,
    vc_facelessPal,
    0,
    vc_faceless_joker_desc,
    vc_faceless_joker_effect
);

/*******************************************************************************
 * 25. Oops! All 6s (Uncommon, $4) — Doubles all listed probabilities
 ******************************************************************************/
MOD_DECLARE_DESC(vc_oops_all_6s_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Doubles all " TTE_GREEN_TAG "listed probabilities" TTE_BLACK_TAG
                      "\n(ex: " TTE_GREEN_TAG "1 in 3" TTE_BLACK_TAG " to " TTE_GREEN_TAG
                      "2 in 3" TTE_BLACK_TAG ")",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_oops_all_6s_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_probability_doubler_source(1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_probability_doubler_source(-1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_24_oops_all_6s,
    "Oops! All 6s",
    UNCOMMON_JOKER,
    4,
    vc_opps_all_6Tiles,
    vc_opps_all_6Pal,
    0,
    vc_oops_all_6s_desc,
    vc_oops_all_6s_effect
);

/*******************************************************************************
 * 26. Merry Andy (Uncommon, $7) — +3 discards each round, -1 hand size
 ******************************************************************************/
MOD_DECLARE_DESC(vc_merry_andy_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_RED_TAG "+3 " TTE_BLACK_TAG "discards each round,\n" TTE_RED_TAG "-1 " TTE_BLACK_TAG
                    "hand size",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_merry_andy_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_discards_bonus(3);
        mod_add_hand_size_bonus(-1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_discards_bonus(-3);
        mod_add_hand_size_bonus(1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_25_merry_andy,
    "Merry Andy",
    UNCOMMON_JOKER,
    7,
    vc_merry_andyTiles,
    vc_merry_andyPal,
    0,
    vc_merry_andy_desc,
    vc_merry_andy_effect
);

/*******************************************************************************
 * 27. Cloud 9 (Uncommon, $7) — Earn $1 for each 9 in full deck at end of round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_cloud_9_desc)
{
    (void)joker;
    char desc[256];
    int nines = mod_count_full_deck_rank(NINE);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG
        "Earn " TTE_YELLOW_TAG "$1" TTE_BLACK_TAG " for each " TTE_YELLOW_TAG "9" TTE_BLACK_TAG
        " in your full deck at end of round\n(Currently " TTE_YELLOW_TAG "$%d" TTE_BLACK_TAG ")",
        nines
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_cloud_9_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_ROUND_END, joker_event);

    int nines = mod_count_full_deck_rank(NINE);
    if (nines > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = nines;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_26_cloud_9,
    "Cloud 9",
    UNCOMMON_JOKER,
    7,
    vc_cloud_9Tiles,
    vc_cloud_9Pal,
    0,
    vc_cloud_9_desc,
    vc_cloud_9_effect
);

/*******************************************************************************
 * 28. Mr. Bones (Uncommon, $5) — Prevents Death if score >= 25% of blind req;
 *     self destructs
 ******************************************************************************/
MOD_DECLARE_DESC(vc_mr_bones_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Prevents Death if chips scored are at least " TTE_YELLOW_TAG
                      "25%" TTE_BLACK_TAG " of required chips\n" TTE_RED_TAG "self destructs",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_mr_bones_effect)
{
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_DEATH_PREVENT, joker_event);

    if (mod_is_copy_joker(joker))
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    u32 blind_req = blind_get_requirement(g_game_vars.current_blind, g_game_vars.ante);
    if ((u64)g_game_vars.score * 4ULL >= (u64)blind_req)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->expire = true;
        effect->message = "Saved!";
        return JOKER_EFFECT_FLAG_PREVENT_DEATH | JOKER_EFFECT_FLAG_EXPIRE |
               JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_27_mr_bones,
    "Mr. Bones",
    UNCOMMON_JOKER,
    5,
    vc_mr_bonesTiles,
    vc_mr_bonesPal,
    0,
    vc_mr_bones_desc,
    vc_mr_bones_effect
);

/*******************************************************************************
 * Shared suit / rank formatting helpers (Castle & The Idol)
 ******************************************************************************/
static const char* vc_suit_desc_colored(u8 suit)
{
    switch (suit)
    {
        case DIAMONDS:
            return TTE_YELLOW_TAG "Diamonds";
        case CLUBS:
            return TTE_DARK_GREEN_TAG "Clubs";
        case HEARTS:
            return TTE_RED_TAG "Hearts";
        case SPADES:
        default:
            return TTE_DARK_BLUE_TAG "Spades";
    }
}

static char* vc_suit_popup_colored(u8 suit)
{
    switch (suit)
    {
        case DIAMONDS:
            return TTE_YELLOW_TAG "Diamonds";
        case CLUBS:
            return TTE_GREEN_TAG "Clubs";
        case HEARTS:
            return TTE_RED_TAG "Hearts";
        case SPADES:
        default:
            return TTE_BLUE_TAG "Spades";
    }
}

static const char* vc_suit_popup_short_colored(u8 suit)
{
    switch (suit)
    {
        case DIAMONDS:
            return TTE_YELLOW_TAG "Diam";
        case CLUBS:
            return TTE_GREEN_TAG "Club";
        case HEARTS:
            return TTE_RED_TAG "Heart";
        case SPADES:
        default:
            return TTE_BLUE_TAG "Spade";
    }
}

static const char* vc_rank_full_name(u8 rank)
{
    static const char* const NAMES[NUM_RANKS] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "Jack", "Queen", "King", "Ace"
    };
    return (rank < NUM_RANKS) ? NAMES[rank] : "Ace";
}

static const char* vc_rank_short_name(u8 rank)
{
    static const char* const NAMES[NUM_RANKS] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
    };
    return (rank < NUM_RANKS) ? NAMES[rank] : "A";
}

/*******************************************************************************
 * 29. Arrowhead (Uncommon, $7) — Played Spade cards give +50 Chips when scored
 ******************************************************************************/
MOD_DECLARE_DESC(vc_arrowhead_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Played cards with " TTE_SPADE_TAG TTE_BLACK_TAG "suit give " TTE_BLUE_TAG
                      "+50" TTE_BLACK_TAG " Chips when scored",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_arrowhead_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    if (mod_card_suits_match(scored_card->suit, SPADES))
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->chips = 50;
        return JOKER_EFFECT_FLAG_CHIPS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_28_arrowhead,
    "Arrowhead",
    UNCOMMON_JOKER,
    7,
    vc_arrowheadTiles,
    vc_arrowheadPal,
    0,
    vc_arrowhead_desc,
    vc_arrowhead_effect
);

/*******************************************************************************
 * 30. Bloodstone (Uncommon, $7) — 1 in 2 chance for played Heart cards to give
 *     X1.5 Mult when scored
 ******************************************************************************/
MOD_DECLARE_DESC(vc_bloodstone_desc)
{
    (void)joker;
    char desc[256];
    u32 num = mod_get_probability_numerator(1);
    snprintf(
        desc,
        sizeof(desc),
        TTE_GREEN_TAG "%lu in 2" TTE_BLACK_TAG " chance for played cards with " TTE_RED_TAG
                      "Heart" TTE_BLACK_TAG " suit to give " TTE_RED_TAG "X1.5" TTE_BLACK_TAG
                      " Mult when scored",
        (unsigned long)num
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_bloodstone_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    if (mod_card_suits_match(scored_card->suit, HEARTS) &&
        mod_roll_probability(1, 2, RNG_SEQ_MOD_JOKERS))
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult_tenths = 15;
        return JOKER_EFFECT_FLAG_XMULT_TENTHS;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_29_bloodstone,
    "Bloodstone",
    UNCOMMON_JOKER,
    7,
    true,
    true,
    vc_blood_stoneTiles,
    vc_blood_stonePal,
    0,
    vc_bloodstone_desc,
    vc_bloodstone_effect
);

/*******************************************************************************
 * 31. Onyx Agate (Uncommon, $7) — Played Club cards give +7 Mult when scored
 ******************************************************************************/
MOD_DECLARE_DESC(vc_onyx_agate_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Played cards with " TTE_CLUB_TAG TTE_BLACK_TAG "suit give " TTE_RED_TAG
                      "+7" TTE_BLACK_TAG " Mult when scored",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_onyx_agate_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    if (mod_card_suits_match(scored_card->suit, CLUBS))
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = 7;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_30_onyx_agate,
    "Onyx Agate",
    UNCOMMON_JOKER,
    7,
    vc_onyx_agateTiles,
    vc_onyx_agatePal,
    0,
    vc_onyx_agate_desc,
    vc_onyx_agate_effect
);

/*******************************************************************************
 * 32. Rough Gem (Uncommon, $7) — Played Diamond cards earn $1 when scored
 ******************************************************************************/
MOD_DECLARE_DESC(vc_rough_gem_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Played cards with " TTE_DIAMOND_TAG TTE_BLACK_TAG "suit earn " TTE_YELLOW_TAG
                      "$1" TTE_BLACK_TAG " when scored",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_rough_gem_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    if (mod_card_suits_match(scored_card->suit, DIAMONDS))
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = 1;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_31_rough_gem,
    "Rough Gem",
    UNCOMMON_JOKER,
    7,
    vc_rough_gemTiles,
    vc_rough_gemPal,
    0,
    vc_rough_gem_desc,
    vc_rough_gem_effect
);

/*******************************************************************************
 * 33. Turtle Bean (Uncommon, $6) — +5 hand size, reduces by 1 every round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_turtle_bean_desc)
{
    char desc[256];
    s32 bonus = (joker != NULL) ? joker->persistent_state : 5;
    snprintf(
        desc,
        sizeof(desc),
        TTE_YELLOW_TAG "+%ld" TTE_BLACK_TAG " hand size, reduces by " TTE_RED_TAG "1" TTE_BLACK_TAG
                       " every round",
        (long)bonus
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_turtle_bean_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 5;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        if (joker->persistent_state > 0)
        {
            mod_add_hand_size_bonus(joker->persistent_state);
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        if (joker->persistent_state > 0)
        {
            mod_add_hand_size_bonus(-joker->persistent_state);
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && !mod_is_copy_joker(joker))
    {
        if (joker->persistent_state > 0)
        {
            joker->persistent_state--;
            mod_add_hand_size_bonus(-1);

            JokerEffect* effect = mod_prepare_effect(joker_effect);
            if (joker->persistent_state <= 0)
            {
                effect->expire = true;
                effect->message = "Eaten!";
                return JOKER_EFFECT_FLAG_EXPIRE | JOKER_EFFECT_FLAG_MESSAGE;
            }

            effect->message = "-1";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_32_turtle_bean,
    "Turtle Bean",
    UNCOMMON_JOKER,
    6,
    true,
    true,
    vc_turtle_beanTiles,
    vc_turtle_beanPal,
    0,
    vc_turtle_bean_desc,
    vc_turtle_bean_effect
);

/*******************************************************************************
 * 34. Riff-raff (Common, $6) — When Blind is selected, create 2 Common Jokers
 *     (Must have room)
 ******************************************************************************/
MOD_DECLARE_DESC(vc_riff_raff_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "When " TTE_YELLOW_TAG "Blind" TTE_BLACK_TAG " is selected, create "
                      TTE_YELLOW_TAG "2" TTE_BLACK_TAG " " TTE_BLUE_TAG "Common" TTE_BLACK_TAG
                      " Jokers\n(Must have room)",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_riff_raff_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_BLIND_SELECTED, joker_event);

    List* owned = get_jokers_list();
    Item* capacity_probe = (owned != NULL) ? (Item*)list_get_at_idx(owned, 0) : NULL;
    int spawned = 0;

    for (int i = 0; i < 2; i++)
    {
        if (capacity_probe == NULL || !joker_object_can_acquire(capacity_probe))
        {
            break;
        }

        int rolled_id = joker_roll_id(COMMON_JOKER, RNG_SEQ_MOD_JOKERS);
        Joker* created = joker_new((u8)rolled_id);
        if (created == NULL)
        {
            break;
        }

        JokerObject* created_obj = joker_object_new(created);
        if (created_obj == NULL)
        {
            joker_destroy(&created);
            break;
        }

        joker_set_rollable(rolled_id, false);
        created_obj->is_owned = true;
        created_obj->x = int2fx(120);
        created_obj->y = int2fx(0);
        joker_object_add_to_owned((Item*)created_obj);
        spawned++;
    }

    if (spawned > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = (spawned == 2) ? "+2 Jokers" : "+1 Joker";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_33_riff_raff,
    "Riff-raff",
    COMMON_JOKER,
    6,
    vc_riff_raffTiles,
    vc_riff_raffPal,
    0,
    vc_riff_raff_desc,
    vc_riff_raff_effect
);

/*******************************************************************************
 * 35. Castle (Uncommon, $6) — Gains +3 Chips per discarded <Suit> card,
 *     suit changes every round
 ******************************************************************************/
static inline u8 vc_castle_get_suit(const Joker* joker)
{
    return (joker != NULL) ? (u8)(joker->persistent_state & 0x3) : SPADES;
}

static inline s32 vc_castle_get_chips(const Joker* joker)
{
    return (joker != NULL) ? (joker->persistent_state >> 2) : 0;
}

static inline void vc_castle_set_state(Joker* joker, s32 chips, u8 suit)
{
    joker->persistent_state = (chips << 2) | (s32)(suit & 0x3);
}

MOD_DECLARE_DESC(vc_castle_desc)
{
    char desc[256];
    u8 suit = vc_castle_get_suit(joker);
    s32 chips = vc_castle_get_chips(joker);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLUE_TAG "+3" TTE_BLACK_TAG " Chips per discarded %s" TTE_BLACK_TAG
                     ", suit changes each round\n(Currently " TTE_BLUE_TAG "+%ld" TTE_BLACK_TAG ")",
        vc_suit_desc_colored(suit),
        (long)chips
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_castle_effect)
{
    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        // shortcut: uniform over 4 suits while GBAlatro has no deck editing; switch to full-deck
        // sampling once deck modification lands
        u8 init_suit = (u8)(rng_get_u32(RNG_SEQ_MOD_JOKERS) % NUM_SUITS);
        vc_castle_set_state(joker, 0, init_suit);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_DISCARDED && scored_card != NULL)
    {
        u8 target_suit = vc_castle_get_suit(joker);
        if (!mod_is_copy_joker(joker) && mod_card_suits_match(scored_card->suit, target_suit))
        {
            s32 new_chips = vc_castle_get_chips(joker) + 3;
            vc_castle_set_state(joker, new_chips, target_suit);
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "+3 Chips";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        s32 chips = vc_castle_get_chips(joker);
        if (chips > 0)
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->chips = (u32)chips;
            return JOKER_EFFECT_FLAG_CHIPS;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && !mod_is_copy_joker(joker))
    {
        // shortcut: uniform over 4 suits while GBAlatro has no deck editing; switch to full-deck
        // sampling once deck modification lands
        u8 new_suit = (u8)(rng_get_u32(RNG_SEQ_MOD_JOKERS) % NUM_SUITS);
        vc_castle_set_state(joker, vc_castle_get_chips(joker), new_suit);
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = vc_suit_popup_colored(new_suit);
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_34_castle,
    "Castle",
    UNCOMMON_JOKER,
    6,
    true,
    true,
    vc_castleTiles,
    vc_castlePal,
    0,
    vc_castle_desc,
    vc_castle_effect
);

/*******************************************************************************
 * 36. The Idol (Uncommon, $6) — Each played <Rank> of <Suit> gives X2 Mult
 *     when scored, card changes every round
 ******************************************************************************/
static inline u8 vc_idol_get_suit(const Joker* joker)
{
    return (joker != NULL) ? (u8)(joker->persistent_state & 0x3) : SPADES;
}

static inline u8 vc_idol_get_rank(const Joker* joker)
{
    u8 rank = (joker != NULL) ? (u8)((joker->persistent_state >> 2) & 0xF) : ACE;
    return (rank < NUM_RANKS) ? rank : ACE;
}

static inline void vc_idol_set_state(Joker* joker, u8 rank, u8 suit)
{
    joker->persistent_state = ((s32)(rank % NUM_RANKS) << 2) | (s32)(suit & 0x3);
}

static char s_idol_round_end_popup[32];

MOD_DECLARE_DESC(vc_the_idol_desc)
{
    char desc[256];
    u8 rank = vc_idol_get_rank(joker);
    u8 suit = vc_idol_get_suit(joker);
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Each played " TTE_YELLOW_TAG "%s" TTE_BLACK_TAG " of %s" TTE_BLACK_TAG
                      " gives " TTE_RED_TAG "X2" TTE_BLACK_TAG
                      " Mult when scored, changes each round",
        vc_rank_full_name(rank),
        vc_suit_desc_colored(suit)
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_the_idol_effect)
{
    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        // shortcut: uniform over 52 standard cards while GBAlatro has no deck editing; switch to
        // full-deck sampling once deck modification lands
        u32 pick = rng_get_u32(RNG_SEQ_MOD_JOKERS) % (NUM_RANKS * NUM_SUITS);
        vc_idol_set_state(joker, (u8)(pick / NUM_SUITS), (u8)(pick % NUM_SUITS));
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_SCORED && scored_card != NULL)
    {
        if (scored_card->rank == vc_idol_get_rank(joker) &&
            mod_card_suits_match(scored_card->suit, vc_idol_get_suit(joker)))
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->xmult = 2;
            return JOKER_EFFECT_FLAG_XMULT;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && !mod_is_copy_joker(joker))
    {
        // shortcut: uniform over 52 standard cards while GBAlatro has no deck editing; switch to
        // full-deck sampling once deck modification lands
        u32 pick = rng_get_u32(RNG_SEQ_MOD_JOKERS) % (NUM_RANKS * NUM_SUITS);
        u8 new_rank = (u8)(pick / NUM_SUITS);
        u8 new_suit = (u8)(pick % NUM_SUITS);
        vc_idol_set_state(joker, new_rank, new_suit);

        snprintf(
            s_idol_round_end_popup,
            sizeof(s_idol_round_end_popup),
            "%s %s",
            vc_rank_short_name(new_rank),
            vc_suit_popup_short_colored(new_suit)
        );
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = s_idol_round_end_popup;
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_35_the_idol,
    "The Idol",
    UNCOMMON_JOKER,
    6,
    true,
    true,
    vc_idolTiles,
    vc_idolPal,
    0,
    vc_the_idol_desc,
    vc_the_idol_effect
);

/*******************************************************************************
 * 37. Chaos the Clown (Common, $4) — 1 free Reroll per shop
 ******************************************************************************/
static void vc_chaos_redraw_reroll_cost(void)
{
    // Clear previous reroll digits before redrawing (handles "$10" -> "$0" shrink cleanly)
    tte_erase_rect(88, 96, 112, 104);
    shop_print_reroll_cost();
}

static int vc_chaos_count_ready(void)
{
    int chaos_id = mod_find_joker_id_by_info(&vc_36_chaos_the_clown_joker_info);
    if (chaos_id == UNDEFINED)
    {
        return 0;
    }

    List* jokers = get_jokers_list();
    if (jokers == NULL)
    {
        return 0;
    }

    int ready = 0;
    ListItr itr = list_itr_create(jokers);
    JokerObject* obj;
    while ((obj = list_itr_next(&itr)))
    {
        if (obj->joker != NULL && obj->joker->id == chaos_id && obj->joker->persistent_state > 0)
        {
            ready++;
        }
    }

    return ready;
}

static void vc_chaos_arm_free_reroll(bool print_now)
{
    int cur_cost = shop_get_reroll_cost();
    if (cur_cost > 0)
    {
        s_chaos_saved_reroll_cost = cur_cost;
        shop_set_reroll_cost(0);
        if (print_now)
        {
            vc_chaos_redraw_reroll_cost();
        }
    }
}

static void vc_chaos_restore_if_none_ready(bool print_now)
{
    if (vc_chaos_count_ready() == 0 && s_chaos_saved_reroll_cost > 0)
    {
        shop_set_reroll_cost(s_chaos_saved_reroll_cost);
        s_chaos_saved_reroll_cost = 0;
        if (print_now)
        {
            vc_chaos_redraw_reroll_cost();
        }
    }
}

MOD_DECLARE_DESC(vc_chaos_the_clown_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "1 free " TTE_GREEN_TAG "Reroll" TTE_BLACK_TAG " per shop",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_chaos_the_clown_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 1;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        joker->persistent_state = 1;
        if (game_get_state() == GAME_STATE_SHOP)
        {
            vc_chaos_arm_free_reroll(true);
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        joker->persistent_state = 0;
        vc_chaos_restore_if_none_ready(game_get_state() == GAME_STATE_SHOP);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && !mod_is_copy_joker(joker))
    {
        joker->persistent_state = 1;
        vc_chaos_arm_free_reroll(false);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_SHOP_REROLL && !mod_is_copy_joker(joker))
    {
        // Only consume one Chaos per free reroll (shop_reroll increments 0 -> 1 right before this)
        if (joker->persistent_state > 0 && shop_get_reroll_cost() == 1 &&
            s_chaos_saved_reroll_cost > 0)
        {
            joker->persistent_state = 0;
            if (vc_chaos_count_ready() > 0)
            {
                shop_set_reroll_cost(0);
                vc_chaos_redraw_reroll_cost();
            }
            else
            {
                shop_set_reroll_cost(s_chaos_saved_reroll_cost);
                s_chaos_saved_reroll_cost = 0;
                vc_chaos_redraw_reroll_cost();
            }
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "Free!";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_36_chaos_the_clown,
    "Chaos the Clown",
    COMMON_JOKER,
    4,
    vc_chaos_the_clownTiles,
    vc_chaos_the_clownPal,
    0,
    vc_chaos_the_clown_desc,
    vc_chaos_the_clown_effect
);

/*******************************************************************************
 * 38. Delayed Gratification (Common, $4) — Earn $2 per discard if no discards
 *     are used by end of the round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_delayed_gratification_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Earn " TTE_YELLOW_TAG "$2" TTE_BLACK_TAG " per " TTE_RED_TAG
                      "discard" TTE_BLACK_TAG " if no discards are used by end of round",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_delayed_gratification_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_ROUND_END, joker_event);

    int base_discards = game_get_base_discards();
    if (g_game_vars.discards > 0 && g_game_vars.discards >= base_discards)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = 2 * g_game_vars.discards;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_37_delayed_gratification,
    // Keep <= 17 chars to avoid unsigned centering underflow in upstream shop.c ITEM_NAME_TEXT_RECT
    "Delayed Grat.",
    COMMON_JOKER,
    4,
    vc_delayed_gratificationTiles,
    vc_delayed_gratificationPal,
    0,
    vc_delayed_gratification_desc,
    vc_delayed_gratification_effect
);

/*******************************************************************************
 * 39. Gift Card (Uncommon, $6) — Add $1 of sell value to every Joker at end
 *     of round
 ******************************************************************************/
static void vc_add_joker_sell_value(Joker* target, int delta)
{
    if (target == NULL || delta <= 0)
    {
        return;
    }
    // joker_get_sell_value() returns max(1, value / 2), so set value = (sell + delta) * 2
    int next_val = (joker_get_sell_value(target) + delta) * 2;
    target->value = (next_val > 255) ? 255 : (u8)next_val;
}

MOD_DECLARE_DESC(vc_gift_card_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Add " TTE_YELLOW_TAG "$1" TTE_BLACK_TAG " of " TTE_YELLOW_TAG
                      "sell value" TTE_BLACK_TAG " to every " TTE_YELLOW_TAG "Joker" TTE_BLACK_TAG
                      " at end of round",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_gift_card_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED && joker->persistent_state > 0)
    {
        // Restore Gift Card's own accumulated sell value across SRAM reload
        vc_add_joker_sell_value(joker, joker->persistent_state);
        return JOKER_EFFECT_FLAG_NONE;
    }

    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_ROUND_END, joker_event);

    if (mod_is_copy_joker(joker))
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    // shortcut: other Jokers' sell value increases do not persist across SRAM reload because
    // SaveGame does not store Joker.value; upgrade when SaveGame persists per-joker sell bonus
    List* jokers = get_jokers_list();
    if (jokers != NULL)
    {
        ListItr itr = list_itr_create(jokers);
        JokerObject* obj;
        while ((obj = list_itr_next(&itr)))
        {
            if (obj->joker != NULL)
            {
                vc_add_joker_sell_value(obj->joker, 1);
            }
        }
    }

    joker->persistent_state++;

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->message = "Value Up!";
    return JOKER_EFFECT_FLAG_MESSAGE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_38_gift_card,
    "Gift Card",
    UNCOMMON_JOKER,
    6,
    vc_gift_cardTiles,
    vc_gift_cardPal,
    0,
    vc_gift_card_desc,
    vc_gift_card_effect
);

/*******************************************************************************
 * 40. Ice Cream (Common, $5) — +100 Chips, -5 Chips for every hand played
 ******************************************************************************/
MOD_DECLARE_DESC(vc_ice_cream_desc)
{
    char desc[256];
    s32 chips = (joker != NULL) ? joker->persistent_state : 100;
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLUE_TAG "+%ld" TTE_BLACK_TAG " Chips\n" TTE_BLUE_TAG "-5" TTE_BLACK_TAG
                     " Chips for every hand played",
        (long)chips
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(vc_ice_cream_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 100;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->chips = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_CHIPS;
    }

    if (joker_event == JOKER_EVENT_ON_HAND_SCORED_END && !mod_is_copy_joker(joker))
    {
        joker->persistent_state -= 5;
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        if (joker->persistent_state <= 0)
        {
            joker->persistent_state = 0;
            effect->expire = true;
            effect->message = "Melted!";
            return JOKER_EFFECT_FLAG_EXPIRE | JOKER_EFFECT_FLAG_MESSAGE;
        }

        effect->message = "-5 Chips";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    vanilla_completed,
    vc_39_ice_cream,
    "Ice Cream",
    COMMON_JOKER,
    5,
    true,
    true,
    vc_ice_creamTiles,
    vc_ice_creamPal,
    0,
    vc_ice_cream_desc,
    vc_ice_cream_effect
);

/*******************************************************************************
 * 41. Troubadour (Uncommon, $6) — +2 hand size, -1 hand each round
 ******************************************************************************/
MOD_DECLARE_DESC(vc_troubadour_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_YELLOW_TAG "+2" TTE_BLACK_TAG " hand size,\n" TTE_BLUE_TAG "-1" TTE_BLACK_TAG
                       " hand each round",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(vc_troubadour_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_hand_size_bonus(2);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_hand_size_bonus(-2);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED && !mod_is_copy_joker(joker))
    {
        if (g_game_vars.hands > 1)
        {
            g_game_vars.hands--;
            display_hands();
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "-1 Hand";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_40_troubadour,
    "Troubadour",
    UNCOMMON_JOKER,
    6,
    vc_troubadourTiles,
    vc_troubadourPal,
    0,
    vc_troubadour_desc,
    vc_troubadour_effect
);

/*******************************************************************************
 * 42. Splash (Common, $3) — Every played card counts in scoring
 ******************************************************************************/
MOD_DECLARE_DESC(vc_splash_desc)
{
    (void)joker;
    return mod_print_desc(TTE_BLACK_TAG "Every played\ncard counts\nin scoring", dest_rect);
}

MOD_DECLARE_EFFECT(vc_splash_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED && !mod_is_copy_joker(joker))
    {
        CardObject** played = mod_get_played_array();
        int top = get_played_top();
        bool rescued_any = false;
        if (played != NULL)
        {
            for (int i = 0; i <= top; i++)
            {
                if (played[i] != NULL && played[i]->card != NULL &&
                    !card_object_is_selected(played[i]))
                {
                    card_object_set_selected(played[i], true);
                    played[i]->ty -= int2fx(10);
                    rescued_any = true;
                }
            }
        }
        if (rescued_any)
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "Splash!";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    vanilla_completed,
    vc_41_splash,
    "Splash",
    COMMON_JOKER,
    3,
    vc_splashTiles,
    vc_splashPal,
    0,
    vc_splash_desc,
    vc_splash_effect
);
