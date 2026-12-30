/**
 * @file mods_menu.c
 *
 * @brief In-game Mods Window allowing players to toggle linked modpacks ON/OFF,
 *        reclaiming active Joker bank slots (max 256) whenever a modpack is disabled.
 */
#include "game/mods_menu.h"

#include "audio_utils.h"
#include "background_mods_menu_gfx.h"
#include "button.h"
#include "game.h"
#include "game/common_ui.h"
#include "game_variables.h"
#include "graphic_utils.h"
#include "joker.h"
#include "mod.h"
#include "save.h"
#include "soundbank.h"

#include <stdio.h>
#include <string.h>
#include <tonc.h>

#define MODS_VISIBLE_ROWS 4

// Palette indices defined by background_mods_menu_gfx.png
#define MODS_SAVE_BTN_MAIN_PAL_IDX   3
#define MODS_CANCEL_BTN_MAIN_PAL_IDX 4
#define MODS_ROW_FILL_PAL_IDX        6
#define MODS_ROW_DIM_BORDER_PAL_IDX  8
#define MODS_ROW0_OUTLINE_PAL_IDX    16
#define MODS_SAVE_OUTLINE_PAL_IDX    20
#define MODS_CANCEL_OUTLINE_PAL_IDX  21

#define MODS_WARNING_DURATION_FRAMES 120

enum ModsBottomButtons
{
    MODS_BTN_SAVE = 0,
    MODS_BTN_CANCEL = 1,
    MODS_BTN_COUNT
};

// Pixel rects for TTE erasing and drawing
// clang-format off
static const Rect MODS_HEADER_TEXT_RECT  = { 16,  16, 224,  24};
static const Rect MODS_DETAILS_TEXT_RECT = { 16,  96, 224, 120};
static const Rect MODS_DESC_TILE_RECT    = {  2,  13,  27,  14};
// clang-format on

static u32 s_pending_mask = 0;
static int s_selected_mod = 0;
static int s_scroll_offset = 0;
static bool s_focus_bottom = false;
static enum ModsBottomButtons s_bottom_btn = MODS_BTN_SAVE;
static int s_warning_timer = 0;

static void mods_menu_update_highlights(void)
{
    size_t pack_count = mod_get_count();

    for (int r = 0; r < MODS_VISIBLE_ROWS; r++)
    {
        size_t mod_idx = (size_t)(s_scroll_offset + r);
        u16 border_clr;
        if (!s_focus_bottom && pack_count > 0 && mod_idx == (size_t)s_selected_mod)
        {
            border_clr = BTN_HIGHLIGHT_COLOR;
        }
        else if (mod_idx < pack_count)
        {
            border_clr = pal_bg_mem[MODS_ROW_DIM_BORDER_PAL_IDX];
        }
        else
        {
            border_clr = pal_bg_mem[MODS_ROW_FILL_PAL_IDX];
        }
        pal_bg_mem[MODS_ROW0_OUTLINE_PAL_IDX + r] = border_clr;
    }

    pal_bg_mem[MODS_SAVE_OUTLINE_PAL_IDX] =
        (s_focus_bottom && s_bottom_btn == MODS_BTN_SAVE && pack_count > 0)
            ? BTN_HIGHLIGHT_COLOR
            : pal_bg_mem[MODS_SAVE_BTN_MAIN_PAL_IDX];
    pal_bg_mem[MODS_CANCEL_OUTLINE_PAL_IDX] = (s_focus_bottom && s_bottom_btn == MODS_BTN_CANCEL)
                                                ? BTN_HIGHLIGHT_COLOR
                                                : pal_bg_mem[MODS_CANCEL_BTN_MAIN_PAL_IDX];
}

static void mods_menu_draw_header(void)
{
    tte_erase_rect_wrapper(MODS_HEADER_TEXT_RECT);

    size_t active_preview = mod_count_active_jokers_for_mask(s_pending_mask);
    const char* count_tag = (s_warning_timer > 0 || active_preview >= MAX_DEFINABLE_JOKERS)
                              ? TTE_RED_TAG
                          : (active_preview >= 220) ? TTE_YELLOW_TAG
                                                    : TTE_GREEN_TAG;

    tte_printf("#{P:16,16}" TTE_WHITE_TAG "MODS");
    tte_printf(
        "#{P:128,16}" TTE_WHITE_TAG "BANK:%s%3u" TTE_WHITE_TAG "/%u",
        count_tag,
        (unsigned)active_preview,
        (unsigned)MAX_DEFINABLE_JOKERS
    );
}

