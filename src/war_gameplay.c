#include "war_gameplay.h"

#include "war_commands.h"
#include "war_gameplay_hud.h"
#include "war_gameplay_selection.h"
#include "war_gameplay_units.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void gameplay_scroll(WarGameplay *gameplay, int dx, int dy)
{
    WarSession *session = gameplay->session;
    int x;
    int y;

    if (!session) {
        return;
    }
    if (dx <= -WAR_GAMEPLAY_SCROLL_SPEED) {
        war_session_scroll(session, dx / WAR_GAMEPLAY_SCROLL_SPEED, 0);
    } else if (dx >= WAR_GAMEPLAY_SCROLL_SPEED) {
        war_session_scroll(session, dx / WAR_GAMEPLAY_SCROLL_SPEED, 0);
    }
    if (dy <= -WAR_GAMEPLAY_SCROLL_SPEED) {
        war_session_scroll(session, 0, dy / WAR_GAMEPLAY_SCROLL_SPEED);
    } else if (dy >= WAR_GAMEPLAY_SCROLL_SPEED) {
        war_session_scroll(session, 0, dy / WAR_GAMEPLAY_SCROLL_SPEED);
    }
    x = session->scroll_x;
    y = session->scroll_y;
    if ((x != gameplay->scroll_x || y != gameplay->scroll_y) &&
        getenv("WAR_NATIVE_DEBUG_GAMEPLAY")) {
        fprintf(stderr,
                "gameplay scroll: %d,%d keys=%d,%d edge=%d,%d mouse=%d,%d frame=%d\n",
                x, y, dx, dy, gameplay->mouse_edge_x, gameplay->mouse_edge_y,
                gameplay->mouse_x, gameplay->mouse_y, gameplay->frame);
    }
    gameplay->scroll_x = x;
    gameplay->scroll_y = y;
}

void war_gameplay_init(WarGameplay *gameplay, WarSession *session)
{
    if (!gameplay) {
        return;
    }
    memset(gameplay, 0, sizeof(*gameplay));
    gameplay->session = session;
    war_controls_init(&gameplay->controls, war_controls_classic_rules());
}

void war_gameplay_set_controls(WarGameplay *gameplay, int use_new_controls)
{
    if (!gameplay) {
        return;
    }
    memset(&gameplay->drag, 0, sizeof(gameplay->drag));
    war_controls_init(&gameplay->controls,
                      use_new_controls ? war_controls_new_rules()
                                       : war_controls_classic_rules());
}

void war_gameplay_enter(WarGameplay *gameplay, WarSession *session,
                        int use_new_controls)
{
    if (!gameplay) {
        return;
    }
    memset(gameplay, 0, sizeof(*gameplay));
    gameplay->session = session;
    war_gameplay_set_controls(gameplay, use_new_controls);
    if (session) {
        gameplay->scroll_x = session->scroll_x;
        gameplay->scroll_y = session->scroll_y;
        fprintf(stderr,
                "gameplay scene: scenario=%04x terrain=%s fog=active scroll=%d,%d view=%dx%d\n",
                session->id, session->terrain_ready ? "loaded" : "failed",
                session->scroll_x, session->scroll_y,
                WAR_GAMEPLAY_VIEW_W, WAR_GAMEPLAY_VIEW_H);
        {
            const char *selection = getenv("WAR_NATIVE_TEST_SELECT");

            if (selection && *selection) {
                war_gameplay_selection_test(gameplay, selection);
            }
        }
    }
}

void war_gameplay_leave(WarGameplay *gameplay)
{
    if (!gameplay) {
        return;
    }
    if (gameplay->session) {
        fprintf(stderr, "gameplay leave: scroll=%d,%d frame=%d\n",
                gameplay->scroll_x, gameplay->scroll_y, gameplay->frame);
    }
    memset(gameplay, 0, sizeof(*gameplay));
}

int war_gameplay_active(const WarGameplay *gameplay)
{
    return gameplay && gameplay->session != NULL;
}

