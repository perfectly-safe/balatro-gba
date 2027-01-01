/**
 * @file mod_jokers.c
 *
 * @brief "Clanker Edition" modpack — 15 custom non-vanilla Jokers ported from the
 *        original Clanker Edition mod onto GBAlatro's linker-section modding API.
 *
 * Build with: `make MODS=clanker` or `make MODS=all`
 */
#include "ck_envious.h"
#include "ck_joker_voorhees.h"
#include "ck_jokkelganger.h"
#include "ck_jonald.h"
#include "ck_last_dance.h"
#include "ck_overkill.h"
#include "ck_pentacle_1.h"
#include "ck_pentacle_2.h"
#include "ck_pentacle_3.h"
#include "ck_prosopagnosia.h"
#include "ck_recursion.h"
#include "ck_service_ace.h"
#include "ck_silver_lining.h"
#include "ck_sloth.h"
#include "ck_vainglorious.h"
#include "mod_api.h"

// Forward-declare Sin & Pentacle JokerInfos for cross-referencing without hardcoded IDs
static const JokerInfo ck_04_vainglorious_joker_info;
static const JokerInfo ck_05_sloth_joker_info;
static const JokerInfo ck_06_envious_joker_info;
static const JokerInfo ck_07_pentacle_1_joker_info;
static const JokerInfo ck_08_pentacle_2_joker_info;
static const JokerInfo ck_09_pentacle_3_joker_info;

// Tracks which of the 7 Sins the player has owned during the current run.
// Bits: 0=Greedy, 1=Lusty, 2=Wrathful, 3=Gluttonous, 4=Vainglorious, 5=Sloth, 6=Envious
static u8 s_acquired_sins_mask = 0;

static int ck_get_sin_bit_for_id(int joker_id)
{
    if (joker_id < 0)
    {
        return UNDEFINED;
    }

    if (joker_id == mod_find_joker_id_by_name("Greedy Joker"))
    {
        return 0;
    }
    if (joker_id == mod_find_joker_id_by_name("Lusty Joker"))
    {
        return 1;
    }
    if (joker_id == mod_find_joker_id_by_name("Wrathful Joker"))
    {
        return 2;
    }
    if (joker_id == mod_find_joker_id_by_name("Gluttonous Joker"))
    {
        return 3;
    }
    if (joker_id == mod_find_joker_id_by_info(&ck_04_vainglorious_joker_info))
    {
        return 4;
    }
    if (joker_id == mod_find_joker_id_by_info(&ck_05_sloth_joker_info))
    {
        return 5;
    }
    if (joker_id == mod_find_joker_id_by_info(&ck_06_envious_joker_info))
    {
        return 6;
    }

    return UNDEFINED;
}

static int ck_count_acquired_sins(void)
{
    int count = 0;
    for (int i = 0; i < 7; i++)
    {
        if (s_acquired_sins_mask & (1U << i))
        {
            count++;
        }
    }
    return count;
}

static void ck_sync_owned_sins_and_unlock_pentacle(void)
{
    List* jokers = get_jokers_list();
    if (jokers != NULL)
    {
        ListItr itr = list_itr_create(jokers);
        JokerObject* obj;
        while ((obj = list_itr_next(&itr)))
        {
            if (obj->joker != NULL)
            {
                int bit = ck_get_sin_bit_for_id(obj->joker->id);
                if (bit != UNDEFINED)
                {
                    s_acquired_sins_mask |= (u8)(1U << bit);
                }
            }
        }
    }

    if (ck_count_acquired_sins() >= 2)
    {
        int form1_id = mod_find_joker_id_by_info(&ck_07_pentacle_1_joker_info);
        int form2_id = mod_find_joker_id_by_info(&ck_08_pentacle_2_joker_info);
        int form3_id = mod_find_joker_id_by_info(&ck_09_pentacle_3_joker_info);
        bool evolved_owned = (form2_id != UNDEFINED && is_joker_owned(form2_id)) ||
                             (form3_id != UNDEFINED && is_joker_owned(form3_id));
        if (form1_id != UNDEFINED && !evolved_owned)
        {
            mod_unlock_joker_in_shop(form1_id);
        }
    }
}

static void ck_on_any_joker_acquired(int joker_id)
{
    int bit = ck_get_sin_bit_for_id(joker_id);
    if (bit != UNDEFINED)
    {
        s_acquired_sins_mask |= (u8)(1U << bit);
        ck_sync_owned_sins_and_unlock_pentacle();
    }
}