static void mods_menu_draw_rows(void)
{
    size_t pack_count = mod_get_count();

    for (int r = 0; r < MODS_VISIBLE_ROWS; r++)
    {
        int y_px = 32 + r * 16;
        Rect row_rect = {16, y_px, 224, y_px + 8};
        tte_erase_rect_wrapper(row_rect);

        size_t mod_idx = (size_t)(s_scroll_offset + r);
        if (mod_idx >= pack_count)
        {
            continue;
        }

        const ModInfo* info = mod_get_info((int)mod_idx);
        const char* name = (info != NULL && info->name != NULL) ? info->name : "Unnamed";
        size_t pack_jokers = mod_get_pack_joker_count((int)mod_idx);

        bool enabled = (s_pending_mask & (1u << mod_idx)) != 0;
        bool can_enable = enabled || mod_can_enable_with_mask(s_pending_mask, (int)mod_idx);

        const char* state_tag = enabled    ? TTE_GREEN_TAG "[ON ]"
                              : can_enable ? TTE_YELLOW_TAG "[OFF]"
                                           : TTE_RED_TAG "[MAX]";
        const char* count_tag = enabled ? TTE_GREEN_TAG : can_enable ? TTE_WHITE_TAG : TTE_RED_TAG;

        char cnt_buf[16];
        snprintf(cnt_buf, sizeof(cnt_buf), "+%u", (unsigned)pack_jokers);
        int name_width = 20 - (int)strlen(cnt_buf);
        if (name_width < 12)
        {
            name_width = 12;
        }

        tte_printf(
            "#{P:16,%d}%s " TTE_WHITE_TAG "%-*.*s%s%s",
            y_px,
            state_tag,
            name_width,
            name_width,
            name,
            count_tag,
            cnt_buf
        );
    }
}

static void mods_menu_draw_details(void)
{
    tte_erase_rect_wrapper(MODS_DETAILS_TEXT_RECT);

    size_t pack_count = mod_get_count();

    if (s_warning_timer > 0)
    {
        tte_printf("#{P:16,96}" TTE_RED_TAG "Bank full! Max %d jokers", MAX_DEFINABLE_JOKERS);
        tte_printf("#{P:16,104}" TTE_WHITE_TAG "Turn off another modpack");
        tte_printf("#{P:16,112}" TTE_WHITE_TAG "to free active slots.");
        return;
    }

    if (pack_count == 0)
    {
        tte_printf("#{P:16,96}" TTE_YELLOW_TAG "No modpacks installed");
        tte_printf("#{P:16,104}" TTE_WHITE_TAG "Build with MODS=all to");
        tte_printf("#{P:16,112}" TTE_WHITE_TAG "enable linked modpacks.");
        return;
    }

    const ModInfo* info = mod_get_info(s_selected_mod);
    if (info == NULL)
    {
        return;
    }

    const char* version = (info->version != NULL) ? info->version : "1.0";
    const char* author = (info->author != NULL) ? info->author : "Unknown";
    const char* desc = (info->description != NULL) ? info->description : "";

    char meta_buf[24];
    snprintf(meta_buf, sizeof(meta_buf), "v%s by %s", version, author);
    tte_printf("#{P:16,96}" TTE_YELLOW_TAG "%-19.19s", meta_buf);

    char page_buf[24];
    snprintf(
        page_buf,
        sizeof(page_buf),
        "(%u/%u)",
        (unsigned)(s_selected_mod + 1),
        (unsigned)pack_count
    );
    tte_printf("#{P:168,96}" TTE_WHITE_TAG "%7s", page_buf);

    char desc_buf[80];
    snprintf(desc_buf, sizeof(desc_buf), TTE_WHITE_TAG "%s", desc);
    tte_printf_justified_in_rect(desc_buf, MODS_DESC_TILE_RECT, JUSTIFY_LEFT, SCREEN_LEFT, true);
}

static void mods_menu_draw_buttons(void)
{
    if (mod_get_count() > 0)
    {
        tte_printf("#{P:64,136}" TTE_WHITE_TAG "Save");
        tte_printf("#{P:136,136}" TTE_WHITE_TAG "Cancel");
    }
    else
    {
        tte_printf("#{P:64,136}" TTE_BLACK_TAG "Save");
        tte_printf("#{P:144,136}" TTE_WHITE_TAG "Back");
    }
}

static void mods_menu_redraw_all(void)
{
    mods_menu_update_highlights();
    mods_menu_draw_header();
    mods_menu_draw_rows();
    mods_menu_draw_details();
    mods_menu_draw_buttons();
}

static void mods_menu_save_and_exit(void)
{
    play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
    mod_set_enabled_mask(s_pending_mask);
    save_options();
    game_change_state(GAME_STATE_MAIN_MENU);
}

