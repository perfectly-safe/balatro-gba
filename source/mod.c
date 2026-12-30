/**
 * @file mod.c
 *
 * @brief Linker-section modpack registry and active-bank capacity enforcement.
 */
#include "mod.h"

#include "joker.h"
#include "mgba_logger.h"
#include "util.h"

#define MOD_FNV1A_OFFSET_BASIS 2166136261u
#define MOD_FNV1A_PRIME        16777619u

// Linker-generated bounds of the `.mods` ROM pointer table (see gba_cart.ld)
extern const ModInfo* const __mods_start[];
extern const ModInfo* const __mods_end[];

static u32 s_enabled_mods_mask = 0;

static u32 s_sanitize_mask(u32 desired_mask)
{
    size_t pack_count = mod_get_count();
    size_t active_jokers = joker_get_base_registry_count();
    u32 accepted_mask = 0;

    for (size_t i = 0; i < pack_count; i++)
    {
        if ((desired_mask & (1u << i)) == 0)
        {
            continue;
        }

        size_t pack_jokers = mod_get_pack_joker_count((int)i);
        if (active_jokers + pack_jokers <= MAX_DEFINABLE_JOKERS)
        {
            accepted_mask |= (1u << i);
            active_jokers += pack_jokers;
        }
        else
        {
            GBAL_UNUSED const ModInfo* info = __mods_start[i];
            MGBA_FUNC_WARN(
                "Modpack '%s' (+%u jokers) skipped: active joker bank cap %d reached",
                (info != NULL && info->name != NULL) ? info->name : "?",
                (unsigned)pack_jokers,
                MAX_DEFINABLE_JOKERS
            );
        }
    }

    return accepted_mask;
}

size_t mod_get_count(void)
{
    size_t raw_count = (size_t)(__mods_end - __mods_start);
    return (raw_count > MAX_MOD_PACKS) ? MAX_MOD_PACKS : raw_count;
}

const ModInfo* mod_get_info(int mod_idx)
{
    if (mod_idx < 0 || (size_t)mod_idx >= mod_get_count())
    {
        return NULL;
    }
    return __mods_start[mod_idx];
}

int mod_find_index(const ModInfo* mod)
{
    if (mod == NULL)
    {
        return UNDEFINED;
    }

    size_t count = mod_get_count();
    for (size_t i = 0; i < count; i++)
    {
        if (__mods_start[i] == mod)
        {
            return (int)i;
        }
    }

    return UNDEFINED;
}

size_t mod_get_pack_joker_count(int mod_idx)
{
    const ModInfo* target = mod_get_info(mod_idx);
    if (target == NULL)
    {
        return 0;
    }

    size_t rom_count = get_joker_rom_registry_size();
    size_t pack_jokers = 0;
    for (size_t i = 0; i < rom_count; i++)
    {
        const JokerInfo* info = get_joker_rom_registry_entry((int)i);
        if (info != NULL && info->owner_mod == target)
        {
            pack_jokers++;
        }
    }

    return pack_jokers;
}

bool mod_is_enabled(int mod_idx)
{
    if (mod_idx < 0 || (size_t)mod_idx >= mod_get_count())
    {
        return false;
    }
    return (s_enabled_mods_mask & (1u << mod_idx)) != 0;
}

bool mod_is_enabled_ptr(const ModInfo* mod)
{
    if (mod == NULL)
    {
        return true;
    }

    int idx = mod_find_index(mod);
    if (idx == UNDEFINED)
    {
        return false;
    }

    return mod_is_enabled(idx);
}

size_t mod_count_active_jokers_for_mask(u32 mask)
{
    size_t total = joker_get_base_registry_count();
    size_t pack_count = mod_get_count();

    for (size_t i = 0; i < pack_count; i++)
    {
        if ((mask & (1u << i)) != 0)
        {
            total += mod_get_pack_joker_count((int)i);
        }
    }

    return total;
}

bool mod_can_enable_with_mask(u32 mask, int mod_idx)
{
    if (mod_idx < 0 || (size_t)mod_idx >= mod_get_count())
    {
        return false;
    }

    if ((mask & (1u << mod_idx)) != 0)
    {
        return true;
    }

    size_t current_active = mod_count_active_jokers_for_mask(mask);
    size_t pack_jokers = mod_get_pack_joker_count(mod_idx);
    return (current_active + pack_jokers) <= MAX_DEFINABLE_JOKERS;
}

u32 mod_get_default_mask(void)
{
    size_t pack_count = mod_get_count();
    u32 desired = 0;

    for (size_t i = 0; i < pack_count; i++)
    {
        const ModInfo* info = __mods_start[i];
        if (info != NULL && info->default_enabled)
        {
            desired |= (1u << i);
        }
    }

    return s_sanitize_mask(desired);
}

u32 mod_get_enabled_mask(void)
{
    return s_enabled_mods_mask;
}

void mod_set_enabled_mask(u32 mask)
{
    s_enabled_mods_mask = s_sanitize_mask(mask);
    joker_rebuild_active_registry();
}

u32 mod_get_config_hash(void)
{
    size_t pack_count = mod_get_count();
    u32 hash = MOD_FNV1A_OFFSET_BASIS;

    for (size_t i = 0; i < pack_count; i++)
    {
        const ModInfo* info = __mods_start[i];
        const char* str = (info != NULL && info->id != NULL) ? info->id : "";
        while (*str != '\0')
        {
            hash ^= (u8)(*str++);
            hash *= MOD_FNV1A_PRIME;
        }
        hash ^= 0xFFu;
        hash *= MOD_FNV1A_PRIME;
    }

    return hash;
}

void mod_init(void)
{
    mod_set_enabled_mask(mod_get_default_mask());
}