static void ck_devour_held_sins(const Joker* excluded)
{
    static const char* const VANILLA_SIN_NAMES[] = {
        "Greedy Joker",
        "Lusty Joker",
        "Wrathful Joker",
        "Gluttonous Joker",
    };

    for (size_t i = 0; i < sizeof(VANILLA_SIN_NAMES) / sizeof(VANILLA_SIN_NAMES[0]); i++)
    {
        int id = mod_find_joker_id_by_name(VANILLA_SIN_NAMES[i]);
        if (id != UNDEFINED)
        {
            mod_destroy_owned_jokers_by_id(id, excluded);
        }
    }

    const JokerInfo* custom_sins[] = {
        &ck_04_vainglorious_joker_info,
        &ck_05_sloth_joker_info,
        &ck_06_envious_joker_info,
    };

    for (size_t i = 0; i < sizeof(custom_sins) / sizeof(custom_sins[0]); i++)
    {
        int id = mod_find_joker_id_by_info(custom_sins[i]);
        if (id != UNDEFINED)
        {
            mod_destroy_owned_jokers_by_id(id, excluded);
        }
    }
}

static int ck_get_sin_id_by_bit(int bit)
{
    switch (bit)
    {
        case 0:
            return mod_find_joker_id_by_name("Greedy Joker");
        case 1:
            return mod_find_joker_id_by_name("Lusty Joker");
        case 2:
            return mod_find_joker_id_by_name("Wrathful Joker");
        case 3:
            return mod_find_joker_id_by_name("Gluttonous Joker");
        case 4:
            return mod_find_joker_id_by_info(&ck_04_vainglorious_joker_info);
        case 5:
            return mod_find_joker_id_by_info(&ck_05_sloth_joker_info);
        case 6:
            return mod_find_joker_id_by_info(&ck_06_envious_joker_info);
        default:
            return UNDEFINED;
    }
}

static int ck_pentacle_roll_boost_hook(enum RngSequence key)
{
    ck_sync_owned_sins_and_unlock_pentacle();

    int form1_id = mod_find_joker_id_by_info(&ck_07_pentacle_1_joker_info);
    int form2_id = mod_find_joker_id_by_info(&ck_08_pentacle_2_joker_info);
    int form3_id = mod_find_joker_id_by_info(&ck_09_pentacle_3_joker_info);

    bool has_form1 = (form1_id != UNDEFINED && is_joker_owned(form1_id));
    bool has_form2 = (form2_id != UNDEFINED && is_joker_owned(form2_id));
    bool has_form3 = (form3_id != UNDEFINED && is_joker_owned(form3_id));

    int sins_count = ck_count_acquired_sins();

    // Boost Form 1 appearance (20%) once 2+ Sins are acquired and no Pentacle is owned
    if (!has_form1 && !has_form2 && !has_form3 && sins_count >= 2 && form1_id != UNDEFINED &&
        mod_is_joker_rollable(form1_id))
    {
        if (rng_get_u32(key) % 100 < 20)
        {
            return form1_id;
        }
    }
    // While holding Form 1 or Form 2, boost missing Sins appearance (30%)
    else if ((has_form1 || has_form2) && sins_count < 7)
    {
        int missing_ids[7];
        int missing_count = 0;
        for (int bit = 0; bit < 7; bit++)
        {
            if (s_acquired_sins_mask & (1U << bit))
            {
                continue;
            }
            int sin_id = ck_get_sin_id_by_bit(bit);
            if (sin_id != UNDEFINED && mod_is_joker_rollable(sin_id))
            {
                missing_ids[missing_count++] = sin_id;
            }
        }

        if (missing_count > 0 && rng_get_u32(key) % 100 < 30)
        {
            return missing_ids[rng_get_u32(key) % (u32)missing_count];
        }
    }

    return UNDEFINED;
}

static void ck_on_run_reset(const ModInfo* mod)
{
    (void)mod;
    s_acquired_sins_mask = 0;
    mod_register_joker_acquired_hook(ck_on_any_joker_acquired);
    mod_register_joker_roll_boost_hook(ck_pentacle_roll_boost_hook);
}

MOD_DEFINE_PACK_EX(
    clanker,
    "clanker",
    "Clanker Edition",
    "Ludere",
    "1.1",
    "15 custom non-vanilla Clanker Jokers",
    true,
    GBALATRO_GAME_VERSION,
    NULL,
    0,
    ck_on_run_reset
);

/*******************************************************************************
 * 1. Recursion (Uncommon, $4) — Wrap-around Straights, +2/+4/+6.. Mult per card,
 *    retriggers all scoring cards once on a Wrap-around Straight
 ******************************************************************************/