static void mods_menu_cancel_and_exit(void)
{
    play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
    game_change_state(GAME_STATE_MAIN_MENU);
}

void mods_menu_change_background(void)
{
    toggle_windows(false, false);
    tte_erase_screen();

    GRIT_CPY(pal_bg_mem, background_mods_menu_gfxPal);
    GRIT_CPY(&tile_mem[MAIN_BG_CBB], background_mods_menu_gfxTiles);
    GRIT_CPY(&se_mem[MAIN_BG_SBB], background_mods_menu_gfxMap);

    // Restore TTE font palettes (overwritten by Main Menu's 163-color logo palette)
    tte_colors_setup();
}

void mods_menu_on_init(void)
{
    change_background(BG_MODS_MENU, true);

    s_pending_mask = mod_get_enabled_mask();
    s_selected_mod = 0;
    s_scroll_offset = 0;
    s_warning_timer = 0;

    if (mod_get_count() == 0)
    {
        s_focus_bottom = true;
        s_bottom_btn = MODS_BTN_CANCEL;
    }
    else
    {
        s_focus_bottom = false;
        s_bottom_btn = MODS_BTN_SAVE;
    }

    mods_menu_redraw_all();
}

void mods_menu_on_update(void)
{
    if (s_warning_timer > 0)
    {
        s_warning_timer--;
        if (s_warning_timer == 0)
        {
            mods_menu_draw_header();
            mods_menu_draw_details();
        }
    }

    if (key_hit(KEY_CARDS_DESELECT))
    {
        mods_menu_cancel_and_exit();
        return;
    }

    size_t pack_count = mod_get_count();
    if (pack_count == 0)
    {
        if (key_hit(KEY_CONFIRM))
        {
            mods_menu_cancel_and_exit();
        }
        return;
    }

    if (!s_focus_bottom)
    {
        if (key_hit(KEY_UP))
        {
            if (s_selected_mod > 0)
            {
                s_selected_mod--;
                if (s_selected_mod < s_scroll_offset)
                {
                    s_scroll_offset = s_selected_mod;
                }
                s_warning_timer = 0;
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                mods_menu_redraw_all();
            }
        }
        else if (key_hit(KEY_DOWN))
        {
            if ((size_t)(s_selected_mod + 1) < pack_count)
            {
                s_selected_mod++;
                if (s_selected_mod >= s_scroll_offset + MODS_VISIBLE_ROWS)
                {
                    s_scroll_offset = s_selected_mod - MODS_VISIBLE_ROWS + 1;
                }
                s_warning_timer = 0;
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                mods_menu_redraw_all();
            }
            else
            {
                s_focus_bottom = true;
                s_bottom_btn = MODS_BTN_SAVE;
                s_warning_timer = 0;
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                mods_menu_redraw_all();
            }
        }
        else if (key_hit(KEY_CONFIRM))
        {
            u32 bit = 1u << s_selected_mod;
            if ((s_pending_mask & bit) != 0)
            {
                s_pending_mask &= ~bit;
                s_warning_timer = 0;
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                mods_menu_redraw_all();
            }
            else if (mod_can_enable_with_mask(s_pending_mask, s_selected_mod))
            {
                s_pending_mask |= bit;
                s_warning_timer = 0;
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
                mods_menu_redraw_all();
            }
            else
            {
                s_warning_timer = FRAMES(MODS_WARNING_DURATION_FRAMES);
                play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE / 2, BUTTON_SFX_VOLUME);
                mods_menu_draw_header();
                mods_menu_draw_details();
            }
        }
    }
    else
    {
        if (key_hit(KEY_UP))
        {
            s_focus_bottom = false;
            s_warning_timer = 0;
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            mods_menu_redraw_all();
        }
        else if (key_hit(KEY_LEFT) && s_bottom_btn != MODS_BTN_SAVE)
        {
            s_bottom_btn = MODS_BTN_SAVE;
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            mods_menu_update_highlights();
        }
        else if (key_hit(KEY_RIGHT) && s_bottom_btn != MODS_BTN_CANCEL)
        {
            s_bottom_btn = MODS_BTN_CANCEL;
            play_sfx(SFX_BUTTON, MM_BASE_PITCH_RATE, BUTTON_SFX_VOLUME);
            mods_menu_update_highlights();
        }
        else if (key_hit(KEY_CONFIRM))
        {
            if (s_bottom_btn == MODS_BTN_SAVE)
            {
                mods_menu_save_and_exit();
            }
            else
            {
                mods_menu_cancel_and_exit();
            }
        }
    }
}

void mods_menu_on_exit(void)
{
    tte_erase_screen();
}
