// SPDX-License-Identifier: AGPL-3.0-or-later
/* pages — what the quick bar (quickbar.c) opens in its own card (Tangzlol-FPV Mod). Each takes the keys until Back or a
 * while without one. Not programs of their own: closing one popup and opening the next took half a second. */
#ifndef ANALOG_PAGES_H
#define ANALOG_PAGES_H

#include "tg_ui.h"

void finder_page(tg_ui *ui);            /* finder.c */
void adjust_page(tg_ui *ui);            /* adjust.c */
void adjust_finish(void);               /* once the card is closed: what is not on flash yet */

#endif