void war_gameplay_update(WarGameplay *gameplay, const WarInput *input,
                         int logical_x, int logical_y, int logical_w,
                         int logical_h)
{
    int dx;
    int dy;

    if (!gameplay || !gameplay->session) {
        return;
    }
    dx = input ? input->scroll_dx : 0;
    dy = input ? input->scroll_dy : 0;
    if (input) {
        int held_dx = (input->arrow_right ? 1 : 0) - (input->arrow_left ? 1 : 0);
        int held_dy = (input->arrow_down ? 1 : 0) - (input->arrow_up ? 1 : 0);

        if (held_dx != 0 || held_dy != 0) {
            gameplay->arrow_hold_ticks++;
            if (gameplay->arrow_hold_ticks > 2 &&
                (gameplay->arrow_hold_ticks % 3) == 0) {
                if (dx == 0) {
                    dx += held_dx;
                }
                if (dy == 0) {
                    dy += held_dy;
                }
            }
        } else {
            gameplay->arrow_hold_ticks = 0;
        }
    }
    gameplay->mouse_x = logical_x;
    gameplay->mouse_y = logical_y;
    {
        const char *hover = getenv("WAR_NATIVE_TEST_HOVER_SLOT");

        if (hover && *hover) {
            SDL_Rect rect = war_command_slot_rect(atoi(hover));

            if (rect.w > 0) {
                gameplay->mouse_x = rect.x + rect.w / 2;
                gameplay->mouse_y = rect.y + rect.h / 2;
            }
        }
    }
    gameplay->mouse_edge_x = 0;
    gameplay->mouse_edge_y = 0;
    if (input && input->mouse_seen && logical_w > 0 && logical_h > 0 &&
        logical_x >= 0 && logical_y >= 0 && logical_x < logical_w &&
        logical_y < logical_h) {
        if (logical_x < WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_x = -1;
        } else if (logical_x >= logical_w - WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_x = 1;
        }
        if (logical_y < WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_y = -1;
        } else if (logical_y >= logical_h - WAR_GAMEPLAY_EDGE_MARGIN) {
            gameplay->mouse_edge_y = 1;
        }
        dx += gameplay->mouse_edge_x;
        dy += gameplay->mouse_edge_y;
    }
    if (dx || dy) {
        gameplay_scroll(gameplay, gameplay->scroll_acc_x + dx * WAR_GAMEPLAY_SCROLL_SPEED,
                        gameplay->scroll_acc_y + dy * WAR_GAMEPLAY_SCROLL_SPEED);
        gameplay->scroll_acc_x =
            (gameplay->scroll_acc_x + dx * WAR_GAMEPLAY_SCROLL_SPEED) %
            WAR_GAMEPLAY_SCROLL_SPEED;
        gameplay->scroll_acc_y =
            (gameplay->scroll_acc_y + dy * WAR_GAMEPLAY_SCROLL_SPEED) %
            WAR_GAMEPLAY_SCROLL_SPEED;
    }
    if (gameplay->drag.active && getenv("WAR_NATIVE_DEBUG_DRAG")) {
        fprintf(stderr,
                "drag state: active=1 dragged=%d visible=%d additive=%d "
                "start=%d,%d cur=%d,%d mouse=%d,%d input=%d,%d logical=%d,%d\n",
                gameplay->drag.dragged, gameplay->drag.visible,
                gameplay->drag.additive, gameplay->drag.start_x,
                gameplay->drag.start_y, gameplay->drag.x, gameplay->drag.y,
                gameplay->mouse_x, gameplay->mouse_y,
                input ? input->mouse_held : -1,
                input ? input->mouse_moved : -1, logical_x, logical_y);
    }
    if (gameplay->drag.active && input && input->mouse_held) {
        war_gameplay_selection_move(gameplay, logical_x, logical_y);
    }
    if (gameplay->drag.active && input && !input->mouse_held) {
        war_gameplay_selection_finish(gameplay);
    }
    gameplay->frame++;
}

void war_gameplay_click(WarGameplay *gameplay, int x, int y, int right_button)
{
    if (!gameplay || !gameplay->session) {
        return;
    }
    if (right_button) {
        if (gameplay->pending_order) {
            war_gameplay_issue_order_forced(gameplay, x, y,
                                            gameplay->pending_order);
        } else {
            war_gameplay_issue_order(gameplay, x, y);
        }
        return;
    }
    if (gameplay->pending_order &&
        x >= WAR_GAMEPLAY_VIEW_X &&
        x < WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W &&
        y >= WAR_GAMEPLAY_VIEW_Y &&
        y < WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H) {
        war_gameplay_issue_order_forced(gameplay, x, y,
                                        gameplay->pending_order);
        return;
    }
    if (war_gameplay_command_click(gameplay, x, y)) {
        return;
    }
    war_gameplay_selection_begin(gameplay, x, y);
}

void war_gameplay_render(SDL_Renderer *renderer, const WarGameplay *gameplay)
{
    if (!renderer || !gameplay || !gameplay->session) {
        return;
    }
    war_session_render_world(renderer, gameplay->session);
    war_session_render_fog(renderer, gameplay->session);
    war_gameplay_units_render(renderer, gameplay);
    war_gameplay_units_render_drag_box(renderer, gameplay);
    war_gameplay_units_render_place_box(renderer, gameplay);
    war_session_render_hud(renderer, gameplay->session);
    war_gameplay_hud_render(renderer, gameplay);
}