static bool ck_has_non_wrap_straight(const u8 ranks[NUM_RANKS])
{
    int straight_size = get_straight_and_flush_size();
    if (!is_shortcut_joker_active())
    {
        int run = 0;
        for (int i = 0; i < NUM_RANKS; i++)
        {
            if (ranks[i])
            {
                if (++run >= straight_size)
                {
                    return true;
                }
            }
            else
            {
                run = 0;
            }
        }

        if (straight_size >= 2 && ranks[ACE])
        {
            int last_needed = TWO + (straight_size - 2);
            if (last_needed <= FIVE)
            {
                bool ok = true;
                for (int r = TWO; r <= last_needed; r++)
                {
                    if (!ranks[r])
                    {
                        ok = false;
                        break;
                    }
                }
                if (ok)
                {
                    return true;
                }
            }
        }

        return false;
    }

    u8 dp[NUM_RANKS] = {0};
    int ace_low_len = ranks[ACE] ? 1 : 0;
    for (int i = 0; i < NUM_RANKS; i++)
    {
        if (ranks[i] == 0)
        {
            dp[i] = 0;
            continue;
        }

        int prev1 = 0;
        int prev2 = 0;
        if (i == TWO)
        {
            prev1 = ace_low_len;
        }
        else if (i == THREE)
        {
            prev1 = dp[TWO];
            prev2 = ace_low_len;
        }
        else if (i == ACE)
        {
            prev1 = dp[KING];
            prev2 = dp[QUEEN];
        }
        else
        {
            prev1 = dp[i - 1];
            prev2 = dp[i - 2];
        }

        dp[i] = (u8)(1 + (prev1 > prev2 ? prev1 : prev2));
        if (dp[i] >= straight_size)
        {
            return true;
        }
    }

    return false;
}

static bool ck_is_wrap_around_straight(void)
{
    if (!get_contained_hands()->STRAIGHT)
    {
        return false;
    }

    CardObject** played = mod_get_played_array();
    int top = get_played_top();
    if (played == NULL || top < 0)
    {
        return false;
    }

    u8 ranks[NUM_RANKS] = {0};
    for (int i = 0; i <= top; i++)
    {
        if (played[i] != NULL && played[i]->card != NULL)
        {
            ranks[played[i]->card->rank]++;
        }
    }

    return !ck_has_non_wrap_straight(ranks);
}

