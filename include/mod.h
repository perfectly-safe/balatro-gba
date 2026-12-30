/**
 * @file mod.h
 *
 * @brief Linker-section modpack registry (`.mods.*`) and runtime enable/disable control.
 */
#ifndef MOD_H
#define MOD_H

#include <stdbool.h>
#include <stddef.h>
#include <tonc_types.h>

#define MAX_MOD_PACKS 32

/**
 * @brief Static ROM metadata describing a linkable modpack.
 */
typedef struct ModInfo
{
    const char* id;
    const char* name;
    const char* author;
    const char* version;
    const char* description;
    bool default_enabled;
} ModInfo;

/**
 * @brief Define and register a modpack into `.mods.50_mod.*`.
 *
 * The resulting `sym##_mod_info` symbol can be referenced from any translation unit in the
 * mod via @ref MOD_EXTERN_PACK and @ref MOD_PACK_REF so its Jokers belong to this pack.
 */
#define MOD_DEFINE_PACK(sym, id_, name_, author_, version_, desc_, default_enabled_) \
    const ModInfo sym##_mod_info = {                                                 \
        .id = (id_),                                                                 \
        .name = (name_),                                                             \
        .author = (author_),                                                         \
        .version = (version_),                                                       \
        .description = (desc_),                                                      \
        .default_enabled = (default_enabled_),                                       \
    };                                                                               \
    static const ModInfo* const sym##_mod_reg_ptr                                    \
        __attribute__((section(".mods.50_mod." #sym), used)) = &sym##_mod_info

/**
 * @brief Forward-declare a modpack defined in another `.c` file of the same mod.
 */
#define MOD_EXTERN_PACK(sym) extern const ModInfo sym##_mod_info

/**
 * @brief Pointer to a @ref ModInfo defined with @ref MOD_DEFINE_PACK.
 */
#define MOD_PACK_REF(sym) (&sym##_mod_info)

/**
 * @brief Initialize default enabled modpacks (respecting @ref MAX_DEFINABLE_JOKERS) and
 *        build the initial active Joker bank.
 */
void mod_init(void);

/**
 * @brief Number of linked modpacks discovered in the `.mods` linker section (clamped to
 *        @ref MAX_MOD_PACKS).
 */
size_t mod_get_count(void);

/**
 * @brief Retrieve metadata for modpack @p mod_idx, or NULL if out of bounds.
 */
const ModInfo* mod_get_info(int mod_idx);

/**
 * @brief Find the index (`0..mod_get_count()-1`) of @p mod, or `UNDEFINED` if not registered.
 */
int mod_find_index(const ModInfo* mod);

/**
 * @brief Count how many Jokers in ROM belong to modpack @p mod_idx.
 */
size_t mod_get_pack_joker_count(int mod_idx);

/**
 * @brief Return true if modpack @p mod_idx is currently enabled.
 */
bool mod_is_enabled(int mod_idx);

/**
 * @brief Return true if @p mod is NULL (vanilla/standalone) or currently enabled.
 */
bool mod_is_enabled_ptr(const ModInfo* mod);

/**
 * @brief Compute the total active Joker bank size if @p mask were applied.
 */
size_t mod_count_active_jokers_for_mask(u32 mask);

/**
 * @brief Return true if enabling @p mod_idx on top of @p mask stays within
 *        @ref MAX_DEFINABLE_JOKERS.
 */
bool mod_can_enable_with_mask(u32 mask, int mod_idx);

/**
 * @brief Compute the default enabled bitmask from linked modpacks' `default_enabled` flags,
 *        automatically skipping packs that would exceed @ref MAX_DEFINABLE_JOKERS.
 */
u32 mod_get_default_mask(void);

/**
 * @brief Get the currently active enabled-modpacks bitmask.
 */
u32 mod_get_enabled_mask(void);

/**
 * @brief Apply a new enabled-modpacks bitmask (clamping/skipping any pack that would exceed
 *        @ref MAX_DEFINABLE_JOKERS) and rebuild the active Joker bank.
 */
void mod_set_enabled_mask(u32 mask);

/**
 * @brief Compute a deterministic 32-bit FNV-1a hash of the linked modpack ID list.
 *        Used by SRAM save/load to avoid applying a stale bitmask when ROM modpacks change.
 */
u32 mod_get_config_hash(void);

#endif // MOD_H
