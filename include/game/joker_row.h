/**
 * @file joker_row.h
 *
 * @brief All the functions used specifically to interact with Jokers.
 *         This includes browsing, swapping, selling, etc.
 */
#ifndef GAME_JOKER_ROW_H
#define GAME_JOKER_ROW_H

#include "joker.h"
#include "selection_grid.h"

/**
 * @brief Notify other owned Jokers that a Joker is being sold (e.g. Joker Voorhees).
 *
 * @param sold_joker pointer to the Joker being sold (excluded from receiving the event)
 * @param sell_price the sell value of the Joker being sold
 * @return true if another owned Joker intercepted the cash payout, false otherwise
 */
bool joker_row_notify_other_jokers_sold(const Joker* sold_joker, int sell_price);

/**
 * @brief Sell the owned Joker at @p joker_idx, firing ON_OTHER_JOKER_SOLD and ON_JOKER_SOLD.
 *
 * @param joker_idx index into get_jokers_list()
 */
void joker_row_sell_owned_joker(int joker_idx);

/**
 * @brief Returns the size of the Jokers' row at the top of the game screen.
 *         Is equal to the number of Jokers owned.
 *
 * @return int
 */
int jokers_sel_row_get_size(void);

/**
 * @brief Handle directional inputs on the Jokers' row at the top of the game screen.
 *
 * @param selection_grid pointer to the SelectionGrid the row is a part of.
 * @param row_idx index of the row this function is called on.
 * @param prev_selection pointer to the coordinates of the previously selected button
 *                        in `selection_grid`
 * @param new_selection pointer to the coordinates of the newly selected button in
 *                       `selection_grid`
 * @return bool
 */
bool jokers_sel_row_on_selection_changed(
    SelectionGrid* selection_grid,
    int row_idx,
    const Selection* prev_selection,
    const Selection* new_selection
);

/**
 * @brief Handle button inputs on the Jokers' row at the top of the game screen.
 *
 * @param selection_grid pointer to the SelectionGrid the row is a part of.
 * @param selection pointer to the coordinates of the currently selected button in
 *                   `selection_grid`
 */
void jokers_sel_row_on_key_transit(SelectionGrid* selection_grid, Selection* selection);

#endif // GAME_JOKER_ROW_H