MOD_DECLARE_DESC(ck_recursion_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_YELLOW_TAG "Straights" TTE_BLACK_TAG " wrap.\nCards give " TTE_RED_TAG
                       "+2,\n+4,+6.." TTE_BLACK_TAG " Mult.\n" TTE_YELLOW_TAG
                       "Retriggers" TTE_BLACK_TAG " wrap\nStraights once",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_recursion_effect)
{
    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_wrap_straight_source(1);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_wrap_straight_source(-1);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        joker->scoring_state = 0;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_SCORED && scored_card != NULL &&
        get_contained_hands()->STRAIGHT)
    {
        CardObject** played = mod_get_played_array();
        int top = get_played_top();
        int ordinal = 0;
        for (int i = 0; i <= top; i++)
        {
            if (played != NULL && played[i] != NULL && card_object_is_selected(played[i]) &&
                played[i]->card != NULL)
            {
                ordinal++;
                if (played[i]->card == scored_card)
                {
                    JokerEffect* effect = mod_prepare_effect(joker_effect);
                    effect->mult = (u32)(ordinal * 2);
                    return JOKER_EFFECT_FLAG_MULT;
                }
            }
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_SCORED_END && scored_card != NULL &&
        ck_is_wrap_around_straight())
    {
        CardObject** played = mod_get_played_array();
        int top = get_played_top();
        for (int i = 0; i <= top; i++)
        {
            if (played != NULL && played[i] != NULL && card_object_is_selected(played[i]) &&
                played[i]->card == scored_card)
            {
                if ((joker->scoring_state & (1 << i)) == 0)
                {
                    joker->scoring_state |= (1 << i);
                    JokerEffect* effect = mod_prepare_effect(joker_effect);
                    effect->retrigger = true;
                    effect->message = "Recurse!";
                    return JOKER_EFFECT_FLAG_RETRIGGER | JOKER_EFFECT_FLAG_MESSAGE;
                }
                break;
            }
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_00_recursion,
    "Recursion",
    UNCOMMON_JOKER,
    4,
    ck_recursionTiles,
    ck_recursionPal,
    0,
    ck_recursion_desc,
    ck_recursion_effect
);

/*******************************************************************************
 * 2. Last Dance (Rare, $8) — Hands -> 1, lost -> Discards; X5 Mult & X3 Chips;
 *    earns $1 per remaining Discard at end of round
 ******************************************************************************/
MOD_DECLARE_DESC(ck_last_dance_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Set " TTE_BLUE_TAG "Hands" TTE_BLACK_TAG " to " TTE_BLUE_TAG
                      "1" TTE_BLACK_TAG ",\nadd to " TTE_RED_TAG "Discards" TTE_BLACK_TAG
                      ".\n" TTE_RED_TAG "X5" TTE_BLACK_TAG " Mult and " TTE_BLUE_TAG
                      "X3" TTE_BLACK_TAG "\nChips. Earn " TTE_YELLOW_TAG "$1" TTE_BLACK_TAG
                      "\nper " TTE_RED_TAG "Discard" TTE_BLACK_TAG " left",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_last_dance_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED)
    {
        if (mod_is_copy_joker(joker) || g_game_vars.hands <= 1)
        {
            return JOKER_EFFECT_FLAG_NONE;
        }

        int stolen_hands = g_game_vars.hands - 1;
        g_game_vars.hands = 1;
        g_game_vars.discards += stolen_hands;
        display_hands();
        display_discards();

        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->message = "Last Dance!";
        return JOKER_EFFECT_FLAG_MESSAGE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult = 5;
        effect->chips = u32_protected_mult(g_game_vars.chips, 2);
        return JOKER_EFFECT_FLAG_XMULT | JOKER_EFFECT_FLAG_CHIPS;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END && g_game_vars.discards > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = g_game_vars.discards;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_01_last_dance,
    "Last Dance",
    RARE_JOKER,
    8,
    ck_last_danceTiles,
    ck_last_dancePal,
    0,
    ck_last_dance_desc,
    ck_last_dance_effect
);

/*******************************************************************************
 * 3. Joker Voorhees (Common, $4) — Intercepts Joker sales into 2x permanent +Mult
 ******************************************************************************/
MOD_DECLARE_DESC(ck_joker_voorhees_desc)
{
    s32 mult = (joker != NULL && joker->persistent_state > 0) ? joker->persistent_state : 2;
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Selling Jokers\ngives " TTE_YELLOW_TAG "$0" TTE_BLACK_TAG
                      ", adds\n" TTE_RED_TAG "2x" TTE_BLACK_TAG " value to " TTE_RED_TAG
                      "Mult" TTE_BLACK_TAG "\n(Now " TTE_RED_TAG "+%ld" TTE_BLACK_TAG " Mult)",
        (long)mult
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(ck_joker_voorhees_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_JOKER_CREATED)
    {
        joker->persistent_state = 2;
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_OTHER_JOKER_SOLD)
    {
        if (mod_is_copy_joker(joker))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }

        int sold_val = mod_get_last_sold_joker_value();
        if (sold_val > 0)
        {
            joker->persistent_state += sold_val * 2;
        }
        return JOKER_EFFECT_FLAG_INTERCEPT_SELL;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT && joker->persistent_state > 0)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = (u32)joker->persistent_state;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_02_joker_voorhees,
    "Joker Voorhees",
    COMMON_JOKER,
    4,
    true,
    true,
    ck_joker_voorheesTiles,
    ck_joker_voorheesPal,
    0,
    ck_joker_voorhees_desc,
    ck_joker_voorhees_effect
);

/*******************************************************************************
 * 4. Overkill (Common, $5) — +$4 per 20% excess score above Blind req (no cap)
 ******************************************************************************/
MOD_DECLARE_DESC(ck_overkill_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Earn " TTE_YELLOW_TAG "$4" TTE_BLACK_TAG " per\n" TTE_YELLOW_TAG
                      "20%" TTE_BLACK_TAG " excess\nscore above\nthe Blind req",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_overkill_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_ON_ROUND_END, joker_event);

    u32 req = mod_get_round_blind_requirement();
    if (req < 5 || g_game_vars.score <= req)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    u32 fifth_req = req / 5;
    u32 chunks = (g_game_vars.score - req) / fifth_req;
    if (chunks == 0)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    // Guard against signed 32-bit overflow on absurd endless scores
    if (chunks > 250000)
    {
        chunks = 250000;
    }

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->money = (int)(chunks * 4);
    return JOKER_EFFECT_FLAG_MONEY;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_03_overkill,
    "Overkill",
    COMMON_JOKER,
    5,
    ck_overkillTiles,
    ck_overkillPal,
    0,
    ck_overkill_desc,
    ck_overkill_effect
);

/*******************************************************************************
 * 5. Vainglorious (Uncommon, $8) — Sin #5 (Pride): Face cards X2 Mult if all face
 ******************************************************************************/
MOD_DECLARE_DESC(ck_vainglorious_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_YELLOW_TAG "Face" TTE_BLACK_TAG " cards give\n" TTE_RED_TAG "X2" TTE_BLACK_TAG
                       " Mult when\nscored if all\nplayed are face",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_vainglorious_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    CardObject** played = mod_get_played_array();
    int played_size = get_played_size();
    if (played == NULL || played_size <= 0)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    for (int i = 0; i < played_size; i++)
    {
        if (played[i] == NULL || played[i]->card == NULL || !card_is_face(played[i]->card))
        {
            return JOKER_EFFECT_FLAG_NONE;
        }
    }

    if (card_is_face(scored_card))
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult = 2;
        return JOKER_EFFECT_FLAG_XMULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_04_vainglorious,
    "Vainglorious",
    UNCOMMON_JOKER,
    8,
    ck_vaingloriousTiles,
    ck_vaingloriousPal,
    0,
    ck_vainglorious_desc,
    ck_vainglorious_effect
);

/*******************************************************************************
 * 6. Sloth (Uncommon, $7) — Sin #6: X4 Mult if played hand has exactly 1 card
 ******************************************************************************/
