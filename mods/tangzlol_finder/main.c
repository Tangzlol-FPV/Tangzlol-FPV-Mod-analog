/*
 * finder — find a drone that is down, by the signal of its analog video transmitter.
 *
 * The program behind the menu entry: a popup of core.display over whatever the goggles show, usually Analog FPV's picture, which
 * goes on. Analog FPV's own programs can start it too, with a launch request for "tangzlol_finder".
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <sys/resource.h>

#include "finder_draw.h"
#include "pages.h"

int main(void)
{
    /* a key is answered ahead of what else waits for a core: the goggles have more to run than cores while analog is on. Far behind
     * the picture's threads, which are real-time */
    setpriority(PRIO_PROCESS, 0, -10);
    tg_ui *ui = tg_ui_open_popup_at("finder", FD_X, FD_Y, FD_W, FD_H);
    if (!ui) return 1;
    tg_ui_key_sounds(ui);
    if (finder_page(ui)) {
        /* a popup stays as large as it was opened, and there is one at a time */
        tg_ui_close(ui);
        if (!(ui = tg_ui_open_popup_at("finder", 0, 0, TG_UI_W, TG_UI_H))) return 1;
        tg_ui_key_sounds(ui);
        aim_page(ui);
    }
    tg_ui_close(ui);
    return 0;
}
