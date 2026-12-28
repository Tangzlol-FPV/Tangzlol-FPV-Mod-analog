// SPDX-License-Identifier: AGPL-3.0-or-later
/* pages — what the program (main.c) shows one after the other. Each takes the keys until Back, or until nothing has come for a while. */
#ifndef FINDER_PAGES_H
#define FINDER_PAGES_H

#include "tg_ui.h"

int finder_page(tg_ui *ui);             /* finder.c, on a popup as large as its card; 1: on to the direction */
void aim_page(tg_ui *ui);               /* aim.c, on a popup of the whole screen */

#endif