MOD_DECLARE_DESC(ck_sloth_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_RED_TAG "X4" TTE_BLACK_TAG " Mult if\nplayed hand\nhas exactly\n" TTE_YELLOW_TAG
                    "1" TTE_BLACK_TAG " card",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_sloth_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    if (get_played_size() == 1)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->xmult = 4;
        return JOKER_EFFECT_FLAG_XMULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_05_sloth,
    "Sloth",
    UNCOMMON_JOKER,
    7,
    ck_slothTiles,
    ck_slothPal,
    0,
    ck_sloth_desc,
    ck_sloth_effect
);

/*******************************************************************************
 * 7. Envious (Common, $5) — Sin #7: Lowest played card becomes 3x highest value
 ******************************************************************************/
MOD_DECLARE_DESC(ck_envious_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Lowest played\ncard gains " TTE_BLUE_TAG "Chips" TTE_BLACK_TAG
                      "\nto equal " TTE_YELLOW_TAG "3x" TTE_BLACK_TAG " the\nhighest card",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_envious_effect)
{
    (void)joker;
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    CardObject** played = mod_get_played_array();
    int played_size = get_played_size();
    if (played == NULL || played_size <= 0)
    {
        return JOKER_EFFECT_FLAG_NONE;
    }

    u8 max_val = 0;
    u8 min_val = 255;
    for (int i = 0; i < played_size; i++)
    {
        if (played[i] != NULL && played[i]->card != NULL)
        {
            u8 val = card_get_value(played[i]->card);
            if (val > max_val)
            {
                max_val = val;
            }
            if (val < min_val)
            {
                min_val = val;
            }
        }
    }

    if (card_get_value(scored_card) == min_val)
    {
        int bonus = ((int)max_val * 3) - (int)min_val;
        if (bonus > 0)
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->chips = (u32)bonus;
            return JOKER_EFFECT_FLAG_CHIPS;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_06_envious,
    "Envious",
    COMMON_JOKER,
    5,
    ck_enviousTiles,
    ck_enviousPal,
    0,
    ck_envious_desc,
    ck_envious_effect
);

/*******************************************************************************
 * 8-10. The Pentacle (Form 1 Dormant, Form 2 Awakened, Form 3 Final)
 ******************************************************************************/
static u32 ck_pentacle_score_absolved(
    bool is_final_form,
    Card* scored_card,
    enum JokerEvent joker_event,
    JokerEffect** joker_effect
)
{
    u32 flags = JOKER_EFFECT_FLAG_NONE;
    u32 added_mult = 0;
    u32 added_chips = 0;
    u32 total_xmult = 1;

    if (joker_event == JOKER_EVENT_ON_CARD_SCORED && scored_card != NULL)
    {
        // Absolved Suit Sins (Greedy, Lusty, Wrathful, Gluttonous): +3 Mult each, any suit
        for (int i = 0; i < 4; i++)
        {
            if (s_acquired_sins_mask & (1U << i))
            {
                added_mult += 3;
            }
        }

        // Absolved Vainglorious: X2 Mult per face card regardless of other played cards
        if ((s_acquired_sins_mask & (1U << 4)) && card_is_face(scored_card))
        {
            total_xmult *= 2;
        }

        // Absolved Envious: every scored card gains Chips up to 3x highest played value
        if (s_acquired_sins_mask & (1U << 6))
        {
            CardObject** played = mod_get_played_array();
            int played_size = get_played_size();
            u8 max_val = 0;
            for (int i = 0; i < played_size; i++)
            {
                if (played != NULL && played[i] != NULL && played[i]->card != NULL)
                {
                    u8 val = card_get_value(played[i]->card);
                    if (val > max_val)
                    {
                        max_val = val;
                    }
                }
            }
            int target_val = (int)max_val * 3;
            int base_val = (int)card_get_value(scored_card);
            if (target_val > base_val)
            {
                added_chips += (u32)(target_val - base_val);
            }
        }
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        // Absolved Sloth: X4 Mult regardless of card count
        if (s_acquired_sins_mask & (1U << 5))
        {
            total_xmult *= 4;
        }

        // Final Form global X7 Mult
        if (is_final_form)
        {
            total_xmult *= 7;
        }
    }

    if (added_mult > 0 || added_chips > 0 || total_xmult > 1)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = added_mult;
        effect->chips = added_chips;
        if (total_xmult > 1)
        {
            effect->xmult = total_xmult;
            flags |= JOKER_EFFECT_FLAG_XMULT;
        }
        if (added_mult > 0)
        {
            flags |= JOKER_EFFECT_FLAG_MULT;
        }
        if (added_chips > 0)
        {
            flags |= JOKER_EFFECT_FLAG_CHIPS;
        }
    }

    return flags;
}

MOD_DECLARE_DESC(ck_pentacle_1_desc)
{
    (void)joker;
    int sins = ck_count_acquired_sins();
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_RED_TAG "+4" TTE_BLACK_TAG " Mult per Sin\nowned. Evolves\nat Blind w/ " TTE_RED_TAG
                    "4+" TTE_BLACK_TAG "\nSins (" TTE_RED_TAG "+%d" TTE_BLACK_TAG
                    " Mult)\n(Sins: " TTE_RED_TAG "%d" TTE_BLACK_TAG "/7)",
        sins * 4,
        sins
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(ck_pentacle_1_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED && !mod_is_copy_joker(joker))
    {
        ck_sync_owned_sins_and_unlock_pentacle();
        if (ck_count_acquired_sins() >= 4)
        {
            int form2_id = mod_find_joker_id_by_info(&ck_08_pentacle_2_joker_info);
            if (form2_id != UNDEFINED)
            {
                mod_ban_joker_in_shop(joker->id);
                ck_devour_held_sins(joker);
                mod_transform_joker(joker, form2_id);
            }
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_INDEPENDENT)
    {
        ck_sync_owned_sins_and_unlock_pentacle();
        int sins = ck_count_acquired_sins();
        if (sins > 0)
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->mult = (u32)(sins * 4);
            return JOKER_EFFECT_FLAG_MULT;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_07_pentacle_1,
    "The Pentacle",
    RARE_JOKER,
    7,
    true,
    false,
    ck_pentacle_1Tiles,
    ck_pentacle_1Pal,
    0,
    ck_pentacle_1_desc,
    ck_pentacle_1_effect
);

MOD_DECLARE_DESC(ck_pentacle_2_desc)
{
    (void)joker;
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Grants Absolved\npowers of eaten\nSins. Evolves\nat " TTE_RED_TAG
                      "7" TTE_BLACK_TAG " (" TTE_RED_TAG "%d" TTE_BLACK_TAG "/7)",
        ck_count_acquired_sins()
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(ck_pentacle_2_effect)
{
    if (joker_event == JOKER_EVENT_ON_BLIND_SELECTED && !mod_is_copy_joker(joker))
    {
        ck_sync_owned_sins_and_unlock_pentacle();
        if (ck_count_acquired_sins() >= 7)
        {
            int form3_id = mod_find_joker_id_by_info(&ck_09_pentacle_3_joker_info);
            if (form3_id != UNDEFINED)
            {
                ck_devour_held_sins(joker);
                mod_transform_joker(joker, form3_id);
            }
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    return ck_pentacle_score_absolved(false, scored_card, joker_event, joker_effect);
}

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_08_pentacle_2,
    "The Pentacle",
    RARE_JOKER,
    7,
    true,
    false,
    ck_pentacle_2Tiles,
    ck_pentacle_2Pal,
    0,
    ck_pentacle_2_desc,
    ck_pentacle_2_effect
);

MOD_DECLARE_DESC(ck_pentacle_3_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "All " TTE_RED_TAG "7" TTE_BLACK_TAG " Absolved\nSin powers,\n" TTE_RED_TAG
                      "X7" TTE_BLACK_TAG " Mult, and\n" TTE_YELLOW_TAG "+$777" TTE_BLACK_TAG
                      " round end",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_pentacle_3_effect)
{
    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_dark_bg_source(1);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_dark_bg_source(-1);
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_ROUND_END)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->money = 777;
        return JOKER_EFFECT_FLAG_MONEY;
    }

    return ck_pentacle_score_absolved(true, scored_card, joker_event, joker_effect);
}

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_09_pentacle_3,
    "The Pentacle",
    RARE_JOKER,
    7,
    false,
    false,
    ck_pentacle_3Tiles,
    ck_pentacle_3Pal,
    0,
    ck_pentacle_3_desc,
    ck_pentacle_3_effect
);

/*******************************************************************************
 * 11. Jokkelganger (Uncommon, $5) — Copies your best played card for hand type
 *     (ranks, Flush, Flush House, Flush Five) and retriggers the highest
 *     scoring card once
 ******************************************************************************/
MOD_DECLARE_DESC(ck_jokkelganger_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLACK_TAG "Copies your best\nplayed card for\nhand or Flush,\n" TTE_YELLOW_TAG
                      "retriggers" TTE_BLACK_TAG " once",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_jokkelganger_effect)
{
    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_hand_promote_source(1);
        if (game_get_state() == GAME_STATE_ROUND && hand_get_nb_selected_cards() > 0)
        {
            compute_hand_value_info();
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_hand_promote_source(-1);
        if (game_get_state() == GAME_STATE_ROUND && hand_get_nb_selected_cards() > 0)
        {
            compute_hand_value_info();
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED)
    {
        // Pick the highest-ranked scoring card in the played hand to retrigger once
        joker->scoring_state = 0;
        CardObject** played = mod_get_played_array();
        int top = get_played_top();
        int best_idx = -1;
        int best_rank = -1;
        for (int i = 0; i <= top; i++)
        {
            if (played[i] != NULL && card_object_is_selected(played[i]) && played[i]->card != NULL)
            {
                if ((int)played[i]->card->rank > best_rank)
                {
                    best_rank = (int)played[i]->card->rank;
                    best_idx = i;
                }
            }
        }
        if (best_idx >= 0)
        {
            joker->scoring_state = best_idx + 1;
        }

        if (get_hand_type() != get_base_hand_type())
        {
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->message = "Promoted!";
            return JOKER_EFFECT_FLAG_MESSAGE;
        }
        return JOKER_EFFECT_FLAG_NONE;
    }

    if (joker_event == JOKER_EVENT_ON_CARD_SCORED_END && scored_card != NULL &&
        joker->scoring_state > 0)
    {
        int target_idx = joker->scoring_state - 1;
        CardObject** played = mod_get_played_array();
        if (target_idx <= get_played_top() && played[target_idx] != NULL &&
            played[target_idx]->card == scored_card)
        {
            joker->scoring_state = 0;
            JokerEffect* effect = mod_prepare_effect(joker_effect);
            effect->retrigger = true;
            effect->message = "Copy!";
            return JOKER_EFFECT_FLAG_RETRIGGER | JOKER_EFFECT_FLAG_MESSAGE;
        }
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_10_jokkelganger,
    "Jokkelganger",
    UNCOMMON_JOKER,
    5,
    ck_jokkelgangerTiles,
    ck_jokkelgangerPal,
    0,
    ck_jokkelganger_desc,
    ck_jokkelganger_effect
);

/*******************************************************************************
 * 12. Jonald (Rare, $8) — +20 Chips; pays $2 per left Joker (max 4) for
 *     additive +X1.5 total Chips each (X1.5 / X3.0 / X4.5 / X6.0)
 ******************************************************************************/
MOD_DECLARE_DESC(ck_jonald_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_BLUE_TAG "+20" TTE_BLACK_TAG " Chips. Taxes\n" TTE_YELLOW_TAG "$2" TTE_BLACK_TAG
                     " per Joker to\nleft (max 4) for\n" TTE_BLUE_TAG "+X1.5" TTE_BLACK_TAG
                     " Chips each",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_jonald_effect)
{
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    int left_jokers = mod_get_joker_index(joker);
    if (left_jokers < 0)
    {
        left_jokers = 0;
    }
    if (left_jokers > 4)
    {
        left_jokers = 4;
    }

    u32 chips = u32_protected_add(g_game_vars.chips, 20);
    int taxed = 0;
    for (int i = 0; i < left_jokers; i++)
    {
        if (g_game_vars.money >= 2)
        {
            g_game_vars.money -= 2;
            taxed++;
        }
    }

    // Additive X1.5 Chips per taxed Joker (X1.5 / X3.0 / X4.5 / X6.0)
    if (taxed > 0)
    {
        u32 halves = (u32)(taxed * 3);
        u32 whole_part = u32_protected_mult(chips, halves / 2);
        u32 half_part = (halves & 1U) ? (chips / 2) : 0;
        chips = u32_protected_add(whole_part, half_part);
    }

    g_game_vars.chips = chips;

    JokerEffect* effect = mod_prepare_effect(joker_effect);
    effect->message = (taxed > 0) ? "Taxed!" : "+20";
    return JOKER_EFFECT_FLAG_MESSAGE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_11_jonald,
    "Jonald",
    RARE_JOKER,
    8,
    ck_jonaldTiles,
    ck_jonaldPal,
    0,
    ck_jonald_desc,
    ck_jonald_effect
);

/*******************************************************************************
 * 13. Service Ace (Uncommon, $7) — Solo played Ace: +1 Hand, +25 Mult & $2.
 *     Every 4th trigger gives X4 Mult & $4 instead ("GAME!").
 ******************************************************************************/
MOD_DECLARE_DESC(ck_service_ace_desc)
{
    static const char* const REMAINING_LABELS[4] = {"3 left", "2 left", "1 left", "Ready!"};
    s32 step = (joker != NULL && joker->persistent_state >= 0 && joker->persistent_state < 4)
                   ? joker->persistent_state
                   : 0;
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "Solo " TTE_YELLOW_TAG "Ace" TTE_BLACK_TAG ":" TTE_BLUE_TAG "+1" TTE_BLACK_TAG
                      " Hand\n" TTE_RED_TAG "+25" TTE_BLACK_TAG " Mult and " TTE_YELLOW_TAG
                      "$2" TTE_BLACK_TAG ".\n4th: " TTE_RED_TAG "X4" TTE_BLACK_TAG " Mult, "
                      TTE_YELLOW_TAG "$4" TTE_BLACK_TAG "\n(Next: " TTE_YELLOW_TAG "%s"
                      TTE_BLACK_TAG ")",
        REMAINING_LABELS[step]
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(ck_service_ace_effect)
{
    MOD_SCORE_ON_EVENT_ONLY_WITH_CARD(scored_card, JOKER_EVENT_ON_CARD_SCORED, joker_event);

    if (get_played_size() == 1 && scored_card->rank == ACE)
    {
        g_game_vars.hands++;
        display_hands();

        s32 step = (joker->persistent_state >= 0 && joker->persistent_state < 4)
                       ? joker->persistent_state
                       : 0;
        if (!mod_is_copy_joker(joker))
        {
            joker->persistent_state = (step + 1) % 4;
        }

        JokerEffect* effect = mod_prepare_effect(joker_effect);
        if (step < 3)
        {
            effect->mult = 25;
            effect->money = 2;
            return JOKER_EFFECT_FLAG_MULT | JOKER_EFFECT_FLAG_MONEY;
        }

        effect->xmult = 4;
        effect->money = 4;
        effect->message = "GAME!";
        return JOKER_EFFECT_FLAG_XMULT | JOKER_EFFECT_FLAG_MONEY | JOKER_EFFECT_FLAG_MESSAGE;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_12_service_ace,
    "Service Ace",
    UNCOMMON_JOKER,
    7,
    true,
    true,
    ck_service_aceTiles,
    ck_service_acePal,
    0,
    ck_service_ace_desc,
    ck_service_ace_effect
);

/*******************************************************************************
 * 14. Prosopagnosia (Uncommon, $4) — Face cards also count as numbered (2-10)
 ******************************************************************************/
MOD_DECLARE_DESC(ck_prosopagnosia_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_YELLOW_TAG "Face" TTE_BLACK_TAG " cards also\ncount as " TTE_YELLOW_TAG
                       "2-10" TTE_BLACK_TAG ",\n" TTE_BLUE_TAG "Odd" TTE_BLACK_TAG ", and "
                       TTE_RED_TAG "Even",
        dest_rect
    );
}

MOD_DECLARE_EFFECT(ck_prosopagnosia_effect)
{
    (void)joker;
    (void)scored_card;
    (void)joker_effect;

    if (joker_event == JOKER_EVENT_ON_JOKER_ACQUIRED)
    {
        mod_add_face_as_number_source(1);
    }
    else if (joker_event == JOKER_EVENT_ON_JOKER_REMOVED)
    {
        mod_add_face_as_number_source(-1);
    }

    return JOKER_EFFECT_FLAG_NONE;
}

MOD_REGISTER_PACK_JOKER(
    clanker,
    ck_13_prosopagnosia,
    "Prosopagnosia",
    UNCOMMON_JOKER,
    4,
    ck_prosopagnosiaTiles,
    ck_prosopagnosiaPal,
    0,
    ck_prosopagnosia_desc,
    ck_prosopagnosia_effect
);

/*******************************************************************************
 * 15. Silver Lining (Uncommon, $6) — Leftmost unscored played card also scores
 *     and permanently adds +2 Mult to this Joker
 ******************************************************************************/
MOD_DECLARE_DESC(ck_silver_lining_desc)
{
    s32 mult = (joker != NULL && joker->persistent_state > 0) ? joker->persistent_state : 0;
    char desc[256];
    snprintf(
        desc,
        sizeof(desc),
        TTE_BLACK_TAG "First " TTE_YELLOW_TAG "unscored" TTE_BLACK_TAG
                      "\ncard also scores\nand adds " TTE_RED_TAG "+2" TTE_BLACK_TAG
                      " Mult\n(Now " TTE_RED_TAG "+%ld" TTE_BLACK_TAG " Mult)",
        (long)mult
    );
    return mod_print_desc(desc, dest_rect);
}

MOD_DECLARE_EFFECT(ck_silver_lining_effect)
{
    (void)scored_card;

    if (joker_event == JOKER_EVENT_ON_HAND_PLAYED && !mod_is_copy_joker(joker))
    {
        CardObject** played = mod_get_played_array();
        int top = get_played_top();
        if (played != NULL)
        {
            for (int i = 0; i <= top; i++)
            {
                if (played[i] != NULL && played[i]->card != NULL &&
                    !card_object_is_selected(played[i]))
                {
                    card_object_set_selected(played[i], true);
                    played[i]->ty -= int2fx(10);
                    joker->persistent_state += 2;
                    JokerEffect* effect = mod_prepare_effect(joker_effect);
                    effect->message = "Silver!";
                    return JOKER_EFFECT_FLAG_MESSAGE;
                }
            }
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

MOD_REGISTER_PACK_JOKER_EX(
    clanker,
    ck_14_silver_lining,
    "Silver Lining",
    UNCOMMON_JOKER,
    6,
    true,
    true,
    ck_silver_liningTiles,
    ck_silver_liningPal,
    0,
    ck_silver_lining_desc,
    ck_silver_lining_effect
);
