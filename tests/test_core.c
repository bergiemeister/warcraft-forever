#define SDL_MAIN_HANDLED
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "war_archive.h"
#include "war_ai.h"
#include "war_audio.h"
#include "war_byoa.h"
#include "war_commands.h"
#include "war_controls.h"
#include "war_dialog.h"
#include "war_exp_icons.h"
#include "war_experience.h"
#include "war_font.h"
#include "war_fog.h"
#include "war_gameplay_hud.h"
#include "war_gameplay_selection.h"
#include "war_gameplay_units.h"
#include "war_graphics.h"
#include "war_input.h"
#include "war_hud.h"
#include "war_loc.h"
#include "war_mission.h"
#include "war_mp_ui.h"
#include "war_music.h"
#include "war_net.h"
#include "war_packet.h"
#include "war_relay_proto.h"
#include "war_render.h"
#include "war_save.h"
#include "war_score.h"
#include "war_session.h"
#include "war_settings.h"
#include "war_slot.h"
#include "war_sim.h"
#include "war_vulkan.h"

static int check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    static const int expected_rng[4] = {5470, 22030, 16144, 7932};
    WarSim sim;
    WarPacketState packets;
    WarScenarioUnits scenario;
    uint16_t selection[1];
    int i;

    SDL_Init(SDL_INIT_EVENTS);
    {
        WarInput input;
        SDL_Event motion;
        SDL_Event down;
        SDL_Event up;
        SDL_Event f10;
        SDL_Event ctrl_down;
        SDL_Event ctrl_up;
        SDL_Event shift_down;
        SDL_Event shift_up;
        SDL_Event wheel;

        memset(&input, 0, sizeof(input));
        memset(&motion, 0, sizeof(motion));
        memset(&down, 0, sizeof(down));
        memset(&up, 0, sizeof(up));
        memset(&f10, 0, sizeof(f10));
        memset(&ctrl_down, 0, sizeof(ctrl_down));
        memset(&ctrl_up, 0, sizeof(ctrl_up));
        memset(&shift_down, 0, sizeof(shift_down));
        memset(&shift_up, 0, sizeof(shift_up));
        memset(&wheel, 0, sizeof(wheel));
        motion.type = SDL_MOUSEMOTION;
        motion.motion.x = 321;
        motion.motion.y = 210;
        down.type = SDL_MOUSEBUTTONDOWN;
        down.button.button = SDL_BUTTON_LEFT;
        down.button.x = 104;
        down.button.y = 255;
        up.type = SDL_MOUSEBUTTONUP;
        up.button.button = SDL_BUTTON_LEFT;
        up.button.x = 104;
        up.button.y = 255;
        f10.type = SDL_KEYDOWN;
        f10.key.keysym.sym = SDLK_F10;
        ctrl_down.type = SDL_KEYDOWN;
        ctrl_down.key.keysym.sym = SDLK_LCTRL;
        ctrl_up.type = SDL_KEYUP;
        ctrl_up.key.keysym.sym = SDLK_LCTRL;
        shift_down.type = SDL_KEYDOWN;
        shift_down.key.keysym.sym = SDLK_LSHIFT;
        shift_up.type = SDL_KEYUP;
        shift_up.key.keysym.sym = SDLK_LSHIFT;
        wheel.type = SDL_MOUSEWHEEL;
        wheel.wheel.y = -2;
        if (!SDL_PushEvent(&motion) || !SDL_PushEvent(&down) ||
            !SDL_PushEvent(&f10)) {
            fprintf(stderr, "FAIL: push input events\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(input.click && input.mouse_held && input.mouse_x == 104 &&
                       input.mouse_y == 255,
                   "mouse click uses button coordinates and holds drag")) {
            return 1;
        }
        if (!check(input.pause_key && input.key == 0,
                   "F10 sets pause key without text key")) {
            return 1;
        }
        if (!SDL_PushEvent(&up)) {
            fprintf(stderr, "FAIL: push mouse up event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(!input.mouse_held, "mouse up releases drag")) {
            return 1;
        }
        if (!SDL_PushEvent(&ctrl_down)) {
            fprintf(stderr, "FAIL: push ctrl down event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(input.ctrl_held && input.ctrl_latched,
                   "ctrl down latches modifier")) {
            return 1;
        }
        {
            SDL_Event focus_lost;

            memset(&focus_lost, 0, sizeof(focus_lost));
            focus_lost.type = SDL_WINDOWEVENT;
            focus_lost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
            if (!SDL_PushEvent(&focus_lost)) {
                fprintf(stderr, "FAIL: push focus lost event\n");
                return 1;
            }
            war_input_begin(&input);
            war_input_pump(&input);
            if (!check(!input.ctrl_held && !input.ctrl_latched &&
                           !input.shift_held && !input.shift_latched &&
                           !input.mouse_held,
                       "focus lost clears latched modifiers")) {
                return 1;
            }
        }
        if (!SDL_PushEvent(&ctrl_up)) {
            fprintf(stderr, "FAIL: push ctrl up event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(!input.ctrl_held && !input.ctrl_latched,
                   "ctrl up clears modifier")) {
            return 1;
        }
        if (!SDL_PushEvent(&shift_down)) {
            fprintf(stderr, "FAIL: push shift down event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(input.shift_held && input.shift_latched,
                   "shift down latches modifier")) {
            return 1;
        }
        if (!SDL_PushEvent(&shift_up)) {
            fprintf(stderr, "FAIL: push shift up event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(!input.shift_held && !input.shift_latched,
                   "shift up clears modifier")) {
            return 1;
        }
        if (!SDL_PushEvent(&wheel)) {
            fprintf(stderr, "FAIL: push wheel event\n");
            return 1;
        }
        war_input_begin(&input);
        war_input_pump(&input);
        if (!check(input.scroll_dy == 2, "mouse wheel scrolls map up")) {
            return 1;
        }
        {
            SDL_Event f12;

            memset(&f12, 0, sizeof(f12));
            f12.type = SDL_KEYDOWN;
            f12.key.keysym.sym = SDLK_F12;
            if (!SDL_PushEvent(&f12)) {
                fprintf(stderr, "FAIL: push f12 event\n");
                return 1;
            }
            war_input_begin(&input);
            war_input_pump(&input);
            if (!check(input.debug_key == 1, "f12 sets debug menu key")) {
                return 1;
            }
        }
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    }

    memset(&scenario, 0, sizeof(scenario));
    scenario.count = 2;
    scenario.units[0].px = 16;
    scenario.units[0].py = 16;
    scenario.units[0].type = 1;
    scenario.units[0].owner = 0;
    scenario.units[1].px = 64;
    scenario.units[1].py = 64;
    scenario.units[1].type = 0;
    scenario.units[1].owner = 1;

    war_sim_init(&sim, 0x12345678u);
    for (i = 0; i < 4; i++) {
        if (!check(war_sim_random(&sim, 0) == expected_rng[i], "rng sequence")) {
            return 1;
        }
    }
    if (!check(war_sim_sync_id(&sim) != 0, "nonzero sync id")) {
        return 1;
    }

    war_sim_init(&sim, 0x12345678u);
    if (!check(war_sim_sync_id(&sim) == 17484, "sync id hash")) {
        return 1;
    }
    if (!check(war_sim_load_units(&sim, &scenario) == 2, "unit load")) {
        return 1;
    }

    war_packet_init(&packets);
    selection[0] = 0;
    if (!check(war_packet_enqueue_selection(&packets, selection, 1), "selection enqueue")) {
        return 1;
    }
    if (!check(war_packet_enqueue_order(&packets, 10, 10, 0, WAR_ORDER_MOVE),
               "order enqueue")) {
        return 1;
    }
    if (!check(war_packet_tick(&packets, &sim, 0) == 2, "packet dispatch count")) {
        return 1;
    }
    if (!check(sim.selected_count == 1 && sim.selected[0] == 0, "selection dispatch")) {
        return 1;
    }
    if (!check(sim.units[0].order == WAR_ORDER_MOVE, "order dispatch")) {
        return 1;
    }
    {
        uint8_t raw_data[10] = {WAR_PACKET_ORDER, 7, 0, 11, 0, 12, 0,
                                0, 0, WAR_ORDER_STOP};
        WarPacket taken;

        if (!check(war_packet_enqueue_raw(&packets, raw_data, sizeof(raw_data)),
                   "raw enqueue") ||
            !check(war_packet_take(&packets, &taken), "packet take") ||
            !check(taken.size == sizeof(raw_data) && taken.data[3] == 11 &&
                   taken.data[9] == WAR_ORDER_STOP, "raw packet roundtrip")) {
            return 1;
        }
    }
    {
        WarPacketState economy;
        WarPacket taken;

        war_packet_init(&economy);
        if (!check(war_packet_enqueue_order(&economy, 14, 10, 0,
                                            WAR_ORDER_HARVEST) &&
                   war_packet_take(&economy, &taken) && taken.size == 10 &&
                   taken.data[9] == WAR_ORDER_HARVEST,
                   "harvest packet roundtrip")) {
            return 1;
        }
        if (!check(war_packet_enqueue_order(&economy, 18, 10, 0,
                                            WAR_ORDER_RETURN) &&
                   war_packet_take(&economy, &taken) && taken.size == 10 &&
                   taken.data[9] == WAR_ORDER_RETURN,
                   "return packet roundtrip")) {
            return 1;
        }
    }

    {
        WarPacketState sync;
        uint8_t raw[7] = {WAR_PACKET_SAVE_ACK, 1, 0,
                          0x78, 0x56, 0x34, 0x12};

        war_packet_init(&sync);
        war_packet_enqueue_save_ready(&sync, 0x12345678u);
        if (!check(war_packet_tick(&sync, NULL, 1) == 1 &&
                   sync.save_ready_count == 1 &&
                   sync.save_ready_checksum == 0x12345678u,
                   "save ready packet")) {
            return 1;
        }
        if (!check(war_packet_enqueue_raw(&sync, raw, sizeof(raw)) &&
                   war_packet_tick(&sync, NULL, 1) == 1 &&
                   sync.save_ack_count == 1 &&
                   sync.save_ack_checksum == 0x12345678u,
                   "save ack packet")) {
            return 1;
        }
    }

    for (i = 0; i < 200; i++) {
        war_sim_tick(&sim);
    }
    {
        WarPacketState sync;

        war_packet_init(&sync);
        war_packet_enqueue_idle(&sync, 100);
        war_packet_enqueue_idle(&sync, 200);
        war_packet_tick(&sync, NULL, 0);
        if (!check(sync.sync_error, "sync mismatch detected")) {
            return 1;
        }
    }

    if (!check(sim.units[0].px == 160 && sim.units[0].py == 160,
               "unit reached destination")) {
        return 1;
    }
    if (!check(sim.units[0].order == WAR_ORDER_IDLE, "unit stopped after move")) {
        return 1;
    }
    if (!check(sim.units[1].px == 64 && sim.units[1].py == 64,
               "unselected unit unchanged")) {
        return 1;
    }

    {
        WarSim attack;
        uint16_t selected = 0;

        war_sim_init(&attack, 1);
        attack.count = 2;
        attack.units[0].active = 1;
        attack.units[0].px = 0;
        attack.units[0].py = 0;
        attack.units[0].tx = 0;
        attack.units[0].ty = 0;
        attack.units[0].hp = 500;
        attack.units[1].active = 1;
        attack.units[1].px = 16;
        attack.units[1].py = 0;
        attack.units[1].tx = 1;
        attack.units[1].ty = 0;
        attack.units[1].hp = 20;
        war_sim_select(&attack, &selected, 1);
        war_sim_order(&attack, 1, 0, 2, WAR_ORDER_ATTACK);
        for (i = 0; i < 800; i++) {
            war_sim_tick(&attack);
        }
        if (!check(!attack.units[1].active && attack.units[0].order == WAR_ORDER_IDLE,
                    "attack killed target")) {
            return 1;
        }
    }

    {
        WarSim buildings;
        uint16_t selected = 0;

        war_sim_init(&buildings, 1);
        buildings.count = 2;
        buildings.units[0].active = 1;
        buildings.units[0].owner = 0;
        buildings.units[0].type = 0x28;
        buildings.units[0].px = 64;
        buildings.units[0].py = 64;
        buildings.units[0].tx = 4;
        buildings.units[0].ty = 4;
        buildings.units[0].hp = 500;
        buildings.units[1].active = 1;
        buildings.units[1].owner = 2;
        buildings.units[1].px = 80;
        buildings.units[1].py = 64;
        buildings.units[1].tx = 5;
        buildings.units[1].ty = 4;
        buildings.units[1].hp = 20;
        war_sim_select(&buildings, &selected, 1);
        war_sim_order(&buildings, 10, 10, 0, WAR_ORDER_MOVE);
        for (i = 0; i < 50; i++) {
            war_sim_tick(&buildings);
        }
        if (!check(buildings.units[0].px == 64 && buildings.units[0].py == 64 &&
                       buildings.units[0].order == WAR_ORDER_IDLE,
                   "building ignores move order")) {
            return 1;
        }
        war_sim_order(&buildings, 5, 4, 2, WAR_ORDER_ATTACK);
        for (i = 0; i < 800; i++) {
            war_sim_tick(&buildings);
        }
        if (!check(!buildings.units[1].active &&
                       buildings.units[0].px == 64 &&
                       buildings.units[0].py == 64,
                    "building attacks without chasing")) {
            return 1;
        }
    }

    {
        WarSim around;
        uint16_t selected = 0;
        int max_py = 0;

        war_sim_init(&around, 1);
        around.count = 2;
        around.units[0].active = 1;
        around.units[0].owner = 0;
        around.units[0].type = 3;
        around.units[0].px = 0;
        around.units[0].py = 0;
        around.units[0].tx = 0;
        around.units[0].ty = 0;
        around.units[0].hp = 500;
        around.units[1].active = 1;
        around.units[1].owner = 2;
        around.units[1].type = 0x28;
        around.units[1].px = 80;
        around.units[1].py = 0;
        around.units[1].tx = 5;
        around.units[1].ty = 0;
        around.units[1].hp = 500;
        war_sim_select(&around, &selected, 1);
        war_sim_order(&around, 10, 0, 0, WAR_ORDER_MOVE);
        for (i = 0; i < 400; i++) {
            war_sim_tick(&around);
            if (around.units[0].py > max_py) {
                max_py = around.units[0].py;
            }
        }
        if (!check(around.units[0].px == 160 && around.units[0].py == 0 &&
                        max_py >= 32,
                    "unit walks around building footprint")) {
            return 1;
        }
    }

    {
        WarSim terrain_sim;
        uint16_t flags[WAR_MAP_TILES];
        uint16_t selected = 0;
        int max_py = 0;

        memset(flags, 0, sizeof(flags));
        flags[2 * WAR_MAP_SIZE + 2] = 0x03cc;
        war_sim_init(&terrain_sim, 1);
        terrain_sim.terrain_flags = flags;
        terrain_sim.count = 1;
        terrain_sim.units[0].active = 1;
        terrain_sim.units[0].owner = 0;
        terrain_sim.units[0].type = 3;
        terrain_sim.units[0].px = 0;
        terrain_sim.units[0].py = 0;
        terrain_sim.units[0].tx = 0;
        terrain_sim.units[0].ty = 0;
        terrain_sim.units[0].hp = 500;
        war_sim_select(&terrain_sim, &selected, 1);
        war_sim_order(&terrain_sim, 4, 2, 0, WAR_ORDER_MOVE);
        for (i = 0; i < 400; i++) {
            war_sim_tick(&terrain_sim);
            if (terrain_sim.units[0].py > max_py) {
                max_py = terrain_sim.units[0].py;
            }
        }
        if (!check(terrain_sim.units[0].tx == 4 && terrain_sim.units[0].ty == 2 &&
                        max_py >= 16,
                    "unit walks around blocked terrain flag")) {
            return 1;
        }
    }

    {
        WarSim mission_sim;
        WarMission mission;

        war_sim_init(&mission_sim, 1);
        mission_sim.count = 2;
        mission_sim.units[0].active = 1;
        mission_sim.units[0].owner = 0;
        mission_sim.units[1].active = 1;
        mission_sim.units[1].owner = 2;
        war_mission_init(&mission, WAR_OBJECTIVE_ELIMINATION, 0, 500);
        if (!check(war_mission_check(&mission, &mission_sim) == WAR_MISSION_NONE,
                   "mission pending") ||
            !check(war_mission_tick(&mission, &mission_sim) == WAR_MISSION_NONE,
                   "mission first poll pending")) {
            return 1;
        }
        mission_sim.units[1].active = 0;
        if (!check(war_mission_check(&mission, &mission_sim) == WAR_MISSION_VICTORY,
                   "mission victory")) {
            return 1;
        }
        war_mission_init(&mission, WAR_OBJECTIVE_ELIMINATION, 0, 500);
        mission_sim.units[1].active = 1;
        mission_sim.units[0].active = 0;
        mission_sim.units[1].active = 1;
        if (!check(war_mission_check(&mission, &mission_sim) == WAR_MISSION_DEFEAT,
                   "mission defeat")) {
            return 1;
        }
        mission_sim.units[0].active = 1;
        mission_sim.units[1].owner = 1;
        mission_sim.units[1].active = 1;
        war_mission_init(&mission, 0x0042u, 0, 500);
        if (!check(war_mission_check(&mission, &mission_sim) == WAR_MISSION_NONE,
                   "mission 2 owner 1 enemy blocks premature victory")) {
            return 1;
        }
        mission_sim.units[1].active = 0;
        if (!check(war_mission_check(&mission, &mission_sim) == WAR_MISSION_VICTORY,
                   "mission 2 victory after owner 1 defeated")) {
            return 1;
        }
        {
            char war_path[1024];
            unsigned char *war;
            size_t war_size = 0;
            WarSession m2;
            int enemies_found = 0;
            int idx;

            snprintf(war_path, sizeof(war_path), "%s\\DATA\\DATA.WAR", argv[1]);
            war = war_read_file(war_path, &war_size);
            if (!check(war != NULL &&
                           war_session_init(&m2, war, war_size, 0x7au, 0, 0),
                       "mission 2 session init")) {
                free(war);
                return 1;
            }
            for (idx = 0; idx < m2.sim.count; idx++) {
                if (m2.sim.units[idx].active && m2.sim.units[idx].owner == 1) {
                    enemies_found++;
                }
            }
            war_session_frame(&m2);
            fprintf(stderr, "m2 check: count=%d enemies=%d obj=%04x res=%u\n",
                    m2.sim.count, enemies_found, m2.mission.objectives,
                    m2.mission.result);
            if (!check(enemies_found > 0 &&
                           m2.mission.result == WAR_MISSION_NONE,
                       "mission 2 does not auto-win on tick 1")) {
                war_session_shutdown(&m2);
                free(war);
                return 1;
            }
            war_session_shutdown(&m2);
            free(war);
        }
    }

    {
        WarScore score;
        int i;

        war_score_init(&score, 0x77);
        if (!check(score.player[0] == 300 && score.pool == 2500 &&
                   score.cap == 1800 && score.rate == 50, "score init")) {
            return 1;
        }
        for (i = 0; i < 10; i++) {
            war_score_tick(&score);
        }
        if (!check(score.player[0] == 800 && score.pool == 2000,
                   "score tick income")) {
            return 1;
        }
        war_score_award(&score, 1, 100);
        war_score_penalty(&score, 1, 50);
        if (!check(score.player[1] == 350 && score.pool == 1950,
                   "score award and penalty")) {
            return 1;
        }
        if (!check(strcmp(war_score_rank(&score, 0), "Footman") == 0,
                   "human rank name")) {
            return 1;
        }
        war_score_init(&score, 0x77);
        if (!check(strcmp(war_score_rank(&score, 1), "Peon") == 0,
                   "orc rank name")) {
            return 1;
        }
        war_score_on_kill(&score, 2, 0, 1, 3, 6);
        if (!check(score.player[0] == 305 && score.pool == 2495,
                   "score kill award")) {
            return 1;
        }
    }

    {
        WarSession session;

        memset(&session, 0, sizeof(session));
        war_session_scroll(&session, -10, -10);
        if (!check(session.scroll_x == 0 && session.scroll_y == 0,
                   "scroll lower bound")) {
            return 1;
        }
        war_session_scroll(&session, 100, 100);
        if (!check(session.scroll_x == 49 && session.scroll_y == 53,
                   "scroll upper bound")) {
            return 1;
        }
    }

    if (argc > 1) {
        char path[1024];
        unsigned char *war;
        size_t war_size = 0;
        unsigned char *scenario;
        size_t scenario_size = 0;
        unsigned char *palette;
        WarGrp grp;

        snprintf(path, sizeof(path), "%s\\DATA\\DATA.WAR", argv[1]);
        war = war_read_file(path, &war_size);
        if (!check(war != NULL, "read DATA.WAR")) {
            return 1;
        }
        if (!check(war_grp_load(&grp, war, war_size, 0x15d), "load GRP 0x15d")) {
            free(war);
            return 1;
        }
        if (!check(grp.frame_count == 25 && grp.max_w == 32 && grp.max_h == 32,
                   "GRP 0x15d header")) {
            war_grp_free(&grp);
            free(war);
            return 1;
        }
        if (!check(grp.frames[0].w <= 32 && grp.frames[0].h <= 32,
                   "GRP 0x15d first frame")) {
            war_grp_free(&grp);
            free(war);
            return 1;
        }
        war_grp_free(&grp);
        scenario = war_load_resource(war, war_size, 0x77, &scenario_size);
        palette = war_scenario_palette_load(war, war_size, scenario, scenario_size);
        if (!check(palette != NULL, "scenario palette")) {
            free(scenario);
            free(war);
            return 1;
        }
        free(palette);
        {
            WarDialog dialog;
            WarUiRenderer ui;
            const WarBitmap *frame;

            if (!check(war_dialog_load(war, war_size, 0x105, &dialog),
                       "load main menu dialog")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(dialog.layer == 0 && dialog.x == 0 && dialog.y == 0 &&
                       dialog.art_count == 3 && dialog.count == 5,
                       "main menu dialog header")) {
                war_dialog_free(&dialog);
                free(scenario);
                free(war);
                return 1;
            }
            war_dialog_set_origin(&dialog, 0, 70);
            if (!check(dialog.y == 70 && dialog.arts[0].id == 0xf5 &&
                       dialog.arts[0].w == 320 && dialog.arts[0].h == 130 &&
                       dialog.items[0].art == 0xf1 &&
                       dialog.items[0].art_pressed == 0xf2 &&
                        dialog.items[0].code == 0 && dialog.items[0].hotkey == 'S' &&
                        dialog.items[1].code == 4 && dialog.items[1].hotkey == 'M' &&
                        strcmp(war_dialog_item_text(&dialog, 0),
                               "@1S@2ingle Player") == 0 &&
                        strcmp(war_dialog_item_text(&dialog, 1),
                               "@1M@2ultiplayer") == 0,
                        "main menu dialog graphics fields")) {
                war_dialog_free(&dialog);
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_dialog_hit(&dialog, dialog.x + dialog.items[0].x + 1,
                                      dialog.y + dialog.items[0].y + 1,
                                      dialog.x, dialog.y) == 0 &&
                       war_dialog_item_contains(&dialog, 0,
                                                dialog.x + dialog.items[0].x - 1,
                                                dialog.y + dialog.items[0].y - 1,
                                                dialog.x, dialog.y, 2) &&
                       war_dialog_hit(&dialog, dialog.x + dialog.items[0].x - 1,
                                      dialog.y + dialog.items[0].y - 1,
                                      dialog.x, dialog.y) < 0,
                       "menu hover margin")) {
                war_dialog_free(&dialog);
                free(scenario);
                free(war);
                return 1;
            }
            war_dialog_free(&dialog);
            if (!check(war_font_load_resource(war, war_size) &&
                       war_font_text_width("@1S@2tart", 1) ==
                       war_font_text_width("Start", 1),
                        "font width ignores color escapes")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_font_text_width_percent("[X]1080p", 125) <= 72,
                       "resolution label fits one-quarter-scale column")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_ui_init(&ui, war, war_size), "initialize menu graphics")) {
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, 0xf5);
            if (!check(ui.palette_ready && frame && frame->w == 320 &&
                       frame->h == 130, "menu frame bitmap")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, 0xeb);
            if (!check(frame && frame->w == 152 && frame->h == 136,
                       "human game menu frame bitmap")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, 0xec);
            if (!check(frame && frame->w == 152 && frame->h == 136,
                       "orc game menu frame bitmap")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, 0xee);
            if (!check(frame && frame->w == 286 && frame->h == 48,
                       "orc quit dialog frame bitmap")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, WAR_UI_BITMAP_GAME_F1);
            if (!check(frame && frame->w == 101 && frame->h == 14,
                       "scaled long game option button")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            frame = war_ui_bitmap(&ui, WAR_UI_BITMAP_GAME_F3);
            if (!check(frame && frame->w == 49 && frame->h == 14,
                       "scaled short game option button")) {
                war_ui_free(&ui);
                free(scenario);
                free(war);
                return 1;
            }
            war_ui_free(&ui);
            if (!check(war_dialog_load(war, war_size, 0x172, &dialog) &&
                       dialog.art_count > 0 && dialog.arts[0].id == 0xeb &&
                       dialog.arts[0].w == 152 && dialog.arts[0].h == 136 &&
                       dialog.count == 6, "game menu dialog frame")) {
                war_dialog_free(&dialog);
                free(scenario);
                free(war);
                return 1;
            }
            war_dialog_free(&dialog);
        }
        {
            WarDialog game_type = {0};
            WarDialog choose_campaign = {0};
            int ok = war_dialog_load(war, war_size, 0x17c, &game_type) &&
                     game_type.count == 5 &&
                     game_type.items[0].code == 5 &&
                     game_type.items[0].hotkey == 'G' &&
                     game_type.items[1].code == 1 &&
                     game_type.items[1].hotkey == 'M' &&
                     game_type.items[2].code == 2 &&
                     game_type.items[2].hotkey == 'N' &&
                     game_type.items[3].code == 3 &&
                     game_type.items[3].hotkey == 'D' &&
                     game_type.items[4].code == 4 &&
                     game_type.items[4].hotkey == 'C' &&
                     game_type.items[0].y == 23 &&
                     game_type.items[1].y == 40 &&
                     game_type.items[2].y == 57 &&
                     game_type.items[3].y == 74 &&
                     game_type.items[4].y == 103;
            if (!check(ok, "multiplayer dialog")) {
                war_dialog_free(&game_type);
                free(scenario);
                free(war);
                return 1;
            }
            war_dialog_free(&game_type);
            ok = war_dialog_load(war, war_size, 0x17d, &choose_campaign) &&
                 choose_campaign.count == 4 &&
                 choose_campaign.items[0].code == 0 &&
                 choose_campaign.items[0].hotkey == 'O' &&
                 choose_campaign.items[1].code == 1 &&
                 choose_campaign.items[1].hotkey == 'H' &&
                 choose_campaign.items[2].code == 2 &&
                 choose_campaign.items[2].hotkey == 'U' &&
                 choose_campaign.items[3].code == 3 &&
                 choose_campaign.items[3].hotkey == 'C';
            if (!check(ok, "choose campaign dialog")) {
                war_dialog_free(&choose_campaign);
                free(scenario);
                free(war);
                return 1;
            }
            war_dialog_free(&choose_campaign);
        }
        {
            unsigned char *pcm = NULL;
            size_t pcm_size = 0;

            if (!check(war_audio_decode(war, war_size, 0x1da, &pcm, &pcm_size) &&
                       pcm_size > 0, "VOC audio decode")) {
                free(pcm);
                free(scenario);
                free(war);
                return 1;
            }
            free(pcm);
            pcm = NULL;
            if (!check(war_audio_decode(war, war_size, 0x226, &pcm, &pcm_size) &&
                       pcm_size > 0, "WAV audio decode")) {
                free(pcm);
                free(scenario);
                free(war);
                return 1;
            }
            free(pcm);
        }
        {
            WarFog fog;

            if (!check(war_fog_init(&fog, war, war_size, scenario, scenario_size),
                       "fog init")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(!war_fog_visible(&fog, 10, 10, 0),
                       "fog initially hidden")) {
                war_fog_free(&fog);
                free(scenario);
                free(war);
                return 1;
            }
            war_fog_reveal_unit(&fog, 0, 10, 10, 0);
            if (!check(war_fog_visible(&fog, 10, 10, 0) &&
                       !war_fog_visible(&fog, 40, 40, 0),
                       "fog reveal")) {
                war_fog_free(&fog);
                free(scenario);
                free(war);
                return 1;
            }
            {
                WarSim sight_sim;

                war_sim_init(&sight_sim, 1);
                sight_sim.count = 4;
                memset(&sight_sim.units[0], 0, sizeof(sight_sim.units[0]));
                sight_sim.units[0].active = 1;
                sight_sim.units[0].owner = 0;
                sight_sim.units[0].type = 0;
                sight_sim.units[0].tx = 10;
                sight_sim.units[0].ty = 10;
                memset(&sight_sim.units[1], 0, sizeof(sight_sim.units[1]));
                sight_sim.units[1].active = 1;
                sight_sim.units[1].owner = 2;
                sight_sim.units[1].type = 0;
                sight_sim.units[1].tx = 40;
                sight_sim.units[1].ty = 40;
                memset(&sight_sim.units[2], 0, sizeof(sight_sim.units[2]));
                sight_sim.units[2].active = 1;
                sight_sim.units[2].owner = 4;
                sight_sim.units[2].type = 0;
                sight_sim.units[2].tx = 50;
                sight_sim.units[2].ty = 50;
                memset(&sight_sim.units[3], 0, sizeof(sight_sim.units[3]));
                sight_sim.units[3].active = 1;
                sight_sim.units[3].owner = 1;
                sight_sim.units[3].type = 0;
                sight_sim.units[3].tx = 60;
                sight_sim.units[3].ty = 60;
                war_fog_rebuild(&fog, &sight_sim, 0, 0);
                if (!check(war_fog_in_sight(&fog, 10, 10) &&
                           !war_fog_in_sight(&fog, 40, 40) &&
                           !war_fog_in_sight(&fog, 50, 50),
                           "fog sight from friendly units only")) {
                    war_fog_free(&fog);
                    free(scenario);
                    free(war);
                    return 1;
                }
                if (!check(!war_fog_in_sight(&fog, 60, 60) &&
                           !war_fog_visible(&fog, 60, 60, 0),
                           "fog excludes owner 1 outside co-op")) {
                    war_fog_free(&fog);
                    free(scenario);
                    free(war);
                    return 1;
                }
                if (!check(war_fog_visible(&fog, 10, 10, 0) &&
                           !war_fog_visible(&fog, 40, 40, 0),
                           "fog explored from friendly units only")) {
                    war_fog_free(&fog);
                    free(scenario);
                    free(war);
                    return 1;
                }
                sight_sim.units[0].tx = 40;
                sight_sim.units[0].ty = 40;
                war_fog_rebuild(&fog, &sight_sim, 0, 0);
                if (!check(!war_fog_in_sight(&fog, 10, 10) &&
                           war_fog_in_sight(&fog, 40, 40) &&
                           war_fog_visible(&fog, 10, 10, 0),
                           "fog sight moves while explored stays")) {
                    war_fog_free(&fog);
                    free(scenario);
                    free(war);
                    return 1;
                }
                war_fog_rebuild(&fog, &sight_sim, 0, 1);
                if (!check(war_fog_in_sight(&fog, 60, 60) &&
                           war_fog_visible(&fog, 60, 60, 0),
                           "co-op vision unions owner 1")) {
                    war_fog_free(&fog);
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            war_fog_free(&fog);
        }
        {
            WarSession visible_session;
            WarGameplay visible_gameplay;

            memset(&visible_session, 0, sizeof(visible_session));
            memset(&visible_gameplay, 0, sizeof(visible_gameplay));
            visible_gameplay.session = &visible_session;
            visible_session.scroll_x = 8;
            visible_session.scroll_y = 8;
            for (int fk = 0; fk < WAR_FOG_MAP_SIZE; fk++) {
                visible_session.fog.map[fk] = 0x000au;
            }
            visible_session.fog.map[10 * WAR_MAP_SIZE + 10] = 0;
            visible_session.sim.count = 3;
            visible_session.sim.units[0].active = 1;
            visible_session.sim.units[0].owner = 4;
            visible_session.sim.units[0].type = WAR_SIM_GOLD_MINE_TYPE;
            visible_session.sim.units[0].tx = 10;
            visible_session.sim.units[0].ty = 10;
            visible_session.sim.units[1].active = 1;
            visible_session.sim.units[1].owner = 4;
            visible_session.sim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
            visible_session.sim.units[1].tx = 12;
            visible_session.sim.units[1].ty = 10;
            visible_session.sim.units[2].active = 1;
            visible_session.sim.units[2].owner = 0;
            visible_session.sim.units[2].type = 3;
            visible_session.sim.units[2].tx = 10;
            visible_session.sim.units[2].ty = 11;
            if (!check(war_gameplay_unit_visible(&visible_gameplay,
                                                 &visible_session.sim.units[0]) &&
                       !war_gameplay_unit_visible(&visible_gameplay,
                                                  &visible_session.sim.units[1]) &&
                       !war_gameplay_unit_visible(&visible_gameplay,
                                                  &visible_session.sim.units[2]),
                       "explored gold mine stays visible outside sight")) {
                free(scenario);
                free(war);
                return 1;
            }
        }
        {
            WarFog mine_fog;
            WarSim mine_sim;

            memset(&mine_fog, 0, sizeof(mine_fog));
            memset(&mine_sim, 0, sizeof(mine_sim));
            for (i = 0; i < WAR_FOG_MAP_SIZE; i++) {
                mine_fog.map[i] = 0x0a0a;
            }
            mine_sim.count = 2;
            mine_sim.units[0].active = 1;
            mine_sim.units[0].owner = 0;
            mine_sim.units[0].type = 3;
            mine_sim.units[0].tx = 10;
            mine_sim.units[0].ty = 10;
            mine_sim.units[1].active = 1;
            mine_sim.units[1].owner = 4;
            mine_sim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
            mine_sim.units[1].tx = 12;
            mine_sim.units[1].ty = 10;
            war_fog_rebuild(&mine_fog, &mine_sim, 0, 0);
            if (!check(mine_fog.map[10 * WAR_MAP_SIZE + 12] == 0x0a00u &&
                       mine_fog.map[10 * WAR_MAP_SIZE + 13] == 0x0a00u &&
                       mine_fog.map[10 * WAR_MAP_SIZE + 14] == 0x0a00u,
                       "nearby sight clears gold mine fog footprint")) {
                free(scenario);
                free(war);
                return 1;
            }
        }
        {
            WarScenarioUnits units;
            WarSim sim;
            unsigned char *orc_scenario = NULL;
            size_t orc_size = 0;
            int worker = -1;
            int mine = -1;
            int gold_before = 0;
            int gold_first = 0;

            orc_scenario = war_load_resource(war, war_size, 0x78, &orc_size);
            war_sim_init(&sim, 1);
            if (!check(orc_scenario &&
                           war_scenario_units_parse(&units, orc_scenario, orc_size, 0) &&
                           war_sim_load_units(&sim, &units) == units.count,
                       "orc scenario units load for harvest")) {
                free(orc_scenario);
                free(scenario);
                free(war);
                return 1;
            }
            for (i = 0; i < sim.count; i++) {
                const WarSimUnit *unit = &sim.units[i];

                if (unit->owner == 0 &&
                    (unit->type == 2 || unit->type == 3) && worker < 0) {
                    worker = i;
                }
                if (unit->type == WAR_SIM_GOLD_MINE_TYPE && mine < 0) {
                    mine = i;
                }
            }
            if (!check(worker >= 0 && mine >= 0,
                       "orc scenario has worker and gold mine")) {
                free(orc_scenario);
                free(scenario);
                free(war);
                return 1;
            }
            gold_before = (int)war_sim_player_gold(&sim, 0);
            sim.selected_count = 1;
            sim.selected[0] = (uint16_t)worker;
            sim.units[worker].selected = 1;
            war_sim_order(&sim, sim.units[mine].tx, sim.units[mine].ty,
                          (uint16_t)(mine + 1), WAR_ORDER_HARVEST);
            for (i = 0; i < 1600; i++) {
                war_sim_tick(&sim);
            }
            gold_first = (int)war_sim_player_gold(&sim, 0);
            if (!check(gold_first > gold_before,
                       "orc scenario worker delivers mine gold")) {
                free(orc_scenario);
                free(scenario);
                free(war);
                return 1;
            }
            for (i = 0; i < 1600; i++) {
                war_sim_tick(&sim);
            }
            if (!check((int)war_sim_player_gold(&sim, 0) > gold_first,
                       "orc scenario worker keeps harvesting automatically")) {
                free(orc_scenario);
                free(scenario);
                free(war);
                return 1;
            }
            free(orc_scenario);
        }
        {
            const WarCommandCard *combat = war_command_card(0, 0, 0, 0);
            const WarCommandCard *worker = war_command_card(2, 0, 0, 0);
            const WarCommandCard *gold_mine = war_command_card(0x32, 0, 1, 0);
            const WarCommandCard *town_hall = war_command_card(0x28, 0, 1, 0);
            const WarCommandCard *orc_hall = war_command_card(0x29, 1, 1, 1);
            const WarCommandCard *orc_combat = war_command_card(0, 0, 0, 1);
            const WarCommandCard *orc_worker = war_command_card(2, 0, 0, 1);
            SDL_Rect first = war_command_slot_rect(0);
            SDL_Rect sixth = war_command_slot_rect(5);

            if (!check(combat && combat->count == 3 &&
                       combat->buttons[0].kind == WAR_COMMAND_MOVE &&
                       combat->buttons[1].kind == WAR_COMMAND_STOP &&
                       combat->buttons[2].kind == WAR_COMMAND_ATTACK,
                        "combat command card")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(combat->buttons[0].icon == 0x21 &&
                           combat->buttons[1].icon == 0x4f &&
                           combat->buttons[2].icon == 0x3f &&
                           orc_combat->buttons[0].icon == 0x22 &&
                           orc_combat->buttons[1].icon == 0x52 &&
                           orc_combat->buttons[2].icon == 0x42,
                       "command button graphics faces")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(worker->buttons[4].icon == 0x25 &&
                           worker->buttons[5].icon == 0x26 &&
                           orc_worker->buttons[4].icon == 0x25 &&
                           orc_worker->buttons[5].icon == 0x26,
                       "build button graphics faces")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(worker && worker->count == 6 &&
                       worker->buttons[2].kind == WAR_COMMAND_REPAIR &&
                       worker->buttons[3].kind == WAR_COMMAND_HARVEST &&
                       worker->buttons[4].kind == WAR_COMMAND_BUILD &&
                       worker->buttons[4].arg == 0x35 &&
                       worker->buttons[5].kind == WAR_COMMAND_BUILD &&
                       worker->buttons[5].arg == 0x36 &&
                       orc_worker->buttons[4].arg == 0x37 &&
                       orc_worker->buttons[5].arg == 0x38,
                       "worker command card")) {
                free(scenario);
                free(war);
                return 1;
            }
            {
                const WarCommandCard *basic = war_command_card(0x35, 0, 0, 0);
                const WarCommandCard *advanced = war_command_card(0x36, 0, 0, 0);
                const WarCommandCard *carrying =
                    war_command_worker_carrying_card(0);

                if (!check(basic && basic->count == 6 &&
                           basic->buttons[0].kind == WAR_COMMAND_BUILD &&
                           basic->buttons[0].arg == 0x20 &&
                           basic->buttons[1].arg == 0x2a &&
                           basic->buttons[2].arg == 0x22 &&
                           basic->buttons[5].kind == WAR_COMMAND_CANCEL,
                           "build basic menu card")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                if (!check(advanced && advanced->count == 6 &&
                           advanced->buttons[0].arg == 0x2e &&
                           advanced->buttons[1].arg == 0x24 &&
                           advanced->buttons[2].arg == 0x2c &&
                           advanced->buttons[3].arg == 0x28 &&
                           advanced->buttons[4].arg == 0x26 &&
                           advanced->buttons[5].kind == WAR_COMMAND_CANCEL,
                           "build advanced menu card")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                if (!check(carrying && carrying->buttons[3].kind ==
                                           WAR_COMMAND_RETURN,
                           "worker carrying command card")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            if (!check(gold_mine && gold_mine->count == 0,
                       "gold mine has no commands")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(town_hall && town_hall->count == 4 &&
                           town_hall->buttons[0].kind == WAR_COMMAND_TRAIN &&
                           town_hall->buttons[0].arg == 2 &&
                           orc_hall && orc_hall->count == 4 &&
                           orc_hall->buttons[0].kind == WAR_COMMAND_TRAIN &&
                           orc_hall->buttons[0].arg == 3,
                       "town hall train types")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(first.x == 4 && first.y == 232 &&
                       first.w == 64 && first.h == 46 &&
                       sixth.x == 72 && sixth.y == 324,
                       "command slot rects")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_unit_graphics_index(0x29, 0) == 83 &&
                       war_unit_graphics_index(0x28, 0) == 81 &&
                       war_unit_graphics_index(0x29, 1) == 82,
                       "finished building graphics index")) {
                free(scenario);
                free(war);
                return 1;
            }
            {
                uint16_t side[WAR_SIDE_GRAPHICS_COUNT];

                war_build_side_graphics(side, 1, 0);
                if (!check(side[83] == 0x13e && side[82] == 0,
                           "orc town hall side graphics")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                war_build_side_graphics(side, 0, 1);
                if (!check(side[81] == 0x13d && side[80] == 0,
                           "human town hall side graphics")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            if (!check(war_command_slot_at(4, 232) == 0 &&
                       war_command_slot_at(72, 232) == 1 &&
                       war_command_slot_at(4, 278) == 2 &&
                       war_command_slot_at(73, 325) == 5 &&
                       war_command_slot_at(0, 0) == -1,
                       "command slot hit test")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_command_hotkey_slot(combat, 'S') == 1 &&
                       war_command_hotkey_slot(combat, 'm') == 0 &&
                       war_command_hotkey_slot(combat, 'H') == -1,
                       "command hotkeys")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(strcmp(war_command_label_text(WAR_COMMAND_MOVE),
                              "@1m@2ove") == 0 &&
                       strcmp(war_command_label_text(WAR_COMMAND_ATTACK),
                              "@1a@2ttack") == 0 &&
                       strcmp(war_command_label_text(WAR_COMMAND_BUILD),
                              "@1b@2uild") == 0,
                       "command label text")) {
                free(scenario);
                free(war);
                return 1;
            }
        }
        {
            const WarControlRules *rules = war_controls_classic_rules();
            WarGameplay gameplay;
            WarControls controls;
            WarSession scroll_session;
            WarSession select_session;
            WarGameplay select_gameplay;
            SDL_Rect drag_rect;

            if (!check(rules->max_selection == 4 &&
                       rules->allow_worker_multiselection == 1 &&
                       rules->right_click_orders == 0 &&
                       rules->require_road_adjacency_for_buildings == 1 &&
                       rules->allow_control_groups == 0,
                        "classic control rules")) {
                free(scenario);
                free(war);
                return 1;
            }
            {
                const WarControlRules *new_rules = war_controls_new_rules();

                if (!check(new_rules->right_click_orders == 1 &&
                           new_rules->allow_control_groups == 1 &&
                           new_rules->drag_box_without_modifier == 1 &&
                           new_rules->additive_modifier ==
                               WAR_CONTROL_ADD_SHIFT,
                           "new control rules")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            if (!check(war_controls_target_command(WAR_COMMAND_MOVE) &&

                       war_controls_target_command(WAR_COMMAND_ATTACK) &&
                       war_controls_target_command(WAR_COMMAND_HARVEST) &&
                       war_controls_target_command(WAR_COMMAND_RETURN) &&
                       war_controls_target_command(WAR_COMMAND_REPAIR) &&
                       war_controls_target_command(WAR_COMMAND_BUILD) &&
                       !war_controls_target_command(WAR_COMMAND_STOP) &&
                       !war_controls_target_command(WAR_COMMAND_TRAIN),
                       "target command classification")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_init(&gameplay, NULL);
            war_controls_init(&controls, rules);
            war_controls_begin(&controls, &gameplay, WAR_COMMAND_ATTACK, 0);
            if (!check(war_controls_target_active(&controls) &&
                       controls.cursor_shape == WAR_CONTROL_CURSOR_TARGET &&
                       gameplay.pending_order == WAR_COMMAND_ATTACK,
                       "target mode enter")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_controls_cancel(&controls, &gameplay);
            if (!check(!war_controls_target_active(&controls) &&
                       controls.cursor_shape == WAR_CONTROL_CURSOR_NORMAL &&
                       gameplay.pending_order == 0,
                       "target mode cancel")) {
                free(scenario);
                free(war);
                return 1;
            }
            memset(&scroll_session, 0, sizeof(scroll_session));
            war_session_center_on_tile(&scroll_session, 40, 30);
            if (!check(scroll_session.scroll_x == 33 &&
                       scroll_session.scroll_y == 25,
                       "minimap camera centering")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_gameplay_hud_group_slot_at(10, 170) == 0 &&
                       war_gameplay_hud_group_slot_at(80, 170) == 1 &&
                       war_gameplay_hud_group_slot_at(10, 214) == 2 &&
                       war_gameplay_hud_group_slot_at(80, 214) == 3 &&
                       war_gameplay_hud_group_slot_at(0, 0) == -1,
                       "group portrait hit test")) {
                free(scenario);
                free(war);
                return 1;
            }
            memset(&select_session, 0, sizeof(select_session));
            war_sim_init(&select_session.sim, 1);
            select_session.sim.count = 3;
            for (int i = 0; i < 3; i++) {
                select_session.sim.units[i].active = 1;
                select_session.sim.units[i].owner = 0;
                select_session.sim.units[i].type = 4;
            }
            war_gameplay_init(&select_gameplay, &select_session);
            war_gameplay_set_gameplay_mode(&select_gameplay, 0);
            war_gameplay_selection_add_unit(&select_gameplay, 1);
            war_gameplay_selection_add_unit(&select_gameplay, 2);
            if (!check(select_session.sim.selected_count == 2 &&
                       select_session.sim.selected[0] == 1 &&
                       select_session.sim.selected[1] == 2,
                       "ctrl multi-select add")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_selection_add_unit(&select_gameplay, 1);
            if (!check(select_session.sim.selected_count == 1 &&
                       select_session.sim.selected[0] == 2,
                       "ctrl multi-select toggle")) {
                free(scenario);
                free(war);
                return 1;
            }
            select_session.sim.units[2].type = 2;
            select_gameplay.command_menu = 0x35;
            if (!check(war_gameplay_active_card(&select_gameplay) ==
                           war_command_card(0x35, 0, 0, 0),
                       "active build menu card")) {
                free(scenario);
                free(war);
                return 1;
            }
            select_gameplay.command_menu = 0;
            if (!check(war_gameplay_active_card(&select_gameplay) ==
                           war_command_card(2, 0, 0, 0),
                       "active worker card")) {
                free(scenario);
                free(war);
                return 1;
            }
            select_session.sim.units[2].carry = 100;
            if (!check(war_gameplay_active_card(&select_gameplay) ==
                           war_command_worker_carrying_card(0),
                       "active carrying card while worker carries gold")) {
                free(scenario);
                free(war);
                return 1;
            }
            select_session.sim.units[2].carry = 0;
            select_session.sim.count = 4;
            select_session.sim.units[3].active = 1;
            select_session.sim.units[3].owner = 0;
            select_session.sim.units[3].type = WAR_SIM_TOWN_HALL_TYPE;
            select_session.sim.units[3].gold = 1000;
            select_session.sim.lumber[0] = 500;
            select_gameplay.command_menu = 0x35;
            if (!check(war_controls_handle_key(&select_gameplay.controls,
                                               &select_gameplay, 'F', 0) &&
                       war_controls_target_active(&select_gameplay.controls) &&
                       select_gameplay.controls.target_kind ==
                           WAR_COMMAND_BUILD &&
                       select_gameplay.controls.target_arg == 0x20 &&
                       select_gameplay.command_menu == 0,
                       "build menu hotkey uses active card")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_controls_cancel(&select_gameplay.controls, &select_gameplay);
            war_gameplay_selection_begin_ex(&select_gameplay, 200, 100, 1);
            if (!check(select_gameplay.drag.active &&
                       select_gameplay.drag.additive &&
                       select_gameplay.drag.visible &&
                       !select_gameplay.drag.dragged &&
                       war_gameplay_drag_box_rect(&select_gameplay,
                                                  &drag_rect) &&
                       drag_rect.x == 196 && drag_rect.y == 96 &&
                       drag_rect.w == 8 && drag_rect.h == 8,
                       "ctrl drag box starts visible box at cursor")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_selection_move(&select_gameplay, 260, 160);
            if (!check(select_gameplay.drag.dragged &&
                       select_gameplay.drag.x == 260 &&
                       select_gameplay.drag.y == 160 &&
                       war_gameplay_drag_box_rect(&select_gameplay,
                                                  &drag_rect) &&
                       drag_rect.x == 200 && drag_rect.y == 100 &&
                       drag_rect.w == 60 && drag_rect.h == 60,
                       "ctrl drag box tracks mouse")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_selection_finish(&select_gameplay);
            if (!check(!select_gameplay.drag.active &&
                       !select_gameplay.drag.visible &&
                       !select_gameplay.drag.additive,
                       "ctrl drag box finishes")) {
                free(scenario);
                free(war);
                return 1;
            }
            select_session.sim.count = 6;
            select_session.sim.selected_count = 0;
            for (int i = 0; i < 6; i++) {
                WarSimUnit *unit = &select_session.sim.units[i];

                memset(unit, 0, sizeof(*unit));
                unit->active = 1;
                unit->owner = 0;
                unit->type = i == 5 ? 0x20 : 4;
                unit->tx = (int16_t)(i + 1);
                unit->ty = 1;
                unit->px = (int16_t)((i + 1) * 32);
                unit->py = 32;
                select_session.fog.visible[unit->ty * 64 + unit->tx] = 1;
            }
            select_gameplay.drag.active = 1;
            select_gameplay.drag.dragged = 1;
            select_gameplay.drag.visible = 1;
            select_gameplay.drag.additive = 1;
            select_gameplay.drag.box_enabled = 1;
            select_gameplay.drag.press_unit = -1;
            select_gameplay.drag.start_x = WAR_GAMEPLAY_VIEW_X;
            select_gameplay.drag.start_y = WAR_GAMEPLAY_VIEW_Y;
            select_gameplay.drag.x =
                WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W;
            select_gameplay.drag.y =
                WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H;
            war_gameplay_selection_finish(&select_gameplay);
            if (!check(select_session.sim.selected_count == 4 &&
                       select_session.sim.selected[0] == 0 &&
                       select_session.sim.selected[1] == 1 &&
                       select_session.sim.selected[2] == 2 &&
                       select_session.sim.selected[3] == 3,
                        "ctrl drag box selects four units without buildings")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_selection_begin_ex(&select_gameplay, WAR_GAMEPLAY_VIEW_X,
                                            WAR_GAMEPLAY_VIEW_Y, 0);
            war_gameplay_selection_move(&select_gameplay,
                                        WAR_GAMEPLAY_VIEW_X + 100,
                                        WAR_GAMEPLAY_VIEW_Y + 100);
            {
                SDL_Rect hidden_rect;

                if (!check(select_gameplay.drag.dragged &&
                           !select_gameplay.drag.visible &&
                           !war_gameplay_drag_box_rect(&select_gameplay,
                                                       &hidden_rect),
                           "plain left drag keeps box hidden")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            war_gameplay_selection_finish(&select_gameplay);
            if (!check(select_session.sim.selected_count == 0,
                       "plain left drag does not box-select")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_set_controls(&select_gameplay, 1);
            war_gameplay_selection_begin_ex(&select_gameplay,
                                            WAR_GAMEPLAY_VIEW_X,
                                            WAR_GAMEPLAY_VIEW_Y, 0);
            if (!check(select_gameplay.drag.box_enabled &&
                       select_gameplay.drag.visible &&
                       !select_gameplay.drag.additive,
                       "new controls plain drag shows box")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_selection_move(&select_gameplay,
                                        WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W,
                                        WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H);
            war_gameplay_selection_finish(&select_gameplay);
            if (!check(select_session.sim.selected_count == 4,
                       "new controls plain drag box-selects")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_set_gameplay_mode(&select_gameplay, 1);
            if (!check(war_controls_handle_key(&select_gameplay.controls,
                                               &select_gameplay, '1', 1) &&
                       select_gameplay.controls.group_counts[0] == 4,
                       "new controls ctrl number assigns group")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_sim_select(&select_session.sim, NULL, 0);
            if (!check(war_controls_handle_key(&select_gameplay.controls,
                                               &select_gameplay, '1', 0) &&
                       select_session.sim.selected_count == 4,
                       "new controls number recalls group")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_gameplay_set_gameplay_mode(&select_gameplay, 0);
            war_gameplay_set_controls(&select_gameplay, 0);
            war_controls_handle_click(&select_gameplay.controls,
                                      &select_gameplay, WAR_GAMEPLAY_VIEW_X,
                                      WAR_GAMEPLAY_VIEW_Y, 0, 0, 0);
            war_gameplay_selection_move(&select_gameplay,
                                        WAR_GAMEPLAY_VIEW_X + 100,
                                        WAR_GAMEPLAY_VIEW_Y + 100);
            {
                SDL_Rect hidden_rect;

                if (!check(!select_gameplay.drag.visible &&
                               !select_gameplay.drag.box_enabled &&
                               !war_gameplay_drag_box_rect(&select_gameplay,
                                                           &hidden_rect),
                           "switching back to classic disables plain drag box")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            war_gameplay_selection_finish(&select_gameplay);
            war_controls_handle_click(&select_gameplay.controls,
                                      &select_gameplay, WAR_GAMEPLAY_VIEW_X,
                                      WAR_GAMEPLAY_VIEW_Y, 1, 1, 0);
            if (!check(!select_gameplay.drag.active &&
                           !select_gameplay.drag.visible,
                       "classic mode right click never starts drag box")) {
                free(scenario);
                free(war);
                return 1;
            }
            war_controls_handle_click(&select_gameplay.controls,
                                      &select_gameplay, WAR_GAMEPLAY_VIEW_X,
                                      WAR_GAMEPLAY_VIEW_Y, 0, 1, 0);
            {
                SDL_Rect visible_rect;

                if (!check(select_gameplay.drag.visible &&
                               select_gameplay.drag.box_enabled &&
                               war_gameplay_drag_box_rect(&select_gameplay,
                                                          &visible_rect),
                           "classic mode ctrl left click starts selection box")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
            {
                uint8_t box_r = 0;
                uint8_t box_g = 0;
                uint8_t box_b = 0;
                WarInput cursor_input;

                war_gameplay_drag_box_color(&box_r, &box_g, &box_b);
                if (!check(box_r == WAR_GAMEPLAY_SELECT_R &&
                               box_g == WAR_GAMEPLAY_SELECT_G &&
                               box_b == WAR_GAMEPLAY_SELECT_B,
                           "drag box matches unit selection green")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                memset(&cursor_input, 0, sizeof(cursor_input));
                war_controls_update(&select_gameplay.controls, &select_gameplay,
                                    &cursor_input, WAR_GAMEPLAY_VIEW_X + 20,
                                    WAR_GAMEPLAY_VIEW_Y + 20);
                if (!check(war_controls_cursor_shape(&select_gameplay.controls) ==
                               WAR_CONTROL_CURSOR_DRAG,
                           "active drag box shows selection cursor")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                war_gameplay_selection_finish(&select_gameplay);
                cursor_input.ctrl_held = 1;
                war_controls_update(&select_gameplay.controls, &select_gameplay,
                                    &cursor_input, WAR_GAMEPLAY_VIEW_X + 20,
                                    WAR_GAMEPLAY_VIEW_Y + 20);
                if (!check(war_controls_cursor_shape(&select_gameplay.controls) ==
                               WAR_CONTROL_CURSOR_DRAG,
                           "classic ctrl hover over viewport shows selection cursor")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                cursor_input.ctrl_held = 0;
                select_gameplay.mouse_edge_x = 1;
                select_gameplay.mouse_edge_y = 0;
                war_controls_update(&select_gameplay.controls, &select_gameplay,
                                    &cursor_input, 638, 100);
                if (!check(war_controls_cursor_shape(&select_gameplay.controls) ==
                               10,
                           "map edge hover selects scroll arrow cursor")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
                select_gameplay.mouse_edge_x = 0;
            }
            {
                uint16_t building_only[1] = {5};


                war_sim_select(&select_session.sim, building_only, 1);
                select_gameplay.drag.active = 1;
                select_gameplay.drag.dragged = 1;
                select_gameplay.drag.visible = 1;
                select_gameplay.drag.additive = 1;
                select_gameplay.drag.box_enabled = 1;
                select_gameplay.drag.press_unit = -1;
                select_gameplay.drag.start_x = WAR_GAMEPLAY_VIEW_X;
                select_gameplay.drag.start_y = WAR_GAMEPLAY_VIEW_Y;
                select_gameplay.drag.x =
                    WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W;
                select_gameplay.drag.y =
                    WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H;
                war_gameplay_selection_finish(&select_gameplay);
                if (!check(select_session.sim.selected_count == 4 &&
                           select_session.sim.selected[0] == 0 &&
                           select_session.sim.selected[3] == 3,
                           "ctrl drag box merge drops buildings")) {
                    free(scenario);
                    free(war);
                    return 1;
                }
            }
        }
        {
            WarSim sim;
            int i;

            war_sim_init(&sim, 1);
            sim.count = 1;
            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 0x28;
            sim.units[0].px = 160;
            sim.units[0].py = 160;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[0].gold = WAR_SIM_TRAIN_GOLD_COST;
            war_sim_order(&sim, 2, 0, 0, WAR_ORDER_TRAIN);
            if (!check(sim.units[0].train_queued &&
                           sim.units[0].train_type == 2 &&
                           sim.units[0].train_ticks == WAR_TRAIN_WORKER_TICKS &&
                           sim.units[0].gold == 0,
                       "town hall queues worker and pays gold")) {
                return 1;
            }
            for (i = 0; i < WAR_TRAIN_WORKER_TICKS * 4; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.count == 2 && sim.units[1].active &&
                           sim.units[1].type == 2 && sim.units[1].owner == 0 &&
                           !sim.units[0].train_queued,
                       "town hall completes worker")) {
                return 1;
            }
        }
        {
            WarSim sim;

            war_sim_init(&sim, 1);
            sim.count = 1;
            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 0x28;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[0].gold = WAR_SIM_TRAIN_GOLD_COST - 1;
            war_sim_order(&sim, 2, 0, 0, WAR_ORDER_TRAIN);
            if (!check(!sim.units[0].train_queued &&
                           sim.units[0].gold == WAR_SIM_TRAIN_GOLD_COST - 1,
                       "town hall refuses train without gold")) {
                return 1;
            }
        }
        {
            WarSim sim;

            war_sim_init(&sim, 1);
            sim.count = 2;
            sim.selected_count = 1;
            sim.selected[0] = 1;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 0x28;
            sim.units[0].px = 160;
            sim.units[0].py = 160;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].gold = war_sim_gold_cost(0x20);
            sim.lumber[0] = war_sim_lumber_cost(0x20);
            sim.units[1].active = 1;
            sim.units[1].owner = 0;
            sim.units[1].type = 2;
            sim.units[1].px = 240;
            sim.units[1].py = 160;
            sim.units[1].tx = 15;
            sim.units[1].ty = 10;
            sim.units[1].hp = 500;
            sim.units[1].selected = 1;
            war_sim_order(&sim, 20, 10,
                          (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x20),
                          WAR_ORDER_BUILD);
            if (!check(sim.count == 3 && sim.units[2].active &&
                           sim.units[2].type == 0x20 &&
                           sim.units[2].tx == 20 && sim.units[2].ty == 10 &&
                           sim.units[2].under_construction &&
                           sim.units[2].hp == 1 &&
                           sim.units[0].gold == 0 && sim.lumber[0] == 0 &&
                           sim.units[1].order == WAR_ORDER_REPAIR &&
                           sim.units[1].target_ref == 3,
                       "worker starts farm construction and pays gold and lumber")) {
                return 1;
            }
            {
                int tick;

                for (tick = 0; tick < 800 && sim.units[2].under_construction;
                     tick++) {
                    war_sim_tick(&sim);
                }
                if (!check(!sim.units[2].under_construction &&
                               sim.units[2].hp == war_sim_unit_max_hp(0x20) &&
                               war_sim_player_food(&sim, 0) == 5 &&
                               sim.units[1].order == WAR_ORDER_IDLE,
                           "worker constructs farm to full hp and food")) {
                    return 1;
                }
            }
            sim.units[0].gold = 50;
            sim.lumber[0] = war_sim_lumber_cost(0x22);
            war_sim_order(&sim, 24, 10,
                          (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x22),
                          WAR_ORDER_BUILD);
            if (!check(sim.count == 3 && sim.units[0].gold == 50,
                       "worker refuses build without gold")) {
                return 1;
            }
            sim.units[0].gold = 500;
            sim.lumber[0] = war_sim_lumber_cost(0x22) - 1;
            war_sim_order(&sim, 24, 10,
                          (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x22),
                          WAR_ORDER_BUILD);
            if (!check(sim.count == 3 &&
                           sim.lumber[0] == war_sim_lumber_cost(0x22) - 1,
                       "worker refuses build without lumber")) {
                return 1;
            }
        }
        {
            WarSim sim;
            int i;

            war_sim_init(&sim, 1);
            sim.count = 3;
            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 2;
            sim.units[0].px = 160;
            sim.units[0].py = 160;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[1].active = 1;
            sim.units[1].owner = 0;
            sim.units[1].type = 0x28;
            sim.units[1].px = 288;
            sim.units[1].py = 160;
            sim.units[1].tx = 18;
            sim.units[1].ty = 10;
            sim.units[1].hp = 500;
            sim.units[2].active = 1;
            sim.units[2].owner = 4;
            sim.units[2].type = 0x32;
            sim.units[2].px = 224;
            sim.units[2].py = 160;
            sim.units[2].tx = 14;
            sim.units[2].ty = 10;
            sim.units[2].gold = 250;
            war_sim_order(&sim, 14, 10, 0, WAR_ORDER_HARVEST);
            if (!check(sim.units[0].order == WAR_ORDER_HARVEST &&
                           sim.units[0].work_ticks == WAR_SIM_HARVEST_TICKS,
                       "worker starts harvest")) {
                return 1;
            }
            for (i = 0; i < 1600 && sim.units[0].carry == 0; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.units[0].carry == WAR_SIM_GOLD_LOAD &&
                           sim.units[2].gold == 250 - WAR_SIM_GOLD_LOAD &&
                           sim.units[0].order == WAR_ORDER_RETURN,
                       "worker carries gold back")) {
                return 1;
            }
            for (i = 0; i < 1600 && sim.units[0].carry != 0; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.units[0].carry == 0 &&
                           sim.units[1].gold == WAR_SIM_GOLD_LOAD &&
                           sim.units[0].order == WAR_ORDER_HARVEST &&
                           sim.units[0].target_ref == 3,
                        "worker deposits gold and resumes harvest")) {
                return 1;
            }
        }
        {
            WarSim sim;
            int i;

            war_sim_init(&sim, 1);
            sim.count = 3;
            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = WAR_SIM_WORKER_TYPE_ALT;
            sim.units[0].px = 160;
            sim.units[0].py = 160;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[1].active = 1;
            sim.units[1].owner = 0;
            sim.units[1].type = WAR_SIM_TOWN_HALL_TYPE;
            sim.units[1].px = 128;
            sim.units[1].py = 160;
            sim.units[1].tx = 8;
            sim.units[1].ty = 10;
            sim.units[1].hp = 500;
            sim.units[2].active = 1;
            sim.units[2].owner = 4;
            sim.units[2].type = WAR_SIM_GOLD_MINE_TYPE;
            sim.units[2].px = 192;
            sim.units[2].py = 160;
            sim.units[2].tx = 12;
            sim.units[2].ty = 10;
            sim.units[2].gold = 250;
            war_sim_order(&sim, 12, 10, 0, WAR_ORDER_HARVEST);
            if (!check(sim.units[0].order == WAR_ORDER_HARVEST,
                       "alt worker starts harvest")) {
                return 1;
            }
            for (i = 0; i < 400 && sim.units[0].carry == 0; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.units[0].carry == WAR_SIM_GOLD_LOAD &&
                           sim.units[2].gold == 250 - WAR_SIM_GOLD_LOAD,
                       "alt worker carries gold back")) {
                return 1;
            }
        }
        {
            WarSim sim;

            war_sim_init(&sim, 1);
            sim.count = 2;
            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = WAR_SIM_WORKER_TYPE_ALT;
            sim.units[0].px = 192;
            sim.units[0].py = 160;
            sim.units[0].tx = 12;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[1].active = 1;
            sim.units[1].owner = 4;
            sim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
            sim.units[1].px = 208;
            sim.units[1].py = 160;
            sim.units[1].tx = 13;
            sim.units[1].ty = 10;
            sim.units[1].hp = 0;
            sim.units[1].gold = 250;
            war_sim_order(&sim, 13, 10, 2, WAR_ORDER_ATTACK);
            if (!check(sim.units[0].order == WAR_ORDER_IDLE &&
                           sim.units[1].active,
                       "gold mine ignores attack order")) {
                return 1;
            }
            sim.units[0].order = WAR_ORDER_ATTACK;
            sim.units[0].target_ref = 2;
            war_sim_tick(&sim);
            if (!check(sim.units[1].active &&
                           sim.units[0].order == WAR_ORDER_IDLE &&
                           sim.units[0].target_ref == 0,
                       "gold mine survives attack tick")) {
                return 1;
            }
        }
        {
            WarSim sim;
            int i;

            war_sim_init(&sim, 1);
            sim.count = 2;

            sim.selected_count = 1;
            sim.selected[0] = 0;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 0x28;
            sim.units[0].px = 160;
            sim.units[0].py = 160;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 500;
            sim.units[0].selected = 1;
            sim.units[1].active = 1;
            sim.units[1].owner = 4;
            sim.units[1].type = 0x32;
            sim.units[1].px = 224;
            sim.units[1].py = 160;
            sim.units[1].tx = 14;
            sim.units[1].ty = 10;
            sim.units[1].gold = 250;
            war_sim_order(&sim, 14, 10, 0, WAR_ORDER_HARVEST);
            for (i = 0; i < 20; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.units[0].order == WAR_ORDER_IDLE &&
                           sim.units[0].carry == 0 && sim.units[1].gold == 250,
                       "building ignores harvest")) {
                return 1;
            }
        }
        {
            WarSession session;
            uint32_t expected;

            memset(&session, 0, sizeof(session));
            if (!check(war_session_init(&session, war, war_size, 0x77, 0, 0),
                       "hud gold session init")) {
                free(scenario);
                free(war);
                return 1;
            }
            session.sim.units[0].active = 1;
            session.sim.units[0].owner = (uint8_t)session.fog_owner;
            session.sim.units[0].type = 0x28;
            session.sim.units[0].gold = 1234;
            session.sim.lumber[session.fog_owner] = 777;
            expected = war_sim_player_gold(&session.sim,
                                           (uint8_t)session.fog_owner);
            war_session_frame(&session);
            if (!check(session.hud.gold == (int)expected &&
                           session.hud.lumber == 777,
                       "hud mirrors sim gold and lumber")) {
                war_session_shutdown(&session);
                free(scenario);
                free(war);
                return 1;
            }
            war_session_shutdown(&session);
        }
        {
            WarHud hud;
            int tile_x = -1;
            int tile_y = -1;

            if (!check(war_hud_init(&hud, war, war_size, scenario, scenario_size),
                       "hud init")) {
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(hud.minimap_panel.w == 72 && hud.minimap_panel.h == 72 &&
                           hud.score_panel.w == 72 && hud.score_panel.h == 72 &&
                           strstr(hud.objectives_text, "6 farms") != NULL,
                       "hud minimap, score panel, and mission objectives text")) {
                war_hud_free(&hud);
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(hud.info_normal.w == 65 && hud.info_normal.h == 12 &&
                           hud.info_pressed.w == 65 &&
                           hud.info_pressed.h == 12,
                       "status info line art")) {
                war_hud_free(&hud);
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(hud.cost_lumber_icon.w == 9 &&
                           hud.cost_lumber_icon.h == 9 &&
                           hud.cost_gold_icon.w == 13 &&
                           hud.cost_gold_icon.h == 6,
                       "hud cost icons")) {
                war_hud_free(&hud);
                free(scenario);
                free(war);
                return 1;
            }
            if (!check(war_hud_minimap_tile(6, 12, &tile_x, &tile_y) &&
                       tile_x == 0 && tile_y == 0,
                       "minimap tile mapping")) {
                war_hud_free(&hud);
                free(scenario);
                free(war);
                return 1;
            }
            war_hud_free(&hud);
        }
        free(scenario);
        if (!check(war_font_load_resource(war, war_size), "font load")) {
            free(war);
            return 1;
        }
        if (!check(war_font_glyph_count() == 224, "font glyph count")) {
            free(war);
            return 1;
        }
        if (!check(war_font_score_glyph_count() > 0 &&
                       WAR_HUD_LUMBER_TEXT_X +
                               war_font_score_text_width("lumber:   500 ", 1) <=
                           WAR_HUD_LUMBER_ICON_X &&
                       WAR_HUD_GOLD_TEXT_X +
                               war_font_score_text_width("gold:   500 ", 1) <=
                           WAR_HUD_GOLD_ICON_X &&
                       WAR_HUD_LUMBER_TEXT_X +
                               war_font_score_text_width("lumber:999999 ", 1) <
                           WAR_HUD_GOLD_TEXT_X,
                   "score font resource counters fit beside icons")) {
            free(war);
            return 1;
        }
        if (!check(war_font_text_width("menu (F10)", 1) +
                           war_font_text_width("@1a@2dvanced", 1) + 8 <=
                       64 * 2,
                    "hover label width fits outside menu button")) {

            free(war);
            return 1;
        }
        if (!check(WAR_HUD_STATUS_TEXT_X +
                           war_font_score_text_width("build @1b@2lacksmith",
                                                     1) <=
                       WAR_HUD_COST_LUMBER_ICON_X,
                   "status bar help text fits before cost icons")) {
            free(war);
            return 1;
        }
        {
            WarCursor cursor;

            if (!check(war_cursor_load(&cursor, war, war_size, 0x109),
                       "cursor load")) {
                free(war);
                return 1;
            }
            if (!check(cursor.hot_x == 0 && cursor.hot_y == 0 &&
                       cursor.w == 7 && cursor.h == 11,
                       "cursor header")) {
            war_cursor_free(&cursor);
            for (int cid = 0; cid < WAR_CONTROL_CURSOR_COUNT; cid++) {
                WarCursor c;

                if (!check(war_cursor_load(&c, war, war_size,
                                           0x109u + (unsigned int)cid),
                           "cursor set load")) {
                    free(war);
                    return 1;
                }
                if (cid == 2 && !check(c.hot_x == 7 && c.hot_y == 5 &&
                                           c.w == 15 && c.h == 11,
                                       "target cursor 0x10b header")) {
                    war_cursor_free(&c);
                    free(war);
                    return 1;
                }
                if (cid == 6 && !check(c.hot_x == 4 && c.hot_y == 4 &&
                                           c.w == 9 && c.h == 9,
                                       "selection cursor 0x10f header")) {
                    war_cursor_free(&c);
                    free(war);
                    return 1;
                }
                war_cursor_free(&c);
            }
                free(war);
                return 1;
            }
            war_cursor_free(&cursor);
        }
        {
            char save_path[1024];
            WarSession source;
            WarSession loaded;
            WarSession corrupted;
            uint16_t idle_sync = 4321;

            snprintf(save_path, sizeof(save_path),
                     "%s\\..\\..\\saves\\core-test.sav", argv[1]);
            memset(&source, 0, sizeof(source));
            memset(&loaded, 0, sizeof(loaded));
            memset(&corrupted, 0, sizeof(corrupted));
            if (!check(war_session_init(&source, war, war_size, 0x77, 0, 0),
                       "save session init")) {
                free(war);
                return 1;
            }
            if (!check(source.command_icons.frame_count > 0x5c &&
                           source.button_normal.data && source.button_pressed.data,
                       "command icon resources")) {
                war_session_shutdown(&source);
                free(war);
                return 1;
            }
            source.tick = 123;
            source.sim.rng_state = 0xabcdef12u;
            source.sim.tick = 456;
            source.sim.units[0].px = 123;
            source.sim.units[0].py = 321;
            source.sim.units[0].hp = 777;
            source.sim.units[0].order = WAR_ORDER_MOVE;
            source.sim.selected[0] = 0;
            source.sim.selected_count = 1;
            source.sim.units[0].selected = 1;
            source.sim.units[0].gold = 12345;
            source.sim.units[0].carry = 55;
            source.sim.units[0].work_ticks = 3;
            source.sim.units[0].harvest_flags = WAR_HARVEST_LUMBER;
            source.sim.units[0].carry_kind = WAR_HARVEST_LUMBER;
            source.sim.units[0].harvest_x = 18;
            source.sim.units[0].harvest_y = 22;
            source.sim.units[0].under_construction = 1;
            source.sim.units[0].research_queued = 1;
            source.sim.units[0].research_row = 9;
            source.sim.units[0].research_ticks = 42;
            source.sim.upgrades[0][1] = 2;
            source.sim.lumber[0] = 650;
            source.sim.dead_men[0] = 3;
            source.sim.dead_men[1] = 7;
            source.sim.dead_buildings[2] = 2;
            source.sim.harvested_gold[0] = 1500;
            source.sim.harvested_lumber[1] = 900;
            source.mission.gold = 999;
            source.mission.result = WAR_MISSION_VICTORY;
            source.scroll_x = 5;
            source.scroll_y = 7;
            source.hud.gold = 800;
            source.hud.lumber = 600;
            source.score.player[0] = 1234;
            source.score.player[1] = 456;
            source.score.pool = 1700;
            source.score.page = 2;
            war_packet_enqueue_idle(&source.packets, idle_sync);
            if (!check(war_save_write(&source, save_path), "save write")) {
                war_session_shutdown(&source);
                free(war);
                return 1;
            }
            if (!check(war_save_load(&loaded, war, war_size, save_path),
                       "save load")) {
                war_session_shutdown(&source);
                free(war);
                return 1;
            }
            if (!check(loaded.id == 0x77 && loaded.tick == 123 &&
                       loaded.sim.rng_state == 0xabcdef12u &&
                       loaded.sim.tick == 456, "save header state") ||
                !check(loaded.sim.units[0].px == 123 &&
                       loaded.sim.units[0].py == 321 &&
                        loaded.sim.units[0].hp == 777 &&
                        loaded.sim.units[0].order == WAR_ORDER_MOVE &&
                        loaded.sim.units[0].selected == 1 &&
                        loaded.sim.units[0].gold == 12345 &&
                        loaded.sim.units[0].carry == 55 &&
                        loaded.sim.units[0].work_ticks == 3 &&
                        loaded.sim.units[0].harvest_flags == WAR_HARVEST_LUMBER &&
                        loaded.sim.units[0].carry_kind == WAR_HARVEST_LUMBER &&
                        loaded.sim.units[0].harvest_x == 18 &&
                        loaded.sim.units[0].harvest_y == 22 &&
                        loaded.sim.units[0].under_construction == 1 &&
                        loaded.sim.units[0].research_queued == 1 &&
                        loaded.sim.units[0].research_row == 9 &&
                        loaded.sim.units[0].research_ticks == 42 &&
                        loaded.sim.upgrades[0][1] == 2 &&
                        loaded.sim.lumber[0] == 650 &&
                        loaded.sim.dead_men[0] == 3 &&
                        loaded.sim.dead_men[1] == 7 &&
                        loaded.sim.dead_buildings[2] == 2 &&
                        loaded.sim.harvested_gold[0] == 1500 &&
                        loaded.sim.harvested_lumber[1] == 900,
                       "save unit state") ||

                !check(loaded.sim.selected_count == 1 &&
                       loaded.sim.selected[0] == 0, "save selection") ||
                !check(loaded.mission.gold == 999 &&
                       loaded.mission.result == WAR_MISSION_VICTORY,
                       "save mission state") ||
                !check(loaded.scroll_x == 5 && loaded.scroll_y == 7 &&
                       loaded.hud.gold == 800 && loaded.hud.lumber == 600,
                       "save view and hud state") ||
                !check(loaded.score.player[0] == 1234 &&
                       loaded.score.player[1] == 456 &&
                       loaded.score.pool == 1700 && loaded.score.page == 2,
                       "save score state") ||
                 !check(loaded.packets.count == 1 &&
                        loaded.packets.sync_id == idle_sync, "save packet state")) {
                war_session_shutdown(&source);
                war_session_shutdown(&loaded);
                free(war);
                return 1;
            }
            {
                char v3_path[1024];
                unsigned char *data;
                uint32_t units;
                uint32_t checksum32;
                size_t payload;
                size_t extension;
                size_t v3_size;
                size_t n;
                FILE *fp;
                WarSession v3_loaded;

                snprintf(v3_path, sizeof(v3_path),
                         "%s\\..\\..\\saves\\core-test-v3.sav", argv[1]);
                fp = fopen(save_path, "rb");
                if (!check(fp != NULL, "v3 fixture open")) {
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                if (fseek(fp, 0, SEEK_END) != 0) {
                    fclose(fp);
                    check(0, "v3 fixture seek end");
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                n = (size_t)ftell(fp);
                rewind(fp);
                data = (unsigned char *)malloc(n);
                if (!check(data != NULL && fread(data, 1, n, fp) == n,
                           "v3 fixture read")) {
                    fclose(fp);
                    free(data);
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                fclose(fp);
                payload = (size_t)(data[24] | (data[25] << 8) |
                                   ((uint32_t)data[26] << 16) |
                                   ((uint32_t)data[27] << 24));
                units = (uint32_t)(data[64 + 24] | (data[64 + 25] << 8) |
                                   ((uint32_t)data[64 + 26] << 16) |
                                   ((uint32_t)data[64 + 27] << 24));
                extension = 4 + (size_t)units * 8 + 24 + (size_t)units * 5 +
                            54 + (size_t)units * 5 + 8 + (size_t)units * 9 +
                            64 + 12 + 4 + (size_t)WAR_MAP_TILES * 6 + 26;
                if (!check(payload > extension, "v3 fixture size")) {
                    free(data);
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                v3_size = 64 + payload - extension;
                data[8] = 3;
                data[9] = 0;
                data[10] = 0;
                data[11] = 0;
                payload -= extension;
                for (n = 0; n < 4; n++) {
                    data[24 + n] = (unsigned char)((payload >> (8 * n)) & 0xffu);
                    data[28 + n] = 0;
                }
                fp = fopen(v3_path, "wb");
                if (!check(fp != NULL && fwrite(data, 1, v3_size, fp) == v3_size,
                           "v3 fixture write")) {
                    if (fp) {
                        fclose(fp);
                    }
                    free(data);
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                fclose(fp);
                checksum32 = war_save_file_checksum(v3_path);
                fp = fopen(v3_path, "r+b");
                if (!check(fp != NULL && fseek(fp, 28, SEEK_SET) == 0,
                           "v3 fixture checksum seek")) {
                    if (fp) {
                        fclose(fp);
                    }
                    free(data);
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                for (n = 0; n < 4; n++) {
                    fputc((int)((checksum32 >> (8 * n)) & 0xffu), fp);
                }
                fclose(fp);
                memset(&v3_loaded, 0, sizeof(v3_loaded));
                if (!check(war_save_load(&v3_loaded, war, war_size, v3_path),
                           "v3 save load") ||
                    !check(v3_loaded.sim.units[0].px == 123 &&
                               v3_loaded.sim.units[0].hp == 777,
                           "v3 save fields")) {
                    war_session_shutdown(&v3_loaded);
                    remove(v3_path);
                    free(data);
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&v3_loaded);
                remove(v3_path);
                free(data);
            }
            {
                FILE *fp = fopen(save_path, "r+b");


                if (!check(fp != NULL, "save open for corruption")) {
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                if (fseek(fp, 100, SEEK_SET) != 0) {
                    fclose(fp);
                    check(0, "save corruption seek");
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                if (fputc(0xff, fp) == EOF) {
                    fclose(fp);
                    check(0, "save corruption write");
                    war_session_shutdown(&source);
                    war_session_shutdown(&loaded);
                    free(war);
                    return 1;
                }
                fclose(fp);
            }
            if (!check(!war_save_load(&corrupted, war, war_size, save_path),
                       "save checksum rejection")) {
                war_session_shutdown(&source);
                war_session_shutdown(&loaded);
                war_session_shutdown(&corrupted);
                free(war);
                return 1;
            }
            remove(save_path);
            war_session_shutdown(&source);
            war_session_shutdown(&loaded);
        }
        {
            char save_dir[1024];
            char slot_path[1024];
            char slot_name[32];
            WarSession slot_source;
            WarSession slot_loaded;

            snprintf(save_dir, sizeof(save_dir), "%s\\..\\..\\saves", argv[1]);
            memset(&slot_source, 0, sizeof(slot_source));
            memset(&slot_loaded, 0, sizeof(slot_loaded));
            if (!check(war_slot_path(slot_path, sizeof(slot_path), save_dir, 1),
                       "slot path") ||
                !check(war_session_init(&slot_source, war, war_size, 0x77, 0, 0),
                       "slot session init")) {
                war_session_shutdown(&slot_source);
                free(war);
                return 1;
            }
            slot_source.sim.units[0].px = 222;
            slot_source.sim.units[0].gold = 777;
            slot_source.sim.units[0].carry = 12;
            slot_source.sim.units[0].work_ticks = 2;
            slot_source.score.player[0] = 900;
            slot_source.score.pool = 2000;
            if (!check(war_slot_write(&slot_source, slot_path, "Test slot"),
                       "slot write") ||
                !check(war_slot_probe(slot_path, slot_name, sizeof(slot_name)) &&
                       strcmp(slot_name, "Test slot") == 0, "slot probe") ||
                !check(war_slot_load(&slot_loaded, war, war_size, slot_path),
                       "slot load")) {
                war_session_shutdown(&slot_source);
                war_session_shutdown(&slot_loaded);
                free(war);
                return 1;
            }
            if (!check(slot_loaded.id == 0x77 &&
                       slot_loaded.sim.units[0].px == 222 &&
                       slot_loaded.sim.units[0].gold == 777 &&
                       slot_loaded.sim.units[0].carry == 12 &&
                       slot_loaded.sim.units[0].work_ticks == 2 &&
                       slot_loaded.score.player[0] == 900 &&
                       slot_loaded.score.pool == 2000, "slot state roundtrip")) {
                war_session_shutdown(&slot_source);
                war_session_shutdown(&slot_loaded);
                free(war);
                return 1;
            }
            remove(slot_path);
            war_session_shutdown(&slot_source);
            war_session_shutdown(&slot_loaded);
        }
        free(war);
    }

    {
        static WarSession friendly_session;
        WarSimUnit friendly_unit;

        memset(&friendly_session, 0, sizeof(friendly_session));
        memset(&friendly_unit, 0, sizeof(friendly_unit));
        friendly_unit.active = 1;
        friendly_unit.owner = 0;
        if (!check(war_gameplay_is_friendly(NULL, &friendly_unit) &&
                       war_gameplay_is_friendly(&friendly_session, &friendly_unit),
                   "default friendly owner")) {
            return 1;
        }
        friendly_unit.owner = 1;
        if (!check(!war_gameplay_is_friendly(NULL, &friendly_unit) &&
                       !war_gameplay_is_friendly(&friendly_session, &friendly_unit),
                   "owner 1 is enemy outside co-op")) {
            return 1;
        }
        friendly_session.net_play_flag = 1;
        if (!check(war_gameplay_is_friendly(&friendly_session, &friendly_unit),
                   "owner 1 is friendly in co-op")) {
            return 1;
        }
    }

    {
        static WarSession selection_session;
        static WarGameplay selection_gameplay;
        WarSimUnit frame_unit;
        SDL_Rect selection_rect;

        memset(&selection_session, 0, sizeof(selection_session));
        memset(&selection_gameplay, 0, sizeof(selection_gameplay));
        selection_gameplay.session = &selection_session;
        memset(&frame_unit, 0, sizeof(frame_unit));
        frame_unit.active = 1;
        frame_unit.type = 3;
        frame_unit.px = 160;
        frame_unit.py = 160;
        if (!check(war_gameplay_unit_selection_rect(&selection_gameplay,
                                                    &frame_unit,
                                                    &selection_rect) &&
                   selection_rect.x == 458 && selection_rect.y == 338 &&
                   selection_rect.w == 44 && selection_rect.h == 44,
                   "selection rect uses unit pixel size")) {
            return 1;
        }
        selection_session.scroll_x = 2;
        if (!check(war_gameplay_unit_selection_rect(&selection_gameplay,
                                                    &frame_unit,
                                                    &selection_rect) &&
                   selection_rect.x == 394,
                   "selection rect follows scroll")) {
            return 1;
        }
        selection_session.scroll_x = 0;
        selection_session.side_graphics[107] = 123;
        selection_session.sprite_ids[0] = 123;
        selection_session.sprite_count = 1;
        selection_session.sprites[0].frame_count = 1;
        selection_session.sprites[0].max_w = 21;
        selection_session.sprites[0].max_h = 21;
        selection_session.sprites[0].frames[0].xoff = 3;
        selection_session.sprites[0].frames[0].yoff = 5;
        selection_session.sprites[0].frames[0].w = 15;
        selection_session.sprites[0].frames[0].h = 15;
        if (!check(war_gameplay_unit_screen_bounds(&selection_gameplay,
                                                   &frame_unit,
                                                   &selection_rect) &&
                   selection_rect.x == 466 && selection_rect.y == 350 &&
                   selection_rect.w == 30 && selection_rect.h == 30,
                   "sprite bounds use frame offsets")) {
            return 1;
        }
        frame_unit.facing = 5;
        if (!check(war_gameplay_unit_screen_bounds(&selection_gameplay,
                                                   &frame_unit,
                                                   &selection_rect) &&
                   selection_rect.x == 464,
                   "flipped sprite bounds use frame offsets")) {
            return 1;
        }

        memset(&frame_unit, 0, sizeof(frame_unit));
        frame_unit.active = 1;
        frame_unit.type = 0x29;
        frame_unit.frame = 7;
        frame_unit.facing = 3;
        if (!check(war_gameplay_unit_frame(&frame_unit) == 0,
                   "building frame stays still")) {
            return 1;
        }
        frame_unit.type = 3;
        frame_unit.frame = 0;
        frame_unit.facing = 0;
        if (!check(war_gameplay_unit_frame(&frame_unit) == 0,
                   "idle unit frame stays still")) {
            return 1;
        }
        frame_unit.frame = 2;
        if (!check(war_gameplay_unit_frame(&frame_unit) == 2,
                   "moving unit uses its sim frame")) {
            return 1;
        }
    }

    {
        static WarSession order_session;
        static WarGameplay order_gameplay;
        WarPacket taken;

        memset(&order_session, 0, sizeof(order_session));
        memset(&order_gameplay, 0, sizeof(order_gameplay));
        war_packet_init(&order_session.packets);
        order_gameplay.session = &order_session;
        order_session.sim.count = 2;
        order_session.sim.selected_count = 1;
        order_session.sim.selected[0] = 0;
        order_session.sim.units[0].active = 1;
        order_session.sim.units[0].owner = 0;
        order_session.sim.units[0].type = 3;
        order_session.sim.units[0].px = 160;
        order_session.sim.units[0].py = 160;
        order_session.sim.units[0].tx = 10;
        order_session.sim.units[0].ty = 10;
        order_session.sim.units[0].hp = 500;
        order_session.sim.units[0].selected = 1;
        order_session.sim.units[1].active = 1;
        order_session.sim.units[1].owner = 2;
        order_session.sim.units[1].type = 3;
        order_session.sim.units[1].px = 224;
        order_session.sim.units[1].py = 160;
        order_session.sim.units[1].tx = 14;
        order_session.sim.units[1].ty = 10;
        order_session.sim.units[1].hp = 500;
        order_session.sim.units[0].type = 4;
        war_fog_rebuild(&order_session.fog, &order_session.sim, 0, 0);
        order_session.side_graphics[107] = 123;
        order_session.sprite_ids[0] = 123;
        order_session.sprite_count = 1;
        order_session.sprites[0].frame_count = 1;
        order_session.sprites[0].max_w = 21;
        order_session.sprites[0].max_h = 21;
        order_session.sprites[0].frames[0].xoff = 3;
        order_session.sprites[0].frames[0].yoff = 5;
        order_session.sprites[0].frames[0].w = 15;
        order_session.sprites[0].frames[0].h = 15;

        war_gameplay_issue_order(&order_gameplay, 100, 100);
        if (!check(order_session.packets.count == 0,
                   "right click outside viewport ignored")) {
            return 1;
        }

        war_gameplay_issue_order(&order_gameplay, 500, 349);
        if (!check(war_packet_take(&order_session.packets, &taken) &&
                       taken.data[0] == WAR_PACKET_ORDER &&
                       taken.data[8] == 0 && taken.data[9] == WAR_ORDER_MOVE,
                   "right click on ground issues move")) {
            return 1;
        }

        war_gameplay_set_controls(&order_gameplay, 1);
        if (!check(war_controls_handle_click(&order_gameplay.controls,
                                            &order_gameplay, 500, 349, 1, 0,
                                            0) &&
                       war_packet_take(&order_session.packets, &taken) &&
                       taken.data[0] == WAR_PACKET_ORDER &&
                       taken.data[9] == WAR_ORDER_MOVE,
                   "new controls right click issues order")) {
            return 1;
        }
        war_gameplay_set_controls(&order_gameplay, 0);

        order_gameplay.pending_order = WAR_ORDER_MOVE;
        war_gameplay_click(&order_gameplay, 500, 349, 0);
        if (!check(war_packet_take(&order_session.packets, &taken) &&
                       taken.data[0] == WAR_PACKET_ORDER &&
                       taken.data[8] == 0 &&
                       taken.data[9] == WAR_ORDER_MOVE &&
                       order_gameplay.pending_order == 0,
                   "left click consumes pending order")) {
            return 1;
        }

        war_gameplay_issue_order(&order_gameplay, 607, 349);
        if (!check(war_packet_take(&order_session.packets, &taken) &&
                        taken.data[0] == WAR_PACKET_ORDER &&
                        taken.data[7] == 2 && taken.data[8] == 0 &&
                        taken.data[9] == WAR_ORDER_ATTACK,
                     "right click on enemy issues attack")) {
            return 1;
        }

        order_session.sim.units[1].owner = 1;
        war_gameplay_issue_order(&order_gameplay, 607, 349);
        if (!check(war_packet_take(&order_session.packets, &taken) &&
                        taken.data[0] == WAR_PACKET_ORDER &&
                        taken.data[7] == 2 && taken.data[8] == 0 &&
                        taken.data[9] == WAR_ORDER_ATTACK,
                   "right click owner 1 enemy issues attack")) {
            return 1;
        }
        order_session.sim.units[1].owner = 2;

        order_session.sim.units[1].type = 0x28;
        order_session.sim.selected[0] = 1;
        war_gameplay_issue_order(&order_gameplay, 500, 349);
        if (!check(order_session.packets.count == 0,
                   "building move issues no packet or sound")) {
            return 1;
        }
        order_session.sim.units[0].type = 0x28;
        order_session.sim.units[0].gold = 1000;
        order_session.sim.selected[0] = 0;
        {
            SDL_Rect rect = war_command_slot_rect(0);

            war_gameplay_command_click(&order_gameplay,
                                       rect.x + rect.w / 2,
                                       rect.y + rect.h / 2);
        }
        if (!check(war_packet_take(&order_session.packets, &taken) &&
                       taken.data[0] == WAR_PACKET_ORDER &&
                       taken.data[3] == 2 && taken.data[4] == 0 &&
                       taken.data[9] == WAR_ORDER_TRAIN,
                   "train button issues train packet")) {
            return 1;
        }
    }

    {
        static WarSession mine_session;
        static WarGameplay mine_gameplay;
        WarPacket taken;
        int i;
        int overlap = 0;

        memset(&mine_session, 0, sizeof(mine_session));
        memset(&mine_gameplay, 0, sizeof(mine_gameplay));
        war_packet_init(&mine_session.packets);
        mine_gameplay.session = &mine_session;
        mine_session.fog_owner = 0;
        mine_session.sim.count = 3;
        mine_session.sim.selected_count = 1;
        mine_session.sim.selected[0] = 0;
        mine_session.sim.units[0].active = 1;
        mine_session.sim.units[0].owner = 0;
        mine_session.sim.units[0].type = 3;
        mine_session.sim.units[0].px = 128;
        mine_session.sim.units[0].py = 160;
        mine_session.sim.units[0].tx = 8;
        mine_session.sim.units[0].ty = 10;
        mine_session.sim.units[0].hp = 500;
        mine_session.sim.units[0].selected = 1;
        mine_session.sim.units[1].active = 1;
        mine_session.sim.units[1].owner = 0;
        mine_session.sim.units[1].type = WAR_SIM_TOWN_HALL_TYPE;
        mine_session.sim.units[1].px = 80;
        mine_session.sim.units[1].py = 128;
        mine_session.sim.units[1].tx = 5;
        mine_session.sim.units[1].ty = 8;
        mine_session.sim.units[1].hp = 1000;
        mine_session.sim.units[1].gold = 0;
        mine_session.sim.units[2].active = 1;
        mine_session.sim.units[2].owner = 4;
        mine_session.sim.units[2].type = WAR_SIM_GOLD_MINE_TYPE;
        mine_session.sim.units[2].px = 192;
        mine_session.sim.units[2].py = 160;
        mine_session.sim.units[2].tx = 12;
        mine_session.sim.units[2].ty = 10;
        mine_session.sim.units[2].hp = 1000;
        mine_session.sim.units[2].gold = 500;
        mine_session.fog.map[10 * WAR_MAP_SIZE + 12] = 0;
        mine_session.fog.visible[10 * WAR_MAP_SIZE + 12] = 1;
        war_gameplay_issue_order_forced(&mine_gameplay, 528, 344,
                                        WAR_ORDER_HARVEST);
        if (!check(war_packet_take(&mine_session.packets, &taken) &&
                       taken.data[3] == 12 && taken.data[4] == 0 &&
                       taken.data[5] == 10 && taken.data[6] == 0 &&
                       taken.data[7] == 3 && taken.data[8] == 0 &&
                       taken.data[9] == WAR_ORDER_HARVEST,
                   "harvest click targets gold mine")) {
            return 1;
        }
        war_gameplay_issue_order(&mine_gameplay, 528, 344);
        if (!check(war_packet_take(&mine_session.packets, &taken) &&
                       taken.data[7] == 3 && taken.data[8] == 0 &&
                       taken.data[9] == WAR_ORDER_HARVEST,
                   "right click on gold mine harvests with worker")) {
            return 1;
        }
        war_gameplay_set_controls(&mine_gameplay, 0);
        if (!check(war_controls_handle_key(&mine_gameplay.controls,
                                           &mine_gameplay, 'h', 0) &&
                       war_controls_target_active(&mine_gameplay.controls) &&
                       war_controls_handle_click(&mine_gameplay.controls,
                                                 &mine_gameplay, 528, 344, 0,
                                                 0, 0) &&
                       war_packet_take(&mine_session.packets, &taken) &&
                       taken.data[7] == 3 && taken.data[8] == 0 &&
                       taken.data[9] == WAR_ORDER_HARVEST,
                   "classic harvest hotkey and click targets gold mine")) {
            return 1;
        }
        war_gameplay_set_controls(&mine_gameplay, 1);
        if (!check(war_controls_handle_click(&mine_gameplay.controls,
                                             &mine_gameplay, 528, 344, 1, 0,
                                             0) &&
                       war_packet_take(&mine_session.packets, &taken) &&
                       taken.data[7] == 3 && taken.data[8] == 0 &&
                       taken.data[9] == WAR_ORDER_HARVEST,
                   "new controls right click harvests gold mine")) {
            return 1;
        }
        war_gameplay_set_controls(&mine_gameplay, 0);
        war_sim_order(&mine_session.sim, 12, 10, 3, WAR_ORDER_HARVEST);
        for (i = 0; i < 800; i++) {
            const WarSimUnit *worker = &mine_session.sim.units[0];

            war_sim_tick(&mine_session.sim);
            if (worker->tx >= 12 && worker->tx <= 14 &&
                worker->ty >= 10 && worker->ty <= 12) {
                overlap = 1;
            }
        }
        if (!check(!overlap && mine_session.sim.units[2].gold < 500 &&
                       mine_session.sim.units[1].gold > 0,
                   "worker harvests mine without walking through it")) {
            return 1;
        }
        {
            WarSim ent_sim;
            int arrived_x = -1;
            int arrived_y = -1;
            int step;

            war_sim_init(&ent_sim, 1);
            ent_sim.count = 2;
            ent_sim.selected_count = 1;
            ent_sim.selected[0] = 0;
            ent_sim.units[0].active = 1;
            ent_sim.units[0].owner = 0;
            ent_sim.units[0].type = 3;
            ent_sim.units[0].px = 13 * 16;
            ent_sim.units[0].py = 8 * 16;
            ent_sim.units[0].tx = 13;
            ent_sim.units[0].ty = 8;
            ent_sim.units[0].hp = 40;
            ent_sim.units[0].selected = 1;
            ent_sim.units[1].active = 1;
            ent_sim.units[1].owner = 4;
            ent_sim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
            ent_sim.units[1].px = 12 * 16;
            ent_sim.units[1].py = 10 * 16;
            ent_sim.units[1].tx = 12;
            ent_sim.units[1].ty = 10;
            ent_sim.units[1].gold = 500;
            war_sim_order(&ent_sim, 12, 10, 2, WAR_ORDER_HARVEST);
            for (step = 0; step < 500 && ent_sim.units[0].carry == 0; step++) {
                war_sim_tick(&ent_sim);
                if (ent_sim.units[0].work_ticks < WAR_SIM_HARVEST_TICKS &&
                    arrived_x < 0) {
                    arrived_x = ent_sim.units[0].tx;
                    arrived_y = ent_sim.units[0].ty;
                }
            }
            if (!check(arrived_x == 13 && arrived_y == 13 &&
                           ent_sim.units[0].carry == WAR_SIM_GOLD_LOAD,
                       "worker approaches gold mine bottom entrance")) {
                return 1;
            }
        }
    }

    if (argc > 1) {
        char path[1024];
        unsigned char *war;
        size_t war_size = 0;
        static WarSession lumber_session;
        static WarGameplay lumber_gameplay;
        WarPacket taken;
        int worker = -1;
        int hall = -1;
        int tree_x = -1;
        int tree_y = -1;
        int best_dist = 0x7fffffff;
        int lumber_before;
        int lumber_first;
        int i;
        int x;
        int y;

        snprintf(path, sizeof(path), "%s\\DATA\\DATA.WAR", argv[1]);
        war = war_read_file(path, &war_size);
        if (!check(war != NULL, "lumber read DATA.WAR")) {
            return 1;
        }
        memset(&lumber_session, 0, sizeof(lumber_session));
        memset(&lumber_gameplay, 0, sizeof(lumber_gameplay));
        if (!check(war_session_init(&lumber_session, war, war_size, 0x78, 0, 0),
                   "lumber session init")) {
            free(war);
            return 1;
        }
        lumber_gameplay.session = &lumber_session;
        war_gameplay_set_controls(&lumber_gameplay, 0);
        for (i = 0; i < lumber_session.sim.count; i++) {
            const WarSimUnit *u = &lumber_session.sim.units[i];
            if (u->active && u->owner == 0 &&
                (u->type == WAR_SIM_WORKER_TYPE ||
                 u->type == WAR_SIM_WORKER_TYPE_ALT) &&
                worker < 0) {
                worker = i;
            }
            if (u->active && u->owner == 0 &&
                u->type == WAR_SIM_TOWN_HALL_TYPE_ALT && hall < 0) {
                hall = i;
            }
        }
        if (!check(worker >= 0 && hall >= 0, "lumber scenario has worker and hall")) {
            war_session_shutdown(&lumber_session);
            free(war);
            return 1;
        }
        for (y = 0; y < WAR_MAP_SIZE; y++) {
            for (x = 0; x < WAR_MAP_SIZE; x++) {
                if (war_terrain_is_tree(&lumber_session.terrain, x, y)) {
                    int dx = x - lumber_session.sim.units[hall].tx;
                    int dy = y - lumber_session.sim.units[hall].ty;
                    int dist = dx * dx + dy * dy;

                    if (dist < best_dist) {
                        best_dist = dist;
                        tree_x = x;
                        tree_y = y;
                    }
                }
            }
        }
        if (!check(tree_x >= 0 && tree_y >= 0, "lumber scenario has tree tile")) {
            war_session_shutdown(&lumber_session);
            free(war);
            return 1;
        }
        lumber_session.scroll_x = tree_x - 7;
        lumber_session.scroll_y = tree_y - 5;
        if (lumber_session.scroll_x < 0) {
            lumber_session.scroll_x = 0;
        }
        if (lumber_session.scroll_y < 0) {
            lumber_session.scroll_y = 0;
        }
        lumber_session.fog.map[tree_y * WAR_MAP_SIZE + tree_x] = 0;
        lumber_session.sim.selected_count = 1;
        lumber_session.sim.selected[0] = (uint16_t)worker;
        lumber_session.sim.units[worker].selected = 1;
        {
            int click_x = WAR_GAMEPLAY_VIEW_X +
                          (tree_x - lumber_session.scroll_x) * 32 + 16;
            int click_y = WAR_GAMEPLAY_VIEW_Y +
                          (tree_y - lumber_session.scroll_y) * 32 + 16;

            war_gameplay_set_controls(&lumber_gameplay, 0);
            if (!check(war_controls_handle_key(&lumber_gameplay.controls,
                                               &lumber_gameplay, 'h', 0) &&
                           war_controls_target_active(&lumber_gameplay.controls) &&
                           war_controls_handle_click(&lumber_gameplay.controls,
                                                     &lumber_gameplay, click_x,
                                                     click_y, 0, 0, 0) &&
                           war_packet_take(&lumber_session.packets, &taken) &&
                           taken.data[3] == (uint8_t)tree_x &&
                           taken.data[5] == (uint8_t)tree_y &&
                           taken.data[7] == 0 && taken.data[8] == 0 &&
                           taken.data[9] == WAR_ORDER_HARVEST,
                       "classic harvest hotkey and click targets tree tile")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            war_gameplay_set_controls(&lumber_gameplay, 1);
            if (!check(war_controls_handle_click(&lumber_gameplay.controls,
                                                 &lumber_gameplay, click_x,
                                                 click_y, 1, 0, 0) &&
                           war_packet_take(&lumber_session.packets, &taken) &&
                           taken.data[3] == (uint8_t)tree_x &&
                           taken.data[5] == (uint8_t)tree_y &&
                           taken.data[7] == 0 && taken.data[8] == 0 &&
                           taken.data[9] == WAR_ORDER_HARVEST,
                       "new controls right click chops explored tree tile")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            war_gameplay_set_controls(&lumber_gameplay, 0);
        }
        lumber_before = (int)war_sim_player_lumber(&lumber_session.sim, 0);
        war_sim_order(&lumber_session.sim, (int16_t)tree_x, (int16_t)tree_y,
                      0, WAR_ORDER_HARVEST);
        for (i = 0; i < 1600 &&
                    (int)war_sim_player_lumber(&lumber_session.sim, 0) ==
                        lumber_before;
             i++) {
            war_session_frame(&lumber_session);
        }
        lumber_first = (int)war_sim_player_lumber(&lumber_session.sim, 0);
        if (!check(lumber_first == lumber_before + WAR_SIM_LUMBER_LOAD &&
                       lumber_session.hud.lumber == lumber_first &&
                       !war_terrain_is_tree(&lumber_session.terrain, tree_x,
                                            tree_y) &&
                       (lumber_session.terrain.flags[tree_y * WAR_MAP_SIZE +
                                                     tree_x] &
                        0x0080u) == 0 &&
                       lumber_session.sim.units[worker].order ==
                           WAR_ORDER_HARVEST &&
                       (lumber_session.sim.units[worker].harvest_flags &
                        WAR_HARVEST_LUMBER) != 0,
                   "orc scenario worker chops tree and delivers lumber")) {
            war_session_shutdown(&lumber_session);
            free(war);
            return 1;
        }
        for (i = 0; i < 1600 &&
                    (int)war_sim_player_lumber(&lumber_session.sim, 0) ==
                        lumber_first;
             i++) {
            war_session_frame(&lumber_session);
        }
        if (!check((int)war_sim_player_lumber(&lumber_session.sim, 0) >
                       lumber_first,
                   "orc scenario worker keeps chopping trees automatically")) {
            war_session_shutdown(&lumber_session);
            free(war);
            return 1;
        }
        if (!check(war_unit_carrying_graphics_index(3, 0, 0) == 7 &&
                       war_unit_carrying_graphics_index(
                           3, 0, WAR_HARVEST_LUMBER) == 107 &&
                       war_unit_carrying_graphics_index(
                           3, 0, WAR_HARVEST_GOLD) == 111 &&
                       war_unit_graphics_index(3, 0) == 107,
                   "worker carrying lumber and gold select distinct graphics slots")) {
            war_session_shutdown(&lumber_session);
            free(war);
            return 1;
        }
        {
            SDL_Rect hall_bounds;

            lumber_session.scroll_x = lumber_session.sim.units[hall].tx - 7;
            lumber_session.scroll_y = lumber_session.sim.units[hall].ty - 5;
            if (lumber_session.scroll_x < 0) {
                lumber_session.scroll_x = 0;
            }
            if (lumber_session.scroll_y < 0) {
                lumber_session.scroll_y = 0;
            }
            lumber_session.sim.units[worker].carry = WAR_SIM_LUMBER_LOAD;
            lumber_session.sim.units[worker].carry_kind = WAR_HARVEST_LUMBER;
            war_gameplay_set_controls(&lumber_gameplay, 1);
            if (!check(war_gameplay_active_card(&lumber_gameplay) ==
                           war_command_worker_carrying_card(
                               lumber_session.player_race) &&
                       war_gameplay_unit_screen_bounds(
                           &lumber_gameplay, &lumber_session.sim.units[hall],
                           &hall_bounds) &&
                       war_controls_handle_click(
                           &lumber_gameplay.controls, &lumber_gameplay,
                           hall_bounds.x + hall_bounds.w / 2,
                           hall_bounds.y + hall_bounds.h / 2, 1, 0, 0) &&
                       war_packet_take(&lumber_session.packets, &taken) &&
                       taken.data[9] == WAR_ORDER_RETURN,
                   "new controls right click on town hall returns carried lumber")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            war_gameplay_set_controls(&lumber_gameplay, 0);
        }
        {
            char status_buf[128];
            int show_costs = 0;
            uint32_t gcost = 0;
            uint32_t lcost = 0;
            SDL_Rect slot_rect;

            lumber_session.sim.selected_count = 1;
            lumber_session.sim.selected[0] = (uint16_t)worker;
            lumber_session.sim.units[worker].selected = 1;
            lumber_gameplay.command_menu = 0;
            lumber_gameplay.menu_info_hover = 1;
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf, "menu (@1F10@2)") == 0 &&
                           !show_costs,
                       "status bar shows menu F10 hint on menu hover")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            lumber_gameplay.menu_info_hover = 0;
            slot_rect = war_command_slot_rect(3);
            lumber_gameplay.mouse_x = slot_rect.x + slot_rect.w / 2;
            lumber_gameplay.mouse_y = slot_rect.y + slot_rect.h / 2;
            lumber_session.sim.units[worker].carry = 0;
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf,
                                  "@1h@2arvest lumber/mine gold") == 0 &&
                           !show_costs,
                       "status bar shows full harvest command hint")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            lumber_gameplay.command_menu = 0x37;
            slot_rect = war_command_slot_rect(0);
            lumber_gameplay.mouse_x = slot_rect.x + slot_rect.w / 2;
            lumber_gameplay.mouse_y = slot_rect.y + slot_rect.h / 2;
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf, "build @1f@2arm") == 0 &&
                           show_costs && gcost == 500 && lcost == 300,
                       "status bar shows build cost overlay")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            lumber_gameplay.command_menu = 0;
            lumber_gameplay.mouse_x = 0;
            lumber_gameplay.mouse_y = 0;
            war_controls_begin(&lumber_gameplay.controls, &lumber_gameplay,
                               WAR_COMMAND_MOVE, 0);
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf, "Select target") == 0,
                       "status bar shows Select target in target mode")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            war_controls_cancel(&lumber_gameplay.controls, &lumber_gameplay);
            lumber_session.sim.units[worker].carry = WAR_SIM_LUMBER_LOAD;
            lumber_session.sim.units[worker].carry_kind = WAR_HARVEST_LUMBER;
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf, "carrying lumber") == 0,
                       "status bar shows carrying lumber")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
            lumber_session.sim.units[worker].carry = 0;
            lumber_session.sim.units[worker].hp = 35;
            if (!check(war_gameplay_hud_status_text(
                           &lumber_gameplay, status_buf, sizeof(status_buf),
                           &show_costs, &gcost, &lcost) &&
                           strcmp(status_buf,
                                  "full repairs will cost 1 gold & lumber") ==
                               0,
                       "status bar shows repair cost for damaged unit")) {
                war_session_shutdown(&lumber_session);
                free(war);
                return 1;
            }
        }
        war_session_shutdown(&lumber_session);
        {
            static WarSession bldg_session;
            static WarGameplay bldg_gameplay;
            uint8_t btype;

            memset(&bldg_session, 0, sizeof(bldg_session));
            memset(&bldg_gameplay, 0, sizeof(bldg_gameplay));
            if (!check(war_session_init(&bldg_session, war, war_size, 0x77, 0,
                                        0),
                       "buildings 3A session init")) {
                free(war);
                return 1;
            }
            bldg_gameplay.session = &bldg_session;
            for (btype = 0x20; btype <= 0x31; btype++) {
                uint8_t race = (uint8_t)(btype & 1u);
                const WarCommandCard *card =
                    war_command_card(btype, 0, 1, race);
                unsigned int fin_idx =
                    war_unit_building_graphics_index(btype, 0, 1);
                unsigned int con_idx =
                    war_unit_building_graphics_index(btype, 0, 0);

                if (!check(card != NULL &&
                               war_sim_unit_max_hp(btype) >= 400 &&
                               war_sim_gold_cost(btype) >= 400 &&
                               fin_idx < WAR_SIDE_GRAPHICS_COUNT &&
                               con_idx < WAR_SIDE_GRAPHICS_COUNT,
                           "all 0x20..0x31 buildings imported")) {
                    war_session_shutdown(&bldg_session);
                    free(war);
                    return 1;
                }
            }
            if (!check(bldg_session.sprite_count >= 25 &&
                           bldg_session.side_graphics[war_unit_building_graphics_index(
                               0x20, 0, 0)] == 0x14d &&
                           bldg_session.side_graphics[war_unit_building_graphics_index(
                               0x30, 0, 1)] == 0x145 &&
                           bldg_session.side_graphics[war_unit_building_graphics_index(
                               0x31, 1, 1)] == 0x146,
                       "session preloads building and construction sprites")) {
                war_session_shutdown(&bldg_session);
                free(war);
                return 1;
            }
            {
                WarSimUnit con;

                memset(&con, 0, sizeof(con));
                con.type = 0x20;
                con.under_construction = 1;
                con.hp = 10;
                if (!check(war_gameplay_unit_frame(&con) == 0,
                           "construction frame phase 0")) {
                    war_session_shutdown(&bldg_session);
                    free(war);
                    return 1;
                }
                con.hp = 200;
                if (!check(war_gameplay_unit_frame(&con) == 1,
                           "construction frame phase 1")) {
                    war_session_shutdown(&bldg_session);
                    free(war);
                    return 1;
                }
                con.hp = 350;
                if (!check(war_gameplay_unit_frame(&con) == 2,
                           "construction frame phase 2")) {
                    war_session_shutdown(&bldg_session);
                    free(war);
                    return 1;
                }
            }
            war_session_shutdown(&bldg_session);
        }
        {
            WarSim sim;
            int i;

            war_sim_init(&sim, 1);
            sim.count = 3;
            sim.units[0].active = 1;
            sim.units[0].owner = 0;
            sim.units[0].type = 0x28;
            sim.units[0].tx = 10;
            sim.units[0].ty = 10;
            sim.units[0].hp = 2500;
            sim.units[0].gold = 5000;
            sim.units[1].active = 1;
            sim.units[1].owner = 0;
            sim.units[1].type = 0x20;
            sim.units[1].tx = 14;
            sim.units[1].ty = 10;
            sim.units[1].hp = 400;
            sim.units[2].active = 1;
            sim.units[2].owner = 0;
            sim.units[2].type = 0x22;
            sim.units[2].tx = 18;
            sim.units[2].ty = 10;
            sim.units[2].hp = 800;
            sim.lumber[0] = 2000;
            sim.selected_count = 1;
            sim.selected[0] = 2;
            war_sim_order(&sim, 8, 0, 0, WAR_ORDER_TRAIN);
            if (!check(!sim.units[2].train_queued,
                       "barracks refuses archer without lumber mill")) {
                free(war);
                return 1;
            }
            war_sim_order(&sim, 0, 0, 0, WAR_ORDER_TRAIN);
            if (!check(sim.units[2].train_queued &&
                           sim.units[2].train_type == 0 &&
                           sim.units[0].gold == 4600,
                       "barracks queues footman using shared gold")) {
                free(war);
                return 1;
            }
            war_sim_order(&sim, 0, 0, 0, WAR_ORDER_CANCEL);
            if (!check(!sim.units[2].train_queued &&
                           sim.units[0].gold == 4900,
                       "cancel training refunds 75 percent")) {
                free(war);
                return 1;
            }
            war_sim_order(&sim, 0, 0, 0, WAR_ORDER_TRAIN);
            for (i = 0; i < 280; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.count == 4 && sim.units[3].active &&
                           sim.units[3].type == 0 &&
                           sim.units[3].hp == 60,
                       "barracks spawns footman")) {
                free(war);
                return 1;
            }
            sim.units[4].active = 1;
            sim.units[4].owner = 0;
            sim.units[4].type = 0x2a;
            sim.units[4].tx = 22;
            sim.units[4].ty = 10;
            sim.units[4].hp = 600;
            sim.count = 5;
            sim.selected[0] = 4;
            war_sim_order(&sim, 0, 0, 0, WAR_ORDER_RESEARCH);
            if (!check(sim.units[4].research_queued &&
                           sim.units[0].gold == 3750,
                       "lumber mill starts ranged upgrade research")) {
                free(war);
                return 1;
            }
            for (i = 0; i < 600; i++) {
                war_sim_tick(&sim);
            }
            if (!check(!sim.units[4].research_queued &&
                           sim.upgrades[0][0] == 1,
                       "lumber mill completes ranged upgrade")) {
                free(war);
                return 1;
            }
            sim.selected[0] = 2;
            war_sim_order(&sim, 8, 0, 0, WAR_ORDER_TRAIN);
            if (!check(sim.units[2].train_queued && sim.units[2].train_type == 8,
                       "barracks trains archer once lumber mill exists")) {
                free(war);
                return 1;
            }
            sim.units[5].active = 1;
            sim.units[5].owner = 0;
            sim.units[5].type = 2;
            sim.units[5].px = 13 * 16;
            sim.units[5].py = 10 * 16;
            sim.units[5].tx = 13;
            sim.units[5].ty = 10;
            sim.units[5].hp = 40;
            sim.count = 6;
            {
                uint32_t gold_now = war_sim_player_gold(&sim, 0);

                if (!check(war_sim_add_player_gold(&sim, 0, 1000) &&
                               war_sim_player_gold(&sim, 0) == gold_now + 1000,
                           "add player gold credits treasury")) {
                    free(war);
                    return 1;
                }
            }
            sim.units[1].hp = 380;
            sim.selected[0] = 5;
            war_sim_order(&sim, 14, 10, 2, WAR_ORDER_REPAIR);
            for (i = 0; i < 40; i++) {
                war_sim_tick(&sim);
            }
            if (!check(sim.units[1].hp == 400 && sim.lumber[0] < 1950,
                       "worker repairs damaged farm using gold and lumber")) {
                free(war);
                return 1;
            }
        }
        {
            static WarSession menu_session;
            static WarGameplay menu_gameplay;
            WarInput inp;
            SDL_Rect place_rect;
            int worker = -1;
            int hall = -1;
            int valid_tx = -1;
            int valid_ty = -1;
            int bad_tx = -1;
            int bad_ty = -1;
            int valid_flag = 0;
            int food_before;
            int count_before;
            int i;

            memset(&menu_session, 0, sizeof(menu_session));
            memset(&menu_gameplay, 0, sizeof(menu_gameplay));
            memset(&inp, 0, sizeof(inp));
            if (!check(war_session_init(&menu_session, war, war_size, 0x78, 0,
                                        0),
                       "3A3 build menu session init")) {
                free(war);
                return 1;
            }
            menu_gameplay.session = &menu_session;
            war_gameplay_set_controls(&menu_gameplay, 0);
            for (i = 0; i < menu_session.sim.count; i++) {
                const WarSimUnit *u = &menu_session.sim.units[i];

                if (u->active && u->owner == 0 &&
                    u->type == WAR_SIM_WORKER_TYPE_ALT && worker < 0) {
                    worker = i;
                }
                if (u->active && u->owner == 0 &&
                    u->type == WAR_SIM_TOWN_HALL_TYPE_ALT && hall < 0) {
                    hall = i;
                }
            }
            if (!check(worker >= 0 && hall >= 0,
                       "3A3 scenario has orc worker and town hall")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            {
                SDL_Rect hall_bounds;
                const WarSimUnit *hall_unit = &menu_session.sim.units[hall];
                int grid_x = WAR_GAMEPLAY_VIEW_X +
                             (hall_unit->tx - menu_session.scroll_x) * 32;
                int grid_y = WAR_GAMEPLAY_VIEW_Y +
                             (hall_unit->ty - menu_session.scroll_y) * 32;

                if (!check(war_gameplay_unit_screen_bounds(&menu_gameplay,
                                                           hall_unit,
                                                           &hall_bounds) &&
                               hall_bounds.x == grid_x &&
                               hall_bounds.y == grid_y,
                           "town hall sprite aligns with tile placement grid")) {
                    war_session_shutdown(&menu_session);
                    free(war);
                    return 1;
                }
            }
            menu_session.sim.selected_count = 1;
            menu_session.sim.selected[0] = (uint16_t)worker;
            menu_session.sim.units[worker].selected = 1;
            if (!check(war_controls_handle_key(&menu_gameplay.controls,
                                               &menu_gameplay, 'b', 0) &&
                           menu_gameplay.command_menu == 0x37 &&
                           war_controls_handle_key(&menu_gameplay.controls,
                                                   &menu_gameplay, 27, 0) &&
                           menu_gameplay.command_menu == 0,
                       "ESC closes build menu back to worker card")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            if (!check(war_controls_handle_key(&menu_gameplay.controls,
                                               &menu_gameplay, 'b', 0) &&
                           menu_gameplay.command_menu == 0x37 &&
                           war_controls_handle_key(&menu_gameplay.controls,
                                                   &menu_gameplay, 'f', 0) &&
                           war_controls_target_active(&menu_gameplay.controls) &&
                           menu_gameplay.controls.target_kind ==
                               WAR_COMMAND_BUILD &&
                           menu_gameplay.controls.target_arg == 0x21,
                       "build basic menu selects farm placement")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            for (int ty = menu_session.scroll_y;
                 ty < menu_session.scroll_y + 10; ty++) {
                for (int tx = menu_session.scroll_x;
                     tx < menu_session.scroll_x + 14; tx++) {
                    if (war_controls_build_placement_valid(
                            &menu_gameplay.controls, &menu_session, 0x21, tx,
                            ty)) {
                        if (valid_tx < 0) {
                            valid_tx = tx;
                            valid_ty = ty;
                        }
                    } else if (bad_tx < 0) {
                        bad_tx = tx;
                        bad_ty = ty;
                    }
                }
            }
            if (!check(valid_tx >= 0 && bad_tx >= 0,
                       "3A3 scenario has valid and blocked build sites")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            menu_gameplay.mouse_x =
                WAR_GAMEPLAY_VIEW_X + (bad_tx - menu_session.scroll_x) * 32 +
                16;
            menu_gameplay.mouse_y =
                WAR_GAMEPLAY_VIEW_Y + (bad_ty - menu_session.scroll_y) * 32 +
                16;
            war_controls_update(&menu_gameplay.controls, &menu_gameplay, &inp,
                                menu_gameplay.mouse_x, menu_gameplay.mouse_y);
            if (!check(war_gameplay_place_box_rect(&menu_gameplay, &place_rect,
                                                   &valid_flag) &&
                           !valid_flag && place_rect.w == 64 &&
                           place_rect.h == 64 &&
                           war_controls_cursor_shape(
                               &menu_gameplay.controls) ==
                               WAR_CONTROL_CURSOR_NO_TARGET,
                       "invalid build tile shows red 2x2 preview and no-target cursor")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            war_controls_handle_click(&menu_gameplay.controls, &menu_gameplay,
                                      menu_gameplay.mouse_x,
                                      menu_gameplay.mouse_y, 0, 0, 0);
            if (!check(menu_session.packets.count == 0 &&
                           war_controls_target_active(&menu_gameplay.controls),
                       "clicking invalid build site stays in placement mode")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            menu_gameplay.mouse_x =
                WAR_GAMEPLAY_VIEW_X +
                (valid_tx - menu_session.scroll_x) * 32 + 16;
            menu_gameplay.mouse_y =
                WAR_GAMEPLAY_VIEW_Y +
                (valid_ty - menu_session.scroll_y) * 32 + 16;
            war_controls_update(&menu_gameplay.controls, &menu_gameplay, &inp,
                                menu_gameplay.mouse_x, menu_gameplay.mouse_y);
            if (!check(war_gameplay_place_box_rect(&menu_gameplay, &place_rect,
                                                   &valid_flag) &&
                           valid_flag &&
                           war_controls_cursor_shape(
                               &menu_gameplay.controls) ==
                               WAR_CONTROL_CURSOR_TARGET,
                       "valid build tile shows green 2x2 preview and target cursor")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            food_before = war_sim_player_food(&menu_session.sim, 0);
            count_before = menu_session.sim.count;
            war_controls_handle_click(&menu_gameplay.controls, &menu_gameplay,
                                      menu_gameplay.mouse_x,
                                      menu_gameplay.mouse_y, 0, 0, 0);
            if (!check(!war_controls_target_active(&menu_gameplay.controls) &&
                           menu_session.packets.count == 1,
                       "valid build click enqueues build packet and exits mode")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            for (i = 0; i < 1200; i++) {
                war_session_frame(&menu_session);
            }
            if (!check(menu_session.sim.count == count_before + 1 &&
                           menu_session.sim.units[count_before].type == 0x21 &&
                           !menu_session.sim.units[count_before]
                                .under_construction &&
                           war_sim_player_food(&menu_session.sim, 0) ==
                               food_before + 4,
                       "build menu flow constructs farm and increases food")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            menu_session.sim.selected[0] = (uint16_t)hall;
            menu_session.sim.units[hall].selected = 1;
            menu_session.sim.units[hall].gold = 500;
            if (!check(war_controls_handle_key(&menu_gameplay.controls,
                                               &menu_gameplay, 'r', 0) &&
                           menu_gameplay.controls.target_kind ==
                               WAR_COMMAND_ROAD &&
                           war_gameplay_place_box_rect(&menu_gameplay,
                                                       &place_rect,
                                                       &valid_flag) &&
                           place_rect.w == 32 && place_rect.h == 32,
                       "town hall road mode shows 1x1 placement preview")) {
                war_session_shutdown(&menu_session);
                free(war);
                return 1;
            }
            war_session_shutdown(&menu_session);
        }
        free(war);
    }

    {
        WarSim bsim;
        uint16_t sel[1];

        if (!check(strcmp(war_ai_difficulty_name(WAR_AI_CLASSIC), "CLASSIC") == 0 &&
                       strcmp(war_ai_difficulty_name(WAR_AI_EASY), "EASY") == 0 &&
                       strcmp(war_ai_difficulty_name(WAR_AI_MEDIUM), "NORMAL") == 0 &&
                       strcmp(war_ai_difficulty_name(WAR_AI_HARD), "HARD") == 0,
                   "ai difficulty names")) {
            return 1;
        }

        war_sim_init(&bsim, 7);
        bsim.count = 3;
        bsim.units[0].active = 1;
        bsim.units[0].owner = 0;
        bsim.units[0].type = 8;
        bsim.units[0].px = 10 * 16;
        bsim.units[0].py = 10 * 16;
        bsim.units[0].tx = 10;
        bsim.units[0].ty = 10;
        bsim.units[0].hp = 60;
        bsim.units[1].active = 1;
        bsim.units[1].owner = 2;
        bsim.units[1].type = 1;
        bsim.units[1].px = 14 * 16;
        bsim.units[1].py = 10 * 16;
        bsim.units[1].tx = 14;
        bsim.units[1].ty = 10;
        bsim.units[1].hp = 60;
        bsim.units[2].active = 1;
        bsim.units[2].owner = 2;
        bsim.units[2].type = 1;
        bsim.units[2].px = 15 * 16;
        bsim.units[2].py = 10 * 16;
        bsim.units[2].tx = 15;
        bsim.units[2].ty = 10;
        bsim.units[2].hp = 60;
        sel[0] = 0;
        war_sim_select(&bsim, sel, 1);
        war_sim_order(&bsim, 14, 10, 2, WAR_ORDER_ATTACK);
        for (i = 0; i < 40; i++) {
            war_sim_tick(&bsim);
        }
        if (!check(bsim.units[0].tx == 10 && bsim.units[1].hp < 60,
                   "archer attacks at range 4 without walking")) {
            return 1;
        }

        war_sim_init(&bsim, 8);
        bsim.count = 3;
        bsim.units[0].active = 1;
        bsim.units[0].owner = 0;
        bsim.units[0].type = 4;
        bsim.units[0].px = 10 * 16;
        bsim.units[0].py = 10 * 16;
        bsim.units[0].tx = 10;
        bsim.units[0].ty = 10;
        bsim.units[0].hp = 120;
        bsim.units[1].active = 1;
        bsim.units[1].owner = 2;
        bsim.units[1].type = 1;
        bsim.units[1].px = 17 * 16;
        bsim.units[1].py = 10 * 16;
        bsim.units[1].tx = 17;
        bsim.units[1].ty = 10;
        bsim.units[1].hp = 60;
        bsim.units[2].active = 1;
        bsim.units[2].owner = 2;
        bsim.units[2].type = 1;
        bsim.units[2].px = 18 * 16;
        bsim.units[2].py = 10 * 16;
        bsim.units[2].tx = 18;
        bsim.units[2].ty = 10;
        bsim.units[2].hp = 60;
        sel[0] = 0;
        war_sim_select(&bsim, sel, 1);
        war_sim_order(&bsim, 17, 10, 2, WAR_ORDER_ATTACK);
        war_sim_tick(&bsim);
        if (!check(bsim.units[0].tx == 10 && !bsim.units[1].active &&
                       bsim.units[2].hp < 60,
                   "catapult hits at range 8 with splash")) {
            return 1;
        }

        war_sim_init(&bsim, 9);
        bsim.upgrades[0][6] = 1;
        bsim.upgrades[0][7] = 1;
        bsim.upgrades[0][8] = 1;
        bsim.upgrades[0][3] = 1;
        bsim.upgrades[0][4] = 1;
        bsim.upgrades[0][5] = 1;
        bsim.count = 6;
        bsim.units[0].active = 1;
        bsim.units[0].owner = 0;
        bsim.units[0].type = 0x0c;
        bsim.units[0].tx = 10;
        bsim.units[0].ty = 10;
        bsim.units[0].px = 10 * 16;
        bsim.units[0].py = 10 * 16;
        bsim.units[0].hp = 40;
        bsim.units[0].mana = 250;
        bsim.units[1].active = 1;
        bsim.units[1].owner = 0;
        bsim.units[1].type = 0;
        bsim.units[1].tx = 11;
        bsim.units[1].ty = 10;
        bsim.units[1].px = 11 * 16;
        bsim.units[1].py = 10 * 16;
        bsim.units[1].hp = 20;
        bsim.units[2].active = 1;
        bsim.units[2].owner = 0;
        bsim.units[2].type = 0x0a;
        bsim.units[2].tx = 10;
        bsim.units[2].ty = 12;
        bsim.units[2].px = 10 * 16;
        bsim.units[2].py = 12 * 16;
        bsim.units[2].hp = 40;
        bsim.units[2].mana = 250;
        bsim.units[3].active = 1;
        bsim.units[3].owner = 0;
        bsim.units[3].type = 0x0d;
        bsim.units[3].tx = 12;
        bsim.units[3].ty = 12;
        bsim.units[3].px = 12 * 16;
        bsim.units[3].py = 12 * 16;
        bsim.units[3].hp = 40;
        bsim.units[3].mana = 250;
        bsim.units[4].active = 1;
        bsim.units[4].owner = 4;
        bsim.units[4].type = WAR_SIM_CORPSE_TYPE;
        bsim.units[4].tx = 13;
        bsim.units[4].ty = 12;
        bsim.units[4].px = 13 * 16;
        bsim.units[4].py = 12 * 16;
        bsim.units[4].corpse_ticks = 200;
        bsim.units[5].active = 1;
        bsim.units[5].owner = 2;
        bsim.units[5].type = 1;
        bsim.units[5].tx = 14;
        bsim.units[5].ty = 12;
        bsim.units[5].px = 14 * 16;
        bsim.units[5].py = 12 * 16;
        bsim.units[5].hp = 60;

        sel[0] = 0;
        war_sim_select(&bsim, sel, 1);
        war_sim_order(&bsim, 11, 10, (uint16_t)((0x11u << 8) | 2u),
                      WAR_ORDER_SPELL);
        war_sim_tick(&bsim);
        if (!check(bsim.units[1].hp == 60 && bsim.units[0].mana == 130,
                   "cleric heal restores hp and spends mana")) {
            return 1;
        }
        war_sim_order(&bsim, 11, 10, (uint16_t)((0x13u << 8) | 2u),
                      WAR_ORDER_SPELL);
        war_sim_tick(&bsim);
        if (!check(bsim.units[1].invis_ticks > 0 && bsim.units[0].mana == 5,
                   "cleric invisibility sets invis ticks")) {
            return 1;
        }
        bsim.units[0].mana = 100;
        war_sim_order(&bsim, 30, 30, (uint16_t)(0x12u << 8), WAR_ORDER_SPELL);
        if (!check(bsim.visions[0].active && bsim.visions[0].tx == 30 &&
                       bsim.visions[0].ty == 30,
                   "far seeing creates temporary fog vision")) {
            return 1;
        }

        sel[0] = 3;
        war_sim_select(&bsim, sel, 1);
        war_sim_order(&bsim, 13, 12, (uint16_t)(0x14u << 8), WAR_ORDER_SPELL);
        war_sim_tick(&bsim);
        if (!check(bsim.units[4].active && bsim.units[4].type == 0x1a &&
                       bsim.units[4].owner == 0,
                   "necrolyte raise dead turns corpse into skeleton")) {
            return 1;
        }
        war_sim_order(&bsim, 11, 10, (uint16_t)((0x15u << 8) | 2u),
                      WAR_ORDER_SPELL);
        war_sim_tick(&bsim);
        if (!check(bsim.units[1].unholy_ticks > 0 && bsim.units[1].hp == 30,
                   "unholy armor halves hp and grants invulnerability")) {
            return 1;
        }

        sel[0] = 2;
        war_sim_select(&bsim, sel, 1);
        war_sim_order(&bsim, 10, 12, (uint16_t)(0x19u << 8), WAR_ORDER_SPELL);
        if (!check(bsim.count == 7 && bsim.units[6].type == 0x18 &&
                       bsim.units[6].owner == 0,
                   "conjurer summons water elemental")) {
            return 1;
        }
        war_sim_order(&bsim, 14, 12, (uint16_t)(0x1au << 8), WAR_ORDER_SPELL);
        for (i = 0; i < 10; i++) {
            war_sim_tick(&bsim);
        }
        if (!check(bsim.units[5].hp < 60,
                   "rain of fire damages enemy in target area")) {
            return 1;
        }

        war_sim_init(&bsim, 10);
        war_sim_set_ai_enabled(&bsim, 1);
        war_sim_set_difficulty(&bsim, WAR_AI_HARD);
        bsim.count = 6;
        bsim.units[0].active = 1;
        bsim.units[0].owner = 0;
        bsim.units[0].type = 0x28;
        bsim.units[0].tx = 10;
        bsim.units[0].ty = 10;
        bsim.units[0].px = 10 * 16;
        bsim.units[0].py = 10 * 16;
        bsim.units[0].hp = 900;
        bsim.units[1].active = 1;
        bsim.units[1].owner = 2;
        bsim.units[1].type = 0x29;
        bsim.units[1].tx = 40;
        bsim.units[1].ty = 40;
        bsim.units[1].px = 40 * 16;
        bsim.units[1].py = 40 * 16;
        bsim.units[1].hp = 900;
        bsim.units[1].gold = 2000;
        bsim.units[2].active = 1;
        bsim.units[2].owner = 2;
        bsim.units[2].type = 0x23;
        bsim.units[2].tx = 44;
        bsim.units[2].ty = 40;
        bsim.units[2].px = 44 * 16;
        bsim.units[2].py = 40 * 16;
        bsim.units[2].hp = 800;
        bsim.units[3].active = 1;
        bsim.units[3].owner = 2;
        bsim.units[3].type = 1;
        bsim.units[3].tx = 42;
        bsim.units[3].ty = 44;
        bsim.units[3].px = 42 * 16;
        bsim.units[3].py = 44 * 16;
        bsim.units[3].hp = 60;
        bsim.units[4].active = 1;
        bsim.units[4].owner = 2;
        bsim.units[4].type = 1;
        bsim.units[4].tx = 43;
        bsim.units[4].ty = 44;
        bsim.units[4].px = 43 * 16;
        bsim.units[4].py = 44 * 16;
        bsim.units[4].hp = 60;
        bsim.units[5].active = 1;
        bsim.units[5].owner = 2;
        bsim.units[5].type = 0x21;
        bsim.units[5].tx = 38;
        bsim.units[5].ty = 40;
        bsim.units[5].px = 38 * 16;
        bsim.units[5].py = 40 * 16;
        bsim.units[5].hp = 400;
        for (i = 0; i < 1040; i++) {
            war_sim_tick(&bsim);
        }
        if (!check(bsim.count > 6 &&
                       (bsim.units[3].tx < 42 || bsim.units[4].tx < 43),
                   "hard ai trains units and launches wave toward player")) {
            return 1;
        }
    }

    {
        WarSettings s;
        WarSettings loaded;
        const char *cfg_path = "build\\test-settings.cfg";
        double hz1 = war_sim_speed_hz(1);
        double hz15 = war_sim_speed_hz(15);
        double hz30 = war_sim_speed_hz(30);
        double hz65 = war_sim_speed_hz(65);
        double hz100 = war_sim_speed_hz(100);

        if (!check(hz30 > 33.3 && hz30 < 33.4,
                   "speed 30 matches 1994 classic 33.33 Hz") ||
            !check(hz1 > 1.0 && hz1 < hz15 && hz15 < hz30 &&
                       hz15 > 16.6 && hz15 < 16.7,
                   "speeds 1..29 scale proportionally below classic") ||
            !check(hz65 > hz30 && hz65 < hz100 && hz100 > 99.9 && hz100 < 100.1,
                   "speeds 31..100 scale smoothly up to 3x classic at 100") ||
            !check(war_sim_speed_hz(0) == hz1 &&
                       war_sim_speed_hz(200) == hz100,
                   "speed clamps cleanly to 1..100")) {
            return 1;
        }

        war_settings_defaults(&s);
        if (!check(s.speed == 30 && s.controls_new == 1 &&
                       s.difficulty == WAR_AI_CLASSIC &&
                       s.graphics_mode == 2 && s.graphics_new == 1 &&
                       s.graphics_scale == WAR_GRAPHICS_SCALE_OFF,
                   "default settings use classic speed 30, borderless new graphics and scale off")) {
            return 1;
        }
        s.speed = 65;
        s.controls_new = 0;
        s.difficulty = WAR_AI_HARD;
        s.volumes[0] = 55;
        s.language = 1;
        s.graphics_mode = 2;
        s.graphics_size = 5;
        s.graphics_scale = WAR_GRAPHICS_SCALE_INTEGER;
        {
            FILE *probe_fp;

            remove(cfg_path);
            probe_fp = fopen(cfg_path, "w");
            if (!probe_fp) {
                cfg_path = "test-settings.cfg";
                remove(cfg_path);
            } else {
                fclose(probe_fp);
                remove(cfg_path);
            }
        }
        if (!check(war_settings_save(&s, cfg_path) &&
                       war_settings_load(&loaded, cfg_path) &&
                       loaded.speed == 65 && loaded.controls_new == 0 &&
                       loaded.difficulty == WAR_AI_HARD &&
                       loaded.volumes[0] == 55 && loaded.language == 1 &&
                       loaded.graphics_mode == 2 && loaded.graphics_size == 5 &&
                       loaded.graphics_scale == WAR_GRAPHICS_SCALE_INTEGER,
                   "settings save and load roundtrip")) {
            remove(cfg_path);
            return 1;
        }
        remove(cfg_path);
        {
            int dx = -1, dy = -1, dw = -1, dh = -1;

            /* 1280x800 with 640x400 -> exact 2x2 in OFF and INTEGER */
            war_settings_compute_viewport(1280, 800, 640, 400,
                                          WAR_GRAPHICS_SCALE_OFF,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 0 && dy == 0 && dw == 1280 && dh == 800,
                       "off viewport exact 2x2 at 1280x800")) {
                return 1;
            }
            /* 1920x1080 with 640x400: OFF aspect-fits 1728x1080, INTEGER snaps to 2x2 1280x800 */
            war_settings_compute_viewport(1920, 1080, 640, 400,
                                          WAR_GRAPHICS_SCALE_OFF,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 96 && dy == 0 && dw == 1728 && dh == 1080,
                       "off viewport aspect-fits 640x400 at 1080p")) {
                return 1;
            }
            war_settings_compute_viewport(1920, 1080, 640, 400,
                                          WAR_GRAPHICS_SCALE_INTEGER,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 320 && dy == 140 && dw == 1280 && dh == 800,
                       "integer viewport snaps 640x400 to 2x2 at 1080p")) {
                return 1;
            }
            /* 1920x1080 ingame 16:9 (712x400): OFF/SHARP fill 1920x1080, INTEGER snaps to 2x2 1424x800 */
            war_settings_compute_viewport(1920, 1080, 712, 400,
                                          WAR_GRAPHICS_SCALE_SHARP,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 0 && dy == 0 && dw == 1920 && dh == 1080,
                       "sharp viewport fills 16:9 712x400 at 1080p")) {
                return 1;
            }
            war_settings_compute_viewport(1920, 1080, 712, 400,
                                          WAR_GRAPHICS_SCALE_INTEGER,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 248 && dy == 140 && dw == 1424 && dh == 800,
                       "integer viewport snaps 16:9 712x400 to 2x2 at 1080p")) {
                return 1;
            }
            /* 3840x2160 4K ingame 16:9 (712x400): INTEGER snaps to 5x5 3560x2000 */
            war_settings_compute_viewport(3840, 2160, 712, 400,
                                          WAR_GRAPHICS_SCALE_INTEGER,
                                          &dx, &dy, &dw, &dh);
            if (!check(dx == 140 && dy == 80 && dw == 3560 && dh == 2000,
                       "integer viewport snaps 16:9 712x400 to 5x5 at 4K")) {
                return 1;
            }
        }
    }

    {
        char war_path[1024];
        char opl_path[1024];
        size_t war_size = 0;
        unsigned char *war;
        int16_t buf[512];
        int nonzero = 0;
        int silent = 1;
        int m = 0, mu = 0, sf = 0, vo = 0;
        WarSim snd_sim;
        uint16_t sel[1];

        war_audio_set_volumes(90, 60, 75, 85);
        war_audio_get_volumes(&m, &mu, &sf, &vo);
        if (!check(m == 90 && mu == 60 && sf == 75 && vo == 85,
                   "audio volume getters and setters")) {
            return 1;
        }
        war_audio_set_volumes(-10, 150, 0, 100);
        war_audio_get_volumes(&m, &mu, &sf, &vo);
        if (!check(m == 0 && mu == 100 && sf == 0 && vo == 100,
                   "audio volumes clamp to 0..100")) {
            return 1;
        }

        snprintf(war_path, sizeof(war_path), "%s\\DATA\\DATA.WAR", argv[1]);
        snprintf(opl_path, sizeof(opl_path), "%s\\DRIVERS\\WARCRAFT.OPL",
                 argv[1]);
        war = war_read_file(war_path, &war_size);
        if (!check(war != NULL, "read DATA.WAR for audio/music tests")) {
            return 1;
        }
        _putenv("WAR_NATIVE_MUSIC_OPL=1");
        war_music_init(opl_path);
        _putenv("WAR_NATIVE_MUSIC_OPL=");
        if (!check(war_music_play_resource(war, war_size, 0x1fu, 1) &&
                       war_music_active_track() == 0x1f,
                   "menu xmidi track loads and activates")) {
            free(war);
            return 1;
        }
        memset(buf, 0, sizeof(buf));
        war_music_render(buf, 512, 22050, 0);
        for (i = 0; i < 512; i++) {
            if (buf[i] != 0) {
                silent = 0;
                break;
            }
        }
        war_music_render(buf, 512, 22050, 80);
        for (i = 0; i < 512; i++) {
            if (buf[i] != 0) {
                nonzero = 1;
                break;
            }
        }
        if (!check(silent && nonzero,
                   "xmidi synth is silent at 0 pct and generates audio at 80 pct")) {
            war_music_shutdown();
            free(war);
            return 1;
        }
        if (!check(war_music_play_resource(war, war_size, 0x11u, 1) &&
                       war_music_active_track() == 0x11,
                   "gameplay xmidi track loads")) {
            war_music_shutdown();
            free(war);
            return 1;
        }
        war_music_shutdown();
        free(war);

        war_sim_init(&snd_sim, 1);
        snd_sim.count = 2;
        snd_sim.units[0].active = 1;
        snd_sim.units[0].owner = 0;
        snd_sim.units[0].type = 0;
        snd_sim.units[0].tx = 10;
        snd_sim.units[0].ty = 10;
        snd_sim.units[0].px = 10 * 16;
        snd_sim.units[0].py = 10 * 16;
        snd_sim.units[0].hp = 60;
        snd_sim.units[1].active = 1;
        snd_sim.units[1].owner = 2;
        snd_sim.units[1].type = 1;
        snd_sim.units[1].tx = 11;
        snd_sim.units[1].ty = 10;
        snd_sim.units[1].px = 11 * 16;
        snd_sim.units[1].py = 10 * 16;
        snd_sim.units[1].hp = 5;
        sel[0] = 0;
        war_sim_select(&snd_sim, sel, 1);
        war_sim_order(&snd_sim, 11, 10, 2, WAR_ORDER_ATTACK);
        war_sim_tick(&snd_sim);
        if (!check(snd_sim.sound_event_count >= 2 &&
                       snd_sim.sound_events[0].kind == WAR_SND_ATTACK,
                   "combat emits attack and death sound events") ||
            !check(snd_sim.dead_men[2] == 1 && snd_sim.dead_men[0] == 0,
                   "combat kill increments dead_men counter")) {
            return 1;
        }
    }

    {
        WarScore end_score;
        WarSim end_sim;
        int32_t targets[13];
        char fmt[32];
        char war_path[1024];
        char win1_path[1024];
        char win2_path[1024];
        char lose1_path[1024];
        unsigned char *war;
        size_t war_size = 0;
        unsigned char *pal;
        size_t pal_size = 0;
        WarBitmap bmp;
        WarDialog dlg;
        WarFlicClip clip1;
        WarFlicClip clip2;

        war_score_format_number(0, fmt, sizeof(fmt));
        if (!check(strcmp(fmt, "0") == 0, "format number 0")) {
            return 1;
        }
        war_score_format_number(1250, fmt, sizeof(fmt));
        if (!check(strcmp(fmt, "1,250") == 0, "format number 1,250")) {
            return 1;
        }
        war_score_format_number(1000000, fmt, sizeof(fmt));
        if (!check(strcmp(fmt, "1,000,000") == 0, "format number 1,000,000")) {
            return 1;
        }

        war_score_init(&end_score, 0x77);
        war_score_apply_end_bonus(&end_score, 1);
        if (!check(end_score.player[0] == 850 && end_score.pool == 1950,
                   "score end bonus victory")) {
            return 1;
        }
        war_score_apply_end_bonus(&end_score, 0);
        if (!check(end_score.player[0] == 900 && end_score.pool == 1900,
                   "score end bonus defeat")) {
            return 1;
        }

        war_sim_init(&end_sim, 1);
        end_sim.count = 4;
        end_sim.units[0].active = 1;
        end_sim.units[0].owner = 0;
        end_sim.units[0].type = 0;
        end_sim.units[1].active = 1;
        end_sim.units[1].owner = 0;
        end_sim.units[1].type = 0x28;
        end_sim.units[2].active = 1;
        end_sim.units[2].owner = 2;
        end_sim.units[2].type = 1;
        end_sim.units[3].active = 1;
        end_sim.units[3].owner = 2;
        end_sim.units[3].type = 0x29;
        end_sim.dead_men[0] = 2;
        end_sim.dead_men[2] = 5;
        end_sim.dead_buildings[0] = 1;
        end_sim.dead_buildings[2] = 3;
        end_sim.harvested_gold[0] = 1400;
        end_sim.harvested_gold[2] = 800;
        end_sim.harvested_lumber[0] = 600;
        end_sim.harvested_lumber[2] = 300;
        war_score_compute_end_targets(&end_sim, &end_score, targets);
        if (!check(targets[0] == 5 && targets[1] == 2 &&
                       targets[2] == 3 && targets[3] == 6 &&
                       targets[4] == 3 && targets[5] == 1 &&
                       targets[6] == 2 && targets[7] == 4 &&
                       targets[8] == 1400 && targets[9] == 800 &&
                       targets[10] == 600 && targets[11] == 300 &&
                       targets[12] == 900,
                   "end screen targets compute all 13 stats")) {
            return 1;
        }

        snprintf(war_path, sizeof(war_path), "%s\\DATA\\DATA.WAR", argv[1]);
        war = war_read_file(war_path, &war_size);
        if (!check(war != NULL, "read DATA.WAR for end screen tests")) {
            return 1;
        }
        if (!check(war_dialog_load(war, war_size, 0x1d4u, &dlg) &&
                       dlg.count == 2 && dlg.items[0].code == 0 &&
                       dlg.items[1].code == 1,
                   "victory dialog 0x1d4 loads")) {
            war_dialog_free(&dlg);
            free(war);
            return 1;
        }
        war_dialog_free(&dlg);
        if (!check(war_dialog_load(war, war_size, 0x176u, &dlg) &&
                       dlg.count == 1 && dlg.items[0].code == 0,
                   "defeat dialog 0x176 loads")) {
            war_dialog_free(&dlg);
            free(war);
            return 1;
        }
        war_dialog_free(&dlg);
        if (!check(war_bitmap_load(&bmp, war, war_size, 0x19du) &&
                       bmp.w == 320 && bmp.h == 200,
                   "end screen human backdrop 0x19d loads")) {
            war_bitmap_free(&bmp);
            free(war);
            return 1;
        }
        war_bitmap_free(&bmp);
        if (!check(war_bitmap_load(&bmp, war, war_size, 0x1a5u) &&
                       bmp.w == 92 && bmp.h == 23,
                   "end screen victory banner 0x1a5 loads")) {
            war_bitmap_free(&bmp);
            free(war);
            return 1;
        }
        war_bitmap_free(&bmp);
        if (!check(war_bitmap_load(&bmp, war, war_size, 0x1a6u) &&
                       bmp.w == 79 && bmp.h == 19,
                   "end screen defeat banner 0x1a6 loads")) {
            war_bitmap_free(&bmp);
            free(war);
            return 1;
        }
        war_bitmap_free(&bmp);
        pal = war_load_resource(war, war_size, 0x19fu, &pal_size);
        if (!check(pal != NULL && pal_size >= WAR_PALETTE_SIZE,
                   "end screen palette 0x19f loads")) {
            free(pal);
            free(war);
            return 1;
        }
        snprintf(win1_path, sizeof(win1_path), "%s\\DATA\\WIN1.WAR", argv[1]);
        snprintf(win2_path, sizeof(win2_path), "%s\\DATA\\WIN2.WAR", argv[1]);
        snprintf(lose1_path, sizeof(lose1_path), "%s\\DATA\\LOSE1.WAR", argv[1]);
        if (!check(war_flic_load_clip_ex(&clip1, win1_path, pal, 0xcfu) &&
                       clip1.count > 0 && clip1.frames[0].width == 184 &&
                       clip1.frames[0].height == 112 &&
                       memcmp(clip1.frames[0].palette + 0xf3 * 3,
                              pal + 0xf3 * 3, 9) == 0,
                   "WIN1.WAR loads and preserves 0xd0..0xff palette")) {
            war_flic_free_clip(&clip1);
            free(pal);
            free(war);
            return 1;
        }
        if (!check(war_flic_load_clip_ex(
                       &clip2, win2_path,
                       clip1.frames[clip1.count - 1].palette, 0xcfu) &&
                       clip2.count > 0,
                   "WIN2.WAR loads")) {
            war_flic_free_clip(&clip1);
            war_flic_free_clip(&clip2);
            free(pal);
            free(war);
            return 1;
        }
        war_flic_free_clip(&clip1);
        war_flic_free_clip(&clip2);
        if (!check(war_flic_load_clip_ex(&clip1, lose1_path, pal, 0xcfu) &&
                       clip1.count > 0 && clip1.frames[0].width == 184 &&
                       clip1.frames[0].height == 112,
                   "LOSE1.WAR loads")) {
            war_flic_free_clip(&clip1);
            free(pal);
            free(war);
            return 1;
        }
        war_flic_free_clip(&clip1);
        free(pal);
        {
            WarBitmap help_bmp;
            unsigned char *help_pal = NULL;
            size_t help_pal_size = 0;
            WarSession m2;
            WarGameplay gp;
            SDL_Event ev;
            WarInput inp;

            if (!check(war_bitmap_load(&help_bmp, war, war_size, 0x100u) &&
                           help_bmp.w == 320 && help_bmp.h == 200,
                       "help screen bitmap 0x100 loads")) {
                war_bitmap_free(&help_bmp);
                free(war);
                return 1;
            }
            war_bitmap_free(&help_bmp);
            help_pal = war_load_resource(war, war_size, 0x101u, &help_pal_size);
            if (!check(help_pal != NULL && help_pal_size >= WAR_PALETTE_SIZE,
                       "help screen palette 0x101 loads")) {
                free(help_pal);
                free(war);
                return 1;
            }
            free(help_pal);

            memset(&inp, 0, sizeof(inp));
            war_input_begin(&inp);
            memset(&ev, 0, sizeof(ev));
            ev.type = SDL_KEYDOWN;
            ev.key.keysym.sym = SDLK_F1;
            SDL_PushEvent(&ev);
            war_input_pump(&inp);
            if (!check(inp.help_key == 1, "f1 sets help_key")) {
                free(war);
                return 1;
            }
            war_input_begin(&inp);
            ev.key.keysym.sym = SDLK_F8;
            SDL_PushEvent(&ev);
            war_input_pump(&inp);
            if (!check(inp.score_page_key == 4, "f8 sets score_page_key 4")) {
                free(war);
                return 1;
            }

            if (!check(war_session_init(&m2, war, war_size, 0x7au, 0, 0) &&
                           strstr(m2.hud.objectives_text, "crush all") != NULL,
                       "mission 2 hud loads objective text")) {
                war_session_shutdown(&m2);
                free(war);
                return 1;
            }
            war_gameplay_enter(&gp, &m2, 1);
            m2.score.page = 3;
            war_controls_handle_click(&gp.controls, &gp, 20, 20, 0, 0, 0);
            if (!check(m2.score.page == 0,
                       "clicking score panel resets to minimap page 0")) {
                war_gameplay_leave(&gp);
                war_session_shutdown(&m2);
                free(war);
                return 1;
            }
            war_gameplay_leave(&gp);
            war_session_shutdown(&m2);

            {
                WarDialog dlg;
                WarCustomConfig cfg;
                WarSession cg;
                WarSession cg_loaded;
                unsigned int sc_id;
                unsigned char save_buf[16384];
                size_t save_len;
                int p0_th = 0;
                int p1_th = 0;
                int p0_peons = 0;
                int p0_grunts = 0;
                int p0_raiders = 0;
                int p0_units = 0;
                int p1_units = 0;
                int k;

                if (!check(war_dialog_load(war, war_size, 0x17fu, &dlg) &&
                               dlg.count == 5,
                           "dialog 0x17f loads 5 items")) {
                    war_dialog_free(&dlg);
                    free(war);
                    return 1;
                }
                war_dialog_free(&dlg);
                if (!check(war_dialog_load(war, war_size, 0x192u, &dlg) &&
                               dlg.count == 23,
                           "dialog 0x192 loads all 23 items")) {
                    war_dialog_free(&dlg);
                    free(war);
                    return 1;
                }
                war_dialog_free(&dlg);

                memset(&cfg, 0, sizeof(cfg));
                cfg.map_group = 0;
                cfg.map_index = 2;
                if (!check(war_custom_resolve_scenario(&cfg, 0x1234u) == 0xacu,
                           "custom resolve forest 3 -> 0xac")) {
                    free(war);
                    return 1;
                }
                cfg.map_group = 2;
                cfg.map_index = 6;
                if (!check(war_custom_resolve_scenario(&cfg, 0x1234u) == 0xbeu,
                           "custom resolve dungeon 7 -> 0xbe")) {
                    free(war);
                    return 1;
                }
                cfg.map_group = 3;
                cfg.map_index = 0;
                sc_id = war_custom_resolve_scenario(&cfg, 0x55aa1234u);
                if (!check(sc_id >= 0xaau && sc_id <= 0xb7u,
                           "custom resolve random town stays forest/swamp")) {
                    free(war);
                    return 1;
                }

                cfg.player_race = 1;
                cfg.enemy_race = 0;
                cfg.map_group = 0;
                cfg.map_index = 0;
                cfg.army[0] = 3; /* 2 Peons */
                cfg.army[1] = 2; /* 1 Grunt */
                cfg.army[2] = 0; /* Spearmen Off */
                cfg.army[3] = 2; /* 1 Raider */
                cfg.army[4] = 1;
                cfg.army[5] = 1;
                cfg.army[6] = 1;
                cfg.difficulty = WAR_AI_MEDIUM;
                cfg.seed = 0x11223344u;
                sc_id = war_custom_resolve_scenario(&cfg, cfg.seed);
                if (!check(war_session_init_custom(&cg, war, war_size, sc_id,
                                                   1, 0, &cfg),
                           "custom forest session init")) {
                    war_session_shutdown(&cg);
                    free(war);
                    return 1;
                }
                for (k = 0; k < cg.sim.count; k++) {
                    const WarSimUnit *u = &cg.sim.units[k];
                    if (!u->active) {
                        continue;
                    }
                    if (u->owner == 0) {
                        if (u->type == 0x29) p0_th++;
                        if (u->type == 0x03) p0_peons++;
                        if (u->type == 0x01) p0_grunts++;
                        if (u->type == 0x07) p0_raiders++;
                    } else if (u->owner == 1) {
                        p1_units++;
                        if (u->type == 0x28) p1_th++;
                    }
                }
                if (!check(cg.player_race == 1 && cg.enemy_race == 0 &&
                               cg.hud.race == 1 && p0_th == 1 && p1_th == 1 &&
                               p0_peons >= 2 && p0_grunts == 1 &&
                               p0_raiders == 1 && p1_units > 0 &&
                               !war_sim_can_train_type(&cg.sim, 0, 9) &&
                               war_mission_check(&cg.mission, &cg.sim) ==
                                   WAR_MISSION_NONE,
                           "custom forest spawns swapped races, army, single start & no autowin")) {
                    war_session_shutdown(&cg);
                    free(war);
                    return 1;
                }
                save_len = war_save_serialize(&cg, save_buf, sizeof(save_buf));
                if (!check(save_len > 0 &&
                               war_save_deserialize(&cg_loaded, war, war_size,
                                                    save_buf, save_len) &&
                               cg_loaded.player_race == 1 &&
                               cg_loaded.enemy_race == 0 &&
                               cg_loaded.hud.race == 1 &&
                               !war_sim_can_train_type(&cg_loaded.sim, 0, 9),
                           "custom game save roundtrip preserves races & unit mask")) {
                    war_session_shutdown(&cg_loaded);
                    war_session_shutdown(&cg);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&cg_loaded);
                war_session_shutdown(&cg);

                cfg.player_race = 0;
                cfg.enemy_race = 1;
                cfg.map_group = 2;
                cfg.map_index = 0;
                cfg.army[0] = 1; /* 0 Peasants */
                cfg.army[1] = 3; /* 2 Footmen */
                cfg.army[2] = 2; /* 1 Archer */
                cfg.army[3] = 1;
                cfg.army[4] = 1;
                cfg.army[5] = 1;
                cfg.army[6] = 1;
                sc_id = war_custom_resolve_scenario(&cfg, cfg.seed);
                if (!check(war_session_init_custom(&cg, war, war_size, sc_id,
                                                   1, 0, &cfg),
                           "custom dungeon session init")) {
                    war_session_shutdown(&cg);
                    free(war);
                    return 1;
                }
                p1_units = 0;
                for (k = 0; k < cg.sim.count; k++) {
                    const WarSimUnit *u = &cg.sim.units[k];
                    if (!u->active) continue;
                    if (u->owner == 0) p0_units++;
                    if (u->owner == 1) p1_units++;
                }
                if (!check(p0_units == 3 && p1_units == 22 &&
                               war_mission_check(&cg.mission, &cg.sim) ==
                                   WAR_MISSION_NONE,
                           "custom dungeon removes anchor worker and loads 22 monsters")) {
                    war_session_shutdown(&cg);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&cg);

                {
                    static WarSession host_s;
                    static WarSession client_s;
                    uint16_t h_sel[1];
                    uint16_t c_sel[1];
                    int h_bldg = -1;
                    int h_unit = -1;
                    int enemy_idx = -1;
                    int step;

                    if (!check(war_session_init_coop(&host_s, war, war_size,
                                                     0x7au, 0, 0x13572468u,
                                                     WAR_AI_MEDIUM, 1) &&
                                   war_session_init_coop(&client_s, war,
                                                         war_size, 0x7au, 1,
                                                         0x13572468u,
                                                         WAR_AI_MEDIUM, 1),
                               "co-op campaign 2-seat init")) {
                        war_session_shutdown(&host_s);
                        war_session_shutdown(&client_s);
                        free(war);
                        return 1;
                    }
                    for (k = 0; k < host_s.sim.count; k++) {
                        const WarSimUnit *u = &host_s.sim.units[k];
                        if (!u->active) continue;
                        if (u->owner == 0 && war_sim_is_building(u) && h_bldg < 0) {
                            h_bldg = k;
                        } else if (u->owner == 0 && !war_sim_is_building(u) &&
                                   h_unit < 0) {
                            h_unit = k;
                        } else if (u->owner == 1 && enemy_idx < 0) {
                            enemy_idx = k;
                        }
                    }
                    if (!check(h_bldg >= 0 && h_unit >= 0 && enemy_idx >= 0 &&
                                   host_s.sim.ai_enabled == 1 &&
                                   host_s.sim.coop_mode == 1 &&
                                   !war_gameplay_is_friendly(
                                       &host_s, &host_s.sim.units[enemy_idx]) &&
                                   !war_fog_visible(
                                       &host_s.fog, host_s.sim.units[enemy_idx].tx,
                                       host_s.sim.units[enemy_idx].ty, 0),
                               "co-op keeps AI active and enemy hidden/hostile")) {
                        war_session_shutdown(&host_s);
                        war_session_shutdown(&client_s);
                        free(war);
                        return 1;
                    }
                    h_sel[0] = (uint16_t)h_bldg;
                    c_sel[0] = (uint16_t)h_unit;
                    war_sim_select_for(&host_s.sim, 0, h_sel, 1);
                    war_packet_enqueue_selection(&host_s.packets, h_sel, 1);
                    war_sim_select_for(&client_s.sim, 1, c_sel, 1);
                    war_packet_enqueue_selection(&client_s.packets, c_sel, 1);
                    war_packet_enqueue_order(
                        &client_s.packets,
                        (int16_t)(client_s.sim.units[h_unit].tx + 1),
                        client_s.sim.units[h_unit].ty, 0, WAR_ORDER_MOVE);

                    for (step = 0; step < 30; step++) {
                        WarPacket unacked[WAR_PACKET_HISTORY_SIZE];
                        WarPacket sync_pkt;
                        int cnt;
                        int p;

                        cnt = war_packet_unacked_collect(
                            &host_s.packets, unacked, WAR_PACKET_HISTORY_SIZE);
                        for (p = 0; p < cnt; p++) {
                            war_packet_ingest_net(&client_s.packets,
                                                  unacked[p].data,
                                                  unacked[p].size);
                        }
                        war_packet_build_tick_sync(
                            &host_s.packets, host_s.sim.tick,
                            war_sim_checksum(&host_s.sim), &sync_pkt);
                        war_packet_ingest_net(&client_s.packets, sync_pkt.data,
                                              sync_pkt.size);

                        cnt = war_packet_unacked_collect(
                            &client_s.packets, unacked, WAR_PACKET_HISTORY_SIZE);
                        for (p = 0; p < cnt; p++) {
                            war_packet_ingest_net(&host_s.packets,
                                                  unacked[p].data,
                                                  unacked[p].size);
                        }
                        war_packet_build_tick_sync(
                            &client_s.packets, client_s.sim.tick,
                            war_sim_checksum(&client_s.sim), &sync_pkt);
                        war_packet_ingest_net(&host_s.packets, sync_pkt.data,
                                              sync_pkt.size);

                        if (war_packet_lockstep_can_advance(&host_s.packets,
                                                            host_s.sim.tick)) {
                            war_session_frame(&host_s);
                        }
                        if (war_packet_lockstep_can_advance(&client_s.packets,
                                                            client_s.sim.tick)) {
                            war_session_frame(&client_s);
                        }
                    }
                    if (!check(host_s.sim.tick == client_s.sim.tick &&
                                   host_s.sim.tick > 10 &&
                                   war_sim_checksum(&host_s.sim) ==
                                       war_sim_checksum(&client_s.sim) &&
                                   (host_s.sim.units[h_bldg].coop_selected_mask & 1u) != 0 &&
                                   (host_s.sim.units[h_unit].coop_selected_mask & 2u) != 0 &&
                                   (client_s.sim.units[h_bldg].coop_selected_mask & 1u) != 0 &&
                                   (client_s.sim.units[h_unit].coop_selected_mask & 2u) != 0,
                               "co-op lockstep keeps checksum & 2-seat selections synced")) {
                        war_session_shutdown(&host_s);
                        war_session_shutdown(&client_s);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&host_s);
                    war_session_shutdown(&client_s);

                    if (!check(war_session_init_coop(&host_s, war, war_size,
                                                     0x8eu, 0, 1u,
                                                     WAR_AI_CLASSIC, 0) &&
                                   war_session_init_coop(&client_s, war,
                                                         war_size, 0x8du, 1, 1u,
                                                         WAR_AI_CLASSIC, 0),
                               "co-op supports final orc and human campaign missions")) {
                        war_session_shutdown(&host_s);
                        war_session_shutdown(&client_s);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&host_s);
                    war_session_shutdown(&client_s);
                }

                {
                    WarLanConfig lcfg;
                    static WarSession lan_h;
                    static WarSession lan_c;
                    static WarSession lan_saved;
                    unsigned char lbuf[16384];
                    size_t llen;
                    unsigned int sc_id;
                    int th_count[4] = {0, 0, 0, 0};
                    int p2_idx = -1;
                    int ai_idx = -1;
                    int step;

                    memset(&lcfg, 0, sizeof(lcfg));
                    lcfg.map_group = 0;
                    lcfg.map_index = 0;
                    if (!check(war_lan_resolve_scenario(&lcfg, 1u) == 0x95u,
                               "lan resolve forest 1 -> 0x95")) {
                        free(war);
                        return 1;
                    }
                    lcfg.map_group = 2;
                    lcfg.map_index = 0;
                    if (!check(war_lan_resolve_scenario(&lcfg, 1u) == 0xa3u,
                               "lan resolve dungeon 1 -> 0xa3")) {
                        free(war);
                        return 1;
                    }
                    lcfg.map_group = 3;
                    lcfg.map_index = 0;
                    sc_id = war_lan_resolve_scenario(&lcfg, 0xabcdef01u);
                    if (!check(sc_id >= 0x95u && sc_id <= 0xa2u,
                               "lan resolve random town -> 0x95..0xa2")) {
                        free(war);
                        return 1;
                    }

                    lcfg.active[0] = 1;
                    lcfg.active[1] = 1;
                    lcfg.active[2] = 1;
                    lcfg.active[3] = 1;
                    lcfg.is_ai[0] = 0;
                    lcfg.is_ai[1] = 0;
                    lcfg.is_ai[2] = 1;
                    lcfg.is_ai[3] = 1;
                    lcfg.race[0] = 0;
                    lcfg.race[1] = 0;
                    lcfg.race[2] = 1;
                    lcfg.race[3] = 1;
                    lcfg.team[0] = 0;
                    lcfg.team[1] = 0;
                    lcfg.team[2] = 1;
                    lcfg.team[3] = 1;
                    lcfg.army[0] = 3;
                    lcfg.army[1] = 2;
                    lcfg.army[2] = 1;
                    lcfg.army[3] = 1;
                    lcfg.army[4] = 1;
                    lcfg.army[5] = 1;
                    lcfg.army[6] = 1;
                    lcfg.map_group = 0;
                    lcfg.map_index = 0;
                    lcfg.difficulty = WAR_AI_HARD;
                    lcfg.seed = 0x24681357u;
                    sc_id = war_lan_resolve_scenario(&lcfg, lcfg.seed);

                    if (!check(war_session_init_lan(&lan_h, war, war_size,
                                                    sc_id, 0, &lcfg, 1) &&
                                   war_session_init_lan(&lan_c, war, war_size,
                                                        sc_id, 1, &lcfg, 1),
                               "lan 2v2 team skirmish init")) {
                        war_session_shutdown(&lan_h);
                        war_session_shutdown(&lan_c);
                        free(war);
                        return 1;
                    }
                    for (k = 0; k < lan_h.sim.count; k++) {
                        const WarSimUnit *u = &lan_h.sim.units[k];
                        if (!u->active || u->owner >= 4) continue;
                        if (u->type == 0x28 || u->type == 0x29) {
                            th_count[u->owner]++;
                        }
                        if (u->owner == 1 && p2_idx < 0) p2_idx = k;
                        if (u->owner == 2 && ai_idx < 0) ai_idx = k;
                    }
                    if (!check(th_count[0] == 1 && th_count[1] == 1 &&
                                   th_count[2] == 1 && th_count[3] == 1 &&
                                   lan_h.sim.ai_player_mask == 0x0cu &&
                                   lan_h.sim.ai_difficulty == WAR_AI_HARD &&
                                   war_sim_are_allies(&lan_h.sim, 0, 1) &&
                                   !war_sim_are_allies(&lan_h.sim, 0, 2) &&
                                   p2_idx >= 0 && ai_idx >= 0 &&
                                   war_gameplay_is_friendly(
                                       &lan_h, &lan_h.sim.units[p2_idx]) &&
                                   !war_gameplay_is_controllable(
                                       &lan_h, &lan_h.sim.units[p2_idx]) &&
                                   !war_gameplay_is_friendly(
                                       &lan_h, &lan_h.sim.units[ai_idx]) &&
                                   war_fog_visible(&lan_h.fog,
                                                   lan_h.sim.units[p2_idx].tx,
                                                   lan_h.sim.units[p2_idx].ty,
                                                   0) &&
                                   !war_fog_visible(&lan_h.fog,
                                                    lan_h.sim.units[ai_idx].tx,
                                                    lan_h.sim.units[ai_idx].ty,
                                                    0) &&
                                   war_mission_check(&lan_h.mission,
                                                     &lan_h.sim) ==
                                       WAR_MISSION_NONE,
                               "lan 2v2 spawns 4 bases, allies share vision, AI hidden & active")) {
                        war_session_shutdown(&lan_h);
                        war_session_shutdown(&lan_c);
                        free(war);
                        return 1;
                    }
                    for (step = 0; step < 30; step++) {
                        WarPacket sync_pkt;

                        war_packet_build_tick_sync(
                            &lan_h.packets, lan_h.sim.tick,
                            war_sim_checksum(&lan_h.sim), &sync_pkt);
                        war_packet_ingest_net(&lan_c.packets, sync_pkt.data,
                                              sync_pkt.size);
                        war_packet_build_tick_sync(
                            &lan_c.packets, lan_c.sim.tick,
                            war_sim_checksum(&lan_c.sim), &sync_pkt);
                        war_packet_ingest_net(&lan_h.packets, sync_pkt.data,
                                              sync_pkt.size);
                        if (war_packet_lockstep_can_advance(&lan_h.packets,
                                                            lan_h.sim.tick)) {
                            war_session_frame(&lan_h);
                        }
                        if (war_packet_lockstep_can_advance(&lan_c.packets,
                                                            lan_c.sim.tick)) {
                            war_session_frame(&lan_c);
                        }
                    }
                    if (!check(lan_h.sim.tick == lan_c.sim.tick &&
                                   war_sim_checksum(&lan_h.sim) ==
                                       war_sim_checksum(&lan_c.sim),
                               "lan 2v2 lockstep checksums match")) {
                        war_session_shutdown(&lan_h);
                        war_session_shutdown(&lan_c);
                        free(war);
                        return 1;
                    }
                    llen = war_save_serialize(&lan_c, lbuf, sizeof(lbuf));
                    if (!check(llen > 0 &&
                                   war_save_deserialize(&lan_saved, war,
                                                        war_size, lbuf, llen) &&
                                   lan_saved.sim.lan_mode == 1 &&
                                   lan_saved.fog_owner == 1 &&
                                   war_sim_are_allies(&lan_saved.sim, 0, 1) &&
                                   !war_sim_are_allies(&lan_saved.sim, 0, 2),
                               "lan 2v2 save roundtrip preserves teams & seat")) {
                        war_session_shutdown(&lan_saved);
                        war_session_shutdown(&lan_h);
                        war_session_shutdown(&lan_c);
                        free(war);
                        return 1;
                    }
                    if (!check(lan_h.fog.viewer_owner == 0 &&
                                   lan_c.fog.viewer_owner == 1 &&
                                   war_fog_visible(&lan_h.fog,
                                                   lan_h.sim.units[p2_idx].tx,
                                                   lan_h.sim.units[p2_idx].ty,
                                                   0) &&
                                   war_fog_visible(&lan_c.fog,
                                                   lan_c.sim.units[p2_idx].tx,
                                                   lan_c.sim.units[p2_idx].ty,
                                                   1) &&
                                   (lan_c.fog.map[lan_c.sim.units[p2_idx].ty * 64 +
                                                  lan_c.sim.units[p2_idx].tx] &
                                    0x1f00u) == 0,
                               "lan player 2 fog viewer_owner reveals own and allied bases")) {
                        war_session_shutdown(&lan_saved);
                        war_session_shutdown(&lan_h);
                        war_session_shutdown(&lan_c);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&lan_saved);
                    war_session_shutdown(&lan_h);
                    war_session_shutdown(&lan_c);
                }
            }
        }
        {
            char save_dir[1024];
            char slot_path[1024];
            static WarSession src_s;
            static WarSession dst_s;
            static uint8_t blob[65536];
            size_t blob_len = 0;
            WarLanConfig cfg4 = {
                {1, 1, 1, 0},
                {0, 0, 1, 1},
                {0, 1, 1, 1},
                {0, 0, 1, 0},
                {3, 2, 1, 1, 1, 1, 1},
                0,
                0,
                WAR_AI_CLASSIC,
                0x99887766u,
                {0, 0, 0, 0}
            };
            unsigned int sc4 = war_lan_resolve_scenario(&cfg4, cfg4.seed);

            snprintf(save_dir, sizeof(save_dir), "%s\\..\\..\\saves", argv[1]);
            memset(&src_s, 0, sizeof(src_s));
            memset(&dst_s, 0, sizeof(dst_s));
            if (!check(war_slot_path(slot_path, sizeof(slot_path), save_dir, 6) &&
                           war_session_init_lan(&src_s, war, war_size, sc4, 0,
                                                &cfg4, 1),
                       "stage4 lan slot init")) {
                war_session_shutdown(&src_s);
                free(war);
                return 1;
            }
            src_s.terrain.tiles[100] = 0x1234u;
            src_s.terrain.flags[100] = 0x0040u;
            src_s.fog.map[100] = 0x0000u;
            if (!check(war_slot_write(&src_s, slot_path, "LAN FOREST") &&
                           war_slot_load(&dst_s, war, war_size, slot_path) &&
                           dst_s.terrain.tiles[100] == 0x1234u &&
                           dst_s.terrain.flags[100] == 0x0040u &&
                           (dst_s.fog.map[100] & 0x001fu) == 0 &&
                           dst_s.sim.lan_mode == 1 &&
                           dst_s.lan_races[0] == 0 &&
                           dst_s.lan_races[1] == 1 &&
                           dst_s.lan_active[0] == 1 &&
                           dst_s.lan_active[1] == 1,
                       "stage4 slot roundtrip preserves terrain fog and lan races")) {
                remove(slot_path);
                war_session_shutdown(&dst_s);
                war_session_shutdown(&src_s);
                free(war);
                return 1;
            }
            war_session_shutdown(&dst_s);
            memset(&dst_s, 0, sizeof(dst_s));
            war_audio_play_music(war, war_size, 0x1fu, 1);
            if (!check(war_slot_export_blob(slot_path, war, war_size, blob,
                                            sizeof(blob), &blob_len) &&
                           blob_len > 0 &&
                           war_audio_music_track() == 0x1f &&
                           war_save_deserialize(&dst_s, war, war_size, blob,
                                                blob_len) &&
                           dst_s.terrain.tiles[100] == 0x1234u &&
                           (dst_s.fog.map[100] & 0x001fu) == 0 &&
                           dst_s.lan_races[1] == 1,
                       "stage4 slot export blob preserves terrain fog and lan races")) {
                remove(slot_path);
                war_session_shutdown(&dst_s);
                war_session_shutdown(&src_s);
                free(war);
                return 1;
            }
            {
                WarScore p2_score;
                int32_t p2_targets[13];

                src_s.sim.lan_mode = 1;
                src_s.sim.team[0] = 0;
                src_s.sim.team[1] = 1;
                src_s.sim.dead_men[0] = 4;
                src_s.sim.dead_men[1] = 2;
                src_s.sim.harvested_gold[0] = 300;
                src_s.sim.harvested_gold[1] = 900;
                src_s.sim.harvested_lumber[1] = 450;
                war_score_init(&p2_score, 0x77u);
                war_score_apply_end_bonus_for(&p2_score, 1, 1);
                war_score_compute_end_targets_for(&src_s.sim, &p2_score, 1,
                                                  p2_targets);
                if (!check(p2_targets[0] == 4 && p2_targets[1] == 2 &&
                               p2_targets[8] == 900 && p2_targets[9] == 300 &&
                               p2_targets[10] == 450 &&
                               p2_targets[12] == 850 &&
                               strcmp(war_score_rank_for(&p2_score, 1, 1),
                                      "Slasher") == 0,
                           "lan player 2 score and endscreen targets use local owner")) {
                    remove(slot_path);
                    war_session_shutdown(&dst_s);
                    war_session_shutdown(&src_s);
                    free(war);
                    return 1;
                }
            }
            remove(slot_path);
            war_session_shutdown(&dst_s);
            war_session_shutdown(&src_s);
        }
        {
            static WarSession gp_sess;
            static WarGameplay gp;
            WarPacket taken;
            WarSim grp_sim;
            uint16_t grp_sel[4] = {0, 1, 2, 3};
            int k;

            /* 1. LAN scenario 0x95 gold mines default to 40000 gold */
            {
                WarLanConfig lcfg;
                int mine_found = 0;

                memset(&lcfg, 0, sizeof(lcfg));
                lcfg.active[0] = 1;
                lcfg.active[1] = 1;
                lcfg.team[1] = 1;
                lcfg.seed = 42u;
                memset(&gp_sess, 0, sizeof(gp_sess));
                if (!check(war_session_init_lan(&gp_sess, war, war_size, 0x95u,
                                                0, &lcfg, 0),
                           "v0.1.1 lan 0x95 init")) {
                    return 1;
                }
                for (k = 0; k < gp_sess.sim.count; k++) {
                    if (gp_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                        mine_found = 1;
                        if (!check(gp_sess.sim.units[k].gold == 40000u,
                                   "v0.1.1 lan gold mine defaults to 40000 gold")) {
                            war_session_shutdown(&gp_sess);
                            free(war);
                            return 1;
                        }
                    }
                }
                if (!check(mine_found, "v0.1.1 lan 0x95 has gold mines")) {
                    war_session_shutdown(&gp_sess);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&gp_sess);
            }

            /* 2. Group move spreads 4 units onto distinct tiles */
            war_sim_init(&grp_sim, 1);
            grp_sim.count = 4;
            for (k = 0; k < 4; k++) {
                grp_sim.units[k].active = 1;
                grp_sim.units[k].owner = 0;
                grp_sim.units[k].type = 0;
                grp_sim.units[k].tx = (int16_t)(10 + k);
                grp_sim.units[k].ty = 10;
                grp_sim.units[k].px = (10 + k) * 16;
                grp_sim.units[k].py = 10 * 16;
                grp_sim.units[k].hp = 60;
            }
            war_sim_select(&grp_sim, grp_sel, 4);
            war_sim_order(&grp_sim, 20, 20, 0, WAR_ORDER_MOVE);
            for (k = 0; k < 400; k++) {
                war_sim_tick(&grp_sim);
            }
            {
                int overlap = 0;
                int a;
                int b;

                for (a = 0; a < 4; a++) {
                    for (b = a + 1; b < 4; b++) {
                        int32_t dpx = grp_sim.units[a].px - grp_sim.units[b].px;
                        int32_t dpy = grp_sim.units[a].py - grp_sim.units[b].py;

                        if (dpx < 0) {
                            dpx = -dpx;
                        }
                        if (dpy < 0) {
                            dpy = -dpy;
                        }
                        if (dpx < 8 && dpy < 8) {
                            overlap = 1;
                        }
                    }
                }
                if (!check(!overlap,
                           "v0.1.1 group move places units side by side (<=0.5 tile overlap)")) {
                    free(war);
                    return 1;
                }
            }

            /* 3. Units surround and damage enemy building (including when top-left is in fog) */
            memset(&gp_sess, 0, sizeof(gp_sess));
            memset(&gp, 0, sizeof(gp));
            war_packet_init(&gp_sess.packets);
            gp_sess.fog_owner = 0;
            gp_sess.scroll_x = 0;
            gp_sess.scroll_y = 0;
            gp_sess.sim.count = 4;
            for (k = 0; k < 3; k++) {
                gp_sess.sim.units[k].active = 1;
                gp_sess.sim.units[k].owner = 0;
                gp_sess.sim.units[k].type = 0;
                gp_sess.sim.units[k].tx = (int16_t)(10 + k);
                gp_sess.sim.units[k].ty = 9;
                gp_sess.sim.units[k].px = (10 + k) * 16;
                gp_sess.sim.units[k].py = 9 * 16;
                gp_sess.sim.units[k].hp = 60;
            }
            gp_sess.sim.units[3].active = 1;
            gp_sess.sim.units[3].owner = 1;
            gp_sess.sim.units[3].type = WAR_SIM_TOWN_HALL_TYPE;
            gp_sess.sim.units[3].tx = 10;
            gp_sess.sim.units[3].ty = 5;
            gp_sess.sim.units[3].px = 10 * 16;
            gp_sess.sim.units[3].py = 5 * 16;
            gp_sess.sim.units[3].hp = 1200;
            /* Only bottom-right tile (12,7) of 3x3 building is in sight; (10,5) is in fog */
            gp_sess.fog.visible[7 * WAR_MAP_SIZE + 12] = 1;
            gp_sess.fog.map[7 * WAR_MAP_SIZE + 12] = 0;
            gp.session = &gp_sess;
            war_sim_select(&gp_sess.sim, grp_sel, 3);
            if (!check(war_gameplay_find_command_target(&gp, 144 + 11 * 32,
                                                        24 + 6 * 32) == 3,
                       "v0.1.1 partially visible enemy building is attack target")) {
                free(war);
                return 1;
            }
            war_gameplay_issue_order(&gp, 144 + 11 * 32, 24 + 6 * 32);
            if (!check(war_packet_take(&gp_sess.packets, &taken) &&
                           taken.data[0] == WAR_PACKET_ORDER &&
                           taken.data[9] == WAR_ORDER_ATTACK &&
                           (taken.data[7] | (taken.data[8] << 8)) == 4,
                       "v0.1.1 right click on building sends attack order")) {
                free(war);
                return 1;
            }
            war_sim_order(&gp_sess.sim, 10, 5, 4, WAR_ORDER_ATTACK);
            for (k = 0; k < 200; k++) {
                war_sim_tick(&gp_sess.sim);
            }
            {
                int distinct = gp_sess.sim.units[0].tx != gp_sess.sim.units[1].tx ||
                               gp_sess.sim.units[0].ty != gp_sess.sim.units[1].ty;

                if (!check(gp_sess.sim.units[3].hp < 1200 && distinct,
                           "v0.1.1 multiple units surround and damage building")) {
                    free(war);
                    return 1;
                }
            }

            /* 4. Clicking explored gold mine selects it and blocks issuing orders */
            memset(&gp_sess, 0, sizeof(gp_sess));
            memset(&gp, 0, sizeof(gp));
            war_packet_init(&gp_sess.packets);
            gp_sess.fog_owner = 0;
            gp_sess.scroll_x = 0;
            gp_sess.scroll_y = 0;
            gp_sess.sim.count = 1;
            gp_sess.sim.units[0].active = 1;
            gp_sess.sim.units[0].owner = 4;
            gp_sess.sim.units[0].type = WAR_SIM_GOLD_MINE_TYPE;
            gp_sess.sim.units[0].tx = 5;
            gp_sess.sim.units[0].ty = 4;
            gp_sess.sim.units[0].px = 5 * 16;
            gp_sess.sim.units[0].py = 4 * 16;
            gp_sess.sim.units[0].gold = 3000;
            gp_sess.fog.map[4 * WAR_MAP_SIZE + 5] = 0;
            gp.session = &gp_sess;
            war_gameplay_selection_begin(&gp, 144 + 6 * 32, 24 + 5 * 32);
            war_gameplay_selection_finish(&gp);
            war_gameplay_issue_order(&gp, 144 + 2 * 32, 24 + 2 * 32);
            if (!check(gp_sess.sim.selected_count == 1 &&
                           gp_sess.sim.selected[0] == 0 &&
                           gp_sess.packets.count == 0,
                       "v0.1.1 clicking explored gold mine selects it without orders")) {
                free(war);
                return 1;
            }

            /* 5. Two workers auto-harvest until mine empties and collapses */
            war_sim_init(&grp_sim, 2);
            grp_sim.count = 4;
            grp_sim.units[0].active = 1;
            grp_sim.units[0].owner = 0;
            grp_sim.units[0].type = 3;
            grp_sim.units[0].tx = 12;
            grp_sim.units[0].ty = 12;
            grp_sim.units[0].px = 12 * 16;
            grp_sim.units[0].py = 12 * 16;
            grp_sim.units[0].hp = 40;
            grp_sim.units[1].active = 1;
            grp_sim.units[1].owner = 0;
            grp_sim.units[1].type = 3;
            grp_sim.units[1].tx = 13;
            grp_sim.units[1].ty = 12;
            grp_sim.units[1].px = 13 * 16;
            grp_sim.units[1].py = 12 * 16;
            grp_sim.units[1].hp = 40;
            grp_sim.units[2].active = 1;
            grp_sim.units[2].owner = 0;
            grp_sim.units[2].type = WAR_SIM_TOWN_HALL_TYPE_ALT;
            grp_sim.units[2].tx = 5;
            grp_sim.units[2].ty = 10;
            grp_sim.units[2].px = 5 * 16;
            grp_sim.units[2].py = 10 * 16;
            grp_sim.units[2].hp = 1200;
            grp_sim.units[3].active = 1;
            grp_sim.units[3].owner = 4;
            grp_sim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
            grp_sim.units[3].tx = 12;
            grp_sim.units[3].ty = 8;
            grp_sim.units[3].px = 12 * 16;
            grp_sim.units[3].py = 8 * 16;
            grp_sim.units[3].gold = 400;
            war_sim_select(&grp_sim, grp_sel, 2);
            war_sim_order(&grp_sim, 12, 8, 4, WAR_ORDER_HARVEST);
            for (k = 0; k < 2500; k++) {
                war_sim_tick(&grp_sim);
            }
            if (!check(grp_sim.units[2].gold == 400 &&
                           !grp_sim.units[3].active &&
                           grp_sim.units[0].order == WAR_ORDER_IDLE &&
                           grp_sim.units[1].order == WAR_ORDER_IDLE,
                       "v0.1.1 two workers auto-harvest full mine until collapse")) {
                free(war);
                return 1;
            }

            /* 6. Control groups prune dead units and ignore non-controllable units */
            memset(&gp_sess, 0, sizeof(gp_sess));
            memset(&gp, 0, sizeof(gp));
            war_packet_init(&gp_sess.packets);
            gp_sess.fog_owner = 0;
            gp_sess.sim.count = 3;
            gp_sess.sim.units[0].active = 1;
            gp_sess.sim.units[0].owner = 0;
            gp_sess.sim.units[0].type = 0;
            gp_sess.sim.units[1].active = 1;
            gp_sess.sim.units[1].owner = 0;
            gp_sess.sim.units[1].type = 0;
            gp_sess.sim.units[2].active = 1;
            gp_sess.sim.units[2].owner = 4;
            gp_sess.sim.units[2].type = WAR_SIM_GOLD_MINE_TYPE;
            gp.session = &gp_sess;
            war_controls_init(&gp.controls, war_controls_new_rules());
            war_sim_select(&gp_sess.sim, grp_sel, 2);
            war_controls_handle_key(&gp.controls, &gp, '1', 1);
            gp_sess.sim.units[0].active = 0;
            war_sim_select(&gp_sess.sim, &grp_sel[2], 1);
            war_controls_handle_click(&gp.controls, &gp, 12, 20, 1, 0, 0);
            if (!check(gp_sess.packets.count == 0,
                       "minimap right-click ignores non-controllable mine")) {
                free(war);
                return 1;
            }
            war_controls_handle_key(&gp.controls, &gp, '1', 0);
            if (!check(gp_sess.sim.selected_count == 1 &&
                           gp_sess.sim.selected[0] == 1 &&
                           gp.controls.group_counts[0] == 1,
                       "control group prunes dead unit on recall")) {
                free(war);
                return 1;
            }
            gp_sess.sim.units[1].active = 0;
            gp_sess.sim.units[0].active = 1;
            war_sim_select(&gp_sess.sim, &grp_sel[0], 1);
            war_controls_handle_key(&gp.controls, &gp, '1', 0);
            if (!check(gp_sess.sim.selected_count == 1 &&
                           gp_sess.sim.selected[0] == 0,
                       "empty dead control group keeps current selection")) {
                free(war);
                return 1;
            }

            /* 7. Held arrow keys scroll continuously in gameplay */
            {
                WarInput arrow_in;
                SDL_Event aev;
                int start_x;
                int f;

                memset(&gp_sess, 0, sizeof(gp_sess));
                if (!check(war_session_init(&gp_sess, war, war_size, 0x78u, 0,
                                            0),
                           "held arrow session init")) {
                    free(war);
                    return 1;
                }
                war_gameplay_enter(&gp, &gp_sess, 1);
                start_x = gp_sess.scroll_x;
                memset(&arrow_in, 0, sizeof(arrow_in));
                memset(&aev, 0, sizeof(aev));
                aev.type = SDL_KEYDOWN;
                aev.key.keysym.sym = SDLK_LEFT;
                SDL_PushEvent(&aev);
                war_input_begin(&arrow_in);
                war_input_pump(&arrow_in);
                for (f = 0; f < 6; f++) {
                    if (f > 0) {
                        war_input_begin(&arrow_in);
                        war_input_pump(&arrow_in);
                    }
                    war_gameplay_update(&gp, &arrow_in, 320, 200, 640, 400);
                }
                if (!check(gp_sess.scroll_x <= start_x - 2,
                           "held left arrow key scrolls continuously")) {
                    war_gameplay_leave(&gp);
                    war_session_shutdown(&gp_sess);
                    free(war);
                    return 1;
                }
                memset(&aev, 0, sizeof(aev));
                aev.type = SDL_KEYUP;
                aev.key.keysym.sym = SDLK_LEFT;
                SDL_PushEvent(&aev);
                war_input_begin(&arrow_in);
                war_input_pump(&arrow_in);
                if (!check(arrow_in.arrow_left == 0,
                           "arrow keyup stops held scroll")) {
                    war_gameplay_leave(&gp);
                    war_session_shutdown(&gp_sess);
                    free(war);
                    return 1;
                }
                war_gameplay_leave(&gp);
                war_session_shutdown(&gp_sess);
            }

            /* 8. Co-op campaign mines scale to >= 10000 gold */
            {
                WarSession coop_m;
                int mine_ok = 0;

                memset(&coop_m, 0, sizeof(coop_m));
                if (!check(war_session_init_coop(&coop_m, war, war_size, 0x78u,
                                                 0, 1u, WAR_AI_CLASSIC, 0),
                           "coop mine scale session init")) {
                    free(war);
                    return 1;
                }
                for (k = 0; k < coop_m.sim.count; k++) {
                    if (coop_m.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                        mine_ok = 1;
                        if (!check(coop_m.sim.units[k].gold >= 10000u,
                                   "coop campaign gold mines have >= 10000 gold")) {
                            war_session_shutdown(&coop_m);
                            free(war);
                            return 1;
                        }
                    }
                }
                if (!check(mine_ok, "coop 0x78 has gold mines")) {
                    war_session_shutdown(&coop_m);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&coop_m);
            }

            /* 9. Mission 1 victory requires 6 completed farms + 1 barracks */
            {
                WarMission m1;
                WarSim msim;

                war_sim_init(&msim, 1);
                war_mission_init(&m1, WAR_OBJECTIVE_SURVIVE, 0, 500);
                msim.count = 8;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = WAR_SIM_TOWN_HALL_TYPE;
                for (k = 1; k <= 6; k++) {
                    msim.units[k].active = 1;
                    msim.units[k].owner = 0;
                    msim.units[k].type = 0x20;
                }
                msim.units[7].active = 1;
                msim.units[7].owner = 0;
                msim.units[7].type = 0x22;
                msim.units[6].under_construction = 1;
                if (!check(war_mission_check(&m1, &msim) == WAR_MISSION_NONE,
                           "mission 1 pending while 6th farm is under construction")) {
                    free(war);
                    return 1;
                }
                msim.units[6].under_construction = 0;
                if (!check(war_mission_check(&m1, &msim) == WAR_MISSION_VICTORY,
                           "mission 1 victory with 6 farms and 1 barracks")) {
                    free(war);
                    return 1;
                }
            }

            /* 10. Missions 4 (0x7d), 6 (0x82), 8 (0x86) objective variants */
            {
                WarMission mx;
                WarSim msim;
                uint16_t flags[WAR_MAP_TILES];

                memset(flags, 0, sizeof(flags));
                flags[3 * 64 + 54] = 0x0020u;
                war_sim_init(&msim, 1);
                msim.terrain_flags = flags;
                msim.count = 2;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = 0;
                msim.units[0].tx = 40;
                msim.units[0].ty = 6;
                msim.units[1].active = 1;
                msim.units[1].owner = 4;
                msim.units[1].type = 0x0f; /* Lothar */
                msim.units[1].tx = 41;
                msim.units[1].ty = 6;
                war_mission_init(&mx, 0x0004u, 0, 0);
                war_sim_tick(&msim);
                if (!check(msim.units[1].owner == 0 &&
                               war_mission_check(&mx, &msim) == WAR_MISSION_NONE,
                           "mission 4 rescues neutral lothar before escape")) {
                    free(war);
                    return 1;
                }
                msim.units[1].tx = 54;
                msim.units[1].ty = 3;
                if (!check(war_mission_check(&mx, &msim) == WAR_MISSION_VICTORY,
                           "mission 4 victory when lothar reaches escape zone")) {
                    free(war);
                    return 1;
                }

                /* 0x82: save 1 enemy tower (0x0012) */
                war_sim_init(&msim, 1);
                msim.count = 3;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = 0;
                msim.units[1].active = 1;
                msim.units[1].owner = 1;
                msim.units[1].type = 0x26; /* tower */
                msim.units[2].active = 1;
                msim.units[2].owner = 1;
                msim.units[2].type = 0; /* enemy footman */
                war_mission_init(&mx, 0x0012u, 0, 0);
                if (!check(war_mission_check(&mx, &msim) == WAR_MISSION_NONE,
                           "mission 6 pending while enemy men alive")) {
                    free(war);
                    return 1;
                }
                msim.units[2].active = 0;
                if (!check(war_mission_check(&mx, &msim) == WAR_MISSION_VICTORY,
                           "mission 6 victory with 1 enemy tower saved")) {
                    free(war);
                    return 1;
                }

                /* 0x86: rescue garona + wipe enemies + reach escape zone */
                war_sim_init(&msim, 1);
                msim.terrain_flags = flags;
                msim.count = 2;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = 1;
                msim.units[1].active = 1;
                msim.units[1].owner = 0;
                msim.units[1].type = 0x12; /* Garona */
                msim.units[1].tx = 10;
                msim.units[1].ty = 10;
                war_mission_init(&mx, 0x0006u, 0, 0);
                if (!check(war_mission_check(&mx, &msim) == WAR_MISSION_NONE,
                           "mission 8 pending until garona reaches escape")) {
                    free(war);
                    return 1;
                }
                msim.units[1].tx = 54;
                msim.units[1].ty = 3;
                if (!check(war_mission_check(&mx, &msim) == WAR_MISSION_VICTORY,
                           "mission 8 victory when enemies dead and garona escaped")) {
                    free(war);
                    return 1;
                }
            }

            /* 11. Auto-harvesting workers immediately stop harvest and build */
            {
                WarSim bsim;
                uint16_t bsel[2] = {0, 1};

                war_sim_init(&bsim, 1);
                bsim.count = 3;
                bsim.units[0].active = 1;
                bsim.units[0].owner = 0;
                bsim.units[0].type = 3;
                bsim.units[0].tx = 10;
                bsim.units[0].ty = 10;
                bsim.units[0].px = 10 * 16;
                bsim.units[0].py = 10 * 16;
                bsim.units[0].order = WAR_ORDER_HARVEST;
                bsim.units[0].harvest_flags = WAR_HARVEST_GOLD;
                bsim.units[1].active = 1;
                bsim.units[1].owner = 0;
                bsim.units[1].type = 3;
                bsim.units[1].tx = 11;
                bsim.units[1].ty = 10;
                bsim.units[1].px = 11 * 16;
                bsim.units[1].py = 10 * 16;
                bsim.units[1].order = WAR_ORDER_HARVEST;
                bsim.units[1].harvest_flags = WAR_HARVEST_LUMBER;
                bsim.units[2].active = 1;
                bsim.units[2].owner = 0;
                bsim.units[2].type = WAR_SIM_TOWN_HALL_TYPE_ALT;
                bsim.units[2].tx = 5;
                bsim.units[2].ty = 10;
                bsim.units[2].px = 5 * 16;
                bsim.units[2].py = 10 * 16;
                bsim.units[2].gold = 1000;
                bsim.lumber[0] = 500;
                war_sim_select(&bsim, bsel, 2);
                war_sim_order(&bsim, 10, 10,
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x21u),
                              WAR_ORDER_BUILD);
                if (!check(bsim.count == 4 && bsim.units[3].type == 0x21 &&
                               bsim.units[0].order == WAR_ORDER_REPAIR &&
                               bsim.units[1].order == WAR_ORDER_REPAIR &&
                               bsim.units[0].harvest_flags == WAR_HARVEST_NONE &&
                               bsim.units[1].harvest_flags == WAR_HARVEST_NONE,
                           "harvesting workers cancel harvest and build together")) {
                    free(war);
                    return 1;
                }
            }

            /* 12. Shift-queued build finishes current lumber cycle then builds */
            {
                static WarSession qsess;
                int qworker = -1;
                int qhall = -1;
                int qtree_x = -1;
                int qtree_y = -1;
                int qx;
                int qy;
                uint16_t qsel[1];
                int qtick;

                memset(&qsess, 0, sizeof(qsess));
                if (!check(war_session_init(&qsess, war, war_size, 0x78u, 0, 0),
                           "shift queue session init")) {
                    free(war);
                    return 1;
                }
                for (k = 0; k < qsess.sim.count; k++) {
                    const WarSimUnit *u = &qsess.sim.units[k];
                    if (u->active && u->owner == 0 && u->type == 3 && qworker < 0) {
                        qworker = k;
                    }
                    if (u->active && u->owner == 0 &&
                        u->type == WAR_SIM_TOWN_HALL_TYPE_ALT && qhall < 0) {
                        qhall = k;
                    }
                }
                for (qy = 0; qy < WAR_MAP_SIZE && qtree_x < 0; qy++) {
                    for (qx = 0; qx < WAR_MAP_SIZE; qx++) {
                        if (war_terrain_is_tree(&qsess.terrain, qx, qy) &&
                            abs(qx - qsess.sim.units[qhall].tx) <= 10 &&
                            abs(qy - qsess.sim.units[qhall].ty) <= 10) {
                            qtree_x = qx;
                            qtree_y = qy;
                            break;
                        }
                    }
                }
                qsess.sim.lumber[0] = 500;
                qsess.sim.units[qhall].gold = 1000;
                qsel[0] = (uint16_t)qworker;
                war_sim_select(&qsess.sim, qsel, 1);
                war_sim_order(&qsess.sim, (int16_t)qtree_x, (int16_t)qtree_y,
                              0, WAR_ORDER_HARVEST);
                war_sim_order(&qsess.sim,
                              (int16_t)(qsess.sim.units[qhall].tx + 4),
                              (int16_t)qsess.sim.units[qhall].ty,
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x21u),
                              (uint8_t)(WAR_ORDER_BUILD | WAR_ORDER_QUEUE_FLAG));
                if (!check(qsess.sim.units[qworker].order == WAR_ORDER_HARVEST &&
                               qsess.sim.units[qworker].order_queue_count == 1,
                           "shift-queued build preserves active harvest")) {
                    war_session_shutdown(&qsess);
                    free(war);
                    return 1;
                }
                for (qtick = 0; qtick < 1200; qtick++) {
                    war_sim_tick(&qsess.sim);
                    if (qsess.sim.harvested_lumber[0] == WAR_SIM_LUMBER_LOAD &&
                        qsess.sim.units[qworker].order == WAR_ORDER_REPAIR) {
                        break;
                    }
                }
                if (!check(qsess.sim.harvested_lumber[0] == WAR_SIM_LUMBER_LOAD &&
                               qsess.sim.units[qworker].order == WAR_ORDER_REPAIR,
                           "worker delivers lumber first then starts queued build")) {
                    war_session_shutdown(&qsess);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&qsess);
            }

            /* 13. Pop limit clamp & status bar training failure notice */
            {
                static WarSession psess;
                WarGameplay pgp;
                char st[128];
                int hall_idx = -1;
                int bar_idx = -1;
                uint16_t psel[1];

                memset(&psess, 0, sizeof(psess));
                if (!check(war_session_init(&psess, war, war_size, 0x77u, 0, 0),
                           "pop limit session init")) {
                    free(war);
                    return 1;
                }
                war_sim_set_pop_limit(&psess.sim, 2);
                if (!check(war_sim_player_food(&psess.sim, 0) == 2 &&
                               war_sim_player_raw_food(&psess.sim, 0) >= 5,
                           "pop limit clamps available food")) {
                    war_session_shutdown(&psess);
                    free(war);
                    return 1;
                }
                for (k = 0; k < psess.sim.count; k++) {
                    if (psess.sim.units[k].owner == 0 &&
                        psess.sim.units[k].type == WAR_SIM_TOWN_HALL_TYPE) {
                        hall_idx = k;
                        break;
                    }
                }
                war_gameplay_enter(&pgp, &psess, 1);
                psel[0] = (uint16_t)hall_idx;
                war_sim_select(&psess.sim, psel, 1);
                war_gameplay_command_slot(&pgp, 0);
                if (!check(war_gameplay_hud_status_text(&pgp, st, sizeof(st),
                                                        NULL, NULL, NULL) &&
                               strstr(st, "population limit") != NULL,
                           "status notice explains population limit reached")) {
                    war_gameplay_leave(&pgp);
                    war_session_shutdown(&psess);
                    free(war);
                    return 1;
                }

                /* Also verify unit lumber cost (Archer = 50 lumber, 450 gold) */
                war_sim_set_pop_limit(&psess.sim, 100);
                psess.sim.units[hall_idx].gold = 2000;
                psess.sim.lumber[0] = 200;
                bar_idx = psess.sim.count++;
                memset(&psess.sim.units[bar_idx], 0,
                       sizeof(psess.sim.units[bar_idx]));
                psess.sim.units[bar_idx].active = 1;
                psess.sim.units[bar_idx].owner = 0;
                psess.sim.units[bar_idx].type = 0x22; /* Barracks */
                psess.sim.units[bar_idx].hp = 800;
                {
                    int mill_idx = psess.sim.count++;
                    memset(&psess.sim.units[mill_idx], 0,
                           sizeof(psess.sim.units[mill_idx]));
                    psess.sim.units[mill_idx].active = 1;
                    psess.sim.units[mill_idx].owner = 0;
                    psess.sim.units[mill_idx].type = 0x2a; /* Lumber Mill */
                    psess.sim.units[mill_idx].hp = 600;
                }
                if (!check(war_sim_unit_train(&psess.sim,
                                              &psess.sim.units[bar_idx], 8) &&
                               psess.sim.lumber[0] == 150 &&
                               war_sim_player_gold(&psess.sim, 0) == 1550,
                           "training archer deducts 450 gold and 50 lumber")) {
                    war_gameplay_leave(&pgp);
                    war_session_shutdown(&psess);
                    free(war);
                    return 1;
                }
                war_gameplay_leave(&pgp);
                war_session_shutdown(&psess);
            }

            /* 14. Single-worker gold mine queue, optimal mine stats & attacker reveal */
            {
                WarSim gsim;
                WarFog gfog;
                WarControls gctrl;
                WarGameplay ggp;
                uint16_t sel2[2] = {0, 1};
                int assigned = -1;
                int optimal = -1;
                int gtick;
                int both_mining = 0;

                war_sim_init(&gsim, 1);
                gsim.count = 4;
                /* 0, 1: workers; 2: town hall; 3: gold mine */
                gsim.units[0].active = 1;
                gsim.units[0].owner = 0;
                gsim.units[0].type = 2;
                gsim.units[0].tx = 11;
                gsim.units[0].ty = 13;
                gsim.units[0].px = 11 * 16;
                gsim.units[0].py = 13 * 16;
                gsim.units[1].active = 1;
                gsim.units[1].owner = 0;
                gsim.units[1].type = 2;
                gsim.units[1].tx = 12;
                gsim.units[1].ty = 13;
                gsim.units[1].px = 12 * 16;
                gsim.units[1].py = 13 * 16;
                gsim.units[2].active = 1;
                gsim.units[2].owner = 0;
                gsim.units[2].type = WAR_SIM_TOWN_HALL_TYPE;
                gsim.units[2].tx = 6;
                gsim.units[2].ty = 10;
                gsim.units[2].px = 6 * 16;
                gsim.units[2].py = 10 * 16;
                gsim.units[2].hp = 1200;
                gsim.units[3].active = 1;
                gsim.units[3].owner = 4;
                gsim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                gsim.units[3].tx = 10;
                gsim.units[3].ty = 10;
                gsim.units[3].px = 10 * 16;
                gsim.units[3].py = 10 * 16;
                gsim.units[3].gold = 5000;
                war_sim_select(&gsim, sel2, 2);
                war_sim_order(&gsim, 10, 10, 4, WAR_ORDER_HARVEST);
                if (!check(war_sim_mine_worker_stats(&gsim, 3, 0, &assigned,
                                                     &optimal) &&
                               assigned == 2 && optimal == 2,
                           "mine worker stats computes assigned and optimal")) {
                    free(war);
                    return 1;
                }
                for (gtick = 0; gtick < 120; gtick++) {
                    war_sim_tick(&gsim);
                    if (gsim.units[0].order == WAR_ORDER_HARVEST &&
                        gsim.units[1].order == WAR_ORDER_HARVEST &&
                        gsim.units[0].work_ticks < WAR_SIM_HARVEST_TICKS &&
                        gsim.units[1].work_ticks < WAR_SIM_HARVEST_TICKS) {
                        both_mining = 1;
                    }
                }
                if (!check(!both_mining &&
                               gsim.units[3].gold < 5000u,
                           "only one worker mines gold at a time while next waits")) {
                    free(war);
                    return 1;
                }

                /* Enemy ranged attacker outside fog sight becomes visible */
                memset(&gfog, 0, sizeof(gfog));
                for (k = 0; k < WAR_FOG_MAP_SIZE; k++) {
                    gfog.map[k] = 0x0a0a;
                }
                gfog.cells = (unsigned char *)calloc(32, 8);
                war_sim_init(&gsim, 2);
                gsim.count = 2;
                gsim.units[0].active = 1;
                gsim.units[0].owner = 0;
                gsim.units[0].type = 0;
                gsim.units[0].tx = 10;
                gsim.units[0].ty = 10;
                gsim.units[0].px = 10 * 16;
                gsim.units[0].py = 10 * 16;
                gsim.units[0].hp = 60;
                gsim.units[1].active = 1;
                gsim.units[1].owner = 1;
                gsim.units[1].type = 8; /* Archer */
                gsim.units[1].tx = 14;
                gsim.units[1].ty = 10;
                gsim.units[1].px = 14 * 16;
                gsim.units[1].py = 10 * 16;
                gsim.units[1].hp = 40;
                sel2[0] = 1;
                war_sim_select(&gsim, sel2, 1);
                war_sim_order(&gsim, 10, 10, 1, WAR_ORDER_ATTACK);
                war_sim_tick(&gsim);
                war_fog_rebuild(&gfog, &gsim, 0, 0);
                if (!check(gsim.units[1].reveal_ticks > 0 &&
                               war_fog_in_sight(&gfog, 14, 10),
                           "attacking enemy outside sight reveals attacker tile")) {
                    free(gfog.cells);
                    free(war);
                    return 1;
                }
                free(gfog.cells);

                /* Control group badge lookup respects gameplay_new */
                war_gameplay_init(&ggp, NULL);
                war_controls_init(&gctrl, war_controls_new_rules());
                gctrl.group_counts[2] = 1;
                gctrl.groups[2][0] = 7;
                if (!check(war_controls_unit_group(&gctrl, 7) == 3,
                           "control group lookup returns 1-based group")) {
                    free(war);
                    return 1;
                }
                gctrl.gameplay_new = 0;
                if (!check(war_controls_unit_group(&gctrl, 7) == 0,
                           "classic gameplay hides control groups")) {
                    free(war);
                    return 1;
                }
            }

            /* 15. Unfinished building does not reveal fog until completed */
            {
                WarFog bfog;
                WarSim bsim;

                memset(&bfog, 0, sizeof(bfog));
                for (k = 0; k < WAR_FOG_MAP_SIZE; k++) {
                    bfog.map[k] = 0x0a0a;
                }
                bfog.cells = (unsigned char *)calloc(32, 8);
                war_sim_init(&bsim, 3);
                bsim.count = 1;
                bsim.units[0].active = 1;
                bsim.units[0].owner = 0;
                bsim.units[0].type = 0x20; /* Farm */
                bsim.units[0].tx = 20;
                bsim.units[0].ty = 20;
                bsim.units[0].under_construction = 1;
                war_fog_rebuild(&bfog, &bsim, 0, 0);
                if (!check(!war_fog_in_sight(&bfog, 20, 20),
                           "building under construction does not reveal fog")) {
                    free(bfog.cells);
                    free(war);
                    return 1;
                }
                bsim.units[0].under_construction = 0;
                war_fog_rebuild(&bfog, &bsim, 0, 0);
                if (!check(war_fog_in_sight(&bfog, 20, 20),
                           "completed building reveals fog")) {
                    free(bfog.cells);
                    free(war);
                    return 1;
                }
                free(bfog.cells);
            }

            /* 16. 15-item building queue & per-minute income tracking */
            {
                WarSim qsim;
                uint16_t bsel[1] = {0};
                uint32_t g_min = 0;
                uint32_t l_min = 0;
                int qi;

                war_sim_init(&qsim, 4);
                qsim.gameplay_new = 1;
                qsim.count = 2;
                qsim.units[0].active = 1;
                qsim.units[0].owner = 0;
                qsim.units[0].type = WAR_SIM_TOWN_HALL_TYPE;
                qsim.units[0].tx = 10;
                qsim.units[0].ty = 10;
                qsim.units[0].px = 10 * 16;
                qsim.units[0].py = 10 * 16;
                qsim.units[0].hp = 1200;
                qsim.units[0].gold = 20000;
                qsim.units[1].active = 1;
                qsim.units[1].owner = 0;
                qsim.units[1].type = 0x20; /* Farm -> +4 food */
                qsim.units[1].hp = 400;
                for (qi = 0; qi < 3; qi++) {
                    int fi = qsim.count++;
                    memset(&qsim.units[fi], 0, sizeof(qsim.units[fi]));
                    qsim.units[fi].active = 1;
                    qsim.units[fi].owner = 0;
                    qsim.units[fi].type = 0x20;
                    qsim.units[fi].hp = 400;
                }
                war_sim_select(&qsim, bsel, 1);
                for (qi = 0; qi < 16; qi++) {
                    war_sim_order(&qsim, 2, 0, 0, WAR_ORDER_TRAIN);
                }
                if (!check(qsim.units[0].train_queued == 1 &&
                               qsim.units[0].train_queue_count == 14 &&
                               war_sim_player_used_food(&qsim, 0) == 15,
                           "building queues up to 15 units total")) {
                    free(war);
                    return 1;
                }
                war_sim_order(&qsim, 0, 0, 0, WAR_ORDER_CANCEL);
                if (!check(qsim.units[0].train_queue_count == 13 &&
                               qsim.units[0].gold == 14400u,
                           "cancel pops last queued unit with 100pct refund")) {
                    free(war);
                    return 1;
                }
                /* Verify predictive per-minute income when assigning workers */
                {
                    int mi = qsim.count++;
                    int wi = qsim.count++;
                    uint16_t wsel[1];

                    memset(&qsim.units[mi], 0, sizeof(qsim.units[mi]));
                    qsim.units[mi].active = 1;
                    qsim.units[mi].owner = 4;
                    qsim.units[mi].type = WAR_SIM_GOLD_MINE_TYPE;
                    qsim.units[mi].tx = 15;
                    qsim.units[mi].ty = 10;
                    qsim.units[mi].gold = 5000;
                    memset(&qsim.units[wi], 0, sizeof(qsim.units[wi]));
                    qsim.units[wi].active = 1;
                    qsim.units[wi].owner = 0;
                    qsim.units[wi].type = 2;
                    qsim.units[wi].tx = 16;
                    qsim.units[wi].ty = 13;
                    wsel[0] = (uint16_t)wi;
                    war_sim_select(&qsim, wsel, 1);
                    war_sim_order(&qsim, 15, 10, (uint16_t)(mi + 1),
                                  WAR_ORDER_HARVEST);
                    war_sim_player_income_per_min(&qsim, 0, &g_min, &l_min);
                    if (!check(g_min > 0 && l_min == 0,
                               "assigning gold worker updates income/min immediately")) {
                        free(war);
                        return 1;
                    }
                }
            }
        }
        {
            static WarSession hud_info_sess;
            WarSimUnit u;
            WarUnitHudInfo info;

            memset(&hud_info_sess, 0, sizeof(hud_info_sess));
            war_sim_init(&hud_info_sess.sim, 1u);
            war_sim_set_ai_enabled(&hud_info_sess.sim, 1);
            war_sim_set_difficulty(&hud_info_sess.sim, WAR_AI_HARD);

            /* 1. Singleplayer Campaign */
            memset(&u, 0, sizeof(u));
            u.active = 1;
            u.owner = 0;
            u.type = 0; /* Footman */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           !info.show_player_badge && !info.show_info_panel,
                       "campaign friendly unit has clean hud")) {
                free(war);
                return 1;
            }
            u.owner = 1;
            u.type = 1; /* Grunt */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           !info.show_player_badge && info.show_info_panel &&
                           strcmp(info.owner_line, "ENEMY") == 0 &&
                           strcmp(info.faction_line, "RACE: ORC") == 0 &&
                           strcmp(info.detail_line, "AI: HARD") == 0,
                       "campaign enemy unit shows faction and ai difficulty")) {
                free(war);
                return 1;
            }
            u.type = 0x20; /* Enemy Human Farm */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_info_panel &&
                           strcmp(info.faction_line, "RACE: HUMAN") == 0 &&
                           strcmp(info.detail_line, "AI: HARD") == 0,
                       "campaign enemy farm shows info panel")) {
                free(war);
                return 1;
            }
            u.type = 0x0c; /* Enemy Human Cleric */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_info_panel &&
                           strcmp(info.faction_line, "RACE: HUMAN") == 0,
                       "campaign enemy caster shows info panel")) {
                free(war);
                return 1;
            }
            u.type = 0x13; /* Dungeon Ogre */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_info_panel &&
                           strcmp(info.faction_line, "RACE: MONSTER") == 0,
                       "monster unit shows monster faction")) {
                free(war);
                return 1;
            }

            /* 2. Custom Game */
            hud_info_sess.custom_game = 1;
            war_sim_set_difficulty(&hud_info_sess.sim, WAR_AI_MEDIUM);
            u.owner = 0;
            u.type = 0;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "P1") == 0 &&
                           strcmp(info.badge_sub, "YOU") == 0 &&
                           !info.show_info_panel,
                       "custom game own unit shows P1 YOU badge")) {
                free(war);
                return 1;
            }
            u.owner = 1;
            u.type = 0x22; /* Human Barracks */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "AI") == 0 &&
                           strcmp(info.badge_sub, "ENEMY") == 0 &&
                           info.show_info_panel &&
                           strcmp(info.owner_line, "P2 (AI)") == 0 &&
                           strcmp(info.faction_line, "RACE: HUMAN") == 0 &&
                           strcmp(info.detail_line, "AI: NORMAL") == 0,
                       "custom game enemy shows P2 (AI), race and difficulty")) {
                free(war);
                return 1;
            }

            /* 3. Co-op Campaign */
            hud_info_sess.custom_game = 0;
            hud_info_sess.sim.coop_mode = 1;
            war_sim_set_difficulty(&hud_info_sess.sim, WAR_AI_EASY);
            u.owner = 0;
            u.type = 1;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "CO-OP") == 0 &&
                           strcmp(info.badge_sub, "P1+P2") == 0 &&
                           !info.show_info_panel,
                       "coop friendly unit shows CO-OP P1+P2 badge")) {
                free(war);
                return 1;
            }
            u.owner = 2;
            u.type = 0;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_info_panel &&
                           strcmp(info.owner_line, "ENEMY (AI)") == 0 &&
                           strcmp(info.faction_line, "RACE: HUMAN") == 0 &&
                           strcmp(info.detail_line, "AI: EASY") == 0,
                       "coop enemy shows ENEMY (AI), race and difficulty")) {
                free(war);
                return 1;
            }

            /* 4. LAN Skirmish */
            hud_info_sess.sim.coop_mode = 0;
            hud_info_sess.sim.lan_mode = 1;
            hud_info_sess.fog_owner = 0;
            hud_info_sess.sim.local_seat = 0;
            hud_info_sess.sim.team[0] = 0;
            hud_info_sess.sim.team[1] = 0;
            hud_info_sess.sim.team[2] = 1;
            hud_info_sess.sim.team[3] = 1;
            hud_info_sess.sim.ai_player_mask = 0x0cu; /* AI1 & AI2 only */
            war_sim_set_difficulty(&hud_info_sess.sim, WAR_AI_HARD);

            u.owner = 0;
            u.type = 0;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "P1 T1") == 0 &&
                           strcmp(info.badge_sub, "YOU") == 0 &&
                           !info.show_info_panel,
                       "lan own unit shows P1 T1 YOU")) {
                free(war);
                return 1;
            }
            u.owner = 1;
            u.type = 1;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "P2 T1") == 0 &&
                           strcmp(info.badge_sub, "ALLY") == 0 &&
                           info.show_info_panel &&
                           strcmp(info.owner_line, "P2 (ALLY)") == 0 &&
                           strcmp(info.faction_line, "RACE: ORC") == 0 &&
                           strcmp(info.detail_line, "HUMAN PLAYER") == 0 &&
                           strcmp(info.extra_line, "TEAM 1") == 0,
                       "lan allied P2 unit shows P2 ALLY HUMAN PLAYER TEAM 1")) {
                free(war);
                return 1;
            }
            u.owner = 2;
            u.type = 0x23; /* Orc Barracks */
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           info.show_player_badge &&
                           strcmp(info.badge_top, "AI1 T2") == 0 &&
                           strcmp(info.badge_sub, "ENEMY") == 0 &&
                           info.show_info_panel &&
                           strcmp(info.owner_line, "AI 1 (ENEMY)") == 0 &&
                           strcmp(info.faction_line, "RACE: ORC") == 0 &&
                           strcmp(info.detail_line, "AI: HARD") == 0 &&
                           strcmp(info.extra_line, "TEAM 2") == 0,
                       "lan enemy AI 1 shows AI 1 ENEMY, race, difficulty, team")) {
                free(war);
                return 1;
            }
            u.owner = 4;
            u.type = WAR_SIM_GOLD_MINE_TYPE;
            if (!check(war_gameplay_hud_unit_info(&hud_info_sess, &u, &info) &&
                           !info.show_player_badge && !info.show_info_panel,
                       "gold mine keeps gold left display")) {
                free(war);
                return 1;
            }
        }
        /* Etappe 2: Replay Introduction clips, 0x108 palette & audio helpers */
        {
            static const char *const intro_files[] = {
                "HINTRO1.WAR", "HINTRO2.WAR",
                "OINTRO1.WAR", "OINTRO2.WAR", "OINTRO3.WAR",
                "CAVE1.WAR", "CAVE2.WAR", "CAVE3.WAR",
                "TITLE.WAR"
            };
            size_t pal_size = 0;
            unsigned char *pal108 =
                war_load_resource(war, war_size, 0x108u, &pal_size);
            int fi;

            if (!check(pal108 && pal_size >= WAR_PALETTE_SIZE,
                       "intro 0x108 palette resource loads")) {
                free(pal108);
                free(war);
                return 1;
            }
            for (fi = 0; fi < (int)(sizeof(intro_files) / sizeof(intro_files[0]));
                 fi++) {
                char fpath[1024];
                WarFlicClip clip;
                int loaded;

                snprintf(fpath, sizeof(fpath), "%s\\DATA\\%s", argv[1],
                         intro_files[fi]);
                loaded = strcmp(intro_files[fi], "TITLE.WAR") == 0
                             ? war_flic_load_clip_ex(&clip, fpath, pal108, 0)
                             : war_flic_load_clip(&clip, fpath);
                if (!check(loaded && clip.count > 0,
                           "intro flic clip loads cleanly")) {
                    war_flic_free_clip(&clip);
                    free(pal108);
                    free(war);
                    return 1;
                }
                war_flic_free_clip(&clip);
            }
            free(pal108);
            war_audio_stop_sfx();
            if (!check(!war_audio_voice_active(),
                       "voice active returns 0 when idle")) {
                free(war);
                return 1;
            }
        }
        /* Etappe 3: Vulkan presenter create/present/resize/destroy test */
        {
            const char *vdrv = getenv("SDL_VIDEODRIVER");

            if ((!vdrv || strcmp(vdrv, "dummy") != 0) &&
                SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
                SDL_Window *vk_win = SDL_CreateWindow(
                    "vk-test", SDL_WINDOWPOS_UNDEFINED,
                    SDL_WINDOWPOS_UNDEFINED, 640, 400,
                    SDL_WINDOW_HIDDEN | SDL_WINDOW_VULKAN);

                if (vk_win) {
                    WarVulkan *vk = war_vulkan_create(vk_win, 640, 400);

                    if (vk) {
                        uint32_t *px =
                            (uint32_t *)calloc(712u * 400u, sizeof(uint32_t));
                        SDL_Rect dst = {0, 0, 640, 400};

                        if (!check(px &&
                                       war_vulkan_device_name(vk)[0] != '\0' &&
                                       war_vulkan_swapchain_width(vk) > 0 &&
                                       war_vulkan_swapchain_height(vk) > 0 &&
                                       war_vulkan_scale_mode(vk) == WAR_VK_SCALE_OFF &&
                                       war_vulkan_present(vk, px, 640 * 4, 640,
                                                          400, &dst) &&
                                       war_vulkan_set_scale_mode(
                                           vk, WAR_VK_SCALE_INTEGER) &&
                                       war_vulkan_scale_mode(vk) == WAR_VK_SCALE_INTEGER &&
                                       war_vulkan_present(vk, px, 640 * 4, 640,
                                                          400, &dst) &&
                                       war_vulkan_set_scale_mode(
                                           vk, WAR_VK_SCALE_SHARP) &&
                                       war_vulkan_scale_mode(vk) == WAR_VK_SCALE_SHARP &&
                                       war_vulkan_set_frame_size(vk, 712, 400) &&
                                       war_vulkan_present(vk, px, 712 * 4, 712,
                                                          400, &dst) &&
                                       war_vulkan_set_scale_mode(
                                           vk, WAR_VK_SCALE_OFF) &&
                                       war_vulkan_scale_mode(vk) == WAR_VK_SCALE_OFF &&
                                       war_vulkan_present(vk, px, 712 * 4, 712,
                                                          400, &dst),
                                   "vulkan create present resize and scale mode toggle")) {
                            free(px);
                            war_vulkan_destroy(vk);
                            SDL_DestroyWindow(vk_win);
                            free(war);
                            return 1;
                        }
                        fprintf(stderr, "vulkan test ok: gpu=%s\n",
                                war_vulkan_device_name(vk));
                        free(px);
                        war_vulkan_destroy(vk);
                    }
                    SDL_DestroyWindow(vk_win);
                }
            }
        }
        /* Etappe 4: 16:9 widescreen gameplay viewport, clamping, picking & HUD */
        {
            static WarSession ws_sess;
            WarGameplay ws_gp;
            WarSimUnit *u;
            SDL_Rect bounds;
            SDL_Rect place_rect;
            WarPacket taken;
            int idx;
            int valid = 0;

            if (!check(war_session_init(&ws_sess, war, war_size, 0x77u, 0, 0),
                       "widescreen session init")) {
                free(war);
                return 1;
            }
            war_gameplay_enter(&ws_gp, &ws_sess, 1);
            war_session_set_view_size(&ws_sess, 552, 352);
            if (!check(war_session_view_w(&ws_sess) == 552 &&
                           war_session_view_h(&ws_sess) == 352,
                       "widescreen session sets 552x352 viewport")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            war_session_scroll_px(&ws_sess, 4000, 4000);
            if (!check(war_session_view_px_x(&ws_sess) == 748 &&
                           war_session_view_px_y(&ws_sess) == 848 &&
                           ws_sess.scroll_x == 46 && ws_sess.scroll_y == 53,
                       "widescreen camera clamps cleanly at right and bottom edges")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            war_session_scroll_px(&ws_sess, 0, -848);
            idx = ws_sess.sim.count;
            if (idx >= WAR_SIM_MAX_UNITS) {
                idx = WAR_SIM_MAX_UNITS - 1;
            } else {
                ws_sess.sim.count++;
            }
            u = &ws_sess.sim.units[idx];
            memset(u, 0, sizeof(*u));
            u->active = 1;
            u->owner = 0;
            u->type = 2; /* Peasant */
            u->tx = 62;
            u->ty = 3;
            u->px = 62 * 16;
            u->py = 3 * 16;
            u->hp = war_sim_unit_max_hp(u->type);
            war_fog_rebuild(&ws_sess.fog, &ws_sess.sim, 0, 0);
            if (!check(war_gameplay_unit_visible(&ws_gp, u) &&
                           war_gameplay_unit_screen_bounds(&ws_gp, u, &bounds) &&
                           bounds.x >= 624 && bounds.x < 696,
                       "unit in extended 16:9 strip (>=624) is visible and positioned")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            if (!check(war_gameplay_find_unit_at_point(
                           &ws_gp, bounds.x + bounds.w / 2,
                           bounds.y + bounds.h / 2) == idx,
                       "mouse picking finds unit in extended 16:9 strip")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            war_gameplay_selection_begin(&ws_gp, bounds.x + bounds.w / 2,
                                         bounds.y + bounds.h / 2);
            if (!check(ws_sess.sim.selected_count == 1 &&
                           ws_sess.sim.selected[0] == (uint16_t)idx,
                       "selection works in extended 16:9 strip")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            war_session_order_click(&ws_sess, 660, 120, 0, WAR_ORDER_MOVE);
            if (!check(war_packet_take(&ws_sess.packets, &taken) &&
                           taken.data[9] == WAR_ORDER_MOVE,
                       "order click works in extended 16:9 strip")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            war_controls_begin(&ws_gp.controls, &ws_gp, WAR_COMMAND_BUILD,
                               0x20);
            ws_gp.mouse_x = 650;
            ws_gp.mouse_y = 120;
            if (!check(war_gameplay_place_box_rect(&ws_gp, &place_rect, &valid) &&
                           place_rect.x >= 624,
                       "build placement box renders in extended 16:9 strip")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            ws_gp.mouse_x = 700; /* on right_strip at x=696..711 */
            if (!check(!war_gameplay_place_box_rect(&ws_gp, &place_rect, &valid),
                       "right strip at x>=696 rejects build placement box")) {
                war_gameplay_leave(&ws_gp);
                war_session_shutdown(&ws_sess);
                free(war);
                return 1;
            }
            /* Zoom out to 2x (200%) via mouse wheel in GRAPHICS: NEW */
            {
                WarInput zin;
                SDL_Surface *sw_surf;
                SDL_Renderer *sw_rend;

                memset(&zin, 0, sizeof(zin));
                zin.wheel_dy = 4; /* 4 steps -> 100 -> 200 */
                war_gameplay_set_graphics_mode(&ws_gp, 1);
                war_gameplay_update(&ws_gp, &zin, 350, 200, 712, 400);
                if (!check(war_session_zoom_percent(&ws_sess) == 200 &&
                               war_session_world_view_w(&ws_sess) == 552 &&
                               war_session_world_view_h(&ws_sess) == 352,
                           "graphics new mouse wheel zooms out to 2x (552x352 world)")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                war_session_scroll_px(&ws_sess, 4000, 4000);
                if (!check(war_session_view_px_x(&ws_sess) == 472 &&
                               war_session_view_px_y(&ws_sess) == 672,
                           "2x zoom camera clamps at 1024-552=472 and 1024-352=672")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                war_session_scroll_px(&ws_sess, 0, -672);
                /* At 2x zoom, vpx=472, unit at px=62*16=992 -> screen_x = 144 + (992 - 472) = 664 */
                if (!check(war_gameplay_unit_visible(&ws_gp, u) &&
                               war_gameplay_unit_screen_bounds(&ws_gp, u, &bounds) &&
                               war_gameplay_find_unit_at_point(
                                   &ws_gp, bounds.x + bounds.w / 2,
                                   bounds.y + bounds.h / 2) == idx,
                           "2x zoom unit bounds and mouse picking match")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                sw_surf = SDL_CreateRGBSurfaceWithFormat(
                    0, 712, 400, 32, SDL_PIXELFORMAT_ABGR8888);
                sw_rend = sw_surf ? SDL_CreateSoftwareRenderer(sw_surf) : NULL;
                if (sw_rend) {
                    war_gameplay_render(sw_rend, &ws_gp);
                    war_graphics_invalidate_renderer(sw_rend);
                    war_terrain_invalidate_renderer(sw_rend);
                    war_hud_invalidate_renderer(sw_rend);
                    war_gameplay_hud_invalidate_renderer(sw_rend);
                    SDL_DestroyRenderer(sw_rend);
                }
                if (sw_surf) {
                    SDL_FreeSurface(sw_surf);
                }
                zin.wheel_dy = -4;
                war_gameplay_update(&ws_gp, &zin, 350, 200, 712, 400);
                if (!check(war_session_zoom_percent(&ws_sess) == 100,
                           "mouse wheel up zooms back to 100pct")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                zin.wheel_dy = 2;
                war_gameplay_update(&ws_gp, &zin, 350, 200, 712, 400);
                war_gameplay_set_graphics_mode(&ws_gp, 0); /* CLASSIC resets zoom */
                if (!check(war_session_zoom_percent(&ws_sess) == 100,
                           "switching graphics mode to CLASSIC resets zoom to 100pct")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                /* Arrow Up/Down in GRAPHICS: NEW must scroll without zooming */
                war_gameplay_set_graphics_mode(&ws_gp, 1);
                memset(&zin, 0, sizeof(zin));
                zin.arrow_down = 1;
                zin.scroll_dy = 1;
                war_gameplay_update(&ws_gp, &zin, 350, 200, 712, 400);
                if (!check(war_session_zoom_percent(&ws_sess) == 100,
                           "arrow key scrolling in GRAPHICS: NEW does not trigger zoom")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                memset(&zin, 0, sizeof(zin));
                zin.wheel_dy = 1;
                zin.scroll_dy = 1;
                war_gameplay_update(&ws_gp, &zin, 350, 200, 712, 400);
                if (!check(war_session_zoom_percent(&ws_sess) == 125,
                           "wheel_dy zooms out even when arrow keys are idle")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                war_session_set_zoom(&ws_sess, 100);
            }
            /* Settings persistence for graphics_new */
            {
                WarSettings ws;
                WarSettings ws_loaded;
                char spath[1024];

                snprintf(spath, sizeof(spath),
                         "%s\\..\\..\\saves\\test-gfx-new.cfg", argv[1]);
                war_settings_defaults(&ws);
                ws.graphics_new = 0;
                ws.graphics_size = 10; /* 3840x2160 4K */
                ws.graphics_scale = WAR_GRAPHICS_SCALE_SHARP;
                if (!check(war_settings_save(&ws, spath) &&
                               war_settings_load(&ws_loaded, spath) &&
                               ws_loaded.graphics_new == 0 &&
                               ws_loaded.graphics_size == 10 &&
                               ws_loaded.graphics_scale == WAR_GRAPHICS_SCALE_SHARP,
                           "settings persists graphics_new=0, 4K graphics_size=10 and graphics_scale=SHARP")) {
                    war_gameplay_leave(&ws_gp);
                    war_session_shutdown(&ws_sess);
                    free(war);
                    return 1;
                }
                remove(spath);
            }
            war_gameplay_leave(&ws_gp);
            war_session_shutdown(&ws_sess);
        }
        /* Localization & Commands JSON loader tests */
        {
            WarLocCatalog tpl_cat;
            WarLocCatalog custom_cat;
            const WarLocEntry *cmd_e;
            WarCommandButton btn_test;
            char custom_path[1024];
            FILE *cfp;

            if (!check(war_loc_init(argv[1], "en") &&
                           war_loc_entry_count() >= 150,
                       "war_loc loads en.json with >=150 entries")) {
                free(war);
                return 1;
            }
            cmd_e = war_loc_find("cmd.help.build.farm");
            if (!check(cmd_e != NULL && cmd_e->cmd_kind == WAR_COMMAND_BUILD &&
                           cmd_e->cmd_arg == 0x20 && cmd_e->hotkey[0] == 'F' &&
                           cmd_e->max_chars > 0 &&
                           strcmp(cmd_e->en, "build @1f@2arm") == 0,
                       "war_loc preserves command kind/arg/hotkey/max_chars metadata")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            btn_test.icon = 0x0e;
            btn_test.key = 'F';
            btn_test.kind = WAR_COMMAND_BUILD;
            btn_test.arg = 0x20;
            if (!check(strcmp(war_command_label(WAR_COMMAND_MOVE), "MOVE") == 0 &&
                           strcmp(war_command_label_text(WAR_COMMAND_MOVE),
                                  "@1m@2ove") == 0 &&
                           strcmp(war_command_button_help_text(&btn_test),
                                  "build @1f@2arm") == 0,
                       "war_commands resolves labels and tooltips through war_loc")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            if (!check(strcmp(war_loc_get("nonexistent.key.test", "FALLBACK_OK"),
                              "FALLBACK_OK") == 0,
                       "war_loc returns compiled fallback for missing key")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            {
                char tpl_path[1024];
                char *base = SDL_GetBasePath();
                int tpl_ok = 0;

                war_loc_catalog_init(&tpl_cat);
                if (base) {
                    snprintf(tpl_path, sizeof(tpl_path),
                             "%slocalization\\translation_template.json", base);
                    tpl_ok = war_loc_catalog_load_file(&tpl_cat, tpl_path);
                    if (!tpl_ok) {
                        snprintf(tpl_path, sizeof(tpl_path),
                                 "%s..\\localization\\translation_template.json",
                                 base);
                        tpl_ok = war_loc_catalog_load_file(&tpl_cat, tpl_path);
                    }
                    SDL_free(base);
                }
                if (!tpl_ok) {
                    tpl_ok = war_loc_catalog_load_file(
                                 &tpl_cat,
                                 "localization\\translation_template.json") ||
                             war_loc_catalog_load_file(
                                 &tpl_cat,
                                 "..\\localization\\translation_template.json");
                }
                if (!check(tpl_ok, "war_loc loads translation_template.json")) {
                    war_loc_catalog_free(&tpl_cat);
                    war_loc_shutdown();
                    free(war);
                    return 1;
                }
            }
            if (!check(tpl_cat.count == war_loc_entry_count() &&
                           strcmp(war_loc_catalog_get(&tpl_cat, "cmd.label.move",
                                                      "x"),
                                  "@1m@2ove") == 0,
                       "empty translation in template falls back cleanly to en")) {
                war_loc_catalog_free(&tpl_cat);
                war_loc_shutdown();
                free(war);
                return 1;
            }
            war_loc_catalog_free(&tpl_cat);

            snprintf(custom_path, sizeof(custom_path),
                     "%s\\..\\..\\saves\\test-loc.json", argv[1]);
            cfp = fopen(custom_path, "wb");
            if (cfp) {
                fprintf(cfp,
                        "{\n"
                        "  \"meta\": {\"format_version\": 1, \"language\": \"de\"},\n"
                        "  \"entries\": {\n"
                        "    \"cmd.label.move\": {\"en\": \"@1m@2ove\", \"translation\": \"@1b@2ewegen\", \"max_chars\": 24, \"command\": {\"kind\": 3, \"arg\": 0, \"hotkey\": \"M\"}},\n"
                        "    \"cmd.label.stop\": {\"en\": \"@1s@2top\", \"translation\": \"\", \"max_chars\": 24}\n"
                        "  }\n"
                        "}\n");
                fclose(cfp);
            }
            war_loc_catalog_init(&custom_cat);
            if (!check(war_loc_catalog_load_file(&custom_cat, custom_path) &&
                           strcmp(war_loc_catalog_get(&custom_cat,
                                                      "cmd.label.move", "fb"),
                                  "@1b@2ewegen") == 0 &&
                           strcmp(war_loc_catalog_get(&custom_cat,
                                                      "cmd.label.stop", "fb"),
                                  "@1s@2top") == 0,
                       "war_loc uses non-empty translation and falls back to en on empty translation")) {
                war_loc_catalog_free(&custom_cat);
                remove(custom_path);
                war_loc_shutdown();
                free(war);
                return 1;
            }
            war_loc_catalog_free(&custom_cat);
            remove(custom_path);
            if (!check(war_loc_set_language(argv[1], "de") &&
                           war_loc_entry_count() >= 500 &&
                           strcmp(war_command_label(WAR_COMMAND_MOVE),
                                  "BEW") == 0 &&
                           strcmp(war_command_label_text(WAR_COMMAND_MOVE),
                                  "bewegen") == 0 &&
                           strcmp(war_command_button_help_text(&btn_test),
                                  "baue @1F@2arm") == 0 &&
                           strcmp(war_loc_translate_en("@1S@2ingleplayer"),
                                  "@1E@2inzelspieler") == 0 &&
                           strcmp(war_loc_get("unit.name.00", "FOOTMAN"),
                                  "SOLDAT") == 0 &&
                           strcmp(war_loc_get("rank.human.4", "Corporal"),
                                  "Korporal") == 0,
                       "war_loc loads full de.json (>=500 entries) and translates commands/dialogs/units/ranks")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            if (!check(war_loc_set_language(argv[1], "de") &&
                           strcmp(war_loc_get("dlg.main.replay_intro", ""),
                                  "Intro erneut abspielen") == 0 &&
                           strcmp(war_loc_get("dlg.main.quit_dos", ""),
                                  "Spiel beenden") == 0 &&
                           strcmp(war_loc_get("dlg.game_menu.quit", ""),
                                  "Beenden") == 0 &&
                           strcmp(war_loc_get("ui.keys.building_0", ""),
                                  "RATHAUS") == 0 &&
                           strcmp(war_command_label(WAR_COMMAND_RALLY),
                                  "SAMMELN") == 0 &&
                           strcmp(war_loc_get("ui.options.scale_off", ""),
                                  "AUS") == 0 &&
                           strcmp(war_loc_get("ui.options.scale_integer", ""),
                                  "INTEGER") == 0 &&
                           strcmp(war_loc_get("ui.options.scale_sharp", ""),
                                  "SCHARF") == 0 &&
                           war_font_text_width("SKALA: INTEGER", 1) <= 101 &&
                           war_font_text_width("SCALE: INTEGER", 1) <= 101,
                       "de.json removes redundant hotkey hints and loads new keys")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            if (!check(war_loc_set_language(argv[1], "en") &&
                           strcmp(war_command_label(WAR_COMMAND_MOVE),
                                  "MOVE") == 0 &&
                           strcmp(war_command_button_help_text(&btn_test),
                                  "build @1f@2arm") == 0 &&
                           !war_loc_find("dlg.main.replay_intro")->hotkey[0] &&
                           !war_loc_find("dlg.main.quit_dos")->hotkey[0],
                       "war_loc switches cleanly back to en.json and clears replay/quit hotkeys")) {
                war_loc_shutdown();
                free(war);
                return 1;
            }
            war_loc_shutdown();
        }
        /* Playtest batch regression tests: 12-unit selection, double-click,
         * scroll speed, arrow no-zoom, building keybinds, rally auto-harvest,
         * and Spearman spear-throwing animation + projectile FX. */
        {
            static WarSession pt_sess;
            WarGameplay pt_gp;
            WarInput pt_in;
            const WarCommandCard *hall_card_new;
            const WarCommandCard *hall_card_old;
            int i;

            if (!check(war_session_init(&pt_sess, war, war_size, 0xaa, 1, 0),
                       "init session for playtest regression checks")) {
                free(war);
                return 1;
            }
            war_gameplay_enter(&pt_gp, &pt_sess, 1);
            war_gameplay_set_gameplay_mode(&pt_gp, 1);
            war_gameplay_set_graphics_mode(&pt_gp, 1);

            /* 1. 40-unit drag selection in GAMEPLAY: NEW vs 4 in CLASSIC */
            pt_sess.sim.count = 0;
            for (i = 0; i < 44; i++) {
                WarSimUnit *u = &pt_sess.sim.units[pt_sess.sim.count++];

                memset(u, 0, sizeof(*u));
                u->active = 1;
                u->type = 0; /* Footman */
                u->owner = 0;
                u->hp = 60;
                u->tx = (int16_t)(2 + (i % 9));
                u->ty = (int16_t)(2 + (i / 9));
                u->px = (int32_t)u->tx * 16;
                u->py = (int32_t)u->ty * 16;
                u->dest_x = u->tx;
                u->dest_y = u->ty;
                pt_sess.fog.visible[u->ty * 64 + u->tx] = 1;
            }
            war_session_scroll_px(&pt_sess, -4000, -4000);
            pt_gp.drag.active = 1;
            pt_gp.drag.dragged = 1;
            pt_gp.drag.visible = 1;
            pt_gp.drag.box_enabled = 1;
            pt_gp.drag.start_x = WAR_GAMEPLAY_VIEW_X;
            pt_gp.drag.start_y = WAR_GAMEPLAY_VIEW_Y;
            pt_gp.drag.x = WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W;
            pt_gp.drag.y = WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H;
            war_gameplay_selection_finish(&pt_gp);
            if (!check(pt_sess.sim.selected_count == 40 &&
                           war_gameplay_hud_group_slot_at_count(10, 152, 40) == 0 &&
                           war_gameplay_hud_group_slot_at_count(122, 218, 40) == 39,
                       "gameplay new supports 40-unit selection and 8x5 hud hit test")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }
            war_gameplay_set_gameplay_mode(&pt_gp, 0);
            pt_gp.drag.active = 1;
            pt_gp.drag.dragged = 1;
            pt_gp.drag.visible = 1;
            pt_gp.drag.box_enabled = 1;
            pt_gp.drag.start_x = WAR_GAMEPLAY_VIEW_X;
            pt_gp.drag.start_y = WAR_GAMEPLAY_VIEW_Y;
            pt_gp.drag.x = WAR_GAMEPLAY_VIEW_X + WAR_GAMEPLAY_VIEW_W;
            pt_gp.drag.y = WAR_GAMEPLAY_VIEW_Y + WAR_GAMEPLAY_VIEW_H;
            war_gameplay_selection_finish(&pt_gp);
            if (!check(pt_sess.sim.selected_count == 4,
                       "gameplay classic keeps 4-unit selection limit")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }

            /* 2. Double-click unit in GAMEPLAY: NEW selects same visible type */
            war_gameplay_set_gameplay_mode(&pt_gp, 1);
            pt_sess.sim.units[1].type = 8; /* Archer - different type */
            {
                SDL_Rect ub;

                war_gameplay_unit_screen_bounds(&pt_gp, &pt_sess.sim.units[0],
                                                &ub);
                war_sim_select(&pt_sess.sim, NULL, 0);
                war_gameplay_selection_begin(&pt_gp, ub.x + ub.w / 2,
                                             ub.y + ub.h / 2);
                if (!check(pt_sess.sim.selected_count == 1 &&
                               pt_sess.sim.selected[0] == 0,
                           "single click selects one unit")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_gameplay_selection_begin(&pt_gp, ub.x + ub.w / 2,
                                             ub.y + ub.h / 2);
                if (!check(pt_sess.sim.selected_count == 40,
                           "double-click selects all visible units of same type up to 40")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
            }

            /* 3. Arrow tap (scroll_dy != 0, wheel_dy == 0) never zooms + scroll speed */
            memset(&pt_in, 0, sizeof(pt_in));
            pt_in.scroll_dy = 1;
            war_gameplay_update(&pt_gp, &pt_in, 300, 200, 712, 400);
            if (!check(war_session_zoom_percent(&pt_sess) == 100,
                       "scroll_dy without wheel_dy never triggers camera zoom")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }
            war_session_scroll_px(&pt_sess, -4000, -4000);
            war_gameplay_set_scroll_speed(&pt_gp, 100);
            memset(&pt_in, 0, sizeof(pt_in));
            pt_in.mouse_seen = 1;
            war_gameplay_update(&pt_gp, &pt_in, 711, 200, 712, 400);
            if (!check(war_session_view_px_x(&pt_sess) == 8,
                       "scroll speed 100 scrolls twice as fast as normal 50")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }
            war_session_scroll_px(&pt_sess, -4000, -4000);
            war_gameplay_set_key_scroll_speed(&pt_gp, 50);
            memset(&pt_in, 0, sizeof(pt_in));
            pt_in.arrow_right = 1;
            war_gameplay_update(&pt_gp, &pt_in, 300, 200, 712, 400);
            if (!check(war_session_view_px_x(&pt_sess) == 12,
                       "keyboard scroll at speed 50 is snappy (12px/frame)")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }
            war_session_scroll_px(&pt_sess, -4000, -4000);
            pt_in.shift_held = 1;
            war_gameplay_update(&pt_gp, &pt_in, 300, 200, 712, 400);
            if (!check(war_session_view_px_x(&pt_sess) == 24,
                       "Shift + arrow key scrolls at double speed (24px/frame)")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }

            /* 4. Rally point button + auto-harvest on gold mine & tree */
            hall_card_old = war_command_card_ex(0x28, 0, 1, 0, 0);
            hall_card_new = war_command_card_ex(0x28, 0, 1, 0, 1);
            if (!check(hall_card_old && hall_card_old->count == 4 &&
                           hall_card_new && hall_card_new->count == 6 &&
                           hall_card_new->buttons[4].kind == WAR_COMMAND_RALLY &&
                           hall_card_new->buttons[5].kind == WAR_COMMAND_DEMOLISH,
                       "rally button exposed only in GAMEPLAY: NEW")) {
                war_gameplay_leave(&pt_gp);
                war_session_shutdown(&pt_sess);
                free(war);
                return 1;
            }
            pt_sess.sim.count = 0;
            {
                WarSimUnit *hall = &pt_sess.sim.units[pt_sess.sim.count++];
                WarSimUnit *hall2 = &pt_sess.sim.units[pt_sess.sim.count++];
                WarSimUnit *mine = &pt_sess.sim.units[pt_sess.sim.count++];
                uint16_t hsel[1] = {0};
                int bkeys[WAR_BUILDING_BIND_COUNT] = {0};

                memset(hall, 0, sizeof(*hall));
                hall->active = 1;
                hall->type = 0x28; /* Town Hall */
                hall->owner = 0;
                hall->hp = war_sim_unit_max_hp(0x28);
                hall->tx = 4;
                hall->ty = 4;
                hall->px = 4 * 16;
                hall->py = 4 * 16;

                memset(hall2, 0, sizeof(*hall2));
                hall2->active = 1;
                hall2->type = 0x28;
                hall2->owner = 0;
                hall2->hp = war_sim_unit_max_hp(0x28);
                hall2->tx = 20;
                hall2->ty = 20;
                hall2->px = 20 * 16;
                hall2->py = 20 * 16;

                memset(mine, 0, sizeof(*mine));
                mine->active = 1;
                mine->type = WAR_SIM_GOLD_MINE_TYPE;
                mine->owner = 4;
                mine->hp = 25500;
                mine->gold = 5000;
                mine->tx = 8;
                mine->ty = 4;
                mine->px = 8 * 16;
                mine->py = 4 * 16;

                war_sim_select(&pt_sess.sim, hsel, 1);
                war_session_center_on_tile(&pt_sess, 10, 10);
                war_controls_handle_click(&pt_gp.controls, &pt_gp,
                                          WAR_GAMEPLAY_VIEW_X + 128,
                                          WAR_GAMEPLAY_VIEW_Y + 128, 1, 0, 0);
                war_session_frame(&pt_sess);
                if (!check(hall->rally_set && hall->rally_kind == 0,
                           "right click on ground with selected building sets rally point")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_packet_enqueue_order(&pt_sess.packets, 8, 4, 3,
                                         WAR_ORDER_RALLY);
                war_session_frame(&pt_sess);
                if (!check(hall->rally_set &&
                               hall->rally_kind == WAR_HARVEST_GOLD &&
                               hall->rally_target_ref == 3,
                           "rally order onto gold mine records gold harvest rally")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_sim_add_player_gold(&pt_sess.sim, 0, 1000);
                pt_sess.sim.lumber[0] = 1000;
                war_packet_enqueue_order(&pt_sess.packets, 2, 0, 0,
                                         WAR_ORDER_TRAIN);
                for (i = 0; i < 600 && pt_sess.sim.count == 3; i++) {
                    war_session_frame(&pt_sess);
                }
                if (!check(pt_sess.sim.count == 4 &&
                               pt_sess.sim.units[3].type == WAR_SIM_WORKER_TYPE &&
                               pt_sess.sim.units[3].order == WAR_ORDER_HARVEST &&
                               pt_sess.sim.units[3].target_ref == 3,
                           "trained worker auto-harvests rallied gold mine")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }

                /* 5. Building keybindings cycle Town Halls & center camera */
                bkeys[0] = 'H';
                war_gameplay_set_building_keys(&pt_gp, bkeys);
                war_sim_select(&pt_sess.sim, NULL, 0);
                if (!check(war_controls_handle_key(&pt_gp.controls, &pt_gp, 'H', 0) &&
                               pt_sess.sim.selected_count == 1 &&
                               pt_sess.sim.selected[0] == 0 &&
                               war_controls_handle_key(&pt_gp.controls, &pt_gp, 'H', 0) &&
                               pt_sess.sim.selected_count == 1 &&
                               pt_sess.sim.selected[0] == 1,
                           "building keybind cycles Town Halls and centers camera")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
            }

            /* 6. Spearman (type 9) throw animation & spear projectile FX */
            pt_sess.sim.count = 0;
            memset(pt_sess.sim.effects, 0, sizeof(pt_sess.sim.effects));
            {
                WarSimUnit *sp = &pt_sess.sim.units[pt_sess.sim.count++];
                WarSimUnit *tgt = &pt_sess.sim.units[pt_sess.sim.count++];
                int saw_throw_frame = 0;
                int saw_spear_fx = 0;

                memset(sp, 0, sizeof(*sp));
                sp->active = 1;
                sp->type = 9; /* Spearman */
                sp->owner = 0;
                sp->hp = 60;
                sp->tx = 5;
                sp->ty = 5;
                sp->px = 5 * 16;
                sp->py = 5 * 16;
                sp->order = WAR_ORDER_ATTACK;
                sp->target_ref = 2;

                memset(tgt, 0, sizeof(*tgt));
                tgt->active = 1;
                tgt->type = 0;
                tgt->owner = 1;
                tgt->hp = 200;
                tgt->tx = 7;
                tgt->ty = 5;
                tgt->px = 7 * 16;
                tgt->py = 5 * 16;

                for (i = 0; i < 20; i++) {
                    int f;

                    war_sim_tick(&pt_sess.sim);
                    if (sp->frame == 5 || sp->frame == 20) {
                        saw_throw_frame = 1;
                    }
                    for (f = 0; f < WAR_SIM_MAX_EFFECTS; f++) {
                        if (pt_sess.sim.effects[f].active &&
                            pt_sess.sim.effects[f].kind == WAR_FX_PROJECTILE_SPEAR) {
                            saw_spear_fx = 1;
                        }
                    }
                }
                if (!check(saw_throw_frame && saw_spear_fx,
                           "spearman uses throw animation frames and spawns spear projectile")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                /* 6b. Archer (type 8) shoot animation & arrow sprite (0x15f) */
                memset(pt_sess.sim.effects, 0, sizeof(pt_sess.sim.effects));
                sp->type = 8;
                sp->attack_cooldown = 0;
                sp->anim_ip = 0;
                sp->frame = 0;
                tgt->hp = 200;
                {
                    int saw_aim = 0;
                    int saw_fire = 0;
                    int saw_arrow_fx = 0;

                    for (i = 0; i < 20; i++) {
                        int f;

                        war_sim_tick(&pt_sess.sim);
                        if (sp->frame == 20) {
                            saw_aim = 1;
                        }
                        if (sp->frame == 0) {
                            saw_fire = 1;
                        }
                        for (f = 0; f < WAR_SIM_MAX_EFFECTS; f++) {
                            if (pt_sess.sim.effects[f].active &&
                                pt_sess.sim.effects[f].kind == WAR_FX_PROJECTILE_ARROW) {
                                saw_arrow_fx = 1;
                            }
                        }
                    }
                    if (!check(saw_aim && saw_fire && saw_arrow_fx &&
                                   pt_sess.arrow_sprite.frame_count == 5,
                               "archer uses shoot frames (20,0) and loads 5-dir arrow sprite")) {
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                }
            }

            /* 7. Settings persistence for scroll_speed and building_keys */
            {
                WarSettings ws;
                WarSettings ws_loaded;
                char spath[1024];

                snprintf(spath, sizeof(spath),
                         "%s\\..\\..\\saves\\test-playtest-settings.cfg",
                         argv[1]);
                war_settings_defaults(&ws);
                ws.scroll_speed = 75;
                ws.key_scroll_speed = 85;
                ws.building_keys[0] = 'H';
                ws.building_keys[1] = 'B';
                snprintf(ws.player_name, sizeof(ws.player_name), "TOBIAS");
                if (!check(war_settings_save(&ws, spath) &&
                               war_settings_load(&ws_loaded, spath) &&
                               ws_loaded.scroll_speed == 75 &&
                               ws_loaded.key_scroll_speed == 85 &&
                               ws_loaded.building_keys[0] == 'H' &&
                               ws_loaded.building_keys[1] == 'B' &&
                               ws_loaded.building_keys[2] == 0 &&
                               strcmp(ws_loaded.player_name, "TOBIAS") == 0,
                           "settings persist scroll_speed, keys and player_name")) {
                    remove(spath);
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                remove(spath);
            }
            /* 8. Modernized Multiplayer & Co-op Lobby UI helpers */
            {
                static WarMpLobbyState mp_st;
                static WarMpMapPreview mp_prev_coop;
                static WarMpMapPreview mp_prev_lan;
                static WarMpMapPreview mp_prev_rnd;
                static WarMpAssets mp_ast;
                WarLanConfig lcfg;
                int ci;

                war_mp_lobby_state_reset(&mp_st);
                war_mp_lobby_set_name(&mp_st, 0, "TOBIAS");
                war_mp_lobby_set_name(&mp_st, 1, "MARCUS");
                if (!check(strcmp(mp_st.slot_names[0], "TOBIAS") == 0 &&
                               strcmp(mp_st.slot_names[1], "MARCUS") == 0,
                           "mp lobby stores slot player names")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                for (ci = 0; ci < 7; ci++) {
                    char msg[32];

                    snprintf(msg, sizeof(msg), "msg_%d\n\t", ci);
                    war_mp_lobby_chat_push(&mp_st, (uint8_t)(ci % 3), msg);
                }
                if (!check(mp_st.chat_count == WAR_MP_CHAT_MAX_LINES &&
                               strcmp(mp_st.chat[0].text, "msg_2  ") == 0 &&
                               strcmp(mp_st.chat[WAR_MP_CHAT_MAX_LINES - 1].text,
                                      "msg_6  ") == 0,
                           "mp lobby chat rolls buffer and sanitizes control chars")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_mp_lobby_scan_add(&mp_st, "192.168.1.10", 17771, "ORC 01",
                                      100);
                war_mp_lobby_scan_add(&mp_st, "192.168.1.10", 17771, "ORC 02",
                                      200);
                war_mp_lobby_scan_add(&mp_st, "192.168.1.20", 17771, "HUM 03",
                                      300);
                if (!check(mp_st.scan_count == 2 &&
                               strcmp(mp_st.scan_hosts[0].label, "ORC 02") == 0 &&
                               strcmp(mp_st.scan_hosts[1].ip, "192.168.1.20") == 0,
                           "mp lobby scan list deduplicates hosts and updates labels")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                if (!check(war_mp_assets_init(&mp_ast, war, war_size) &&
                               mp_ast.ready && mp_ast.icons.frame_count >= 10,
                           "mp assets load command icons 0x16b and palette")) {
                    war_mp_assets_free(&mp_ast);
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_mp_assets_free(&mp_ast);

                memset(&lcfg, 0, sizeof(lcfg));
                lcfg.active[0] = 1;
                lcfg.active[1] = 1;
                lcfg.race[1] = 1;
                if (!check(war_mp_map_preview_load(&mp_prev_coop, war, war_size,
                                                   0x78u, 0, 0, NULL) &&
                               mp_prev_coop.loaded &&
                               mp_prev_coop.mine_count > 0 &&
                               mp_prev_coop.unit_count > 0 &&
                               war_mp_map_preview_load(&mp_prev_lan, war,
                                                       war_size, 0x95u, 1, 0,
                                                       &lcfg) &&
                               mp_prev_lan.loaded &&
                               mp_prev_lan.mine_count > 0 &&
                               war_mp_map_preview_load(&mp_prev_rnd, war,
                                                       war_size, 0, 1, 1,
                                                       &lcfg) &&
                               mp_prev_rnd.loaded && mp_prev_rnd.is_random,
                           "mp map preview loads co-op campaign, lan skirmish and random")) {
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                if (!check(war_loc_init(argv[1], "de") &&
                               strcmp(war_loc_get("ui.mp_ui.hub_coop_title", ""),
                                      "KOOP-KAMPAGNE") == 0 &&
                               strcmp(war_loc_get("ui.mp_ui.ready", ""),
                                      "BEREIT") == 0 &&
                               strcmp(war_loc_get("ui.mp_ui.slot_open", ""),
                                      "Offen") == 0 &&
                               strcmp(war_loc_get("ui.mp_ui.locked_title", ""),
                                      "SPIEL (FEST)") == 0,
                           "mp ui de.json entries load cleanly")) {
                    war_loc_shutdown();
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_loc_shutdown();
                {
                    static WarSession slot_sess;

                    memset(&lcfg, 0, sizeof(lcfg));
                    lcfg.active[0] = 1;
                    lcfg.active[1] = 1;
                    lcfg.is_ai[1] = 1;
                    lcfg.active[2] = 1;
                    lcfg.is_ai[2] = 1;
                    lcfg.team[0] = 0;
                    lcfg.team[1] = 1;
                    lcfg.team[2] = 2;
                    lcfg.slot_diff[1] = WAR_AI_EASY;
                    lcfg.slot_diff[2] = WAR_AI_HARD;
                    lcfg.army[0] = 1;
                    if (!check(war_session_init_lan(&slot_sess, war, war_size,
                                                    0x95u, 0, &lcfg, 0) &&
                                   war_sim_ai_difficulty(&slot_sess.sim, 1) ==
                                       WAR_AI_EASY &&
                                   war_sim_ai_difficulty(&slot_sess.sim, 2) ==
                                       WAR_AI_HARD &&
                                   slot_sess.sim.team[2] == 2,
                               "lan session preserves per-slot AI difficulty and team")) {
                        war_session_shutdown(&slot_sess);
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&slot_sess);
                }
                {
                    static WarSession pause_sess;

                    memset(&pause_sess, 0, sizeof(pause_sess));
                    if (!check(war_session_init_coop(&pause_sess, war, war_size,
                                                     0x78u, 1, 0x1234u,
                                                     WAR_AI_CLASSIC, 0),
                               "coop pause test session init")) {
                        war_session_shutdown(&pause_sess);
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                    war_sim_order_for(&pause_sess.sim, 1, 0, 0, 0,
                                      WAR_ORDER_PAUSE);
                    if (!check(pause_sess.sim.paused == 1 &&
                                   pause_sess.sim.pause_by == 1,
                               "WAR_ORDER_PAUSE pauses coop sim and records seat")) {
                        war_session_shutdown(&pause_sess);
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                    war_sim_order_for(&pause_sess.sim, 0, 0, 0, 0,
                                      WAR_ORDER_PAUSE);
                    if (!check(pause_sess.sim.paused == 0,
                               "WAR_ORDER_PAUSE unpauses coop sim")) {
                        war_session_shutdown(&pause_sess);
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&pause_sess);
                }
                {
                    unsigned char raddr[16];
                    int rlen = 0;

                    if (!check(strcmp(WAR_RELAY_DEFAULT_HOST,
                                      "87.106.215.160") == 0 &&
                                   WAR_RELAY_DEFAULT_PORT == 25566u,
                               "relay background endpoint matches server config")) {
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                    if (!check(war_net_resolve("localhost", 25566u, raddr, &rlen) &&
                                   rlen > 0,
                               "war_net_resolve resolves DNS hostname localhost")) {
                        war_gameplay_leave(&pt_gp);
                        war_session_shutdown(&pt_sess);
                        free(war);
                        return 1;
                    }
                }
                if (!check(war_loc_init(argv[1], "de") &&
                               war_loc_entry_count() == 758 &&
                               strcmp(war_loc_get("ui.online.title", ""),
                                      "ONLINE-MEHRSPIELER") == 0 &&
                               strcmp(war_loc_get("ui.mp.online", ""),
                                      "@1O@2nline") == 0 &&
                               strcmp(war_loc_get("ui.mp.lan", ""),
                                      "@1L@2AN") == 0,
                           "online localization entries (758) load in de.json")) {
                    war_loc_shutdown();
                    war_gameplay_leave(&pt_gp);
                    war_session_shutdown(&pt_sess);
                    free(war);
                    return 1;
                }
                war_loc_shutdown();
#ifdef _WIN32
                {
                    STARTUPINFOA si;
                    PROCESS_INFORMATION pi;
                    char cmd[512];
                    int launched = 0;
                    const unsigned int test_port = 25581u;

                    memset(&si, 0, sizeof(si));
                    si.cb = sizeof(si);
                    memset(&pi, 0, sizeof(pi));
                    snprintf(cmd, sizeof(cmd),
                             "build\\warcraft-relay.exe --port %u --quiet",
                             test_port);
                    launched = CreateProcessA(NULL, cmd, NULL, NULL, FALSE,
                                              CREATE_NO_WINDOW, NULL, NULL, &si,
                                              &pi);
                    if (!launched) {
                        snprintf(cmd, sizeof(cmd),
                                 "warcraft-relay.exe --port %u --quiet",
                                 test_port);
                        launched = CreateProcessA(NULL, cmd, NULL, NULL, FALSE,
                                                  CREATE_NO_WINDOW, NULL, NULL,
                                                  &si, &pi);
                    }
                    if (check(launched != 0,
                              "launch warcraft-relay.exe for UDP relay e2e test")) {
                        WarNet ctrl_h;
                        WarNet ctrl_g;
                        WarNet ctrl_extra;
                        uint8_t pkt[64];
                        uint8_t rbuf[512];
                        size_t rsz = 0;
                        uint32_t room_id = 0;
                        uint32_t h_tok = 0;
                        uint32_t g_tok = 0;
                        char code[8] = {0};
                        int got_create = 0;
                        int got_list = 0;
                        int got_join = 0;
                        int got_full = 0;
                        int t;

                        SDL_Delay(120);
                        war_net_init(&ctrl_h, WAR_NET_MODE_CLIENT, "127.0.0.1",
                                     test_port, 0u);
                        war_net_init(&ctrl_g, WAR_NET_MODE_CLIENT, "127.0.0.1",
                                     test_port, 0u);
                        war_net_init(&ctrl_extra, WAR_NET_MODE_CLIENT,
                                     "127.0.0.1", test_port, 0u);

                        /* 1. Create public Co-op room */
                        memset(pkt, 0, sizeof(pkt));
                        war_rly_write_magic(pkt, WAR_RLY_CREATE_REQ);
                        pkt[5] = WAR_RLY_MODE_COOP;
                        pkt[6] = 1u;
                        war_rly_wr32(pkt + 8, 0x11223344u);
                        snprintf((char *)(pkt + 12), 16, "Alice");
                        snprintf((char *)(pkt + 28), 32, "01 WESTFALL");
                        war_net_send(&ctrl_h, pkt, 60u);
                        for (t = 0; t < 40 && !got_create; t++) {
                            if (war_net_recv(&ctrl_h, rbuf, sizeof(rbuf), &rsz) &&
                                war_rly_has_magic(rbuf, rsz) &&
                                rbuf[4] == WAR_RLY_CREATE_OK && rsz >= 28u) {
                                room_id = war_rly_rd32(rbuf + 12);
                                h_tok = war_rly_rd32(rbuf + 16);
                                memcpy(code, rbuf + 20, 8);
                                code[7] = '\0';
                                got_create = 1;
                            } else {
                                SDL_Delay(10);
                            }
                        }

                        /* 2. List public rooms */
                        memset(pkt, 0, sizeof(pkt));
                        war_rly_write_magic(pkt, WAR_RLY_LIST_REQ);
                        pkt[5] = WAR_RLY_MODE_ALL;
                        war_rly_wr32(pkt + 8, 1u);
                        war_net_send(&ctrl_g, pkt, 12u);
                        for (t = 0; t < 40 && !got_list; t++) {
                            if (war_net_recv(&ctrl_g, rbuf, sizeof(rbuf), &rsz) &&
                                war_rly_has_magic(rbuf, rsz) &&
                                rbuf[4] == WAR_RLY_LIST_RESP && rsz >= 12u &&
                                rbuf[5] >= 1u) {
                                if (memcmp(rbuf + 12, code, 6) == 0 &&
                                    strcmp((const char *)(rbuf + 24), "Alice") == 0) {
                                    got_list = 1;
                                }
                            } else {
                                SDL_Delay(10);
                            }
                        }

                        /* 3. Guest joins by room code */
                        memset(pkt, 0, sizeof(pkt));
                        war_rly_write_magic(pkt, WAR_RLY_JOIN_REQ);
                        war_rly_wr32(pkt + 8, 0x55667788u);
                        memcpy(pkt + 12, code, 8);
                        snprintf((char *)(pkt + 20), 16, "Bob");
                        war_net_send(&ctrl_g, pkt, 36u);
                        for (t = 0; t < 40 && !got_join; t++) {
                            if (war_net_recv(&ctrl_g, rbuf, sizeof(rbuf), &rsz) &&
                                war_rly_has_magic(rbuf, rsz) &&
                                rbuf[4] == WAR_RLY_JOIN_OK && rsz >= 44u) {
                                g_tok = war_rly_rd32(rbuf + 16);
                                got_join = (war_rly_rd32(rbuf + 12) == room_id &&
                                            strcmp((const char *)(rbuf + 28),
                                                   "Alice") == 0);
                            } else {
                                SDL_Delay(10);
                            }
                        }

                        /* 4. Third client gets ROOM IS FULL */
                        war_rly_wr32(pkt + 8, 0x99aabbccu);
                        war_net_send(&ctrl_extra, pkt, 36u);
                        for (t = 0; t < 40 && !got_full; t++) {
                            if (war_net_recv(&ctrl_extra, rbuf, sizeof(rbuf),
                                             &rsz) &&
                                war_rly_has_magic(rbuf, rsz) &&
                                rbuf[4] == WAR_RLY_ERR &&
                                rbuf[5] == WAR_RLY_ERR_FULL) {
                                got_full = 1;
                            } else {
                                SDL_Delay(10);
                            }
                        }

                        war_net_free(&ctrl_h);
                        war_net_free(&ctrl_g);
                        war_net_free(&ctrl_extra);

                        if (!check(got_create && strlen(code) == 6 && got_list &&
                                       got_join && got_full,
                                   "relay server creates, lists, joins and rejects 3rd peer")) {
                            TerminateProcess(pi.hProcess, 0);
                            CloseHandle(pi.hProcess);
                            CloseHandle(pi.hThread);
                            war_gameplay_leave(&pt_gp);
                            war_session_shutdown(&pt_sess);
                            free(war);
                            return 1;
                        }

                        /* 5. Transparent WarNet relay data + peer leave -> BYE */
                        {
                            WarNet rly_h;
                            WarNet rly_g;
                            const uint8_t msg_hg[5] = {0x42u, 1u, 9u, 8u, 7u};
                            const uint8_t msg_gh[4] = {0x41u, 1u, 2u, 3u};
                            char fip[32];
                            unsigned int fprt = 0;
                            int got_hg = 0;
                            int got_gh = 0;
                            int got_bye = 0;

                            war_net_init_relay(&rly_h, WAR_NET_MODE_HOST,
                                               "127.0.0.1", test_port, room_id,
                                               h_tok, 0u, code);
                            war_net_init_relay(&rly_g, WAR_NET_MODE_CLIENT,
                                               "127.0.0.1", test_port, room_id,
                                               g_tok, 1u, code);
                            SDL_Delay(20);
                            war_net_send(&rly_h, msg_hg, sizeof(msg_hg));
                            war_net_send(&rly_g, msg_gh, sizeof(msg_gh));
                            for (t = 0; t < 40 && (!got_hg || !got_gh); t++) {
                                if (!got_hg &&
                                    war_net_recv_from(&rly_g, rbuf, sizeof(rbuf),
                                                      &rsz, fip, sizeof(fip),
                                                      &fprt) &&
                                    rsz == sizeof(msg_hg) &&
                                    memcmp(rbuf, msg_hg, sizeof(msg_hg)) == 0 &&
                                    strcmp(fip, "ONLINE") == 0) {
                                    got_hg = 1;
                                }
                                if (!got_gh &&
                                    war_net_recv_from(&rly_h, rbuf, sizeof(rbuf),
                                                      &rsz, fip, sizeof(fip),
                                                      &fprt) &&
                                    rsz == sizeof(msg_gh) &&
                                    memcmp(rbuf, msg_gh, sizeof(msg_gh)) == 0) {
                                    got_gh = 1;
                                }
                                SDL_Delay(10);
                            }
                            war_net_free(&rly_g);
                            for (t = 0; t < 40 && !got_bye; t++) {
                                if (war_net_recv(&rly_h, rbuf, sizeof(rbuf),
                                                 &rsz) &&
                                    rsz >= 2u && rbuf[0] == 0x44u) {
                                    got_bye = 1;
                                } else {
                                    SDL_Delay(10);
                                }
                            }
                            war_net_free(&rly_h);
                            if (!check(got_hg && got_gh && got_bye,
                                       "war_net relay forwards bidirectional game packets and synthesizes BYE on leave")) {
                                TerminateProcess(pi.hProcess, 0);
                                CloseHandle(pi.hProcess);
                                CloseHandle(pi.hThread);
                                war_gameplay_leave(&pt_gp);
                                war_session_shutdown(&pt_sess);
                                free(war);
                                return 1;
                            }
                        }
                        TerminateProcess(pi.hProcess, 0);
                        WaitForSingleObject(pi.hProcess, 1000);
                        CloseHandle(pi.hProcess);
                        CloseHandle(pi.hThread);
                    }
                }
#endif
            }

            war_gameplay_leave(&pt_gp);
            war_session_shutdown(&pt_sess);
        }

        /* v0.3.2 co-op bugfixes & new features */
        {
            static WarSession fx_sess;
            WarGameplay fx_gp;

            /* 1. Unit slot reuse when sim->count == WAR_SIM_MAX_UNITS */
            if (!check(war_session_init_coop(&fx_sess, war, war_size, 0x79, 0,
                                             0x1234u, WAR_AI_CLASSIC, 0),
                       "init co-op mission 2 for regression checks")) {
                free(war);
                return 1;
            }
            {
                WarSim *s = &fx_sess.sim;
                int k;
                uint16_t sel1[1];

                for (k = s->count; k < WAR_SIM_MAX_UNITS; k++) {
                    memset(&s->units[k], 0, sizeof(s->units[k]));
                    s->units[k].active = 0;
                    s->units[k].type = WAR_SIM_CORPSE_TYPE;
                }
                s->count = WAR_SIM_MAX_UNITS;
                s->units[0].active = 1;
                s->units[0].owner = 0;
                s->units[0].type = 2; /* Peasant */
                s->units[0].tx = 10;
                s->units[0].ty = 10;
                s->units[0].px = 160;
                s->units[0].py = 160;
                s->units[0].hp = 40;
                s->gold[0] = 5000;
                s->lumber[0] = 5000;
                {
                    int cx, cy;

                    for (cy = 9; cy <= 13; cy++) {
                        for (cx = 10; cx <= 15; cx++) {
                            fx_sess.terrain.flags[cy * 64 + cx] = 0;
                        }
                    }
                }
                sel1[0] = 0;
                war_sim_select(s, sel1, 1);
                war_sim_order(s, 12, 10,
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | 0x20u),
                              WAR_ORDER_BUILD);
                {
                    int found_new_farm = 0;

                    for (k = 0; k < s->count; k++) {
                        if (s->units[k].active && s->units[k].type == 0x20u &&
                            s->units[k].tx == 12 && s->units[k].ty == 10) {
                            found_new_farm = 1;
                            break;
                        }
                    }
                    if (!check(found_new_farm,
                               "unit slot reuse allows building at WAR_SIM_MAX_UNITS")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                }
            }
            war_session_shutdown(&fx_sess);

            /* 2. Kennel (0x2d) & Tower (0x27) build, train, research + spell rows */
            {
                WarSim ks;
                uint16_t ksel[1] = {0};

                war_sim_init(&ks, 1);
                ks.count = 3;
                ks.gold[0] = 8000;
                ks.lumber[0] = 4000;
                ks.units[0].active = 1;
                ks.units[0].owner = 0;
                ks.units[0].type = 3; /* Peon */
                ks.units[0].tx = 10;
                ks.units[0].ty = 10;
                ks.units[0].px = 160;
                ks.units[0].py = 160;
                ks.units[0].hp = 40;
                ks.units[1].active = 1;
                ks.units[1].owner = 0;
                ks.units[1].type = 0x2b; /* Orc Lumber Mill */
                ks.units[1].tx = 20;
                ks.units[1].ty = 20;
                ks.units[1].hp = 600;
                ks.units[2].active = 1;
                ks.units[2].owner = 0;
                ks.units[2].type = 0x2f; /* Orc Blacksmith */
                ks.units[2].tx = 25;
                ks.units[2].ty = 20;
                ks.units[2].hp = 800;
                war_sim_select(&ks, ksel, 1);
                if (!check(war_sim_unit_build(&ks, &ks.units[0], 0x2d, 12, 10) &&
                               war_sim_unit_build(&ks, &ks.units[0], 0x27, 16, 10),
                           "orc kennel 0x2d and tower 0x27 build with prerequisites")) {
                    free(war);
                    return 1;
                }
                ks.units[3].under_construction = 0;
                ks.units[3].hp = war_sim_unit_max_hp(0x2d);
                ks.units[4].under_construction = 0;
                ks.units[4].hp = war_sim_unit_max_hp(0x27);
                ks.units[5].active = 1;
                ks.units[5].owner = 0;
                ks.units[5].type = 0x21; /* Farm for food */
                ks.units[5].tx = 30;
                ks.units[5].ty = 20;
                ks.units[5].hp = 400;
                ks.count = 6;
                if (!check(war_sim_unit_research(&ks, &ks.units[3], 2) &&
                               war_sim_unit_train(&ks, &ks.units[4], 0x0b) &&
                               war_sim_spell_research_row(0x16) == 3 &&
                               war_sim_spell_research_row(0x18) == 3 &&
                               war_sim_spell_research_row(0x17) == 5 &&
                               war_sim_spell_research_row(0x19) == 5,
                           "kennel research, tower train warlock, and minor/major summon rows")) {
                    free(war);
                    return 1;
                }
            }

            /* 3. Walls (0x35) block units, road (+10% speed), and wall attack damage */
            if (!check(war_session_init(&fx_sess, war, war_size, 0x77, 0, 0),
                       "init session for wall and road checks")) {
                free(war);
                return 1;
            }
            {
                WarSim *s = &fx_sess.sim;
                uint16_t hall_idx = 0;
                uint16_t foot_idx = 0;
                uint16_t sel1[1];
                int k;

                for (k = 0; k < s->count; k++) {
                    if (s->units[k].owner == 0 &&
                        s->units[k].type == WAR_SIM_TOWN_HALL_TYPE) {
                        hall_idx = (uint16_t)k;
                    } else if (s->units[k].owner == 0 &&
                               s->units[k].type == 0) {
                        foot_idx = (uint16_t)k;
                    }
                }
                s->gold[0] = 2000;
                sel1[0] = hall_idx;
                war_sim_select(s, sel1, 1);
                {
                    int wx = (int)s->units[hall_idx].tx - 4;
                    int wy = (int)s->units[hall_idx].ty;

                    /* Clear a test strip near Town Hall and around (20..26, 20) */
                    for (k = -2; k <= 2; k++) {
                        fx_sess.terrain.flags[wy * 64 + (wx + k)] = 0;
                    }
                    for (k = 18; k <= 28; k++) {
                        fx_sess.terrain.flags[20 * 64 + k] = 0;
                        fx_sess.terrain.flags[19 * 64 + k] = 0;
                        fx_sess.terrain.flags[21 * 64 + k] = 0;
                    }
                    war_sim_order(s, (int16_t)wx, (int16_t)wy,
                                  (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                             WAR_SIM_WALL_TYPE),
                                  WAR_ORDER_BUILD);
                    if (!check((fx_sess.terrain.flags[wy * 64 + wx] & 0x000cu) ==
                                   0x000cu,
                               "wall placement sets blocking 0x0c flag and finished tile")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                    foot_idx = (uint16_t)s->count;
                    memset(&s->units[foot_idx], 0, sizeof(s->units[foot_idx]));
                    s->units[foot_idx].active = 1;
                    s->units[foot_idx].owner = 0;
                    s->units[foot_idx].type = 0; /* Footman */
                    s->units[foot_idx].hp = 60;
                    s->count++;
                    s->units[foot_idx].tx = (int16_t)(wx - 1);
                    s->units[foot_idx].ty = (int16_t)wy;
                    s->units[foot_idx].px = (wx - 1) * 16;
                    s->units[foot_idx].py = wy * 16;
                    sel1[0] = foot_idx;
                    war_sim_select(s, sel1, 1);
                    war_sim_order(s, (int16_t)wx, (int16_t)wy, 0,
                                  WAR_ORDER_ATTACK);
                    for (k = 0; k < 120; k++) {
                        war_sim_tick(s);
                    }
                    if (!check((fx_sess.terrain.flags[wy * 64 + wx] & 0x000cu) ==
                                   0x000cu,
                               "non-siege unit cannot attack built wall")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                    {
                        uint16_t cat_idx = (uint16_t)s->count;

                        memset(&s->units[cat_idx], 0, sizeof(s->units[cat_idx]));
                        s->units[cat_idx].active = 1;
                        s->units[cat_idx].owner = 0;
                        s->units[cat_idx].type = 4; /* Human Catapult */
                        s->units[cat_idx].hp = 120;
                        s->units[cat_idx].tx = (int16_t)(wx - 5);
                        s->units[cat_idx].ty = (int16_t)wy;
                        s->units[cat_idx].px = (wx - 5) * 16;
                        s->units[cat_idx].py = wy * 16;
                        s->count++;
                        sel1[0] = cat_idx;
                        war_sim_select(s, sel1, 1);
                        war_sim_order(s, (int16_t)wx, (int16_t)wy, 0,
                                      WAR_ORDER_ATTACK);
                        for (k = 0; k < 400 &&
                                    (fx_sess.terrain.flags[wy * 64 + wx] &
                                     0x000cu) == 0x000cu;
                             k++) {
                            war_sim_tick(s);
                        }
                        if (!check((fx_sess.terrain.flags[wy * 64 + wx] &
                                    0x000cu) == 0,
                                   "siege weapon can attack and destroy built wall")) {
                            war_session_shutdown(&fx_sess);
                            free(war);
                            return 1;
                        }
                    }
                }

                /* Road +10% speed check */
                war_sim_order(s, 20, 20,
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                         WAR_SIM_ROAD_TYPE),
                              WAR_ORDER_BUILD);
                for (k = 20; k <= 26; k++) {
                    war_terrain_place_road(&fx_sess.terrain, k, 19);
                }
                {
                    WarSimUnit *r_unit = &s->units[foot_idx];
                    WarSimUnit *n_unit;
                    int r_idx;

                    r_idx = s->count++;
                    n_unit = &s->units[r_idx];
                    memset(n_unit, 0, sizeof(*n_unit));
                    n_unit->active = 1;
                    n_unit->owner = 0;
                    n_unit->type = 0;
                    n_unit->hp = 60;
                    n_unit->tx = 20;
                    n_unit->ty = 21;
                    n_unit->px = 20 * 16;
                    n_unit->py = 21 * 16;
                    n_unit->order = WAR_ORDER_MOVE;
                    n_unit->dest_x = 26;
                    n_unit->dest_y = 21;

                    r_unit = &s->units[foot_idx];
                    memset(r_unit, 0, sizeof(*r_unit));
                    r_unit->active = 1;
                    r_unit->owner = 0;
                    r_unit->type = 0;
                    r_unit->hp = 60;
                    r_unit->tx = 20;
                    r_unit->ty = 19;
                    r_unit->px = 20 * 16;
                    r_unit->py = 19 * 16;
                    r_unit->order = WAR_ORDER_MOVE;
                    r_unit->dest_x = 26;
                    r_unit->dest_y = 19;
                    for (k = 0; k < 60; k++) {
                        war_sim_tick(s);
                    }
                    if (!check(r_unit->px >= n_unit->px + 8 &&
                                   r_unit->px <= n_unit->px + 10,
                               "units walk faster on roads (+15%)")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                }
            }
            war_session_shutdown(&fx_sess);

            /* 4. Stationary AI in Mission 2 (no base) stays put, does not launch wave */
            if (!check(war_session_init(&fx_sess, war, war_size, 0x79, 0, 0),
                       "init mission 2 for stationary ai check")) {
                free(war);
                return 1;
            }
            {
                int k;
                int16_t start_x[64];
                int16_t start_y[64];
                int n_en = 0;
                int moved = 0;

                for (k = 0; k < fx_sess.sim.count && n_en < 64; k++) {
                    if (fx_sess.sim.units[k].active &&
                        fx_sess.sim.units[k].owner == 1) {
                        start_x[n_en] = fx_sess.sim.units[k].tx;
                        start_y[n_en] = fx_sess.sim.units[k].ty;
                        n_en++;
                    }
                }
                for (k = 0; k < 2000; k++) {
                    war_sim_tick(&fx_sess.sim);
                }
                n_en = 0;
                for (k = 0; k < fx_sess.sim.count && n_en < 64; k++) {
                    if (fx_sess.sim.units[k].active &&
                        fx_sess.sim.units[k].owner == 1) {
                        if (fx_sess.sim.units[k].tx != start_x[n_en] ||
                            fx_sess.sim.units[k].ty != start_y[n_en]) {
                            moved = 1;
                        }
                        n_en++;
                    }
                }
                if (!check(!moved,
                           "stationary AI in mission 2 does not charge across map")) {
                    war_session_shutdown(&fx_sess);
                    free(war);
                    return 1;
                }
            }
            war_session_shutdown(&fx_sess);

            /* 5. Lumber Mill drop-off, Player Cleric auto-heal, Necrolyte auto-raise,
                  Spearman target rotation, Catapult/Warlock/Skeleton anims, Formations */
            {
                WarSim s;
                uint16_t sel[4];
                int k;
                int step;

                war_sim_init(&s, 1);
                s.ai_enabled = 1;
                s.count = 4;
                /* 0: Peasant carrying lumber, 1: Lumber Mill (0x2a), 2: Cleric, 3: Wounded Footman */
                s.units[0].active = 1;
                s.units[0].owner = 0;
                s.units[0].type = 2;
                s.units[0].tx = 12;
                s.units[0].ty = 10;
                s.units[0].px = 12 * 16;
                s.units[0].py = 10 * 16;
                s.units[0].hp = 40;
                s.units[0].carry = WAR_SIM_LUMBER_LOAD;
                s.units[0].carry_kind = WAR_HARVEST_LUMBER;
                s.units[0].harvest_flags = WAR_HARVEST_LUMBER;
                s.units[1].active = 1;
                s.units[1].owner = 0;
                s.units[1].type = 0x2a; /* Lumber Mill */
                s.units[1].tx = 14;
                s.units[1].ty = 10;
                s.units[1].px = 14 * 16;
                s.units[1].py = 10 * 16;
                s.units[1].hp = 600;
                s.units[2].active = 1;
                s.units[2].owner = 0;
                s.units[2].type = 0x0c; /* Cleric */
                s.units[2].tx = 5;
                s.units[2].ty = 5;
                s.units[2].px = 5 * 16;
                s.units[2].py = 5 * 16;
                s.units[2].hp = 40;
                s.units[2].mana = 100;
                s.units[3].active = 1;
                s.units[3].owner = 0;
                s.units[3].type = 0; /* Wounded Footman */
                s.units[3].tx = 6;
                s.units[3].ty = 5;
                s.units[3].px = 6 * 16;
                s.units[3].py = 5 * 16;
                s.units[3].hp = 20;
                s.upgrades[0][6] = 1; /* Healing researched */

                sel[0] = 0;
                war_sim_select(&s, sel, 1);
                war_sim_order(&s, 14, 10, 0, WAR_ORDER_RETURN);
                for (step = 0; step < 200 && s.units[0].carry > 0; step++) {
                    war_sim_tick(&s);
                }
                if (!check(s.units[0].carry == 0 && s.lumber[0] == WAR_SIM_LUMBER_LOAD,
                           "worker drops off lumber at lumber mill") ||
                    !check(s.units[3].hp > 20,
                           "player cleric auto-heals wounded ally once researched")) {
                    free(war);
                    return 1;
                }

                /* Spearman target switch turns facing + Catapult/Warlock/Skeleton anim safety */
                war_sim_init(&s, 1);
                s.count = 6;
                s.units[0].active = 1;
                s.units[0].owner = 0;
                s.units[0].type = 9; /* Spearman */
                s.units[0].tx = 10;
                s.units[0].ty = 10;
                s.units[0].px = 160;
                s.units[0].py = 160;
                s.units[0].hp = 60;
                s.units[1].active = 1;
                s.units[1].owner = 1;
                s.units[1].type = 0;
                s.units[1].tx = 13;
                s.units[1].ty = 10;
                s.units[1].hp = 60;
                s.units[2].active = 1;
                s.units[2].owner = 1;
                s.units[2].type = 0;
                s.units[2].tx = 7;
                s.units[2].ty = 10;
                s.units[2].hp = 60;
                s.units[3].active = 1;
                s.units[3].owner = 0;
                s.units[3].type = 4; /* Catapult */
                s.units[3].tx = 20;
                s.units[3].ty = 20;
                s.units[3].hp = 120;
                s.units[3].order = WAR_ORDER_ATTACK;
                s.units[3].target_ref = 2;
                s.units[4].active = 1;
                s.units[4].owner = 0;
                s.units[4].type = 0x0b; /* Warlock */
                s.units[4].tx = 13;
                s.units[4].ty = 12;
                s.units[4].hp = 40;
                s.units[4].order = WAR_ORDER_ATTACK;
                s.units[4].target_ref = 2;
                s.units[5].active = 1;
                s.units[5].owner = 0;
                s.units[5].type = 0x1a; /* Skeleton */
                s.units[5].tx = 13;
                s.units[5].ty = 11;
                s.units[5].hp = 40;
                s.units[5].order = WAR_ORDER_ATTACK;
                s.units[5].target_ref = 2;
                sel[0] = 0;
                war_sim_select(&s, sel, 1);
                war_sim_order(&s, 13, 10, 2, WAR_ORDER_ATTACK);
                war_sim_tick(&s);
                {
                    uint8_t east_face = s.units[0].facing;

                    war_sim_order(&s, 7, 10, 3, WAR_ORDER_ATTACK);
                    if (!check(east_face == 2 && s.units[0].facing == 6,
                               "spearman rotates immediately on target switch")) {
                        free(war);
                        return 1;
                    }
                }
                {
                    int anim_bad = 0;

                    for (k = 0; k < 20; k++) {
                        war_sim_tick(&s);
                        if (s.units[3].frame == 10 || s.units[3].frame == 25 ||
                            s.units[3].frame == 35 ||
                            s.units[4].frame == 10 || s.units[4].frame == 25 ||
                            s.units[4].frame == 40 ||
                            s.units[5].frame == 10 || s.units[5].frame == 25 ||
                            s.units[5].frame == 40) {
                            anim_bad = 1;
                        }
                    }
                    if (!check(!anim_bad,
                               "catapult/warlock/skeleton attacks never play death frames")) {
                        free(war);
                        return 1;
                    }
                }

                /* Formation: melee in front of catapult toward destination */
                war_sim_init(&s, 1);
                s.count = 2;
                s.units[0].active = 1;
                s.units[0].owner = 0;
                s.units[0].type = 4; /* Catapult (tier 2) */
                s.units[0].tx = 10;
                s.units[0].ty = 10;
                s.units[0].px = 160;
                s.units[0].py = 160;
                s.units[0].hp = 120;
                s.units[1].active = 1;
                s.units[1].owner = 0;
                s.units[1].type = 0; /* Footman (tier 0) */
                s.units[1].tx = 11;
                s.units[1].ty = 10;
                s.units[1].px = 11 * 16;
                s.units[1].py = 10 * 16;
                s.units[1].hp = 60;
                sel[0] = 0;
                sel[1] = 1;
                war_sim_select(&s, sel, 2);
                war_sim_order(&s, 30, 10, 0, WAR_ORDER_MOVE);
                if (!check(s.units[1].dest_x > s.units[0].dest_x,
                           "formation places melee front and catapult rear")) {
                    free(war);
                    return 1;
                }

                /* Co-op global production bar seat tracking & click-to-cancel */
                if (!check(war_session_init_coop(&fx_sess, war, war_size, 0x77,
                                                 0, 1u, WAR_AI_CLASSIC, 0),
                           "init coop session for global prod cancel test")) {
                    free(war);
                    return 1;
                }
                war_gameplay_enter(&fx_gp, &fx_sess, 1);
                {
                    WarSim *cs = &fx_sess.sim;
                    uint16_t csel[1] = {0};
                    uint16_t bref = 0;
                    uint8_t pk = 0, pa = 0, ps = 0;
                    uint32_t g_before;

                    cs->count = 2;
                    memset(&cs->units[0], 0, sizeof(cs->units[0]));
                    cs->units[0].active = 1;
                    cs->units[0].owner = 0;
                    cs->units[0].type = 0x22; /* Barracks */
                    cs->units[0].tx = 10;
                    cs->units[0].ty = 10;
                    cs->units[0].hp = 800;
                    memset(&cs->units[1], 0, sizeof(cs->units[1]));
                    cs->units[1].active = 1;
                    cs->units[1].owner = 0;
                    cs->units[1].type = 0x20; /* Farm */
                    cs->units[1].tx = 14;
                    cs->units[1].ty = 10;
                    cs->units[1].hp = 400;
                    cs->gold[0] = 2000;
                    war_sim_select_for(cs, 1, csel, 1);
                    war_sim_order_for(cs, 1, 0, 0, 0, WAR_ORDER_TRAIN);
                    g_before = war_sim_player_gold(cs, 0);
                    if (!check(cs->units[0].train_queued &&
                                   cs->units[0].train_seat == 1 &&
                                   war_gameplay_hud_global_prod_hit(
                                       &fx_gp, WAR_GAMEPLAY_VIEW_X + 10,
                                       WAR_GAMEPLAY_VIEW_Y + 10, &bref, &pk,
                                       &pa, &ps) &&
                                   bref == 1 && pk == 0 && pa == 0 && ps == 1,
                               "global prod bar tracks co-op seat and hit-tests icon")) {
                        war_gameplay_leave(&fx_gp);
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                    war_sim_order_for(
                        cs, 0, (int16_t)(ps + 1u),
                        (int16_t)(0x4000u | ((uint16_t)pk << 8) | pa),
                        bref, WAR_ORDER_CANCEL);
                    if (!check(!cs->units[0].train_queued &&
                                   war_sim_player_gold(cs, 0) > g_before,
                               "global prod bar cancel stops production and refunds gold")) {
                        war_gameplay_leave(&fx_gp);
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                }
                war_gameplay_leave(&fx_gp);
                war_session_shutdown(&fx_sess);

                /* 6. Necrolyte auto-raise-dead, Gold Mine bottom entrance routing,
                      A* around U-wall, Mission 10 no-Hall gold + PLGL save/load +
                      WAR_ORDER_DEBUG_RES/WIN + WarSettings unlock persistence */
                {
                    WarSim ns;
                    uint16_t nsel[1] = {0};
                    int crossed_mine = 0;
                    int raised = 0;
                    int step;

                    /* Necrolyte auto-raise-dead */
                    war_sim_init(&ns, 1);
                    ns.ai_enabled = 1;
                    ns.count = 2;
                    ns.units[0].active = 1;
                    ns.units[0].owner = 0;
                    ns.units[0].type = 0x0d; /* Necrolyte */
                    ns.units[0].tx = 10;
                    ns.units[0].ty = 10;
                    ns.units[0].px = 10 * 16;
                    ns.units[0].py = 10 * 16;
                    ns.units[0].hp = 40;
                    ns.units[0].mana = 120;
                    ns.units[1].active = 1;
                    ns.units[1].owner = 4;
                    ns.units[1].type = WAR_SIM_CORPSE_TYPE;
                    ns.units[1].tx = 11;
                    ns.units[1].ty = 10;
                    ns.units[1].px = 11 * 16;
                    ns.units[1].py = 10 * 16;
                    ns.units[1].hp = 1;
                    ns.upgrades[0][6] = 1; /* Raise Dead researched */
                    for (step = 0; step < 30; step++) {
                        war_sim_tick(&ns);
                    }
                    for (step = 0; step < ns.count; step++) {
                        if (ns.units[step].active &&
                            ns.units[step].type == 0x1a &&
                            ns.units[step].owner == 0) {
                            raised = 1;
                        }
                    }
                    if (!check(raised,
                               "player necrolyte auto-raises corpse once researched")) {
                        free(war);
                        return 1;
                    }

                    /* Gold Mine bottom entrance routing: worker north of mine routes around */
                    war_sim_init(&ns, 1);
                    ns.count = 2;
                    ns.units[0].active = 1;
                    ns.units[0].owner = 0;
                    ns.units[0].type = 2; /* Peasant */
                    ns.units[0].tx = 11;
                    ns.units[0].ty = 8;
                    ns.units[0].px = 11 * 16;
                    ns.units[0].py = 8 * 16;
                    ns.units[0].hp = 40;
                    ns.units[1].active = 1;
                    ns.units[1].owner = 4;
                    ns.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
                    ns.units[1].tx = 10;
                    ns.units[1].ty = 10;
                    ns.units[1].px = 10 * 16;
                    ns.units[1].py = 10 * 16;
                    ns.units[1].gold = 1000;
                    war_sim_select(&ns, nsel, 1);
                    war_sim_order(&ns, 11, 11, 2, WAR_ORDER_HARVEST);
                    for (step = 0; step < 260 && ns.units[0].carry == 0; step++) {
                        war_sim_tick(&ns);
                        if (ns.units[0].tx >= 10 && ns.units[0].tx <= 12 &&
                            ns.units[0].ty >= 10 && ns.units[0].ty <= 12) {
                            crossed_mine = 1;
                        }
                    }
                    if (!check(!crossed_mine &&
                                   ns.units[0].carry == WAR_SIM_GOLD_LOAD &&
                                   ns.units[0].ty >= 12,
                               "worker north of gold mine walks around to bottom entrance")) {
                        free(war);
                        return 1;
                    }

                    /* A* pathfinding around a blocking wall */
                    war_sim_init(&ns, 1);
                    ns.count = 5;
                    ns.units[0].active = 1;
                    ns.units[0].owner = 0;
                    ns.units[0].type = 0;
                    ns.units[0].tx = 10;
                    ns.units[0].ty = 10;
                    ns.units[0].px = 10 * 16;
                    ns.units[0].py = 10 * 16;
                    ns.units[0].hp = 60;
                    /* Blocking buildings at x=12, y=9..12 */
                    for (step = 1; step <= 2; step++) {
                        ns.units[step].active = 1;
                        ns.units[step].owner = 1;
                        ns.units[step].type = 0x20; /* 2x2 Farm */
                        ns.units[step].tx = 12;
                        ns.units[step].ty = (int16_t)(7 + step * 2);
                        ns.units[step].hp = 400;
                    }
                    ns.units[3].active = 1;
                    ns.units[3].owner = 1;
                    ns.units[3].type = 0x20;
                    ns.units[3].tx = 10;
                    ns.units[3].ty = 8;
                    ns.units[3].hp = 400;
                    ns.units[4].active = 1;
                    ns.units[4].owner = 1;
                    ns.units[4].type = 0x20;
                    ns.units[4].tx = 10;
                    ns.units[4].ty = 12;
                    ns.units[4].hp = 400;
                    war_sim_select(&ns, nsel, 1);
                    war_sim_order(&ns, 15, 10, 0, WAR_ORDER_MOVE);
                    for (step = 0; step < 320 &&
                                   (ns.units[0].tx != 15 ||
                                    ns.units[0].ty != 10);
                         step++) {
                        war_sim_tick(&ns);
                    }
                    if (!check(ns.units[0].tx == 15 && ns.units[0].ty == 10,
                               "a* routes unit cleanly around concave obstacle")) {
                        free(war);
                        return 1;
                    }
                }

                /* Mission 10 (no-Town-Hall) gold pool, WAR_ORDER_DEBUG_RES/WIN, PLGL save/load */
                if (!check(war_session_init_coop(&fx_sess, war, war_size, 0x89,
                                                 0, 1u, WAR_AI_CLASSIC, 0),
                           "init co-op mission 10 (no town hall) for gold test")) {
                    free(war);
                    return 1;
                }
                {
                    uint32_t g0 = war_sim_player_gold(&fx_sess.sim, 0);
                    char spath[1024];
                    WarSession loaded_m10;
                    WarSettings ws;
                    WarSettings ws2;
                    char cfg_path[1024];

                    war_sim_order(&fx_sess.sim, 1000, 0, 0, WAR_ORDER_DEBUG_RES);
                    war_sim_order(&fx_sess.sim, 0, 0, 0, WAR_ORDER_DEBUG_WIN);
                    if (!check(g0 > 0 &&
                                   war_sim_player_gold(&fx_sess.sim, 0) == g0 + 1000u &&
                                   fx_sess.sim.debug_win_flag == 1,
                               "no-town-hall mission keeps starting gold and debug orders sync")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                    snprintf(spath, sizeof(spath), "%s\\..\\..\\saves\\test-plgl.sav",
                             argv[1]);
                    memset(&loaded_m10, 0, sizeof(loaded_m10));
                    if (!check(war_save_write(&fx_sess, spath) &&
                                   war_save_load(&loaded_m10, war, war_size, spath) &&
                                   war_sim_player_gold(&loaded_m10.sim, 0) == g0 + 1000u,
                               "plgl save/load preserves shared player gold pool")) {
                        war_session_shutdown(&loaded_m10);
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&loaded_m10);
                    remove(spath);

                    snprintf(cfg_path, sizeof(cfg_path),
                             "%s\\..\\..\\saves\\test-unlock-settings.cfg",
                             argv[1]);
                    war_settings_defaults(&ws);
                    ws.unlocked_human = 5;
                    ws.unlocked_orc = 7;
                    war_settings_save(&ws, cfg_path);
                    war_settings_defaults(&ws2);
                    war_settings_load(&ws2, cfg_path);
                    remove(cfg_path);
                    if (!check(ws2.unlocked_human == 5 && ws2.unlocked_orc == 7,
                               "settings persist unlocked_human and unlocked_orc")) {
                        war_session_shutdown(&fx_sess);
                        free(war);
                        return 1;
                    }
                }
                war_session_shutdown(&fx_sess);

                /* 7. v0.3.3 Playtest Bugfixes & New Features */
                {
                    WarSim ts;
                    uint16_t tsel[32];
                    int k;

                    /* 7a. Spearman right-click does NOT reset attack_cooldown; cooldown ticks during move/idle */
                    war_sim_init(&ts, 1);
                    ts.count = 2;
                    ts.units[0].active = 1;
                    ts.units[0].owner = 0;
                    ts.units[0].type = 9; /* Spearman */
                    ts.units[0].tx = 10;
                    ts.units[0].ty = 10;
                    ts.units[0].px = 160;
                    ts.units[0].py = 160;
                    ts.units[0].hp = 45;
                    ts.units[1].active = 1;
                    ts.units[1].owner = 1;
                    ts.units[1].type = 0; /* Footman */
                    ts.units[1].tx = 13;
                    ts.units[1].ty = 10;
                    ts.units[1].px = 13 * 16;
                    ts.units[1].py = 10 * 16;
                    ts.units[1].hp = 500;
                    tsel[0] = 0;
                    war_sim_select(&ts, tsel, 1);
                    war_sim_order(&ts, 13, 10, 2, WAR_ORDER_ATTACK);
                    war_sim_tick(&ts);
                    if (!check(ts.units[1].hp < 500 && ts.units[0].attack_cooldown > 0,
                               "spearman fires initial shot and enters cooldown")) {
                        free(war);
                        return 1;
                    }
                    {
                        uint16_t hp_after_first = ts.units[1].hp;
                        uint8_t cd_before = ts.units[0].attack_cooldown;

                        war_sim_order(&ts, 13, 10, 2, WAR_ORDER_ATTACK);
                        if (!check(ts.units[0].attack_cooldown == cd_before,
                                   "right-click attack order preserves remaining cooldown")) {
                            free(war);
                            return 1;
                        }
                        war_sim_tick(&ts);
                        if (!check(ts.units[1].hp == hp_after_first &&
                                       ts.units[0].attack_cooldown == cd_before - 1u,
                                   "spearman cannot rapid-fire on repeated right-clicks")) {
                            free(war);
                            return 1;
                        }
                    }

                    /* 7b. Large army (32 units) pathfinding & 0.5-tile overlap without spinning */
                    war_sim_init(&ts, 1);
                    ts.count = 34;
                    for (k = 0; k < 32; k++) {
                        ts.units[k].active = 1;
                        ts.units[k].owner = 0;
                        ts.units[k].type = 0;
                        ts.units[k].tx = (int16_t)(8 + (k % 8));
                        ts.units[k].ty = (int16_t)(8 + (k / 8));
                        ts.units[k].px = ts.units[k].tx * 16;
                        ts.units[k].py = ts.units[k].ty * 16;
                        ts.units[k].hp = 60;
                        tsel[k] = (uint16_t)k;
                    }
                    /* Obstacle buildings leaving a 2-tile choke */
                    ts.units[32].active = 1;
                    ts.units[32].owner = 1;
                    ts.units[32].type = 0x20;
                    ts.units[32].tx = 18;
                    ts.units[32].ty = 7;
                    ts.units[32].hp = 400;
                    ts.units[33].active = 1;
                    ts.units[33].owner = 1;
                    ts.units[33].type = 0x20;
                    ts.units[33].tx = 18;
                    ts.units[33].ty = 11;
                    ts.units[33].hp = 400;
                    war_sim_select(&ts, tsel, 32);
                    war_sim_order(&ts, 26, 10, 0, WAR_ORDER_MOVE);
                    {
                        int has_half_offset = 0;
                        int idle_count = 0;

                        for (k = 0; k < 32; k++) {
                            if (ts.units[k].dest_ox != 0 || ts.units[k].dest_oy != 0) {
                                has_half_offset = 1;
                            }
                        }
                        for (k = 0; k < 640; k++) {
                            war_sim_tick(&ts);
                        }
                        for (k = 0; k < 32; k++) {
                            if (ts.units[k].order == WAR_ORDER_IDLE &&
                                ts.units[k].tx >= 20) {
                                idle_count++;
                            }
                        }
                        if (!check(has_half_offset && idle_count == 32,
                                   "32-unit army uses 0.5-tile overlap and passes choke without spinning")) {
                            for (k = 0; k < 32; k++) {
                                if (ts.units[k].order != WAR_ORDER_IDLE || ts.units[k].tx < 20) {
                                    fprintf(stderr, "  u%d: px=%d,%d (%d,%d) dst=(%d,%d)+(%d,%d) ord=%u st=%u\n",
                                            k, ts.units[k].px, ts.units[k].py, ts.units[k].tx, ts.units[k].ty,
                                            ts.units[k].dest_x, ts.units[k].dest_y, ts.units[k].dest_ox, ts.units[k].dest_oy,
                                            ts.units[k].order, ts.units[k].stuck_ticks);
                                }
                            }
                            free(war);
                            return 1;
                        }
                    }

                    /* 7c. Road preference, road-line drag build, and demolish (building + road/wall) */
                    if (!check(war_session_init(&fx_sess, war, war_size, 0x77, 0, 0),
                               "init session for road-line, demolish, explore, idle-worker checks")) {
                        free(war);
                        return 1;
                    }
                    {
                        int16_t lx[128];
                        int16_t ly[128];
                        int ln = war_sim_road_line_tiles(20, 20, 24, 22, lx, ly);
                        uint16_t bsel[1];
                        int idx_worker = -1;
                        int idx_barracks = -1;
                        uint32_t g_before;
                        uint32_t g_after;

                        if (!check(ln == 7 && lx[0] == 20 && ly[0] == 20 &&
                                       lx[6] == 24 && ly[6] == 22,
                                   "road line helper produces connected 4-way L-path")) {
                            war_session_shutdown(&fx_sess);
                            free(war);
                            return 1;
                        }
                        for (k = 0; k < fx_sess.sim.count; k++) {
                            if (fx_sess.sim.units[k].active &&
                                fx_sess.sim.units[k].owner == 0) {
                                if (fx_sess.sim.units[k].type == 2 && idx_worker < 0) {
                                    idx_worker = k;
                                }
                                if (fx_sess.sim.units[k].type == 0x22 && idx_barracks < 0) {
                                    idx_barracks = k;
                                }
                            }
                        }
                        /* Spawn a Barracks if scenario 0x77 didn't start with one */
                        if (idx_barracks < 0) {
                            idx_barracks = fx_sess.sim.count++;
                            memset(&fx_sess.sim.units[idx_barracks], 0,
                                   sizeof(fx_sess.sim.units[idx_barracks]));
                            fx_sess.sim.units[idx_barracks].active = 1;
                            fx_sess.sim.units[idx_barracks].owner = 0;
                            fx_sess.sim.units[idx_barracks].type = 0x22;
                            fx_sess.sim.units[idx_barracks].tx = 28;
                            fx_sess.sim.units[idx_barracks].ty = 28;
                            fx_sess.sim.units[idx_barracks].px = 28 * 16;
                            fx_sess.sim.units[idx_barracks].py = 28 * 16;
                            fx_sess.sim.units[idx_barracks].hp = 800;
                        }
                        fx_sess.sim.gold[0] = 2000;
                        bsel[0] = (uint16_t)idx_worker;
                        war_sim_select(&fx_sess.sim, bsel, 1);
                        g_before = war_sim_player_gold(&fx_sess.sim, 0);
                        {
                            int16_t px_pair = (int16_t)(20 | (23 << 8));
                            int16_t py_pair = (int16_t)(20 | (20 << 8));

                            war_sim_order(
                                &fx_sess.sim, px_pair, py_pair,
                                (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG | WAR_SIM_ROAD_TYPE),
                                WAR_ORDER_BUILD_LINE);
                        }
                        g_after = war_sim_player_gold(&fx_sess.sim, 0);
                        if (!check(g_after < g_before &&
                                       (fx_sess.terrain.flags[20 * 64 + 20] & 3u) != 0 &&
                                       (fx_sess.terrain.flags[20 * 64 + 23] & 3u) != 0,
                                   "road line drag builds multiple road tiles and deducts gold")) {
                            war_session_shutdown(&fx_sess);
                            free(war);
                            return 1;
                        }
                        /* Demolish one road tile & one own building */
                        war_sim_order(&fx_sess.sim, 21, 20, 0, WAR_ORDER_DEMOLISH);
                        if (!check((fx_sess.terrain.flags[20 * 64 + 21] & 3u) == 0,
                                   "demolish removes road tile cleanly")) {
                            war_session_shutdown(&fx_sess);
                            free(war);
                            return 1;
                        }
                        g_before = war_sim_player_gold(&fx_sess.sim, 0);
                        war_sim_order(&fx_sess.sim, 28, 28,
                                      (uint16_t)(idx_barracks + 1),
                                      WAR_ORDER_DEMOLISH);
                        if (!check(!fx_sess.sim.units[idx_barracks].active &&
                                       war_sim_player_gold(&fx_sess.sim, 0) > g_before,
                                   "demolish destroys own building and refunds gold")) {
                            war_session_shutdown(&fx_sess);
                            free(war);
                            return 1;
                        }

                        /* 7d. Idle worker indicator & Explore command */
                        war_gameplay_enter(&fx_gp, &fx_sess, 1);
                        {
                            uint16_t idles[32];
                            int idle_n = war_gameplay_hud_idle_worker_count(
                                &fx_gp, idles, 32);
                            const WarCommandCard *c_new = war_command_card_ex(
                                0, 0, 0, 0, 1);
                            const WarCommandCard *th_new = war_command_card_ex(
                                0x28, 0, 1, 0, 1);
                            int foot_idx = -1;

                            for (k = 0; k < fx_sess.sim.count; k++) {
                                if (fx_sess.sim.units[k].active &&
                                    fx_sess.sim.units[k].owner == 0 &&
                                    fx_sess.sim.units[k].type == 0) {
                                    foot_idx = k;
                                    break;
                                }
                            }
                            if (!check(idle_n > 0 &&
                                           c_new && c_new->count == 5 &&
                                           c_new->buttons[3].kind == WAR_COMMAND_EXPLORE &&
                                           c_new->buttons[4].kind == WAR_COMMAND_FORM_MENU &&
                                           th_new && th_new->count == 6 &&
                                           th_new->buttons[5].kind == WAR_COMMAND_DEMOLISH,
                                       "idle workers detected and explore/demolish cards populated")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                            if (foot_idx >= 0) {
                                int16_t sx0 = fx_sess.sim.units[foot_idx].tx;
                                int16_t sy0 = fx_sess.sim.units[foot_idx].ty;
                                uint16_t fsel[1] = {(uint16_t)foot_idx};

                                war_sim_select(&fx_sess.sim, fsel, 1);
                                war_sim_order(&fx_sess.sim, 0, 0, 0,
                                              WAR_ORDER_EXPLORE);
                                for (k = 0; k < 80; k++) {
                                    war_sim_tick(&fx_sess.sim);
                                }
                                if (!check(fx_sess.sim.units[foot_idx].order == WAR_ORDER_EXPLORE &&
                                               (fx_sess.sim.units[foot_idx].tx != sx0 ||
                                                fx_sess.sim.units[foot_idx].ty != sy0),
                                           "explore order autonomously moves unit toward unexplored tiles")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                            }
                        }
                        war_gameplay_leave(&fx_gp);
                    }
                    war_session_shutdown(&fx_sess);

                    /* 7e. Worker gold mine queue lines up behind entrance */
                    war_sim_init(&ts, 1);
                    ts.count = 4;
                    ts.units[0].active = 1;
                    ts.units[0].owner = 0;
                    ts.units[0].type = 0x28; /* Town Hall */
                    ts.units[0].tx = 10;
                    ts.units[0].ty = 18;
                    ts.units[0].px = 10 * 16;
                    ts.units[0].py = 18 * 16;
                    ts.units[0].hp = 1200;
                    ts.units[1].active = 1;
                    ts.units[1].owner = 4;
                    ts.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
                    ts.units[1].tx = 20;
                    ts.units[1].ty = 15;
                    ts.units[1].px = 20 * 16;
                    ts.units[1].py = 15 * 16;
                    ts.units[1].gold = 5000;
                    ts.units[2].active = 1;
                    ts.units[2].owner = 0;
                    ts.units[2].type = 2;
                    ts.units[2].tx = 19;
                    ts.units[2].ty = 18;
                    ts.units[2].px = 19 * 16;
                    ts.units[2].py = 18 * 16;
                    ts.units[2].hp = 40;
                    ts.units[3].active = 1;
                    ts.units[3].owner = 0;
                    ts.units[3].type = 2;
                    ts.units[3].tx = 16;
                    ts.units[3].ty = 18;
                    ts.units[3].px = 16 * 16;
                    ts.units[3].py = 18 * 16;
                    ts.units[3].hp = 40;
                    tsel[0] = 2;
                    tsel[1] = 3;
                    war_sim_select(&ts, tsel, 2);
                    war_sim_order(&ts, 21, 16, 2, WAR_ORDER_HARVEST);
                    for (k = 0; k < 220; k++) {
                        war_sim_tick(&ts);
                    }
                    if (!check(ts.harvested_gold[0] >= WAR_SIM_GOLD_LOAD &&
                                   (ts.units[2].tx != ts.units[3].tx ||
                                    ts.units[2].ty != ts.units[3].ty),
                               "workers queue cleanly at gold mine and deposit gold")) {
                        free(war);
                        return 1;
                    }

                    /* 7f. Lockstep match_epoch rejects stale pre-restart packets */
                    {
                        WarPacketState p_host;
                        WarPacketState p_peer;
                        WarPacket old_sync;
                        WarPacket old_ord;

                        war_packet_init(&p_host);
                        war_packet_enable_lockstep(&p_host, 0);
                        war_packet_set_epoch(&p_host, 2);

                        war_packet_init(&p_peer);
                        war_packet_enable_lockstep(&p_peer, 1);
                        war_packet_set_epoch(&p_peer, 1); /* old match epoch */
                        war_packet_build_tick_sync(&p_peer, 4500u, 0xdeadbeefu,
                                                   &old_sync);
                        war_packet_enqueue_order(&p_peer, 10, 10, 0,
                                                 WAR_ORDER_MOVE);
                        war_packet_unacked_collect(&p_peer, &old_ord, 1);

                        war_packet_ingest_net(&p_host, old_sync.data,
                                              old_sync.size);
                        war_packet_ingest_net(&p_host, old_ord.data,
                                              old_ord.size);
                        if (!check(p_host.peer_seen_count == 0 &&
                                       p_host.peer_tick == 0 &&
                                       p_host.peer_last_seq == 0,
                                   "lockstep epoch rejects stale packets after restart")) {
                            free(war);
                            return 1;
                        }
                    }

                    /* 7g. Controls UI integration: road drag line, demolish (button + Delete + wall), explore ('E'), idle worker (click + Tab) */
                    if (!check(war_session_init(&fx_sess, war, war_size, 0x77, 0, 0),
                               "init session for UI controls integration test")) {
                        free(war);
                        return 1;
                    }
                    fx_sess.sim.gold[0] = 3000;
                    war_gameplay_enter(&fx_gp, &fx_sess, 1);
                    war_gameplay_set_gameplay_mode(&fx_gp, 1);
                    {
                        int hall_idx = -1;
                        int wc = 0;
                        int w0_idx = -1;
                        int foot_idx = -1;
                        uint16_t s1[1];
                        WarInput ui_in;
                        int sx0;
                        int sy0;
                        int sx1;
                        int sy1;
                        int vpx;
                        int vpy;

                        for (k = 0; k < fx_sess.sim.count; k++) {
                            const WarSimUnit *u = &fx_sess.sim.units[k];

                            if (!u->active || u->owner != 0) {
                                continue;
                            }
                            if ((u->type == 0x28 || u->type == 0x29) && hall_idx < 0) {
                                hall_idx = k;
                            } else if ((u->type == 2 || u->type == 3) && wc < 4) {
                                if (w0_idx < 0) {
                                    w0_idx = k;
                                }
                                wc++;
                            } else if (u->type == 0 && foot_idx < 0) {
                                foot_idx = k;
                            }
                        }
                        /* Ensure 2 idle workers exist */
                        while (wc < 2 && fx_sess.sim.count < WAR_SIM_MAX_UNITS) {
                            int nw = fx_sess.sim.count++;
                            memset(&fx_sess.sim.units[nw], 0, sizeof(fx_sess.sim.units[nw]));
                            fx_sess.sim.units[nw].active = 1;
                            fx_sess.sim.units[nw].owner = 0;
                            fx_sess.sim.units[nw].type = 2;
                            fx_sess.sim.units[nw].tx = (int16_t)(12 + wc);
                            fx_sess.sim.units[nw].ty = 12;
                            fx_sess.sim.units[nw].px = (12 + wc) * 16;
                            fx_sess.sim.units[nw].py = 12 * 16;
                            fx_sess.sim.units[nw].hp = 40;
                            if (w0_idx < 0) {
                                w0_idx = nw;
                            }
                            wc++;
                        }
                        if (hall_idx >= 0) {
                            int tx0 = fx_sess.sim.units[hall_idx].tx;
                            int ty0 = fx_sess.sim.units[hall_idx].ty + 4;
                            int tx1 = tx0 + 3;
                            int ty1 = ty0 + 1;

                            if (ty1 >= 62) {
                                ty0 = 20;
                                ty1 = 21;
                            }
                            /* Reveal target tiles in fog for build placement check */
                            for (int ry = ty0 - 1; ry <= ty1 + 1; ry++) {
                                for (int rx = tx0 - 1; rx <= tx1 + 1; rx++) {
                                    if (rx >= 0 && ry >= 0 && rx < 64 && ry < 64) {
                                        fx_sess.fog.map[ry * 64 + rx] = 0;
                                    }
                                }
                            }
                            war_session_center_on_tile(&fx_sess, tx0 + 1, ty0);
                            fx_gp.scroll_x = fx_sess.scroll_x;
                            fx_gp.scroll_y = fx_sess.scroll_y;
                            vpx = war_session_view_px_x(&fx_sess);
                            vpy = war_session_view_px_y(&fx_sess);
                            sx0 = WAR_GAMEPLAY_VIEW_X + (tx0 * 16 - vpx) * 2 + 8;
                            sy0 = WAR_GAMEPLAY_VIEW_Y + (ty0 * 16 - vpy) * 2 + 8;
                            sx1 = WAR_GAMEPLAY_VIEW_X + (tx1 * 16 - vpx) * 2 + 8;
                            sy1 = WAR_GAMEPLAY_VIEW_Y + (ty1 * 16 - vpy) * 2 + 8;

                            /* Road drag line via WarControls */
                            s1[0] = (uint16_t)hall_idx;
                            war_sim_select(&fx_sess.sim, s1, 1);
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'R', 0);
                            memset(&ui_in, 0, sizeof(ui_in));
                            ui_in.mouse_held = 1;
                            war_controls_handle_click(&fx_gp.controls, &fx_gp, sx0, sy0, 0, 0, 0);
                            war_controls_update(&fx_gp.controls, &fx_gp, &ui_in, sx1, sy1);
                            if (!check(fx_gp.controls.line_drag_active == 1 &&
                                           fx_gp.controls.line_end_x == tx1 &&
                                           fx_gp.controls.line_end_y == ty1,
                                       "road drag updates live end tile while mouse held")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                            ui_in.mouse_held = 0;
                            war_controls_update(&fx_gp.controls, &fx_gp, &ui_in, sx1, sy1);
                            war_session_frame(&fx_sess);
                            if (!check((fx_sess.terrain.flags[ty0 * 64 + tx0] & 3u) != 0 &&
                                           (fx_sess.terrain.flags[ty1 * 64 + tx1] & 3u) != 0,
                                       "road drag release builds full road line through WarSession")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }

                            /* Wall place + Demolish via worker Build Basic 'B' -> 'D' + click */
                            war_terrain_place_wall(&fx_sess.terrain, tx0, ty0 + 2);
                            s1[0] = (uint16_t)w0_idx;
                            war_sim_select(&fx_sess.sim, s1, 1);
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'B', 0);
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'D', 0);
                            war_controls_update(&fx_gp.controls, &fx_gp, &ui_in, sx0, sy0);
                            if (!check(fx_gp.controls.target_kind == WAR_COMMAND_DEMOLISH &&
                                           fx_gp.controls.cursor_shape == WAR_CONTROL_CURSOR_ENEMY_TARGET,
                                       "demolish target mode highlights road/building with target cursor")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                            war_controls_handle_click(&fx_gp.controls, &fx_gp, sx0, sy0, 0, 0, 0);
                            war_session_frame(&fx_sess);
                            if (!check((fx_sess.terrain.flags[ty0 * 64 + tx0] & 3u) == 0,
                                       "demolish click removes road tile")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'B', 0);
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'D', 0);
                            war_controls_handle_click(&fx_gp.controls, &fx_gp, sx0, sy0 + 64, 0, 0, 0);
                            war_session_frame(&fx_sess);
                            if (!check((fx_sess.terrain.flags[(ty0 + 2) * 64 + tx0] & 0x000cu) == 0,
                                       "demolish click removes wall tile cleanly")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }

                            /* Delete key demolishes selected own building */
                            {
                                int fb = fx_sess.sim.count++;
                                uint32_t gb = war_sim_player_gold(&fx_sess.sim, 0);

                                memset(&fx_sess.sim.units[fb], 0, sizeof(fx_sess.sim.units[fb]));
                                fx_sess.sim.units[fb].active = 1;
                                fx_sess.sim.units[fb].owner = 0;
                                fx_sess.sim.units[fb].type = 0x20;
                                fx_sess.sim.units[fb].tx = 30;
                                fx_sess.sim.units[fb].ty = 30;
                                fx_sess.sim.units[fb].px = 30 * 16;
                                fx_sess.sim.units[fb].py = 30 * 16;
                                fx_sess.sim.units[fb].hp = 400;
                                s1[0] = (uint16_t)fb;
                                war_sim_select(&fx_sess.sim, s1, 1);
                                war_controls_handle_key(&fx_gp.controls, &fx_gp, 127, 0);
                                war_session_frame(&fx_sess);
                                if (!check(!fx_sess.sim.units[fb].active &&
                                               war_sim_player_gold(&fx_sess.sim, 0) > gb,
                                           "Delete key demolishes selected own building with refund")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                            }
                        }

                        /* Idle worker HUD button click + Tab cycling */
                        if (wc >= 2) {
                            uint16_t first_pick;
                            uint16_t second_pick;

                            war_controls_handle_click(
                                &fx_gp.controls, &fx_gp,
                                WAR_GAMEPLAY_VIEW_X + 10,
                                WAR_GAMEPLAY_VIEW_Y +
                                    war_session_view_h(&fx_sess) - 16,
                                0, 0, 0);
                            first_pick = fx_sess.sim.selected_count == 1
                                             ? fx_sess.sim.selected[0]
                                             : 0xffffu;
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, '\t', 0);
                            second_pick = fx_sess.sim.selected_count == 1
                                              ? fx_sess.sim.selected[0]
                                              : 0xffffu;
                            if (!check(first_pick != 0xffffu &&
                                           second_pick != 0xffffu &&
                                           first_pick != second_pick,
                                       "idle worker button click and Tab cycle distinct idle workers")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                        }

                        /* Explore hotkey 'E' on combat unit */
                        if (foot_idx >= 0) {
                            s1[0] = (uint16_t)foot_idx;
                            war_sim_select(&fx_sess.sim, s1, 1);
                            war_controls_handle_key(&fx_gp.controls, &fx_gp, 'E', 0);
                            war_session_frame(&fx_sess);
                            if (!check(fx_sess.sim.units[foot_idx].order == WAR_ORDER_EXPLORE,
                                       "E hotkey activates WAR_ORDER_EXPLORE on combat unit")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                        }

                        /* Road preference in A*: detour along roads preferred over off-road */
                        {
                            WarTerrain rt;
                            WarSim rs;
                            uint16_t rsel[1] = {0};
                            int stepped_road = 0;

                            memset(&rt, 0, sizeof(rt));
                            war_sim_init(&rs, 1);
                            war_sim_bind_terrain(&rs, &rt);
                            for (k = 10; k <= 20; k++) {
                                rt.flags[11 * 64 + k] |= 1u;
                            }
                            rt.flags[10 * 64 + 10] |= 1u;
                            rt.flags[10 * 64 + 20] |= 1u;
                            rs.count = 1;
                            rs.units[0].active = 1;
                            rs.units[0].owner = 0;
                            rs.units[0].type = 2;
                            rs.units[0].tx = 10;
                            rs.units[0].ty = 10;
                            rs.units[0].px = 10 * 16;
                            rs.units[0].py = 10 * 16;
                            rs.units[0].hp = 40;
                            war_sim_select(&rs, rsel, 1);
                            war_sim_order(&rs, 20, 10, 0, WAR_ORDER_MOVE);
                            for (k = 0; k < 60; k++) {
                                war_sim_tick(&rs);
                                if (rs.units[0].ty == 11) {
                                    stepped_road = 1;
                                }
                            }
                            if (!check(stepped_road,
                                       "pathfinder prefers parallel road tiles for +20% boost")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                        }

                        /* Ctrl + LMB Team Ping on viewport & minimap (NEW controls) */
                        {
                            uint16_t old_sel_count;
                            int mx;
                            int my;

                            fx_sess.sim.coop_mode = 1;
                            fx_sess.sim.local_seat = 0;
                            memset(fx_gp.pings, 0, sizeof(fx_gp.pings));
                            fx_gp.pending_ping_send = 0;
                            old_sel_count = (uint16_t)fx_sess.sim.selected_count;
                            war_controls_handle_click(
                                &fx_gp.controls, &fx_gp,
                                WAR_GAMEPLAY_VIEW_X + 40,
                                WAR_GAMEPLAY_VIEW_Y + 40, 0, 1, 0);
                            if (!check(fx_gp.pings[0].active &&
                                           fx_gp.pending_ping_send == 1 &&
                                           fx_gp.pings[0].seat == 0 &&
                                           fx_sess.sim.selected_count ==
                                               (int)old_sel_count,
                                       "ctrl+lmb on viewport triggers ping without changing selection")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                            fx_gp.pending_ping_send = 0;
                            mx = (3 + 12) * 2 + 1;
                            my = (6 + 15) * 2 + 1;
                            war_controls_handle_click(&fx_gp.controls, &fx_gp,
                                                      mx, my, 0, 1, 0);
                            if (!check(fx_gp.pending_ping_send == 1 &&
                                           fx_gp.pending_ping_tx == 12 &&
                                           fx_gp.pending_ping_ty == 15 &&
                                           fx_gp.pings[1].active &&
                                           fx_gp.pings[1].tx == 12 &&
                                           fx_gp.pings[1].ty == 15,
                                       "ctrl+lmb on minimap triggers ping at exact map tile")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                        }

                        /* Road placement with units on tile + building displacement */
                        {
                            int bi;
                            int rx = -1;
                            int ry = -1;
                            int bx = -1;
                            int by = -1;
                            int unit_idx = -1;
                            int outsider_idx = -1;
                            int enemy_idx = -1;
                            int worker_idx = -1;
                            int t;

                            for (bi = 0; bi < fx_sess.sim.count; bi++) {
                                if (fx_sess.sim.units[bi].active &&
                                    fx_sess.sim.units[bi].owner == 0 &&
                                    fx_sess.sim.units[bi].type == 2) {
                                    worker_idx = bi;
                                    break;
                                }
                            }
                            for (int py = 10; py < 45 && bx < 0; py++) {
                                for (int px = 10; px < 45 && bx < 0; px++) {
                                    if (war_sim_can_place_building(
                                            &fx_sess.sim, 0x20, px, py) &&
                                        war_sim_can_place_building(
                                            &fx_sess.sim, 0x20, px + 3, py) &&
                                        war_fog_visible(&fx_sess.fog, px, py,
                                                        fx_sess.fog_owner) &&
                                        war_fog_visible(&fx_sess.fog, px + 1,
                                                        py + 1,
                                                        fx_sess.fog_owner)) {
                                        bx = px;
                                        by = py;
                                        rx = px + 3;
                                        ry = py;
                                    }
                                }
                            }
                            if (worker_idx >= 0 && bx >= 0 &&
                                war_sim_place_custom_unit(&fx_sess.sim, rx, ry,
                                                          0, 0) &&
                                war_sim_place_custom_unit(&fx_sess.sim, bx, by,
                                                          0, 0) &&
                                war_sim_place_custom_unit(&fx_sess.sim, bx + 4,
                                                          by + 1, 0, 0)) {
                                for (bi = 0; bi < fx_sess.sim.count; bi++) {
                                    const WarSimUnit *u = &fx_sess.sim.units[bi];

                                    if (!u->active || war_sim_is_building(u)) {
                                        continue;
                                    }
                                    if (u->tx == rx && u->ty == ry) {
                                        int road_ok =
                                            war_controls_build_placement_valid(
                                                &fx_gp.controls, &fx_sess,
                                                WAR_SIM_ROAD_TYPE, rx, ry);
                                        uint16_t sel = (uint16_t)worker_idx;

                                        war_sim_select(&fx_sess.sim, &sel, 1);
                                        war_sim_add_player_gold(&fx_sess.sim, 0,
                                                                500);
                                        war_sim_order(
                                            &fx_sess.sim, (int16_t)rx,
                                            (int16_t)ry,
                                            (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                                       WAR_SIM_ROAD_TYPE),
                                            WAR_ORDER_BUILD);
                                        if (!check(road_ok &&
                                                       (fx_sess.sim.terrain_flags
                                                            [ry * WAR_MAP_SIZE +
                                                             rx] &
                                                        0x0003u) != 0 &&
                                                       u->tx == rx &&
                                                       u->ty == ry &&
                                                       u->order ==
                                                           WAR_ORDER_IDLE,
                                                   "road builds under unit without displacing it")) {
                                            war_gameplay_leave(&fx_gp);
                                            war_session_shutdown(&fx_sess);
                                            free(war);
                                            return 1;
                                        }
                                    } else if (u->tx == bx && u->ty == by) {
                                        unit_idx = bi;
                                    } else if (u->tx == bx + 4 &&
                                               u->ty == by + 1) {
                                        outsider_idx = bi;
                                    }
                                }
                                if (unit_idx >= 0 && outsider_idx >= 0) {
                                    int build_ok =
                                        war_controls_build_placement_valid(
                                            &fx_gp.controls, &fx_sess, 0x20, bx,
                                            by);
                                    uint16_t sel = (uint16_t)worker_idx;
                                    int out_tx =
                                        fx_sess.sim.units[outsider_idx].tx;
                                    int out_ty =
                                        fx_sess.sim.units[outsider_idx].ty;

                                    war_sim_select(&fx_sess.sim, &sel, 1);
                                    war_sim_order(
                                        &fx_sess.sim, (int16_t)bx, (int16_t)by,
                                        (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                                   0x20),
                                        WAR_ORDER_BUILD);
                                    for (t = 0; t < 40; t++) {
                                        war_sim_tick(&fx_sess.sim);
                                    }
                                    {
                                        const WarSimUnit *du =
                                            &fx_sess.sim.units[unit_idx];
                                        const WarSimUnit *ou =
                                            &fx_sess.sim.units[outsider_idx];
                                        int outside_fp =
                                            (du->tx < bx || du->tx >= bx + 2 ||
                                             du->ty < by || du->ty >= by + 2);

                                        if (!check(build_ok && outside_fp &&
                                                       ou->tx == out_tx &&
                                                       ou->ty == out_ty &&
                                                       ou->order ==
                                                           WAR_ORDER_IDLE,
                                                   "building displaces only overlapping own units")) {
                                            war_gameplay_leave(&fx_gp);
                                            war_session_shutdown(&fx_sess);
                                            free(war);
                                            return 1;
                                        }
                                    }
                                }
                            }
                            if (bx >= 0 &&
                                war_sim_place_custom_unit(&fx_sess.sim, bx + 6,
                                                          by + 6, 1, 1)) {
                                for (bi = 0; bi < fx_sess.sim.count; bi++) {
                                    if (fx_sess.sim.units[bi].active &&
                                        fx_sess.sim.units[bi].owner == 1 &&
                                        fx_sess.sim.units[bi].tx == bx + 6 &&
                                        fx_sess.sim.units[bi].ty == by + 6) {
                                        enemy_idx = bi;
                                        break;
                                    }
                                }
                                if (enemy_idx >= 0 &&
                                    !check(!war_controls_build_placement_valid(
                                               &fx_gp.controls, &fx_sess, 0x20,
                                               bx + 6, by + 6),
                                           "enemy unit still blocks building placement")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                            }
                        }

                        /* Co-op unit role permissions menu/order + save roundtrip */
                        {
                            uint8_t roles[WAR_COOP_ROLE_COUNT] = {
                                WAR_COOP_PERM_P1, WAR_COOP_PERM_P1,
                                WAR_COOP_PERM_P2, WAR_COOP_PERM_BOTH,
                                WAR_COOP_PERM_BOTH
                            };
                            int16_t rx = (int16_t)(roles[0] | (roles[1] << 2) |
                                                   (roles[2] << 4) |
                                                   (roles[3] << 6));
                            int16_t ry = (int16_t)roles[4];
                            int w_idx = -1;
                            int m_idx = -1;
                            int r_idx = -1;
                            int ui;
                            uint8_t save_buf[65536];
                            size_t save_len;

                            fx_sess.sim.coop_mode = 1;
                            fx_sess.sim.local_seat = 0;
                            fx_sess.fog_owner = 0;
                            war_sim_place_custom_unit(&fx_sess.sim, 22, 22, 2,
                                                      0);
                            war_sim_place_custom_unit(&fx_sess.sim, 23, 22, 0,
                                                      0);
                            war_sim_place_custom_unit(&fx_sess.sim, 24, 22, 8,
                                                      0);
                            for (ui = 0; ui < fx_sess.sim.count; ui++) {
                                const WarSimUnit *u = &fx_sess.sim.units[ui];

                                if (!u->active || u->owner != 0) {
                                    continue;
                                }
                                if (w_idx < 0 && u->type == 2) {
                                    w_idx = ui;
                                } else if (m_idx < 0 && u->type == 0) {
                                    m_idx = ui;
                                } else if (r_idx < 0 && u->type == 8) {
                                    r_idx = ui;
                                }
                            }
                            war_sim_order(&fx_sess.sim, rx, ry, 0,
                                          WAR_ORDER_COOP_ROLES);
                            if (w_idx >= 0 && m_idx >= 0 && r_idx >= 0) {
                                int p1_ok =
                                    war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[w_idx]) &&
                                    war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[m_idx]) &&
                                    !war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[r_idx]);
                                int p2_ok;
                                int p2_idle;
                                uint16_t mixed[3] = {
                                    (uint16_t)w_idx, (uint16_t)m_idx,
                                    (uint16_t)r_idx
                                };

                                fx_sess.sim.local_seat = 1;
                                p2_ok =
                                    !war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[w_idx]) &&
                                    !war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[m_idx]) &&
                                    war_gameplay_is_controllable(
                                        &fx_sess, &fx_sess.sim.units[r_idx]);
                                p2_idle = war_gameplay_hud_idle_worker_count(
                                    &fx_gp, NULL, 0);
                                war_sim_select_for(&fx_sess.sim, 1, mixed, 3);
                                if (!check(p1_ok && p2_ok && p2_idle == 0 &&
                                               fx_sess.sim.coop_selected_count[1] ==
                                                   1 &&
                                               fx_sess.sim.coop_selected[1][0] ==
                                                   (uint16_t)r_idx,
                                           "co-op unit role permissions enforce P1/P2 control")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                                save_len = war_save_serialize(
                                    &fx_sess, save_buf, sizeof(save_buf));
                                if (save_len > 0) {
                                    static WarSession rt_sess;

                                    memset(&rt_sess, 0, sizeof(rt_sess));
                                    if (!check(war_save_deserialize(
                                                   &rt_sess, war, war_size,
                                                   save_buf, save_len) &&
                                                   rt_sess.sim.coop_unit_roles[0] ==
                                                       WAR_COOP_PERM_P1 &&
                                                   rt_sess.sim.coop_unit_roles[1] ==
                                                       WAR_COOP_PERM_P1 &&
                                                   rt_sess.sim.coop_unit_roles[2] ==
                                                       WAR_COOP_PERM_P2,
                                               "co-op unit roles survive save/load roundtrip")) {
                                        war_session_shutdown(&rt_sess);
                                        war_gameplay_leave(&fx_gp);
                                        war_session_shutdown(&fx_sess);
                                        free(war);
                                        return 1;
                                    }
                                    war_session_shutdown(&rt_sess);
                                }
                            }
                        }

                        /* Wall line drag build (ignoring/displacing own units), direct demolish button, Cleric auto-heal without AI, Mine road optimal, upgrade () tooltips */
                        {
                            /* 1. Upgrade tooltips include () descriptions */
                            WarCommandButton rbtn = {0x48, 'U', WAR_COMMAND_RESEARCH, 0};
                            WarCommandButton mbtn = {0x40, 'W', WAR_COMMAND_RESEARCH, 1};
                            WarCommandButton sbtn = {0x50, 'H', WAR_COMMAND_RESEARCH, 9};
                            const char *rh = war_command_button_help_text_for(&rbtn, 0);
                            const char *mh = war_command_button_help_text_for(&mbtn, 0);
                            const char *sh = war_command_button_help_text_for(&sbtn, 0);

                            if (!check(strchr(rh, '(') && strchr(rh, ')') &&
                                           strchr(mh, '(') && strchr(mh, ')') &&
                                           strchr(sh, '(') && strchr(sh, ')'),
                                       "upgrade tooltips include parenthesized effect info")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }

                            /* 2. Direct Demolish button on selected own building */
                            {
                                int bi;
                                int farm_idx = -1;

                                for (bi = 0; bi < fx_sess.sim.count; bi++) {
                                    if (fx_sess.sim.units[bi].active &&
                                        fx_sess.sim.units[bi].owner == 0 &&
                                        (fx_sess.sim.units[bi].type == 0x20 ||
                                         fx_sess.sim.units[bi].type == 0x21)) {
                                        farm_idx = bi;
                                        break;
                                    }
                                }
                                if (farm_idx >= 0) {
                                    uint16_t sel = (uint16_t)farm_idx;
                                    const WarCommandCard *fc;
                                    int demo_slot = -1;
                                    int si;

                                    fx_sess.sim.local_seat = 0;
                                    fx_sess.fog_owner = 0;
                                    fx_sess.sim.coop_unit_roles[WAR_COOP_ROLE_BUILDINGS] =
                                        WAR_COOP_PERM_BOTH;
                                    war_gameplay_set_gameplay_mode(&fx_gp, 1);
                                    war_sim_select(&fx_sess.sim, &sel, 1);
                                    fc = war_gameplay_active_card(&fx_gp);
                                    for (si = 0; fc && si < fc->count; si++) {
                                        if (fc->buttons[si].kind ==
                                            WAR_COMMAND_DEMOLISH) {
                                            demo_slot = si;
                                            break;
                                        }
                                    }
                                    if (demo_slot >= 0) {
                                        war_gameplay_command_slot(&fx_gp,
                                                                  demo_slot);
                                        war_session_frame(&fx_sess);
                                        if (!check(!war_controls_target_active(
                                                       &fx_gp.controls) &&
                                                       !fx_sess.sim.units[farm_idx]
                                                            .active,
                                                   "demolish button on selected building destroys it immediately")) {
                                            war_gameplay_leave(&fx_gp);
                                            war_session_shutdown(&fx_sess);
                                            free(war);
                                            return 1;
                                        }
                                    }
                                }
                            }

                            /* 3. Wall line drag build + displacing own unit */
                            {
                                int wx = -1;
                                int wy = -1;
                                int worker_idx = -1;
                                int bi;

                                for (bi = 0; bi < fx_sess.sim.count; bi++) {
                                    if (fx_sess.sim.units[bi].active &&
                                        fx_sess.sim.units[bi].owner == 0 &&
                                        (fx_sess.sim.units[bi].type == 2 ||
                                         fx_sess.sim.units[bi].type == 3)) {
                                        worker_idx = bi;
                                        break;
                                    }
                                }
                                for (int py = 12; py < 45 && wx < 0; py++) {
                                    for (int px = 12; px < 45 && wx < 0; px++) {
                                        if (war_sim_can_place_building(
                                                &fx_sess.sim, 0x33, px, py) &&
                                            war_sim_can_place_building(
                                                &fx_sess.sim, 0x33, px + 1, py) &&
                                            war_sim_can_place_building(
                                                &fx_sess.sim, 0x33, px + 2, py) &&
                                            war_fog_visible(&fx_sess.fog, px,
                                                            py,
                                                            fx_sess.fog_owner) &&
                                            war_fog_visible(&fx_sess.fog,
                                                            px + 2, py,
                                                            fx_sess.fog_owner)) {
                                            wx = px;
                                            wy = py;
                                        }
                                    }
                                }
                                if (worker_idx >= 0 && wx >= 0) {
                                    uint16_t sel = (uint16_t)worker_idx;
                                    int16_t px_pair = (int16_t)(
                                        (wx & 0xff) | (((wx + 2) & 0xff) << 8));
                                    int16_t py_pair = (int16_t)(
                                        (wy & 0xff) | ((wy & 0xff) << 8));

                                    fx_sess.sim.coop_unit_roles[WAR_COOP_ROLE_WORKERS] =
                                        WAR_COOP_PERM_BOTH;
                                    war_sim_place_custom_unit(&fx_sess.sim,
                                                              wx + 1, wy, 0, 0);
                                    war_sim_select(&fx_sess.sim, &sel, 1);
                                    war_sim_add_player_gold(&fx_sess.sim, 0,
                                                            500);
                                    war_sim_order(
                                        &fx_sess.sim, px_pair, py_pair,
                                        (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                                   WAR_SIM_WALL_TYPE),
                                        WAR_ORDER_BUILD_LINE);
                                    for (int t = 0; t < 30; t++) {
                                        war_sim_tick(&fx_sess.sim);
                                    }
                                    {
                                        int w0 =
                                            (fx_sess.sim.terrain_flags
                                                 [wy * WAR_MAP_SIZE + wx] &
                                             0x000cu) == 0x000cu;
                                        int w1 =
                                            (fx_sess.sim.terrain_flags
                                                 [wy * WAR_MAP_SIZE + (wx + 1)] &
                                             0x000cu) == 0x000cu;
                                        int w2 =
                                            (fx_sess.sim.terrain_flags
                                                 [wy * WAR_MAP_SIZE + (wx + 2)] &
                                             0x000cu) == 0x000cu;

                                        if (!check(w0 && w1 && w2,
                                                   "wall line drag builds all tiles even with own unit on line")) {
                                            war_gameplay_leave(&fx_gp);
                                            war_session_shutdown(&fx_sess);
                                            free(war);
                                            return 1;
                                        }
                                    }
                                }
                            }
                        }

                        /* 4. Cleric auto-heal without ai_enabled + Mine optimal workers with roads + Group movement anti-jitter */
                        {
                            static WarSim hsim;
                            WarTerrain hterr;
                            int opt_no_road = 0;
                            int opt_road = 0;
                            int ass = 0;
                            int t;

                            memset(&hterr, 0, sizeof(hterr));
                            war_sim_init(&hsim, 1);
                            war_sim_bind_terrain(&hsim, &hterr);
                            hsim.ai_enabled = 0;
                            hsim.upgrades[0][6] = 1;
                            hsim.count = 4;
                            hsim.units[0].active = 1;
                            hsim.units[0].owner = 0;
                            hsim.units[0].type = 0x0c; /* Cleric */
                            hsim.units[0].tx = 10;
                            hsim.units[0].ty = 10;
                            hsim.units[0].px = 10 * 16;
                            hsim.units[0].py = 10 * 16;
                            hsim.units[0].hp = 40;
                            hsim.units[0].mana = 12; /* < 15, >= 3 */
                            hsim.units[1].active = 1;
                            hsim.units[1].owner = 0;
                            hsim.units[1].type = 0; /* Injured footman */
                            hsim.units[1].tx = 12;
                            hsim.units[1].ty = 10;
                            hsim.units[1].px = 12 * 16;
                            hsim.units[1].py = 10 * 16;
                            hsim.units[1].hp = 20;
                            hsim.units[2].active = 1;
                            hsim.units[2].owner = 0;
                            hsim.units[2].type = WAR_SIM_TOWN_HALL_TYPE;
                            hsim.units[2].tx = 10;
                            hsim.units[2].ty = 20;
                            hsim.units[2].px = 10 * 16;
                            hsim.units[2].py = 20 * 16;
                            hsim.units[2].hp = 1200;
                            hsim.units[3].active = 1;
                            hsim.units[3].owner = 4;
                            hsim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                            hsim.units[3].tx = 26;
                            hsim.units[3].ty = 18;
                            hsim.units[3].px = 26 * 16;
                            hsim.units[3].py = 18 * 16;
                            hsim.units[3].gold = 5000;

                            for (t = 0; t < 20; t++) {
                                war_sim_tick(&hsim);
                            }
                            war_sim_mine_worker_stats(&hsim, 3, 0, &ass,
                                                      &opt_no_road);
                            for (int rx = 12; rx <= 27; rx++) {
                                hterr.flags[20 * WAR_MAP_SIZE + rx] |= 0x0001u;
                            }
                            war_sim_mine_worker_stats(&hsim, 3, 0, &ass,
                                                      &opt_road);
                            if (!check(hsim.units[1].hp > 20 &&
                                           opt_road > 0 &&
                                           opt_road < opt_no_road,
                                       "cleric auto-heals without AI and roads reduce optimal mine workers")) {
                                war_gameplay_leave(&fx_gp);
                                war_session_shutdown(&fx_sess);
                                free(war);
                                return 1;
                            }
                        }

                        /* 5. Group formations submenu (Line, Box, Spread), worker road preference, 400-unit slot save/load, Yield & Return, 80-unit tick */
                        {
                            /* 5a. Formations submenu via HUD slot 4 + 'F'/'1'/'2'/'3' hotkeys */
                            uint16_t fsel[4];
                            int fi;

                            for (fi = 0; fi < 4; fi++) {
                                war_sim_place_custom_unit(&fx_sess.sim,
                                                          14 + fi, 14,
                                                          fi < 2 ? 0 : 8, 0);
                            }
                            {
                                int fn = 0;
                                int ui;

                                for (ui = 0; ui < fx_sess.sim.count && fn < 4;
                                     ui++) {
                                    if (fx_sess.sim.units[ui].active &&
                                        fx_sess.sim.units[ui].owner == 0 &&
                                        !war_sim_is_building(
                                            &fx_sess.sim.units[ui])) {
                                        fsel[fn++] = (uint16_t)ui;
                                    }
                                }
                                if (fn >= 2) {
                                    SDL_Rect form_btn =
                                        war_command_slot_rect(4);
                                    SDL_Rect box_btn =
                                        war_command_slot_rect(1);
                                    const WarCommandCard *subcard;

                                    war_sim_select(&fx_sess.sim, fsel, fn);
                                    if (!check(war_gameplay_command_click(
                                                   &fx_gp, form_btn.x + 10,
                                                   form_btn.y + 10) &&
                                                   fx_gp.command_menu == 0x39,
                                               "clicking FORM command slot opens formation submenu")) {
                                        war_gameplay_leave(&fx_gp);
                                        war_session_shutdown(&fx_sess);
                                        free(war);
                                        return 1;
                                    }
                                    subcard = war_gameplay_active_card(&fx_gp);
                                    if (!check(subcard &&
                                                   subcard->count == 6 &&
                                                   subcard->buttons[0].kind ==
                                                       WAR_COMMAND_FORMATION &&
                                                   subcard->buttons[1].kind ==
                                                       WAR_COMMAND_FORMATION &&
                                                   subcard->buttons[2].kind ==
                                                       WAR_COMMAND_FORMATION &&
                                                   subcard->buttons[5].kind ==
                                                       WAR_COMMAND_CANCEL,
                                               "formation submenu exposes LINE/BOX/SPREAD and CANCEL")) {
                                        war_gameplay_leave(&fx_gp);
                                        war_session_shutdown(&fx_sess);
                                        free(war);
                                        return 1;
                                    }
                                    war_gameplay_command_click(
                                        &fx_gp, box_btn.x + 10,
                                        box_btn.y + 10);
                                    war_session_frame(&fx_sess);
                                    if (!check(fx_sess.sim.formations[0] ==
                                                   WAR_FORMATION_BOX &&
                                                   fx_gp.command_menu == 0,
                                               "clicking BOX inside formation submenu switches formation and closes submenu")) {
                                        war_gameplay_leave(&fx_gp);
                                        war_session_shutdown(&fx_sess);
                                        free(war);
                                        return 1;
                                    }
                                    war_controls_handle_key(&fx_gp.controls,
                                                            &fx_gp, 'F', 0);
                                    war_controls_handle_key(&fx_gp.controls,
                                                            &fx_gp, '3', 0);
                                    war_session_frame(&fx_sess);
                                    if (!check(fx_sess.sim.formations[0] ==
                                                   WAR_FORMATION_SPREAD &&
                                                   fx_gp.command_menu == 0,
                                               "F then 3 selects spread formation via submenu hotkeys")) {
                                        war_gameplay_leave(&fx_gp);
                                        war_session_shutdown(&fx_sess);
                                        free(war);
                                        return 1;
                                    }
                                }
                            }

                            /* 5a-road. Workers prefer road detour over grass & move faster */
                            {
                                static WarSim rsim;
                                WarTerrain rterr;
                                uint16_t rsel[1] = {0};
                                int rx;
                                int stepped_on_road = 0;

                                memset(&rterr, 0, sizeof(rterr));
                                war_sim_init(&rsim, 1);
                                war_sim_bind_terrain(&rsim, &rterr);
                                rsim.count = 1;
                                rsim.units[0].active = 1;
                                rsim.units[0].owner = 0;
                                rsim.units[0].type = 2; /* Peasant */
                                rsim.units[0].tx = 10;
                                rsim.units[0].ty = 10;
                                rsim.units[0].px = 10 * 16;
                                rsim.units[0].py = 10 * 16;
                                rsim.units[0].hp = 30;
                                /* Road runs 2 tiles south at y=12 from x=10..20 */
                                for (rx = 10; rx <= 20; rx++) {
                                    rterr.flags[12 * WAR_MAP_SIZE + rx] |=
                                        0x0001u;
                                }
                                war_sim_select(&rsim, rsel, 1);
                                war_sim_order(&rsim, 20, 10, 0, WAR_ORDER_MOVE);
                                for (rx = 0; rx < 180; rx++) {
                                    war_sim_tick(&rsim);
                                    if (rsim.units[0].ty == 12) {
                                        stepped_on_road = 1;
                                    }
                                }
                                if (!check(stepped_on_road &&
                                               rsim.units[0].tx == 20 &&
                                               rsim.units[0].ty == 10,
                                           "worker detours onto parallel road and reaches target")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                            }

                            /* 5b. 400-unit late-game slot save/load (formerly >18400 byte Save Failed) */
                            {
                                char slot_path[512];
                                const char *tdir = getenv("TEMP");
                                static WarSession big_load;
                                int orig_count = fx_sess.sim.count;

                                if (!tdir || !*tdir) {
                                    tdir = ".";
                                }
                                while (fx_sess.sim.count < 400) {
                                    int bi = fx_sess.sim.count++;

                                    memset(&fx_sess.sim.units[bi], 0,
                                           sizeof(fx_sess.sim.units[bi]));
                                    fx_sess.sim.units[bi].active = 1;
                                    fx_sess.sim.units[bi].owner = 0;
                                    fx_sess.sim.units[bi].type = 0;
                                    fx_sess.sim.units[bi].tx =
                                        (int16_t)(5 + (bi % 40));
                                    fx_sess.sim.units[bi].ty =
                                        (int16_t)(5 + (bi / 40));
                                    fx_sess.sim.units[bi].px =
                                        fx_sess.sim.units[bi].tx * 16;
                                    fx_sess.sim.units[bi].py =
                                        fx_sess.sim.units[bi].ty * 16;
                                    fx_sess.sim.units[bi].hp = 60;
                                }
                                fx_sess.mission.result = WAR_MISSION_VICTORY;
                                snprintf(slot_path, sizeof(slot_path),
                                         "%s\\test_big_400.sav", tdir);
                                memset(&big_load, 0, sizeof(big_load));
                                if (!check(war_slot_write(&fx_sess, slot_path,
                                                          "BIG400") &&
                                               war_slot_load(&big_load, war,
                                                             war_size,
                                                             slot_path) &&
                                               big_load.sim.count == 400 &&
                                               big_load.sim.formations[0] ==
                                                   WAR_FORMATION_SPREAD,
                                           "400-unit post-victory slot save and load succeeds")) {
                                    war_session_shutdown(&big_load);
                                    remove(slot_path);
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                                war_session_shutdown(&big_load);
                                remove(slot_path);
                                fx_sess.sim.count = orig_count;
                                fx_sess.mission.result = WAR_MISSION_NONE;
                            }

                            /* 5c. Yield & Return + 80-unit tick smoke */
                            {
                                static WarSim ysim;
                                WarTerrain yterr;
                                uint16_t ysel[1] = {0};
                                uint16_t msel[WAR_SIM_MAX_SELECTED];
                                int t;
                                int yielded = 0;
                                int returned = 0;

                                memset(&yterr, 0, sizeof(yterr));
                                war_sim_init(&ysim, 1);
                                war_sim_bind_terrain(&ysim, &yterr);
                                ysim.count = 2;
                                /* Unit 0 surrounded by Unit 1 in front */
                                ysim.units[0].active = 1;
                                ysim.units[0].owner = 0;
                                ysim.units[0].type = 0;
                                ysim.units[0].tx = 10;
                                ysim.units[0].ty = 10;
                                ysim.units[0].px = 160;
                                ysim.units[0].py = 160;
                                ysim.units[0].hp = 60;
                                ysim.units[1].active = 1;
                                ysim.units[1].owner = 0;
                                ysim.units[1].type = 0;
                                ysim.units[1].tx = 11;
                                ysim.units[1].ty = 10;
                                ysim.units[1].px = 168;
                                ysim.units[1].py = 160;
                                ysim.units[1].hp = 60;
                                war_sim_select(&ysim, ysel, 1);
                                war_sim_order(&ysim, 15, 10, 0, WAR_ORDER_MOVE);
                                for (t = 0; t < 160; t++) {
                                    war_sim_tick(&ysim);
                                    if (ysim.units[1].yield_active != 0) {
                                        yielded = 1;
                                    }
                                    if (yielded &&
                                        ysim.units[1].yield_active == 0 &&
                                        ysim.units[1].px == 168 &&
                                        ysim.units[1].py == 160) {
                                        returned = 1;
                                    }
                                }
                                if (!check(yielded && returned &&
                                               ysim.units[0].tx >= 14,
                                           "idle ally yields to let trapped unit out then returns home")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }

                                /* 80 moving units tick cleanly */
                                ysim.count = 80;
                                for (t = 0; t < 80; t++) {
                                    memset(&ysim.units[t], 0,
                                           sizeof(ysim.units[t]));
                                    ysim.units[t].active = 1;
                                    ysim.units[t].owner = 0;
                                    ysim.units[t].type = 0;
                                    ysim.units[t].tx = (int16_t)(5 + (t % 10));
                                    ysim.units[t].ty = (int16_t)(5 + (t / 10));
                                    ysim.units[t].px = ysim.units[t].tx * 16;
                                    ysim.units[t].py = ysim.units[t].ty * 16;
                                    ysim.units[t].hp = 60;
                                    if (t < 40) {
                                        msel[t] = (uint16_t)t;
                                    }
                                }
                                war_sim_select(&ysim, msel, 40);
                                war_sim_order(&ysim, 35, 25, 0, WAR_ORDER_MOVE);
                                for (t = 0; t < 60; t++) {
                                    war_sim_tick(&ysim);
                                }
                                if (!check(ysim.units[0].px > 100 &&
                                               ysim.units[39].px > 100,
                                           "40 selected / 80 active units path cleanly with cache")) {
                                    war_gameplay_leave(&fx_gp);
                                    war_session_shutdown(&fx_sess);
                                    free(war);
                                    return 1;
                                }
                            }
                        }
                    }
                    war_gameplay_leave(&fx_gp);
                    war_session_shutdown(&fx_sess);
                }
            }
        }

        /* 8. Dynamic AI Gold Mine Placement & Economy by Difficulty (SP + Co-op) */
        {
            static WarSession ai_sess;
            static WarSession ai_sess_b;
            int mines_before;
            int mines_after;
            int k;

            /* 8a. Classic preserves original map (no extra mine on H06 0x81, SP & Co-op) */
            if (!check(war_session_init(&ai_sess, war, war_size, 0x81u, 0, 0),
                       "init H06 classic for ai economy test")) {
                free(war);
                return 1;
            }
            mines_before = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_before++;
                }
            }
            war_sim_set_difficulty(&ai_sess.sim, WAR_AI_CLASSIC);
            war_session_prepare_ai_economy(&ai_sess);
            mines_after = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_after++;
                }
            }
            if (!check(mines_after == mines_before,
                       "classic SP H06 does not spawn extra gold mines")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);

            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x81u,
                                             0, 42u, WAR_AI_CLASSIC, 1),
                       "init H06 co-op classic")) {
                free(war);
                return 1;
            }
            mines_after = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_after++;
                }
            }
            if (!check(mines_after == mines_before,
                       "classic Co-op H06 does not spawn extra gold mines")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);

            /* 8b. Classic H09 (0 starting workers) keeps original resources & does not train workers */
            if (!check(war_session_init(&ai_sess, war, war_size, 0x87u, 0, 0),
                       "init H09 classic")) {
                free(war);
                return 1;
            }
            {
                uint32_t g1 = war_sim_player_gold(&ai_sess.sim, 1);
                int wrk = 0;

                for (k = 0; k < 600; k++) {
                    war_sim_tick(&ai_sess.sim);
                }
                for (k = 0; k < ai_sess.sim.count; k++) {
                    if (ai_sess.sim.units[k].active &&
                        ai_sess.sim.units[k].owner == 1 &&
                        (ai_sess.sim.units[k].type == 2 ||
                         ai_sess.sim.units[k].type == 3)) {
                        wrk++;
                    }
                }
                if (!check(g1 == 3000u && wrk == 0 &&
                               ai_sess.sim.harvested_gold[1] == 0 &&
                               ai_sess.sim.harvested_lumber[1] == 0,
                           "classic H09 keeps original 3000 gold and trains no workers")) {
                    war_session_shutdown(&ai_sess);
                    free(war);
                    return 1;
                }
            }
            war_session_shutdown(&ai_sess);

            /* 8c. Easy/Normal/Hard place reachable mine on H06 (with matching gold) & Co-op lockstep parity */
            {
                static const uint8_t diffs[3] = {
                    WAR_AI_EASY, WAR_AI_MEDIUM, WAR_AI_HARD
                };
                static const uint32_t expected_gold[3] = {
                    18000u, 30000u, 45000u
                };
                int di;

                for (di = 0; di < 3; di++) {
                    const WarSimUnit *spawned_mine = NULL;

                    if (!check(war_session_init_coop(
                                   &ai_sess, war, war_size, 0x81u, 0,
                                   0x12345u, diffs[di], 1) &&
                                   war_session_init_coop(
                                       &ai_sess_b, war, war_size, 0x81u, 1,
                                       0x12345u, diffs[di], 1),
                               "init H06 co-op modern difficulty")) {
                        war_session_shutdown(&ai_sess);
                        war_session_shutdown(&ai_sess_b);
                        free(war);
                        return 1;
                    }
                    mines_after = 0;
                    for (k = 0; k < ai_sess.sim.count; k++) {
                        if (ai_sess.sim.units[k].active &&
                            ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                            mines_after++;
                            spawned_mine = &ai_sess.sim.units[k];
                        }
                    }
                    if (!check(mines_after == mines_before + 1 &&
                                   spawned_mine != NULL &&
                                   spawned_mine->gold == expected_gold[di] &&
                                   !war_fog_visible(&ai_sess.fog,
                                                    spawned_mine->tx,
                                                    spawned_mine->ty, 0) &&
                                   war_sim_checksum(&ai_sess.sim) ==
                                       war_sim_checksum(&ai_sess_b.sim),
                               "modern difficulty spawns deterministic fogged mine with scaled gold")) {
                        war_session_shutdown(&ai_sess);
                        war_session_shutdown(&ai_sess_b);
                        free(war);
                        return 1;
                    }
                    /* Verify fog & minimap reveal when a player scout arrives */
                    war_fog_reveal_unit(&ai_sess.fog, 0, spawned_mine->tx,
                                        spawned_mine->ty, 0);
                    war_fog_rebuild(&ai_sess.fog, &ai_sess.sim, 0, 0);
                    if (!check(war_fog_visible(&ai_sess.fog, spawned_mine->tx,
                                               spawned_mine->ty, 0),
                               "spawned gold mine becomes fog/minimap visible when explored")) {
                        war_session_shutdown(&ai_sess);
                        war_session_shutdown(&ai_sess_b);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&ai_sess);
                    war_session_shutdown(&ai_sess_b);
                }
            }

            /* 8d. H03 (existing nearby mine) spawns no duplicate; H01/H04 (no base) spawn none */
            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x7bu,
                                             0, 1u, WAR_AI_HARD, 0),
                       "init H03 co-op hard")) {
                free(war);
                return 1;
            }
            mines_after = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_after++;
                }
            }
            if (!check(mines_after == 5,
                       "H03 with existing nearby mine does not spawn duplicate")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);

            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x77u,
                                             0, 1u, WAR_AI_HARD, 0),
                       "init H01 squad mission co-op hard")) {
                free(war);
                return 1;
            }
            mines_after = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_after++;
                }
            }
            if (!check(mines_after == 4,
                       "H01 squad mission without AI base spawns no extra mines")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);

            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x7du,
                                             0, 1u, WAR_AI_HARD, 0),
                       "init H04 dungeon mission co-op hard")) {
                free(war);
                return 1;
            }
            mines_after = 0;
            for (k = 0; k < ai_sess.sim.count; k++) {
                if (ai_sess.sim.units[k].active &&
                    ai_sess.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE) {
                    mines_after++;
                }
            }
            if (!check(mines_after == 0,
                       "H04 dungeon mission without AI base spawns no mines")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);

            /* 8e. Active Gold + Lumber harvesting on Normal + lockstep on H06 & H09 */
            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x81u,
                                             0, 0x777u, WAR_AI_MEDIUM, 1) &&
                           war_session_init_coop(&ai_sess_b, war, war_size,
                                                 0x81u, 1, 0x777u,
                                                 WAR_AI_MEDIUM, 1),
                       "init H06 co-op normal economy sim")) {
                war_session_shutdown(&ai_sess);
                war_session_shutdown(&ai_sess_b);
                free(war);
                return 1;
            }
            for (k = 0; k < 1200; k++) {
                war_sim_tick(&ai_sess.sim);
                war_sim_tick(&ai_sess_b.sim);
            }
            if (!check(ai_sess.sim.harvested_gold[1] > 0 &&
                           war_sim_checksum(&ai_sess.sim) ==
                               war_sim_checksum(&ai_sess_b.sim),
                       "normal AI harvests gold from spawned H06 mine in co-op lockstep")) {
                war_session_shutdown(&ai_sess);
                war_session_shutdown(&ai_sess_b);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);
            war_session_shutdown(&ai_sess_b);

            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x87u,
                                             0, 0x779u, WAR_AI_MEDIUM, 1) &&
                           war_session_init_coop(&ai_sess_b, war, war_size,
                                                 0x87u, 1, 0x779u,
                                                 WAR_AI_MEDIUM, 1),
                       "init H09 co-op normal economy sim")) {
                war_session_shutdown(&ai_sess);
                war_session_shutdown(&ai_sess_b);
                free(war);
                return 1;
            }
            for (k = 0; k < 3400; k++) {
                war_sim_tick(&ai_sess.sim);
                war_sim_tick(&ai_sess_b.sim);
            }
            {
                int wrk_norm = 0;

                for (k = 0; k < ai_sess.sim.count; k++) {
                    if (ai_sess.sim.units[k].active &&
                        ai_sess.sim.units[k].owner == 1 &&
                        (ai_sess.sim.units[k].type == 2 ||
                         ai_sess.sim.units[k].type == 3)) {
                        wrk_norm++;
                    }
                }
                if (!check(wrk_norm >= 4 && wrk_norm <= 6 &&
                               ai_sess.sim.harvested_gold[1] > 0 &&
                               ai_sess.sim.harvested_lumber[1] > 0 &&
                               war_sim_checksum(&ai_sess.sim) ==
                                   war_sim_checksum(&ai_sess_b.sim),
                           "normal AI on H09 trains 4-6 workers, harvests gold & lumber, stays in lockstep")) {
                    war_session_shutdown(&ai_sess);
                    war_session_shutdown(&ai_sess_b);
                    free(war);
                    return 1;
                }
            }
            war_session_shutdown(&ai_sess);
            war_session_shutdown(&ai_sess_b);

            /* 8f. Easy caps at <= 3 workers; Hard builds 6-8+ workers, replaces lost worker & builds Mill near distant forest */
            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x81u,
                                             0, 0x888u, WAR_AI_EASY, 0),
                       "init H06 easy cap check")) {
                free(war);
                return 1;
            }
            for (k = 0; k < 1600; k++) {
                war_sim_tick(&ai_sess.sim);
            }
            {
                int wrk_easy = 0;

                for (k = 0; k < ai_sess.sim.count; k++) {
                    if (ai_sess.sim.units[k].active &&
                        ai_sess.sim.units[k].owner == 1 &&
                        (ai_sess.sim.units[k].type == 2 ||
                         ai_sess.sim.units[k].type == 3)) {
                        wrk_easy++;
                    }
                }
                if (!check(wrk_easy >= 2 && wrk_easy <= 3 &&
                               (ai_sess.sim.harvested_gold[1] > 0 ||
                                ai_sess.sim.harvested_lumber[1] > 0),
                           "easy AI caps at 2-3 workers and harvests resources")) {
                    war_session_shutdown(&ai_sess);
                    free(war);
                    return 1;
                }
            }
            war_session_shutdown(&ai_sess);

            /* 8g. Hard AI builds up to 8 workers, replaces lost worker, and builds Lumber Mill near distant forest */
            {
                static WarSim hsim;
                WarTerrain hterr;
                int wrk_hard = 0;
                int mills = 0;
                int tx;

                memset(&hterr, 0, sizeof(hterr));
                war_sim_init(&hsim, 123u);
                war_sim_set_ai_enabled(&hsim, 1);
                war_sim_set_difficulty(&hsim, WAR_AI_HARD);
                war_sim_bind_terrain(&hsim, &hterr);
                /* Place a forest band 12 tiles east of Town Hall */
                for (tx = 22; tx <= 25; tx++) {
                    int ty;
                    for (ty = 8; ty <= 14; ty++) {
                        hterr.flags[ty * WAR_MAP_SIZE + tx] |= 0x0080u;
                    }
                }
                hsim.count = 6;
                /* Human base far away */
                hsim.units[0].active = 1;
                hsim.units[0].owner = 0;
                hsim.units[0].type = 0x28;
                hsim.units[0].tx = 50;
                hsim.units[0].ty = 50;
                hsim.units[0].px = 50 * 16;
                hsim.units[0].py = 50 * 16;
                hsim.units[0].hp = 900;
                /* AI Town Hall at (10, 10) with gold + lumber + 2 farms */
                hsim.units[1].active = 1;
                hsim.units[1].owner = 1;
                hsim.units[1].type = 0x28;
                hsim.units[1].tx = 10;
                hsim.units[1].ty = 10;
                hsim.units[1].px = 10 * 16;
                hsim.units[1].py = 10 * 16;
                hsim.units[1].hp = 900;
                hsim.units[1].gold = 6000;
                hsim.lumber[1] = 2000;
                hsim.units[2].active = 1;
                hsim.units[2].owner = 1;
                hsim.units[2].type = 0x20;
                hsim.units[2].tx = 7;
                hsim.units[2].ty = 10;
                hsim.units[2].px = 7 * 16;
                hsim.units[2].py = 10 * 16;
                hsim.units[2].hp = 400;
                hsim.units[3].active = 1;
                hsim.units[3].owner = 1;
                hsim.units[3].type = 0x20;
                hsim.units[3].tx = 7;
                hsim.units[3].ty = 13;
                hsim.units[3].px = 7 * 16;
                hsim.units[3].py = 13 * 16;
                hsim.units[3].hp = 400;
                hsim.units[4].active = 1;
                hsim.units[4].owner = 1;
                hsim.units[4].type = 0x20;
                hsim.units[4].tx = 7;
                hsim.units[4].ty = 7;
                hsim.units[4].px = 7 * 16;
                hsim.units[4].py = 7 * 16;
                hsim.units[4].hp = 400;
                /* Barracks */
                hsim.units[5].active = 1;
                hsim.units[5].owner = 1;
                hsim.units[5].type = 0x22;
                hsim.units[5].tx = 10;
                hsim.units[5].ty = 15;
                hsim.units[5].px = 10 * 16;
                hsim.units[5].py = 15 * 16;
                hsim.units[5].hp = 800;

                war_ai_prepare_economy(&hsim);
                for (k = 0; k < 1800; k++) {
                    war_sim_tick(&hsim);
                }
                for (k = 0; k < hsim.count; k++) {
                    if (hsim.units[k].active && hsim.units[k].owner == 1) {
                        if (hsim.units[k].type == 2 || hsim.units[k].type == 3) {
                            wrk_hard++;
                        } else if (hsim.units[k].type == 0x2a ||
                                   hsim.units[k].type == 0x2b) {
                            mills++;
                        }
                    }
                }
                if (!check(wrk_hard >= 6 && mills >= 1 &&
                               hsim.harvested_gold[1] > 0 &&
                               hsim.harvested_lumber[1] > 0,
                           "hard AI builds 6-8+ workers, builds Lumber Mill near forest and harvests both")) {
                    free(war);
                    return 1;
                }
                /* Kill one worker and verify Hard replaces it promptly */
                for (k = 0; k < hsim.count; k++) {
                    if (hsim.units[k].active && hsim.units[k].owner == 1 &&
                        (hsim.units[k].type == 2 || hsim.units[k].type == 3)) {
                        hsim.units[k].active = 0;
                        break;
                    }
                }
                for (k = 0; k < 620; k++) {
                    war_sim_tick(&hsim);
                }
                {
                    int replaced = 0;
                    for (k = 0; k < hsim.count; k++) {
                        if (hsim.units[k].active && hsim.units[k].owner == 1 &&
                            (hsim.units[k].type == 2 ||
                             hsim.units[k].type == 3)) {
                            replaced++;
                        }
                    }
                    if (!check(replaced == wrk_hard ||
                                   hsim.units[1].train_queued,
                               "hard AI immediately starts replacing lost worker")) {
                        free(war);
                        return 1;
                    }
                }
            }

            /* 8h. Singleplayer save/load preserves AI difficulty & dynamically spawned mine */
            if (!check(war_session_init(&ai_sess, war, war_size, 0x81u, 0, 0),
                       "init H06 for SP save/load difficulty check")) {
                free(war);
                return 1;
            }
            war_sim_set_difficulty(&ai_sess.sim, WAR_AI_HARD);
            war_session_prepare_ai_economy(&ai_sess);
            {
                char spath[512];
                const char *tdir = getenv("TEMP");
                static WarSession loaded_ai;

                if (!tdir || !*tdir) {
                    tdir = ".";
                }
                snprintf(spath, sizeof(spath), "%s\\test_ai_econ_sp.sav", tdir);
                memset(&loaded_ai, 0, sizeof(loaded_ai));
                if (!check(war_save_write(&ai_sess, spath) &&
                               war_save_load(&loaded_ai, war, war_size,
                                             spath) &&
                               war_sim_ai_difficulty(&loaded_ai.sim, 1) ==
                                   WAR_AI_HARD &&
                               loaded_ai.sim.count == ai_sess.sim.count,
                           "SP save/load preserves AI difficulty and spawned gold mine")) {
                    war_session_shutdown(&loaded_ai);
                    remove(spath);
                    war_session_shutdown(&ai_sess);
                    free(war);
                    return 1;
                }
                war_session_shutdown(&loaded_ai);
                remove(spath);
            }
            war_session_shutdown(&ai_sess);

            /* 8i. Normal/Hard expand to new reachable mine when own mine depletes (skip unreachable mine) */
            {
                static WarSim esim;
                WarTerrain eterr;
                int x;
                int y;
                uint32_t g_before;

                memset(&eterr, 0, sizeof(eterr));
                war_sim_init(&esim, 55u);
                war_sim_set_ai_enabled(&esim, 1);
                war_sim_set_difficulty(&esim, WAR_AI_HARD);
                war_sim_bind_terrain(&esim, &eterr);
                /* Wall off an unreachable decoy mine at (22, 10) with water/rocks */
                for (y = 8; y <= 15; y++) {
                    for (x = 20; x <= 26; x++) {
                        if (y == 8 || y == 15 || x == 20 || x == 26) {
                            eterr.flags[y * WAR_MAP_SIZE + x] |= 0x0040u;
                        }
                    }
                }
                esim.count = 6;
                /* Human base far away */
                esim.units[0].active = 1;
                esim.units[0].owner = 0;
                esim.units[0].type = 0x28;
                esim.units[0].tx = 55;
                esim.units[0].ty = 55;
                esim.units[0].px = 55 * 16;
                esim.units[0].py = 55 * 16;
                esim.units[0].hp = 900;
                /* AI Town Hall + 2 workers */
                esim.units[1].active = 1;
                esim.units[1].owner = 1;
                esim.units[1].type = 0x28;
                esim.units[1].tx = 6;
                esim.units[1].ty = 6;
                esim.units[1].px = 6 * 16;
                esim.units[1].py = 6 * 16;
                esim.units[1].hp = 900;
                esim.units[1].gold = 600;
                esim.lumber[1] = 400;
                esim.units[2].active = 1;
                esim.units[2].owner = 1;
                esim.units[2].type = 2;
                esim.units[2].tx = 8;
                esim.units[2].ty = 10;
                esim.units[2].px = 8 * 16;
                esim.units[2].py = 10 * 16;
                esim.units[2].hp = 40;
                /* Initial mine with only 100 gold left (collapses on first harvest) */
                esim.units[3].active = 1;
                esim.units[3].owner = 4;
                esim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                esim.units[3].tx = 12;
                esim.units[3].ty = 6;
                esim.units[3].px = 12 * 16;
                esim.units[3].py = 6 * 16;
                esim.units[3].gold = 100;
                /* Unreachable decoy mine inside walled box */
                esim.units[4].active = 1;
                esim.units[4].owner = 4;
                esim.units[4].type = WAR_SIM_GOLD_MINE_TYPE;
                esim.units[4].tx = 22;
                esim.units[4].ty = 10;
                esim.units[4].px = 22 * 16;
                esim.units[4].py = 10 * 16;
                esim.units[4].gold = 20000;
                /* Reachable expansion mine further south at (10, 26) */
                esim.units[5].active = 1;
                esim.units[5].owner = 4;
                esim.units[5].type = WAR_SIM_GOLD_MINE_TYPE;
                esim.units[5].tx = 10;
                esim.units[5].ty = 26;
                esim.units[5].px = 10 * 16;
                esim.units[5].py = 26 * 16;
                esim.units[5].gold = 25000;

                for (k = 0; k < 400; k++) {
                    war_sim_tick(&esim);
                }
                g_before = esim.harvested_gold[1];
                for (k = 0; k < 1200; k++) {
                    war_sim_tick(&esim);
                }
                if (!check(!esim.units[3].active &&
                               esim.units[4].gold == 20000u &&
                               esim.units[5].gold < 25000u &&
                               esim.harvested_gold[1] > g_before,
                           "hard AI skips unreachable mine and harvests new reachable mine after depletion")) {
                    free(war);
                    return 1;
                }
            }

            /* 8j. Hard exploits mine to exact optimal calculation & fair non-cheating starting resources */
            {
                static WarSim osim;
                WarTerrain oterr;
                int assigned = 0;
                int optimal = 0;
                int tx;

                memset(&oterr, 0, sizeof(oterr));
                war_sim_init(&osim, 99u);
                war_sim_set_ai_enabled(&osim, 1);
                war_sim_set_difficulty(&osim, WAR_AI_HARD);
                war_sim_bind_terrain(&osim, &oterr);
                for (tx = 4; tx <= 7; tx++) {
                    int ty;
                    for (ty = 18; ty <= 22; ty++) {
                        oterr.flags[ty * WAR_MAP_SIZE + tx] |= 0x0080u;
                    }
                }
                osim.count = 6;
                osim.units[0].active = 1;
                osim.units[0].owner = 0;
                osim.units[0].type = 0x28;
                osim.units[0].tx = 55;
                osim.units[0].ty = 55;
                osim.units[0].px = 55 * 16;
                osim.units[0].py = 55 * 16;
                osim.units[0].hp = 900;
                osim.units[1].active = 1;
                osim.units[1].owner = 1;
                osim.units[1].type = 0x28;
                osim.units[1].tx = 8;
                osim.units[1].ty = 8;
                osim.units[1].px = 8 * 16;
                osim.units[1].py = 8 * 16;
                osim.units[1].hp = 900;
                osim.units[1].gold = 6000;
                osim.lumber[1] = 2000;
                osim.units[2].active = 1;
                osim.units[2].owner = 1;
                osim.units[2].type = 0x20;
                osim.units[2].tx = 5;
                osim.units[2].ty = 8;
                osim.units[2].px = 5 * 16;
                osim.units[2].py = 8 * 16;
                osim.units[2].hp = 400;
                osim.units[3].active = 1;
                osim.units[3].owner = 1;
                osim.units[3].type = 0x20;
                osim.units[3].tx = 5;
                osim.units[3].ty = 11;
                osim.units[3].px = 5 * 16;
                osim.units[3].py = 11 * 16;
                osim.units[3].hp = 400;
                osim.units[4].active = 1;
                osim.units[4].owner = 1;
                osim.units[4].type = 0x20;
                osim.units[4].tx = 5;
                osim.units[4].ty = 14;
                osim.units[4].px = 5 * 16;
                osim.units[4].py = 14 * 16;
                osim.units[4].hp = 400;
                /* Mine at (16, 8) -> optimal >= 4 */
                osim.units[5].active = 1;
                osim.units[5].owner = 4;
                osim.units[5].type = WAR_SIM_GOLD_MINE_TYPE;
                osim.units[5].tx = 16;
                osim.units[5].ty = 8;
                osim.units[5].px = 16 * 16;
                osim.units[5].py = 8 * 16;
                osim.units[5].gold = 45000;

                for (k = 0; k < 2800; k++) {
                    war_sim_tick(&osim);
                }
                war_sim_mine_worker_stats(&osim, 5, 1, &assigned, &optimal);
                if (!check(optimal > 0 && assigned == optimal &&
                               osim.harvested_gold[1] > 0 &&
                               osim.harvested_lumber[1] > 0,
                           "hard AI saturates mine to exact optimal worker count")) {
                    free(war);
                    return 1;
                }
            }

            /* Fair non-cheating starting resources per owner in Easy/Normal/Hard on H09 (0x87) */
            if (!check(war_session_init_coop(&ai_sess, war, war_size, 0x87u,
                                             0, 1u, WAR_AI_HARD, 0),
                       "init H09 co-op hard for resource parity check")) {
                free(war);
                return 1;
            }
            if (!check(war_sim_player_gold(&ai_sess.sim, 1) ==
                           war_sim_player_gold(&ai_sess.sim, 0) &&
                       war_sim_player_gold(&ai_sess.sim, 2) ==
                           war_sim_player_gold(&ai_sess.sim, 0) &&
                       ai_sess.sim.lumber[1] == ai_sess.sim.lumber[0] &&
                       ai_sess.sim.lumber[2] == ai_sess.sim.lumber[0],
                       "easy/normal/hard AI opponents have own fair non-cheating starting resources")) {
                war_session_shutdown(&ai_sess);
                free(war);
                return 1;
            }
            war_session_shutdown(&ai_sess);
        }

        /* 9. Regression tests for 10 gameplay/UI fixes & 3 features */
        {
            static WarSim tsim;
            WarTerrain tterr;
            WarFog tfog;

            /* 9a. Road +12% pathfinding for combat units + non-detour on far road */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.count = 1;
            tsim.units[0].active = 1;
            tsim.units[0].owner = 0;
            tsim.units[0].type = 0; /* Footman */
            tsim.units[0].hp = 60;
            tsim.units[0].tx = 10;
            tsim.units[0].ty = 10;
            tsim.units[0].px = 10 * 16;
            tsim.units[0].py = 10 * 16;
            for (int rx = 10; rx <= 26; rx++) {
                tterr.flags[11 * WAR_MAP_SIZE + rx] |= 0x0001u;
            }
            {
                uint16_t sel0[1] = {0};
                int stepped_road = 0;
                int k;

                war_sim_select(&tsim, sel0, 1);
                war_sim_order(&tsim, 26, 10, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 260; k++) {
                    war_sim_tick(&tsim);
                    if (tsim.units[0].ty == 11) {
                        stepped_road = 1;
                    }
                }
                if (!check(stepped_road && tsim.units[0].tx == 26 &&
                               tsim.units[0].ty == 10,
                           "combat units take faster +12% parallel road")) {
                    free(war);
                    return 1;
                }
            }
            /* Far road (4 tiles south over 8 tiles) is slower than grass -> stay off road */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.count = 1;
            tsim.units[0].active = 1;
            tsim.units[0].owner = 0;
            tsim.units[0].type = 0;
            tsim.units[0].hp = 60;
            tsim.units[0].tx = 10;
            tsim.units[0].ty = 10;
            tsim.units[0].px = 10 * 16;
            tsim.units[0].py = 10 * 16;
            for (int rx = 10; rx <= 18; rx++) {
                tterr.flags[14 * WAR_MAP_SIZE + rx] |= 0x0001u;
            }
            {
                uint16_t sel0[1] = {0};
                int touched_far_road = 0;
                int k;

                war_sim_select(&tsim, sel0, 1);
                war_sim_order(&tsim, 18, 10, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 160; k++) {
                    war_sim_tick(&tsim);
                    if (tsim.units[0].ty == 14) {
                        touched_far_road = 1;
                    }
                }
                if (!check(!touched_far_road && tsim.units[0].tx == 18 &&
                               tsim.units[0].ty == 10,
                           "units ignore far road detour when grass is faster")) {
                    free(war);
                    return 1;
                }
            }

            /* 9b. Mine optimal recalculates downward when queue forms */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.count = 6;
            for (int w = 0; w < 4; w++) {
                tsim.units[w].active = 1;
                tsim.units[w].owner = 0;
                tsim.units[w].type = 2; /* Peasant */
                tsim.units[w].hp = 40;
                tsim.units[w].tx = (int16_t)(11 - w);
                tsim.units[w].ty = (w == 0) ? 13 : 14;
                tsim.units[w].px = tsim.units[w].tx * 16;
                tsim.units[w].py = tsim.units[w].ty * 16;
            }
            tsim.units[4].active = 1;
            tsim.units[4].owner = 0;
            tsim.units[4].type = WAR_SIM_TOWN_HALL_TYPE;
            tsim.units[4].tx = 4;
            tsim.units[4].ty = 10;
            tsim.units[4].px = 4 * 16;
            tsim.units[4].py = 10 * 16;
            tsim.units[4].hp = 1200;
            tsim.units[5].active = 1;
            tsim.units[5].owner = 4;
            tsim.units[5].type = WAR_SIM_GOLD_MINE_TYPE;
            tsim.units[5].tx = 10;
            tsim.units[5].ty = 10;
            tsim.units[5].px = 10 * 16;
            tsim.units[5].py = 10 * 16;
            tsim.units[5].gold = 5000;
            {
                uint16_t wsel[4] = {0, 1, 2, 3};
                int ass_q = 0;
                int opt_q = 99;
                int k;

                war_sim_select(&tsim, wsel, 4);
                war_sim_order(&tsim, 10, 10, 6, WAR_ORDER_HARVEST);
                for (k = 0; k < 20; k++) {
                    war_sim_tick(&tsim);
                }
                war_sim_mine_worker_stats(&tsim, 5, 0, &ass_q, &opt_q);
                if (!check(ass_q == 4 && opt_q == 3,
                           "mine optimal accurately and stably reports 3 for 4-tile mine with handoff")) {
                    free(war);
                    return 1;
                }
            }

            /* 9c. Selected group moves at slowest unit's speed */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.count = 2;
            tsim.units[0].active = 1;
            tsim.units[0].owner = 0;
            tsim.units[0].type = 6; /* Knight (fast) */
            tsim.units[0].hp = 90;
            tsim.units[0].tx = 10;
            tsim.units[0].ty = 10;
            tsim.units[0].px = 10 * 16;
            tsim.units[0].py = 10 * 16;
            tsim.units[1].active = 1;
            tsim.units[1].owner = 0;
            tsim.units[1].type = 4; /* Catapult (slow) */
            tsim.units[1].hp = 120;
            tsim.units[1].tx = 10;
            tsim.units[1].ty = 12;
            tsim.units[1].px = 10 * 16;
            tsim.units[1].py = 12 * 16;
            {
                uint16_t gsel[2] = {0, 1};
                int k;

                war_sim_select(&tsim, gsel, 2);
                war_sim_order(&tsim, 25, 11, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 50; k++) {
                    war_sim_tick(&tsim);
                }
                if (!check(tsim.units[0].group_speed_q10 > 0 &&
                               tsim.units[0].group_speed_q10 ==
                                   tsim.units[1].group_speed_q10 &&
                               (tsim.units[0].px - tsim.units[1].px) <= 8 &&
                               (tsim.units[1].px - tsim.units[0].px) <= 8,
                           "group selection matches slowest unit speed")) {
                    free(war);
                    return 1;
                }
            }

            /* 9d. Formations LINE / BOX / SPREAD & anti-crossing */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.count = 9;
            for (int u = 0; u < 9; u++) {
                tsim.units[u].active = 1;
                tsim.units[u].owner = 0;
                tsim.units[u].type = (u == 4) ? 8 : 0; /* 1 Archer + 8 Footmen */
                tsim.units[u].hp = 60;
                tsim.units[u].tx = (int16_t)(10 + (u % 3));
                tsim.units[u].ty = (int16_t)(10 + (u / 3));
                tsim.units[u].px = tsim.units[u].tx * 16;
                tsim.units[u].py = tsim.units[u].ty * 16;
            }
            {
                uint16_t fsel[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};

                war_sim_select(&tsim, fsel, 9);
                war_sim_order(&tsim, WAR_FORMATION_BOX, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&tsim, 30, 30, 0, WAR_ORDER_MOVE);
                if (!check(tsim.units[4].dest_x == 30 &&
                               tsim.units[4].dest_y == 30,
                           "BOX formation places ranged unit in interior center slot")) {
                    free(war);
                    return 1;
                }
                /* LINE formation: melee row ahead of archer and no lateral X-crossing */
                tsim.units[0].tx = 12; /* right footman */
                tsim.units[2].tx = 10; /* left footman */
                war_sim_order(&tsim, WAR_FORMATION_LINE, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&tsim, 11, 25, 0, WAR_ORDER_MOVE);
                if (!check(tsim.units[4].dest_y <= tsim.units[0].dest_y &&
                               tsim.units[2].dest_x <= tsim.units[0].dest_x,
                           "LINE formation keeps melee in front and preserves lateral order")) {
                    free(war);
                    return 1;
                }
                /* SPREAD formation: wider spacing between adjacent units */
                war_sim_order(&tsim, WAR_FORMATION_SPREAD, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&tsim, 40, 20, 0, WAR_ORDER_MOVE);
                {
                    int min_dx = 999;

                    for (int a = 0; a < 9; a++) {
                        for (int b = a + 1; b < 9; b++) {
                            int dx = (tsim.units[a].dest_x * 16 + tsim.units[a].dest_ox) -
                                     (tsim.units[b].dest_x * 16 + tsim.units[b].dest_ox);
                            int dy = (tsim.units[a].dest_y * 16 + tsim.units[a].dest_oy) -
                                     (tsim.units[b].dest_y * 16 + tsim.units[b].dest_oy);
                            int d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);

                            if (d < min_dx) {
                                min_dx = d;
                            }
                        }
                    }
                    if (!check(min_dx >= 24,
                               "SPREAD formation maintains wide unit spacing")) {
                        free(war);
                        return 1;
                    }
                }
            }

            /* 9e. Last Town Hall protection & Advanced Build Town Hall in NEW */
            war_sim_init(&tsim, 1u);
            tsim.gameplay_new = 1;
            tsim.count = 2;
            tsim.units[0].active = 1;
            tsim.units[0].owner = 0;
            tsim.units[0].type = WAR_SIM_TOWN_HALL_TYPE;
            tsim.units[0].tx = 10;
            tsim.units[0].ty = 10;
            tsim.units[0].hp = 1200;
            tsim.units[1].active = 1;
            tsim.units[1].owner = 0;
            tsim.units[1].type = 2;
            tsim.units[1].tx = 14;
            tsim.units[1].ty = 10;
            tsim.units[1].hp = 40;
            {
                uint16_t hsel[1] = {0};
                WarCommandButton demo_btn = {0x28, 'D', WAR_COMMAND_DEMOLISH, 0};

                if (!check(war_sim_can_build_type(&tsim, 0, 0x28) == 1 &&
                               !war_sim_can_demolish_unit(&tsim, &tsim.units[0]) &&
                               !war_command_button_available(&tsim, &tsim.units[0],
                                                             0, &demo_btn),
                           "last town hall cannot be demolished and Town Hall buildable in NEW")) {
                    free(war);
                    return 1;
                }
                tsim.gameplay_new = 0;
                if (!check(war_sim_can_build_type(&tsim, 0, 0x28) == 0,
                           "classic mode disallows building second Town Hall")) {
                    free(war);
                    return 1;
                }
                tsim.gameplay_new = 1;
                war_sim_select(&tsim, hsel, 1);
                war_sim_order(&tsim, -1, -1, 0, WAR_ORDER_DEMOLISH);
                if (!check(tsim.units[0].active == 1,
                           "WAR_ORDER_DEMOLISH ignores last town hall")) {
                    free(war);
                    return 1;
                }
                /* Add second hall -> first hall becomes demolishable */
                tsim.count = 3;
                tsim.units[2].active = 1;
                tsim.units[2].owner = 0;
                tsim.units[2].type = WAR_SIM_TOWN_HALL_TYPE;
                tsim.units[2].tx = 20;
                tsim.units[2].ty = 10;
                tsim.units[2].hp = 1200;
                if (!check(war_sim_can_demolish_unit(&tsim, &tsim.units[0]) == 1,
                           "second town hall enables demolishing first")) {
                    free(war);
                    return 1;
                }
                war_sim_order(&tsim, -1, -1, 0, WAR_ORDER_DEMOLISH);
                if (!check(tsim.units[0].active == 0 &&
                               tsim.units[2].active == 1 &&
                               !war_sim_can_demolish_unit(&tsim, &tsim.units[2]),
                           "demolishing first town hall leaves second protected as last")) {
                    free(war);
                    return 1;
                }
            }

            /* 9f. Player-built wall sight radius in GAMEPLAY: NEW only */
            memset(&tterr, 0, sizeof(tterr));
            war_sim_init(&tsim, 1u);
            war_sim_bind_terrain(&tsim, &tterr);
            tsim.gameplay_new = 1;
            tsim.gold[0] = 500;
            /* Pre-placed scenario wall at (40, 40) with wall_owner == 0 */
            tterr.flags[40 * WAR_MAP_SIZE + 40] |= 0x000cu;
            tsim.count = 2;
            tsim.units[0].active = 1;
            tsim.units[0].owner = 0;
            tsim.units[0].type = 2; /* Peasant */
            tsim.units[0].tx = 5;
            tsim.units[0].ty = 5;
            tsim.units[0].px = 5 * 16;
            tsim.units[0].py = 5 * 16;
            tsim.units[0].hp = 40;
            tsim.units[1].active = 1;
            tsim.units[1].owner = 0;
            tsim.units[1].type = WAR_SIM_TOWN_HALL_TYPE;
            tsim.units[1].tx = 18;
            tsim.units[1].ty = 20;
            tsim.units[1].hp = 900;
            {
                uint16_t wsel[1] = {0};
                int16_t lx = (int16_t)(25 | (25 << 8));
                int16_t ly = (int16_t)(25 | (25 << 8));

                war_sim_select(&tsim, wsel, 1);
                war_sim_order(&tsim, lx, ly,
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                         WAR_SIM_WALL_TYPE),
                              WAR_ORDER_BUILD_LINE);
                war_sim_tick(&tsim);
                memset(&tfog, 0, sizeof(tfog));
                war_fog_rebuild(&tfog, &tsim, 0, 0);
                if (!check(tsim.wall_owner[25 * WAR_MAP_SIZE + 25] == 1 &&
                               war_fog_in_sight(&tfog, 25, 25) &&
                               war_fog_in_sight(&tfog, 27, 25) &&
                               !war_fog_in_sight(&tfog, 40, 40),
                           "player-built walls grant sight in NEW while pre-placed walls do not")) {
                    free(war);
                    return 1;
                }
                tsim.gameplay_new = 0;
                war_fog_rebuild(&tfog, &tsim, 0, 0);
                if (!check(!war_fog_in_sight(&tfog, 25, 25),
                           "walls do not grant sight in CLASSIC gameplay")) {
                    free(war);
                    return 1;
                }
            }

            /* 9g. Co-op group lock & Shift+Number unassign */
            {
                static WarSession cs;
                static WarGameplay cg;
                uint16_t csel[1] = {0};

                if (!check(war_session_init_coop(&cs, war, war_size, 0x77u, 0,
                                                 1u, WAR_AI_MEDIUM, 0),
                           "init co-op session for group lock test")) {
                    free(war);
                    return 1;
                }
                cs.sim.gameplay_new = 1;
                war_gameplay_init(&cg, &cs);
                war_gameplay_set_controls(&cg, 1);
                war_gameplay_set_gameplay_mode(&cg, 1);
                /* Find an active mobile unit owned by player 0 */
                {
                    int uidx = -1;
                    int uidx2 = -1;

                    for (int u = 0; u < cs.sim.count; u++) {
                        if (cs.sim.units[u].active && cs.sim.units[u].owner == 0 &&
                            !war_sim_is_building(&cs.sim.units[u])) {
                            if (uidx < 0) {
                                uidx = u;
                            } else {
                                uidx2 = u;
                                break;
                            }
                        }
                    }
                    if (!check(uidx >= 0 && uidx2 >= 0,
                               "co-op test found mobile player units")) {
                        war_gameplay_leave(&cg);
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                    csel[0] = (uint16_t)uidx;
                    war_sim_select(&cs.sim, csel, 1);
                    war_controls_handle_key_ex(&cg.controls, &cg, '1', 1, 0);
                    war_packet_tick(&cs.packets, &cs.sim, 0);
                    if (!check(cs.sim.units[uidx].coop_group_owner == 1 &&
                                   war_sim_coop_seat_can_control(&cs.sim, 0,
                                                                 &cs.sim.units[uidx]) &&
                                   !war_sim_coop_seat_can_control(&cs.sim, 1,
                                                                  &cs.sim.units[uidx]),
                               "co-op group assignment locks unit from partner")) {
                        war_gameplay_leave(&cg);
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                    /* Save/load roundtrip preserves wall_owner and coop_group_owner */
                    {
                        static WarSession ls;
                        char spath[512];
                        const char *tdir = getenv("TEMP");

                        if (!tdir || !*tdir) {
                            tdir = ".";
                        }
                        cs.sim.wall_owner[12 * WAR_MAP_SIZE + 12] = 1u;
                        snprintf(spath, sizeof(spath), "%s\\test_wall_cgrp.sav",
                                 tdir);
                        memset(&ls, 0, sizeof(ls));
                        if (!check(war_save_write(&cs, spath) &&
                                       war_save_load(&ls, war, war_size, spath) &&
                                       ls.sim.wall_owner[12 * WAR_MAP_SIZE + 12] == 1u &&
                                       ls.sim.units[uidx].coop_group_owner == 1u,
                                   "save/load roundtrip preserves wall_owner and coop_group_owner")) {
                            war_session_shutdown(&ls);
                            remove(spath);
                            war_gameplay_leave(&cg);
                            war_session_shutdown(&cs);
                            free(war);
                            return 1;
                        }
                        war_session_shutdown(&ls);
                        remove(spath);
                    }
                    /* Shift+1 removes selected unit from group 1 & unlocks for partner via real packet queue */
                    war_controls_handle_key_ex(&cg.controls, &cg, '1', 0, 1);
                    war_packet_tick(&cs.packets, &cs.sim, 0);
                    if (!check(cg.controls.group_counts[0] == 0 &&
                                   cs.sim.units[uidx].coop_group_owner == 0 &&
                                   war_sim_coop_seat_can_control(&cs.sim, 1,
                                                                 &cs.sim.units[uidx]),
                               "Shift+1 unassigns unit from group and releases co-op lock")) {
                        war_gameplay_leave(&cg);
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                    /* Reassigning group 1 with Ctrl+1 on a different unit unlocks the old unit */
                    war_sim_select(&cs.sim, csel, 1);
                    war_controls_handle_key_ex(&cg.controls, &cg, '1', 1, 0);
                    war_packet_tick(&cs.packets, &cs.sim, 0);
                    csel[0] = (uint16_t)uidx2;
                    war_sim_select(&cs.sim, csel, 1);
                    war_controls_handle_key_ex(&cg.controls, &cg, '1', 1, 0);
                    war_packet_tick(&cs.packets, &cs.sim, 0);
                    if (!check(cs.sim.units[uidx].coop_group_owner == 0 &&
                                   war_sim_coop_seat_can_control(&cs.sim, 1,
                                                                 &cs.sim.units[uidx]) &&
                                   cs.sim.units[uidx2].coop_group_owner == 1 &&
                                   !war_sim_coop_seat_can_control(&cs.sim, 1,
                                                                  &cs.sim.units[uidx2]),
                               "Ctrl+1 overwrite releases old unit co-op lock and locks new unit")) {
                        war_gameplay_leave(&cg);
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                }
                war_gameplay_leave(&cg);
                war_session_shutdown(&cs);
            }

            /* 9h. Road drag status bar text formatting (no printf % crash) */
            {
                static WarSession rs;
                static WarGameplay rg;
                char sbuf[128];
                int gok = 0;
                uint32_t gc = 0;
                uint32_t lc = 0;

                if (!check(war_session_init(&rs, war, war_size, 0x77u, 0, 0),
                           "init session for road drag status text test")) {
                    free(war);
                    return 1;
                }
                war_gameplay_init(&rg, &rs);
                rg.controls.target_kind = WAR_COMMAND_ROAD;
                rg.controls.target_arg = WAR_SIM_ROAD_TYPE;
                rg.controls.line_drag_active = 1;
                rg.controls.line_start_x = 10;
                rg.controls.line_start_y = 10;
                rg.controls.line_end_x = 14;
                rg.controls.line_end_y = 10;
                war_loc_init(argv[1], "en");
                sbuf[0] = '\0';
                if (!check(war_gameplay_hud_status_text(&rg, sbuf, sizeof(sbuf),
                                                        &gok, &gc, &lc) &&
                               strstr(sbuf, "+15% spd") != NULL,
                           "road drag status text formats cleanly in en")) {
                    war_loc_shutdown();
                    war_gameplay_leave(&rg);
                    war_session_shutdown(&rs);
                    free(war);
                    return 1;
                }
                war_loc_init(argv[1], "de");
                sbuf[0] = '\0';
                if (!check(war_gameplay_hud_status_text(&rg, sbuf, sizeof(sbuf),
                                                        &gok, &gc, &lc) &&
                               strstr(sbuf, "+15% tempo") != NULL,
                           "road drag status text formats cleanly in de")) {
                    war_loc_shutdown();
                    war_gameplay_leave(&rg);
                    war_session_shutdown(&rs);
                    free(war);
                    return 1;
                }
                war_loc_shutdown();
                war_gameplay_leave(&rg);
                war_session_shutdown(&rs);
            }

            /* 9i. Workers on roads keep to right-hand lane & pass cleanly */
            {
                static WarSim wsim;
                WarTerrain wterr;
                uint16_t s0[1] = {0};
                uint16_t s1[1] = {1};
                int east_right_seen = 0;
                int west_right_seen = 0;
                int max_stuck = 0;
                int k;

                memset(&wterr, 0, sizeof(wterr));
                war_sim_init(&wsim, 1u);
                war_sim_bind_terrain(&wsim, &wterr);
                for (k = 9; k <= 27; k++) {
                    wterr.flags[15 * WAR_MAP_SIZE + k] |= 0x0001u;
                }
                wsim.count = 2;
                wsim.units[0].active = 1;
                wsim.units[0].owner = 0;
                wsim.units[0].type = 2; /* Peasant going East */
                wsim.units[0].hp = 40;
                wsim.units[0].tx = 10;
                wsim.units[0].ty = 15;
                wsim.units[0].px = 10 * 16;
                wsim.units[0].py = 15 * 16;
                wsim.units[1].active = 1;
                wsim.units[1].owner = 0;
                wsim.units[1].type = 2; /* Peasant going West */
                wsim.units[1].hp = 40;
                wsim.units[1].tx = 26;
                wsim.units[1].ty = 15;
                wsim.units[1].px = 26 * 16;
                wsim.units[1].py = 15 * 16;
                war_sim_select(&wsim, s0, 1);
                war_sim_order(&wsim, 27, 15, 0, WAR_ORDER_MOVE);
                war_sim_select(&wsim, s1, 1);
                war_sim_order(&wsim, 9, 15, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 280; k++) {
                    war_sim_tick(&wsim);
                    if (wsim.units[0].tx >= 14 && wsim.units[0].tx <= 22 &&
                        wsim.units[0].py == 15 * 16 + 4) {
                        east_right_seen = 1;
                    }
                    if (wsim.units[1].tx >= 14 && wsim.units[1].tx <= 22 &&
                        wsim.units[1].py == 15 * 16 - 4) {
                        west_right_seen = 1;
                    }
                    if (wsim.units[0].stuck_ticks > max_stuck) {
                        max_stuck = wsim.units[0].stuck_ticks;
                    }
                    if (wsim.units[1].stuck_ticks > max_stuck) {
                        max_stuck = wsim.units[1].stuck_ticks;
                    }
                }
                if (!check(east_right_seen && west_right_seen &&
                               max_stuck == 0 &&
                               wsim.units[0].tx == 27 &&
                               wsim.units[0].ty == 15 &&
                               wsim.units[1].tx == 9 &&
                               wsim.units[1].ty == 15,
                           "workers keep right on roads and pass oncoming workers with zero stuck ticks")) {
                    free(war);
                    return 1;
                }
            }

            /* 9j. Units colliding head-on or with stopped allies step out of the way */
            {
                static WarSim csim;
                WarTerrain cterr;
                uint16_t s0[1] = {0};
                uint16_t s1[1] = {1};
                int saw_yield = 0;
                int k;

                memset(&cterr, 0, sizeof(cterr));
                war_sim_init(&csim, 1u);
                war_sim_bind_terrain(&csim, &cterr);
                csim.count = 2;
                csim.units[0].active = 1;
                csim.units[0].owner = 0;
                csim.units[0].type = 0; /* Footman East */
                csim.units[0].hp = 60;
                csim.units[0].tx = 10;
                csim.units[0].ty = 20;
                csim.units[0].px = 10 * 16;
                csim.units[0].py = 20 * 16;
                csim.units[1].active = 1;
                csim.units[1].owner = 0;
                csim.units[1].type = 0; /* Footman West */
                csim.units[1].hp = 60;
                csim.units[1].tx = 18;
                csim.units[1].ty = 20;
                csim.units[1].px = 18 * 16;
                csim.units[1].py = 20 * 16;
                war_sim_select(&csim, s0, 1);
                war_sim_order(&csim, 19, 20, 0, WAR_ORDER_MOVE);
                war_sim_select(&csim, s1, 1);
                war_sim_order(&csim, 9, 20, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 200; k++) {
                    war_sim_tick(&csim);
                }
                if (!check(csim.units[0].tx == 19 && csim.units[0].ty == 20 &&
                               csim.units[1].tx == 9 && csim.units[1].ty == 20,
                           "head-on colliding units sidestep right and pass cleanly")) {
                    fprintf(stderr, "9j debug: u0=(%d,%d px=%d,%d ord=%d st=%u) u1=(%d,%d px=%d,%d ord=%d st=%u)\n",
                            csim.units[0].tx, csim.units[0].ty, csim.units[0].px, csim.units[0].py,
                            (int)csim.units[0].order, (unsigned)csim.units[0].stuck_ticks,
                            csim.units[1].tx, csim.units[1].ty, csim.units[1].px, csim.units[1].py,
                            (int)csim.units[1].order, (unsigned)csim.units[1].stuck_ticks);
                    free(war);
                    return 1;
                }

                /* Stopped unit yields out of the way of passing unit in bottleneck */
                war_sim_init(&csim, 1u);
                memset(&cterr, 0, sizeof(cterr));
                war_sim_bind_terrain(&csim, &cterr);
                cterr.flags[24 * WAR_MAP_SIZE + 12] |= 0x0080u;
                cterr.flags[24 * WAR_MAP_SIZE + 14] |= 0x0080u;
                cterr.flags[26 * WAR_MAP_SIZE + 12] |= 0x0080u;
                cterr.flags[26 * WAR_MAP_SIZE + 13] |= 0x0080u;
                cterr.flags[26 * WAR_MAP_SIZE + 14] |= 0x0080u;
                csim.count = 2;
                csim.units[0].active = 1;
                csim.units[0].owner = 0;
                csim.units[0].type = 0;
                csim.units[0].hp = 60;
                csim.units[0].tx = 12;
                csim.units[0].ty = 25;
                csim.units[0].px = 12 * 16;
                csim.units[0].py = 25 * 16;
                csim.units[1].active = 1;
                csim.units[1].owner = 0;
                csim.units[1].type = 0;
                csim.units[1].hp = 60;
                csim.units[1].tx = 13;
                csim.units[1].ty = 25;
                csim.units[1].px = 13 * 16;
                csim.units[1].py = 25 * 16;
                csim.units[1].order = WAR_ORDER_STOP;
                war_sim_select(&csim, s0, 1);
                war_sim_order(&csim, 16, 25, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 120; k++) {
                    war_sim_tick(&csim);
                    if (csim.units[1].yield_active != 0) {
                        saw_yield = 1;
                    }
                }
                if (!check(saw_yield && csim.units[0].tx == 16 &&
                               csim.units[0].ty == 25,
                           "stopped unit yields out of moving unit path")) {
                    free(war);
                    return 1;
                }
            }

            /* 9k. Easy AI mines gold with 1 worker even when >= 400 gold & lumber available */
            {
                static WarSim esim;
                WarTerrain eterr;
                int k;

                memset(&eterr, 0, sizeof(eterr));
                war_sim_init(&esim, 1u);
                war_sim_set_ai_enabled(&esim, 1);
                war_sim_set_difficulty(&esim, WAR_AI_EASY);
                war_sim_bind_terrain(&esim, &eterr);
                for (int tx = 4; tx <= 7; tx++) {
                    for (int ty = 8; ty <= 12; ty++) {
                        eterr.flags[ty * WAR_MAP_SIZE + tx] |= 0x0080u;
                    }
                }
                esim.count = 4;
                esim.units[0].active = 1;
                esim.units[0].owner = 0;
                esim.units[0].type = 0x28;
                esim.units[0].tx = 50;
                esim.units[0].ty = 50;
                esim.units[0].hp = 900;
                esim.units[1].active = 1;
                esim.units[1].owner = 1;
                esim.units[1].type = 0x28; /* AI Town Hall */
                esim.units[1].tx = 10;
                esim.units[1].ty = 10;
                esim.units[1].hp = 900;
                esim.units[1].gold = 600; /* >= 400 gold */
                esim.units[2].active = 1;
                esim.units[2].owner = 1;
                esim.units[2].type = 2; /* 1 Peasant */
                esim.units[2].tx = 10;
                esim.units[2].ty = 14;
                esim.units[2].px = 10 * 16;
                esim.units[2].py = 14 * 16;
                esim.units[2].hp = 40;
                esim.units[3].active = 1;
                esim.units[3].owner = 4;
                esim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                esim.units[3].tx = 16;
                esim.units[3].ty = 10;
                esim.units[3].gold = 10000;
                for (k = 0; k < 400; k++) {
                    war_sim_tick(&esim);
                }
                if (!check(esim.harvested_gold[1] > 0,
                           "easy AI mines gold first even with 1 worker and >= 400 gold")) {
                    free(war);
                    return 1;
                }
            }

            /* 9l. Workers switch to next explored mine when current empties, stop if none explored */
            {
                static WarSim msim;
                WarTerrain mterr;
                uint16_t msel[1] = {0};
                int k;

                memset(&mterr, 0, sizeof(mterr));
                war_sim_init(&msim, 1u);
                war_sim_bind_terrain(&msim, &mterr);
                msim.count = 4;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = 2;
                msim.units[0].tx = 11;
                msim.units[0].ty = 13;
                msim.units[0].px = 11 * 16;
                msim.units[0].py = 13 * 16;
                msim.units[0].hp = 40;
                msim.units[1].active = 1;
                msim.units[1].owner = 0;
                msim.units[1].type = WAR_SIM_TOWN_HALL_TYPE;
                msim.units[1].tx = 6;
                msim.units[1].ty = 10;
                msim.units[1].hp = 900;
                /* Mine A at (10, 10) with 100 gold left */
                msim.units[2].active = 1;
                msim.units[2].owner = 4;
                msim.units[2].type = WAR_SIM_GOLD_MINE_TYPE;
                msim.units[2].tx = 10;
                msim.units[2].ty = 10;
                msim.units[2].gold = 100;
                /* Mine B at (30, 30) - initially unexplored */
                msim.units[3].active = 1;
                msim.units[3].owner = 4;
                msim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                msim.units[3].tx = 30;
                msim.units[3].ty = 30;
                msim.units[3].gold = 5000;
                war_sim_select(&msim, msel, 1);
                war_sim_order(&msim, 10, 10, 3, WAR_ORDER_HARVEST);
                for (k = 0; k < 200; k++) {
                    war_sim_tick(&msim);
                }
                if (!check(msim.units[0].order == WAR_ORDER_IDLE &&
                               msim.units[2].gold == 0,
                           "worker stops when mine empties and no other mine is explored")) {
                    free(war);
                    return 1;
                }
                /* Now reveal Mine B and reset Mine A -> worker switches to Mine B */
                msim.units[2].active = 1;
                msim.units[2].gold = 100;
                msim.units[0].tx = 11;
                msim.units[0].ty = 13;
                msim.units[0].px = 11 * 16;
                msim.units[0].py = 13 * 16;
                msim.explored[30 * WAR_MAP_SIZE + 30] |= 1u;
                war_sim_select(&msim, msel, 1);
                war_sim_order(&msim, 10, 10, 3, WAR_ORDER_HARVEST);
                for (k = 0; k < 200; k++) {
                    war_sim_tick(&msim);
                }
                if (!check(msim.units[0].target_ref == 4 &&
                               (msim.units[0].order == WAR_ORDER_HARVEST ||
                                msim.units[0].order == WAR_ORDER_RETURN),
                           "worker automatically moves to next explored mine when current empties")) {
                    free(war);
                    return 1;
                }
            }

            /* 9m. Wall Town Hall radius + Lumber Mill auto-chop + Road binding */
            {
                static WarSim lsim;
                WarTerrain lterr;
                uint16_t lsel[1] = {0};
                int k;

                memset(&lterr, 0, sizeof(lterr));
                war_sim_init(&lsim, 1u);
                war_sim_bind_terrain(&lsim, &lterr);
                lsim.gold[0] = 2000;
                lsim.lumber[0] = 2000;
                lterr.flags[10 * WAR_MAP_SIZE + 20] |= 0x0080u; /* tree near mill */
                lsim.count = 3;
                lsim.units[0].active = 1;
                lsim.units[0].owner = 0;
                lsim.units[0].type = 2;
                lsim.units[0].tx = 16;
                lsim.units[0].ty = 10;
                lsim.units[0].px = 16 * 16;
                lsim.units[0].py = 10 * 16;
                lsim.units[0].hp = 40;
                lsim.units[1].active = 1;
                lsim.units[1].owner = 0;
                lsim.units[1].type = WAR_SIM_TOWN_HALL_TYPE;
                lsim.units[1].tx = 8;
                lsim.units[1].ty = 8;
                lsim.units[1].hp = 900;
                /* Lumber Mill under construction 1 step away from completion */
                lsim.units[2].active = 1;
                lsim.units[2].owner = 0;
                lsim.units[2].type = 0x2a;
                lsim.units[2].tx = 17;
                lsim.units[2].ty = 10;
                lsim.units[2].hp = war_sim_unit_max_hp(0x2a) - 1;
                lsim.units[2].under_construction = 1;
                if (!check(war_sim_can_place_wall(&lsim, 0, 14, 14) == 1 &&
                               war_sim_can_place_wall(&lsim, 0, 40, 40) == 0,
                           "walls allowed near Town Hall and blocked far across the map")) {
                    free(war);
                    return 1;
                }
                war_sim_select(&lsim, lsel, 1);
                war_sim_order(&lsim, 17, 10, 3, WAR_ORDER_REPAIR);
                for (k = 0; k < 40; k++) {
                    war_sim_tick(&lsim);
                }
                if (!check(!lsim.units[2].under_construction &&
                               lsim.units[0].order == WAR_ORDER_HARVEST &&
                               (lsim.units[0].harvest_flags &
                                WAR_HARVEST_LUMBER) != 0,
                           "worker automatically harvests lumber after completing Lumber Mill")) {
                    free(war);
                    return 1;
                }

                /* Road binding: worker follows L-shaped road instead of cutting grass diagonal */
                memset(&lterr, 0, sizeof(lterr));
                war_sim_init(&lsim, 1u);
                war_sim_bind_terrain(&lsim, &lterr);
                /* L-road from (10,10) -> (18,10) -> (18,18) */
                for (int x = 10; x <= 18; x++) {
                    lterr.flags[10 * WAR_MAP_SIZE + x] |= 0x0001u;
                }
                for (int y = 10; y <= 18; y++) {
                    lterr.flags[y * WAR_MAP_SIZE + 18] |= 0x0001u;
                }
                lsim.count = 1;
                lsim.units[0].active = 1;
                lsim.units[0].owner = 0;
                lsim.units[0].type = 2; /* Peasant */
                lsim.units[0].tx = 10;
                lsim.units[0].ty = 10;
                lsim.units[0].px = 10 * 16;
                lsim.units[0].py = 10 * 16;
                lsim.units[0].hp = 40;
                war_sim_select(&lsim, lsel, 1);
                war_sim_order(&lsim, 18, 18, 0, WAR_ORDER_MOVE);
                {
                    int cut_center = 0;
                    int passed_corner = 0;

                    for (k = 0; k < 280; k++) {
                        war_sim_tick(&lsim);
                        if (lsim.units[0].tx >= 17 && lsim.units[0].ty <= 11) {
                            passed_corner = 1;
                        }
                        if (lsim.units[0].tx >= 12 && lsim.units[0].tx <= 16 &&
                            lsim.units[0].ty >= 12 && lsim.units[0].ty <= 16) {
                            cut_center = 1;
                        }
                    }
                    if (!check(passed_corner && !cut_center &&
                                   lsim.units[0].tx == 18 &&
                                   lsim.units[0].ty == 18,
                               "worker stays bound to L-shaped road instead of cutting grass")) {
                        free(war);
                        return 1;
                    }
                }
            }

            /* 9n. Formations place ranged units in 2nd row behind melee (5+1, 3+5, small BOX) */
            {
                static WarSim fsim;
                WarTerrain fterr;
                uint16_t fsel[8] = {0, 1, 2, 3, 4, 5, 6, 7};

                memset(&fterr, 0, sizeof(fterr));
                war_sim_init(&fsim, 1u);
                war_sim_bind_terrain(&fsim, &fterr);
                fsim.count = 6;
                for (int u = 0; u < 6; u++) {
                    fsim.units[u].active = 1;
                    fsim.units[u].owner = 0;
                    fsim.units[u].type = (u == 5) ? 8 : 0; /* 5 Footmen + 1 Archer */
                    fsim.units[u].hp = 60;
                    fsim.units[u].tx = (int16_t)(10 + u);
                    fsim.units[u].ty = 10;
                }
                war_sim_select(&fsim, fsel, 6);
                war_sim_order(&fsim, WAR_FORMATION_LINE, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&fsim, 12, 24, 0, WAR_ORDER_MOVE);
                if (!check(fsim.units[5].dest_y < fsim.units[0].dest_y &&
                               fsim.units[5].dest_y < fsim.units[4].dest_y,
                           "5 Footmen + 1 Archer LINE places Archer cleanly in 2nd row")) {
                    free(war);
                    return 1;
                }
                /* Small BOX (4 Footmen + 2 Archers) keeps Archers behind Footmen */
                fsim.units[4].type = 8;
                war_sim_order(&fsim, WAR_FORMATION_BOX, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&fsim, 12, 30, 0, WAR_ORDER_MOVE);
                if (!check(fsim.units[4].dest_y < fsim.units[0].dest_y &&
                               fsim.units[5].dest_y < fsim.units[3].dest_y,
                           "small BOX never places Archers in front of Footmen")) {
                    free(war);
                    return 1;
                }
            }

            /* 9o. Pulling 1 unit out of center of 5x5 formation + worker through blocking formation */
            {
                static WarSim psim;
                WarTerrain pterr;
                uint16_t psel[1];
                int k;

                memset(&pterr, 0, sizeof(pterr));
                war_sim_init(&psim, 1u);
                war_sim_bind_terrain(&psim, &pterr);
                psim.count = 25;
                for (int r = 0; r < 5; r++) {
                    for (int c = 0; c < 5; c++) {
                        int idx = r * 5 + c;

                        psim.units[idx].active = 1;
                        psim.units[idx].owner = 0;
                        psim.units[idx].type = 0; /* Footman */
                        psim.units[idx].hp = 60;
                        psim.units[idx].tx = (int16_t)(20 + c);
                        psim.units[idx].ty = (int16_t)(20 + r);
                        psim.units[idx].px = psim.units[idx].tx * 16;
                        psim.units[idx].py = psim.units[idx].ty * 16;
                    }
                }
                psel[0] = 12; /* exact center (22, 22) */
                war_sim_select(&psim, psel, 1);
                war_sim_order(&psim, 34, 22, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 300; k++) {
                    war_sim_tick(&psim);
                }
                if (!check(psim.units[12].tx == 34 && psim.units[12].ty == 22,
                           "unit pulled from middle of packed 5x5 formation reaches target")) {
                    free(war);
                    return 1;
                }

                /* Worker walks through a 3x5 formation blocking a 3-tile corridor */
                memset(&pterr, 0, sizeof(pterr));
                war_sim_init(&psim, 1u);
                war_sim_bind_terrain(&psim, &pterr);
                for (int x = 10; x <= 20; x++) {
                    pterr.flags[33 * WAR_MAP_SIZE + x] |= 0x0080u;
                    pterr.flags[37 * WAR_MAP_SIZE + x] |= 0x0080u;
                }
                psim.count = 16;
                for (int r = 0; r < 3; r++) {
                    for (int c = 0; c < 5; c++) {
                        int idx = r * 5 + c;

                        psim.units[idx].active = 1;
                        psim.units[idx].owner = 0;
                        psim.units[idx].type = 0;
                        psim.units[idx].hp = 60;
                        psim.units[idx].tx = (int16_t)(12 + c);
                        psim.units[idx].ty = (int16_t)(34 + r);
                        psim.units[idx].px = psim.units[idx].tx * 16;
                        psim.units[idx].py = psim.units[idx].ty * 16;
                    }
                }
                psim.units[15].active = 1;
                psim.units[15].owner = 0;
                psim.units[15].type = 2; /* Peasant */
                psim.units[15].hp = 40;
                psim.units[15].tx = 9;
                psim.units[15].ty = 35;
                psim.units[15].px = 9 * 16;
                psim.units[15].py = 35 * 16;
                psel[0] = 15;
                war_sim_select(&psim, psel, 1);
                war_sim_order(&psim, 21, 35, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 280; k++) {
                    war_sim_tick(&psim);
                }
                if (!check(psim.units[15].tx == 21 && psim.units[15].ty == 35,
                           "worker passes through large formation blocking corridor")) {
                    free(war);
                    return 1;
                }
            }

            /* 9p. Newly built closer/faster Town Hall becomes drop-off & updates mine optimal */
            {
                static WarSim dsim;
                WarTerrain dterr;
                uint16_t dsel[1];
                int ass = 0;
                int opt_old = 0;
                int opt_new = 0;
                int k;

                memset(&dterr, 0, sizeof(dterr));
                war_sim_init(&dsim, 1u);
                war_sim_bind_terrain(&dsim, &dterr);
                dsim.count = 5;
                /* Old Town Hall far at (8, 10) */
                dsim.units[0].active = 1;
                dsim.units[0].owner = 0;
                dsim.units[0].type = WAR_SIM_TOWN_HALL_TYPE;
                dsim.units[0].tx = 8;
                dsim.units[0].ty = 10;
                dsim.units[0].hp = 900;
                /* Mine at (30, 10) */
                dsim.units[1].active = 1;
                dsim.units[1].owner = 4;
                dsim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
                dsim.units[1].tx = 30;
                dsim.units[1].ty = 10;
                dsim.units[1].gold = 5000;
                /* Returning worker carrying gold at (28, 12) */
                dsim.units[2].active = 1;
                dsim.units[2].owner = 0;
                dsim.units[2].type = 2;
                dsim.units[2].tx = 28;
                dsim.units[2].ty = 12;
                dsim.units[2].px = 28 * 16;
                dsim.units[2].py = 12 * 16;
                dsim.units[2].hp = 40;
                dsim.units[2].carry = 100;
                dsim.units[2].carry_kind = WAR_HARVEST_GOLD;
                dsim.units[2].harvest_flags = WAR_HARVEST_GOLD;
                dsim.units[2].target_ref = 2;
                dsim.units[2].order = WAR_ORDER_RETURN;
                dsim.units[2].dest_x = 10;
                dsim.units[2].dest_y = 12;
                /* Builder completing new Town Hall at (23, 10) */
                dsim.units[3].active = 1;
                dsim.units[3].owner = 0;
                dsim.units[3].type = 2;
                dsim.units[3].tx = 22;
                dsim.units[3].ty = 10;
                dsim.units[3].px = 22 * 16;
                dsim.units[3].py = 10 * 16;
                dsim.units[3].hp = 40;
                dsim.units[4].active = 1;
                dsim.units[4].owner = 0;
                dsim.units[4].type = WAR_SIM_TOWN_HALL_TYPE;
                dsim.units[4].tx = 23;
                dsim.units[4].ty = 10;
                dsim.units[4].hp = war_sim_unit_max_hp(WAR_SIM_TOWN_HALL_TYPE) - 1;
                dsim.units[4].under_construction = 1;

                war_sim_mine_worker_stats(&dsim, 1, 0, &ass, &opt_old);
                dsel[0] = 3;
                war_sim_select(&dsim, dsel, 1);
                war_sim_order(&dsim, 23, 10, 5, WAR_ORDER_REPAIR);
                for (k = 0; k < 120; k++) {
                    war_sim_tick(&dsim);
                }
                war_sim_mine_worker_stats(&dsim, 1, 0, &ass, &opt_new);
                if (!check(!dsim.units[4].under_construction &&
                               dsim.units[4].gold >= 100u &&
                               dsim.units[0].gold == 0u &&
                               opt_new > 0 && opt_new < opt_old,
                           "newly built faster Town Hall receives gold and updates mine optimal")) {
                    free(war);
                    return 1;
                }
            }

            /* 9q. 3 workers on 3-optimal mine clear queue & optimal stays stable; no zero-wait gold or queue cutting */
            {
                static WarSim qmsim;
                WarTerrain qmterr;
                uint16_t qsel[4] = {0, 1, 2, 3};
                int ass_m = 0;
                int opt_m = 0;
                int opt_min = 99;
                int opt_max = 0;
                int overlap_or_fast_gold = 0;
                uint32_t prev_carry[4] = {0, 0, 0, 0};
                int entered_tick[4] = {-1, -1, -1, -1};
                int k;

                memset(&qmterr, 0, sizeof(qmterr));
                war_sim_init(&qmsim, 1u);
                war_sim_bind_terrain(&qmsim, &qmterr);
                qmsim.count = 6;
                for (int w = 0; w < 3; w++) {
                    qmsim.units[w].active = 1;
                    qmsim.units[w].owner = 0;
                    qmsim.units[w].type = 2;
                    qmsim.units[w].hp = 40;
                    qmsim.units[w].tx = (int16_t)(11 - w);
                    qmsim.units[w].ty = 13;
                    qmsim.units[w].px = qmsim.units[w].tx * 16;
                    qmsim.units[w].py = qmsim.units[w].ty * 16;
                }
                qmsim.units[4].active = 1;
                qmsim.units[4].owner = 0;
                qmsim.units[4].type = WAR_SIM_TOWN_HALL_TYPE;
                qmsim.units[4].tx = 4;
                qmsim.units[4].ty = 10;
                qmsim.units[4].hp = 1200;
                qmsim.units[5].active = 1;
                qmsim.units[5].owner = 4;
                qmsim.units[5].type = WAR_SIM_GOLD_MINE_TYPE;
                qmsim.units[5].tx = 10;
                qmsim.units[5].ty = 10;
                qmsim.units[5].gold = 5000;

                war_sim_select(&qmsim, qsel, 3);
                war_sim_order(&qmsim, 10, 10, 6, WAR_ORDER_HARVEST);
                for (k = 0; k < 420; k++) {
                    war_sim_tick(&qmsim);
                    war_sim_mine_worker_stats(&qmsim, 5, 0, &ass_m, &opt_m);
                    if (opt_m < opt_min) {
                        opt_min = opt_m;
                    }
                    if (opt_m > opt_max) {
                        opt_max = opt_m;
                    }
                    for (int w = 0; w < 3; w++) {
                        if (qmsim.units[5].active_miner_ref == (uint16_t)(w + 1) &&
                            entered_tick[w] < 0) {
                            entered_tick[w] = k;
                        }
                        if (prev_carry[w] == 0 && qmsim.units[w].carry > 0) {
                            if (entered_tick[w] < 0 ||
                                (k - entered_tick[w]) < WAR_SIM_HARVEST_TICKS) {
                                overlap_or_fast_gold = 1;
                            }
                            entered_tick[w] = -1;
                        }
                        if (qmsim.units[5].active_miner_ref != 0 &&
                            qmsim.units[5].active_miner_ref != (uint16_t)(w + 1) &&
                            qmsim.units[w].px == 11 * 16 &&
                            qmsim.units[w].py == 13 * 16) {
                            overlap_or_fast_gold = 1;
                        }
                        prev_carry[w] = qmsim.units[w].carry;
                    }
                }
                if (!check(ass_m == 3 && opt_min == 3 && opt_max == 3 &&
                               !overlap_or_fast_gold &&
                               qmsim.harvested_gold[0] >= 500u,
                           "3 workers on 3-optimal mine stay rock-steady without queue cutting or zero-wait gold")) {
                    free(war);
                    return 1;
                }
            }

            /* 9r. Sending unit through 0.5-tile-packed 36-unit army + pulling center unit */
            {
                static WarSim bsim;
                WarTerrain bterr;
                uint16_t bsel[1];
                int saw_army_yield = 0;
                int k;

                memset(&bterr, 0, sizeof(bterr));
                war_sim_init(&bsim, 1u);
                war_sim_bind_terrain(&bsim, &bterr);
                /* Wall corridor forcing unit straight through the 36-unit army */
                for (int x = 10; x <= 28; x++) {
                    bterr.flags[20 * WAR_MAP_SIZE + x] |= 0x0080u;
                    bterr.flags[24 * WAR_MAP_SIZE + x] |= 0x0080u;
                }
                for (int y = 20; y <= 24; y++) {
                    bterr.flags[y * WAR_MAP_SIZE + 10] |= 0x0080u;
                    bterr.flags[y * WAR_MAP_SIZE + 28] |= 0x0080u;
                }
                bsim.count = 37;
                for (int r = 0; r < 6; r++) {
                    for (int c = 0; c < 6; c++) {
                        int idx = r * 6 + c;

                        bsim.units[idx].active = 1;
                        bsim.units[idx].owner = 0;
                        bsim.units[idx].type = 0;
                        bsim.units[idx].hp = 60;
                        bsim.units[idx].px = 18 * 16 + c * 8;
                        bsim.units[idx].py = 21 * 16 + r * 8;
                        bsim.units[idx].tx = (int16_t)((bsim.units[idx].px + 8) / 16);
                        bsim.units[idx].ty = (int16_t)((bsim.units[idx].py + 8) / 16);
                        bsim.units[idx].order = (r == 0) ? WAR_ORDER_STOP : WAR_ORDER_IDLE;
                    }
                }
                bsim.units[36].active = 1;
                bsim.units[36].owner = 0;
                bsim.units[36].type = 0;
                bsim.units[36].hp = 60;
                bsim.units[36].tx = 14;
                bsim.units[36].ty = 22;
                bsim.units[36].px = 14 * 16;
                bsim.units[36].py = 22 * 16;
                bsel[0] = 36;
                war_sim_select(&bsim, bsel, 1);
                war_sim_order(&bsim, 26, 22, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 260; k++) {
                    war_sim_tick(&bsim);
                    for (int u = 0; u < 36; u++) {
                        if (bsim.units[u].yield_active != 0) {
                            saw_army_yield = 1;
                        }
                    }
                }
                if (!check(saw_army_yield && bsim.units[36].tx == 26 &&
                               bsim.units[36].ty == 22,
                           "unit sent through 0.5-tile-packed 36-unit army passes cleanly as army yields")) {
                    free(war);
                    return 1;
                }

                /* Pull center unit out of 0.5-tile-packed 36-unit army */
                memset(&bterr, 0, sizeof(bterr));
                war_sim_init(&bsim, 1u);
                war_sim_bind_terrain(&bsim, &bterr);
                bsim.count = 36;
                for (int r = 0; r < 6; r++) {
                    for (int c = 0; c < 6; c++) {
                        int idx = r * 6 + c;

                        bsim.units[idx].active = 1;
                        bsim.units[idx].owner = 0;
                        bsim.units[idx].type = 0;
                        bsim.units[idx].hp = 60;
                        bsim.units[idx].px = 20 * 16 + c * 8;
                        bsim.units[idx].py = 20 * 16 + r * 8;
                        bsim.units[idx].tx = (int16_t)((bsim.units[idx].px + 8) / 16);
                        bsim.units[idx].ty = (int16_t)((bsim.units[idx].py + 8) / 16);
                    }
                }
                bsel[0] = 2 * 6 + 2; /* middle of 6x6 packed army */
                war_sim_select(&bsim, bsel, 1);
                war_sim_order(&bsim, 32, 22, 0, WAR_ORDER_MOVE);
                for (k = 0; k < 260; k++) {
                    war_sim_tick(&bsim);
                }
                if (!check(bsim.units[14].tx == 32 && bsim.units[14].ty == 22,
                           "center unit pulled from 0.5-tile-packed 36-unit army exits cleanly")) {
                    free(war);
                    return 1;
                }
            }

            /* 9s. Roads cannot be placed on bridges (0x0010 terrain flag) */
            {
                static WarSim rsim;
                WarTerrain rterr;
                uint16_t rsel[1] = {0};

                memset(&rterr, 0, sizeof(rterr));
                war_sim_init(&rsim, 1u);
                war_sim_bind_terrain(&rsim, &rterr);
                rsim.gold[0] = 500;
                rsim.count = 1;
                rsim.units[0].active = 1;
                rsim.units[0].owner = 0;
                rsim.units[0].type = 2;
                rsim.units[0].hp = 40;
                rsim.units[0].tx = 10;
                rsim.units[0].ty = 10;
                rsim.units[0].px = 10 * 16;
                rsim.units[0].py = 10 * 16;
                /* Bridge spanning x=14..16, y=10 */
                rterr.flags[10 * WAR_MAP_SIZE + 14] = 0x0010u;
                rterr.flags[10 * WAR_MAP_SIZE + 15] = 0x0010u;
                rterr.flags[10 * WAR_MAP_SIZE + 16] = 0x0010u;
                if (!check(war_sim_can_place_road(&rsim, 13, 10) &&
                               !war_sim_can_place_road(&rsim, 14, 10) &&
                               !war_sim_can_place_road(&rsim, 15, 10) &&
                               !war_sim_can_place_road(&rsim, 16, 10) &&
                               war_sim_can_place_road(&rsim, 17, 10),
                           "war_sim_can_place_road rejects bridge tiles")) {
                    free(war);
                    return 1;
                }
                war_sim_select(&rsim, rsel, 1);
                war_sim_order(&rsim, (int16_t)(13 | (17 << 8)),
                              (int16_t)(10 | (10 << 8)),
                              (uint16_t)(WAR_SIM_BUILD_TARGET_FLAG |
                                         WAR_SIM_ROAD_TYPE),
                              WAR_ORDER_BUILD_LINE);
                if (!check((rterr.flags[10 * WAR_MAP_SIZE + 13] & 0x0003u) != 0 &&
                               (rterr.flags[10 * WAR_MAP_SIZE + 14] & 0x0003u) == 0 &&
                               (rterr.flags[10 * WAR_MAP_SIZE + 15] & 0x0003u) == 0 &&
                               (rterr.flags[10 * WAR_MAP_SIZE + 16] & 0x0003u) == 0 &&
                               (rterr.flags[10 * WAR_MAP_SIZE + 17] & 0x0003u) != 0 &&
                               rsim.gold[0] == 400u,
                           "road-line drag skips bridge tiles without charging gold")) {
                    free(war);
                    return 1;
                }
            }

            /* 9t. Casters (0x0a..0x0d) have sight radius >= attack range (including diagonals) */
            {
                static WarSim msim;
                WarFog mfog;
                static const uint8_t ctypes[4] = {0x0au, 0x0bu, 0x0cu, 0x0du};

                for (int ci = 0; ci < 4; ci++) {
                    uint8_t ct = ctypes[ci];
                    int r = (int)war_sim_unit_range(ct);

                    memset(&mfog, 0, sizeof(mfog));
                    for (int k = 0; k < WAR_FOG_MAP_SIZE; k++) {
                        mfog.map[k] = 0x0a0au;
                    }
                    war_sim_init(&msim, 1u);
                    msim.count = 1;
                    msim.units[0].active = 1;
                    msim.units[0].owner = 0;
                    msim.units[0].type = ct;
                    msim.units[0].hp = 50;
                    msim.units[0].tx = 20;
                    msim.units[0].ty = 20;
                    war_fog_rebuild(&mfog, &msim, 0, 0);
                    if (!check(war_fog_visible(&mfog, 20 + r, 20, 0) &&
                                   war_fog_visible(&mfog, 20, 20 + r, 0) &&
                                   war_fog_visible(&mfog, 20 + r, 20 + r, 0) &&
                                   war_fog_visible(&mfog, 20 - r, 20 - r, 0),
                               "caster sight covers full attack range including diagonals")) {
                        free(war);
                        return 1;
                    }
                }
            }

            /* 9u. BOX formation places all mages & ranged units strictly inside melee perimeter */
            {
                static WarSim boxsim;
                WarTerrain boxterr;
                uint16_t bsel[16];
                int min_mx = 999, max_mx = -1, min_my = 999, max_my = -1;
                int all_inside = 1;

                memset(&boxterr, 0, sizeof(boxterr));
                war_sim_init(&boxsim, 1u);
                war_sim_bind_terrain(&boxsim, &boxterr);
                boxsim.count = 16;
                for (int u = 0; u < 16; u++) {
                    boxsim.units[u].active = 1;
                    boxsim.units[u].owner = 0;
                    if (u < 10) {
                        boxsim.units[u].type = 0; /* 10 Footmen */
                    } else if (u < 13) {
                        boxsim.units[u].type = 8; /* 3 Archers */
                    } else {
                        boxsim.units[u].type = 0x0au; /* 3 Conjurers */
                    }
                    boxsim.units[u].hp = 60;
                    boxsim.units[u].tx = (int16_t)(10 + (u % 4));
                    boxsim.units[u].ty = (int16_t)(10 + (u / 4));
                    boxsim.units[u].px = boxsim.units[u].tx * 16;
                    boxsim.units[u].py = boxsim.units[u].ty * 16;
                    bsel[u] = (uint16_t)u;
                }
                war_sim_select(&boxsim, bsel, 16);
                war_sim_order(&boxsim, WAR_FORMATION_BOX, 0, 0,
                              WAR_ORDER_FORMATION);
                war_sim_order(&boxsim, 30, 30, 0, WAR_ORDER_MOVE);
                for (int u = 0; u < 10; u++) {
                    if (boxsim.units[u].dest_x < min_mx) {
                        min_mx = boxsim.units[u].dest_x;
                    }
                    if (boxsim.units[u].dest_x > max_mx) {
                        max_mx = boxsim.units[u].dest_x;
                    }
                    if (boxsim.units[u].dest_y < min_my) {
                        min_my = boxsim.units[u].dest_y;
                    }
                    if (boxsim.units[u].dest_y > max_my) {
                        max_my = boxsim.units[u].dest_y;
                    }
                }
                for (int u = 10; u < 16; u++) {
                    if (boxsim.units[u].dest_x <= min_mx ||
                        boxsim.units[u].dest_x >= max_mx ||
                        boxsim.units[u].dest_y <= min_my ||
                        boxsim.units[u].dest_y >= max_my) {
                        all_inside = 0;
                    }
                }
                if (!check(all_inside,
                           "BOX formation places all 6 mages and archers strictly inside melee ring")) {
                    free(war);
                    return 1;
                }
            }

            /* 9v. Optimal workers on 6-tile & 8-tile mines run steady-state without standing queue, and harvesting worker passes 36-unit army */
            {
                static WarSim msim;
                WarTerrain mterr;
                uint16_t wsel[10];
                int ass_v = 0;
                int opt_v = 0;
                int max_waiters = 0;
                int k;

                /* 6-tile mine: optimal=5, steady-state queue after initial stagger should be 0 */
                memset(&mterr, 0, sizeof(mterr));
                war_sim_init(&msim, 1u);
                war_sim_bind_terrain(&msim, &mterr);
                msim.count = 7;
                msim.units[0].active = 1;
                msim.units[0].owner = 0;
                msim.units[0].type = WAR_SIM_TOWN_HALL_TYPE;
                msim.units[0].tx = 8;
                msim.units[0].ty = 8;
                msim.units[0].hp = 1200;
                msim.units[1].active = 1;
                msim.units[1].owner = 4;
                msim.units[1].type = WAR_SIM_GOLD_MINE_TYPE;
                msim.units[1].tx = 16;
                msim.units[1].ty = 8;
                msim.units[1].gold = 20000;
                for (int w = 0; w < 5; w++) {
                    int idx = 2 + w;

                    msim.units[idx].active = 1;
                    msim.units[idx].owner = 0;
                    msim.units[idx].type = 2;
                    msim.units[idx].hp = 40;
                    msim.units[idx].tx = (int16_t)(12 + w);
                    msim.units[idx].ty = 11;
                    msim.units[idx].px = msim.units[idx].tx * 16;
                    msim.units[idx].py = msim.units[idx].ty * 16;
                    wsel[w] = (uint16_t)idx;
                }
                war_sim_mine_worker_stats(&msim, 1, 0, &ass_v, &opt_v);
                war_sim_select(&msim, wsel, opt_v);
                war_sim_order(&msim, 16, 8, 2, WAR_ORDER_HARVEST);
                for (k = 0; k < 700; k++) {
                    war_sim_tick(&msim);
                    if (k >= 350) {
                        int waiters = 0;

                        for (int w = 0; w < opt_v; w++) {
                            const WarSimUnit *wu = &msim.units[2 + w];

                            if (wu->order == WAR_ORDER_HARVEST && wu->carry == 0 &&
                                msim.units[1].active_miner_ref != (uint16_t)(2 + w + 1) &&
                                wu->frame == 0 && wu->stuck_ticks >= 4u) {
                                waiters++;
                            }
                        }
                        if (waiters > max_waiters) {
                            max_waiters = waiters;
                        }
                    }
                }
                if (!check(opt_v == 5 && max_waiters == 0 &&
                               msim.harvested_gold[0] >= 1000u,
                           "5 workers on 6-tile optimal mine run with zero steady-state queue")) {
                    fprintf(stderr, "9v debug: opt=%d max_waiters=%d gold=%u\n",
                            opt_v, max_waiters, (unsigned)msim.harvested_gold[0]);
                    free(war);
                    return 1;
                }

                /* Harvesting worker with active miner at mine passes through 0.5-tile-packed 36-unit army */
                memset(&mterr, 0, sizeof(mterr));
                war_sim_init(&msim, 1u);
                war_sim_bind_terrain(&msim, &mterr);
                for (int x = 10; x <= 30; x++) {
                    mterr.flags[18 * WAR_MAP_SIZE + x] |= 0x0080u;
                    mterr.flags[22 * WAR_MAP_SIZE + x] |= 0x0080u;
                }
                for (int y = 18; y <= 22; y++) {
                    mterr.flags[y * WAR_MAP_SIZE + 10] |= 0x0080u;
                }
                msim.count = 39;
                for (int r = 0; r < 6; r++) {
                    for (int c = 0; c < 6; c++) {
                        int idx = r * 6 + c;

                        msim.units[idx].active = 1;
                        msim.units[idx].owner = 0;
                        msim.units[idx].type = 0;
                        msim.units[idx].hp = 60;
                        msim.units[idx].px = 16 * 16 + c * 8;
                        msim.units[idx].py = 19 * 16 + r * 8;
                        msim.units[idx].tx = (int16_t)((msim.units[idx].px + 8) / 16);
                        msim.units[idx].ty = (int16_t)((msim.units[idx].py + 8) / 16);
                    }
                }
                msim.units[36].active = 1;
                msim.units[36].owner = 4;
                msim.units[36].type = WAR_SIM_GOLD_MINE_TYPE;
                msim.units[36].tx = 28;
                msim.units[36].ty = 18;
                msim.units[36].gold = 5000;
                /* Already mining worker -> forces worker 38 to have mine_rank > 0 */
                msim.units[37].active = 1;
                msim.units[37].owner = 0;
                msim.units[37].type = 2;
                msim.units[37].hp = 40;
                msim.units[37].tx = 29;
                msim.units[37].ty = 21;
                msim.units[37].px = 29 * 16;
                msim.units[37].py = 21 * 16;
                msim.units[37].order = WAR_ORDER_HARVEST;
                msim.units[37].harvest_flags = WAR_HARVEST_GOLD;
                msim.units[37].target_ref = 37;
                msim.units[37].work_ticks = 32;
                msim.units[36].active_miner_ref = 38;
                /* Worker 38 behind the 36-unit army ordered to harvest */
                msim.units[38].active = 1;
                msim.units[38].owner = 0;
                msim.units[38].type = 2;
                msim.units[38].hp = 40;
                msim.units[38].tx = 12;
                msim.units[38].ty = 20;
                msim.units[38].px = 12 * 16;
                msim.units[38].py = 20 * 16;
                wsel[0] = 38;
                war_sim_select(&msim, wsel, 1);
                war_sim_order(&msim, 28, 18, 37, WAR_ORDER_HARVEST);
                for (k = 0; k < 320; k++) {
                    war_sim_tick(&msim);
                }
                if (!check(msim.units[38].tx >= 26,
                           "harvesting worker with mine_rank > 0 passes 36-unit army cleanly")) {
                    free(war);
                    return 1;
                }
            }

            /* 10. New Experience mode core suite */
            {
                /* 10a. WarSettings default stays NEW (1) and roundtrips 0/1/2 */
                WarSettings ws;
                const char *cfg_p = "build/test_nexp_settings.cfg";

                war_settings_defaults(&ws);
                if (!check(ws.gameplay_new == WAR_GAMEPLAY_NEW,
                           "new experience: default gameplay mode stays NEW (1)")) {
                    free(war);
                    return 1;
                }
                ws.gameplay_new = WAR_GAMEPLAY_NEW_EXPERIENCE;
                if (!check(war_settings_save(&ws, cfg_p) &&
                               war_settings_load(&ws, cfg_p) &&
                               ws.gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE,
                           "new experience: settings save/load preserves mode 2")) {
                    remove(cfg_p);
                    free(war);
                    return 1;
                }
                remove(cfg_p);

                /* 10b. Eligibility, exclusions (Peasant/Peon/Catapult), and Kill-XP 3 tiers */
                if (!check(war_exp_is_eligible_type(0x00) &&
                               war_exp_is_eligible_type(0x01) &&
                               war_exp_is_eligible_type(0x06) &&
                               war_exp_is_eligible_type(0x07) &&
                               war_exp_is_eligible_type(0x08) &&
                               war_exp_is_eligible_type(0x09) &&
                               war_exp_is_eligible_type(0x0a) &&
                               war_exp_is_eligible_type(0x0b) &&
                               war_exp_is_eligible_type(0x0c) &&
                               war_exp_is_eligible_type(0x0d) &&
                               war_exp_is_eligible_type(0x1a) &&
                               !war_exp_is_eligible_type(0x02) &&
                               !war_exp_is_eligible_type(0x03) &&
                               !war_exp_is_eligible_type(0x04) &&
                               !war_exp_is_eligible_type(0x05) &&
                               WAR_EXP_XP_RANK2 == 50 &&
                               WAR_EXP_XP_RANK3 == 500 &&
                               WAR_EXP_KILL_LOW == 10 &&
                               WAR_EXP_KILL_MEDIUM == 25 &&
                               WAR_EXP_KILL_HIGH == 50 &&
                               war_exp_kill_xp_for_type(0x02) == WAR_EXP_KILL_LOW &&
                               war_exp_kill_xp_for_type(0x1a) == WAR_EXP_KILL_LOW &&
                               war_exp_kill_xp_for_type(0x00) == WAR_EXP_KILL_MEDIUM &&
                               war_exp_kill_xp_for_type(0x06) == WAR_EXP_KILL_MEDIUM &&
                               war_exp_kill_xp_for_type(0x22) == 0,
                           "new experience: unit eligibility, worker/catapult exclusions & 3 kill-XP tiers (10/25/50, halved ranks 50/500)")) {
                    free(war);
                    return 1;
                }

                /* 10c. Warrior Rage, kill-only XP (no passive XP), ranks 100/1000, Spec & 200g Reset */
                {
                    static WarSim es;
                    uint16_t sel[1] = {0};

                    war_sim_init(&es, 42u);
                    war_sim_set_gameplay_new(&es, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    es.gold[0] = 300;
                    es.count = 3;
                    /* Unit 0: Footman */
                    es.units[0].active = 1;
                    es.units[0].owner = 0;
                    es.units[0].type = 0x00;
                    es.units[0].hp = 60;
                    es.units[0].tx = 10;
                    es.units[0].ty = 10;
                    es.units[0].px = 10 * 16;
                    es.units[0].py = 10 * 16;
                    war_sim_init_exp_unit(&es, &es.units[0], 0);
                    /* Unit 1: Enemy Peon (Tier 1 = 10 XP) */
                    es.units[1].active = 1;
                    es.units[1].owner = 1;
                    es.units[1].type = 0x03;
                    es.units[1].hp = 5;
                    es.units[1].tx = 11;
                    es.units[1].ty = 10;
                    es.units[1].px = 11 * 16;
                    es.units[1].py = 10 * 16;
                    /* Unit 2: Enemy Knight (Tier 2 = 25 XP) */
                    es.units[2].active = 1;
                    es.units[2].owner = 1;
                    es.units[2].type = 0x06;
                    es.units[2].hp = 5;
                    es.units[2].tx = 10;
                    es.units[2].ty = 11;
                    es.units[2].px = 10 * 16;
                    es.units[2].py = 11 * 16;

                    /* No passive XP gain over time */
                    for (int t = 0; t < 250; t++) {
                        war_sim_tick(&es);
                    }
                    if (!check(es.units[0].exp_xp == 0 &&
                                   es.units[0].exp_rank == WAR_EXP_RANK_LOW,
                               "new experience: units gain no passive XP over time")) {
                        free(war);
                        return 1;
                    }
                    /* Warrior kills Peon -> gains Rage + Kill-XP (10) */
                    war_sim_select(&es, sel, 1);
                    war_sim_order(&es, 11, 10, 2, WAR_ORDER_ATTACK);
                    for (int t = 0; t < 5; t++) {
                        war_sim_tick(&es);
                    }
                    if (!check(!es.units[1].active && es.units[0].mana > 0 &&
                                   es.units[0].exp_xp == WAR_EXP_KILL_LOW,
                               "new experience: Warrior builds Rage on hit and gains Kill-XP")) {
                        free(war);
                        return 1;
                    }
                    /* Award more XP: 39+10=49 stays Rank 1, +1=50 reaches Rank 2 (50..499), 500 reaches Rank 3 */
                    war_sim_award_xp(&es, &es.units[0], 39);
                    int r1_under_50 = (es.units[0].exp_xp == 49 &&
                                       es.units[0].exp_rank == WAR_EXP_RANK_LOW);
                    war_sim_award_xp(&es, &es.units[0], 100);
                    if (!check(r1_under_50 &&
                                   es.units[0].exp_rank == WAR_EXP_RANK_NORMAL,
                               "new experience: 49 XP stays Rank 1, 50..499 XP is Rank 2 (Rank 3 requires 500 XP)")) {
                        free(war);
                        return 1;
                    }
                    war_sim_award_xp(&es, &es.units[0], WAR_EXP_XP_RANK3);
                    war_sim_order(&es, 2, 0, 0, WAR_ORDER_EXP_SPEC); /* Fury = 2 */
                    es.units[0].mana = 40;
                    war_sim_order(&es, (int16_t)((1 << 8) | 10), 10, 0,
                                  WAR_ORDER_EXP_CAST);
                    if (!check(es.units[0].exp_rank == WAR_EXP_RANK_EXPERT &&
                                   es.units[0].exp_spec == 2 &&
                                   es.units[0].exp_eff_ticks[WAR_EXP_EFF_ENRAGE] > 0 &&
                                   es.units[0].mana == 20,
                               "new experience: Rank 3 + Fury Spec + Enrage Rage consumption")) {
                        free(war);
                        return 1;
                    }
                    war_sim_order(&es, 0, 0, 0, WAR_ORDER_EXP_RESET);
                    if (!check(es.gold[0] == 100 && es.units[0].exp_spec == 0 &&
                                   es.units[0].exp_xp == 0 &&
                                   es.units[0].exp_rank == WAR_EXP_RANK_LOW &&
                                   es.units[0].exp_autocast == 0x7u,
                               "new experience: 200g reset clears spec and all XP while keeping autocast default ON")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10d. Mana regen (combat < OOC < near Temple) + Priest Spirit Tap 2x */
                {
                    static WarSim ms;

                    war_sim_init(&ms, 43u);
                    war_sim_set_gameplay_new(&ms, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    ms.count = 3;
                    /* Unit 0: Priest (Cleric) in combat */
                    ms.units[0].active = 1;
                    ms.units[0].owner = 0;
                    ms.units[0].type = 0x0c;
                    ms.units[0].hp = 40;
                    ms.units[0].tx = 10;
                    ms.units[0].ty = 10;
                    war_sim_init_exp_unit(&ms, &ms.units[0], 0);
                    ms.units[0].mana = 10;
                    ms.units[0].exp_combat_ticks = 200;
                    /* Unit 1: Cleric out of combat far from temple */
                    ms.units[1].active = 1;
                    ms.units[1].owner = 0;
                    ms.units[1].type = 0x0c;
                    ms.units[1].hp = 40;
                    ms.units[1].tx = 40;
                    ms.units[1].ty = 40;
                    war_sim_init_exp_unit(&ms, &ms.units[1], 0);
                    ms.units[1].mana = 10;
                    ms.units[1].exp_combat_ticks = 0;
                    /* Unit 2: Church at (41, 41) -> Unit 1 is near temple! Let's put Unit 2 at (40,40) for Unit 3 */
                    ms.units[2].active = 1;
                    ms.units[2].owner = 0;
                    ms.units[2].type = 0x24; /* Church */
                    ms.units[2].hp = 700;
                    ms.units[2].tx = 50;
                    ms.units[2].ty = 50;
                    ms.count = 4;
                    ms.units[3].active = 1;
                    ms.units[3].owner = 0;
                    ms.units[3].type = 0x0c;
                    ms.units[3].hp = 40;
                    ms.units[3].tx = 51;
                    ms.units[3].ty = 51;
                    war_sim_init_exp_unit(&ms, &ms.units[3], 0);
                    ms.units[3].mana = 10;

                    for (int t = 0; t < 60; t++) {
                        war_sim_tick(&ms);
                    }
                    if (!check(ms.units[0].mana < ms.units[1].mana &&
                                   ms.units[1].mana < ms.units[3].mana,
                               "new experience: Mana regen combat < OOC < near temple")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10e. Archer shared CD & Spearman melee-by-default + autocast step-back Spear Throw -> return to melee */
                {
                    static WarSim hs;
                    uint16_t sel[1];

                    war_sim_init(&hs, 44u);
                    war_sim_set_gameplay_new(&hs, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    hs.count = 4;
                    /* Archer */
                    hs.units[0].active = 1;
                    hs.units[0].owner = 0;
                    hs.units[0].type = 0x08;
                    hs.units[0].hp = 60;
                    hs.units[0].tx = 10;
                    hs.units[0].ty = 10;
                    hs.units[0].px = 10 * 16;
                    hs.units[0].py = 10 * 16;
                    war_sim_init_exp_unit(&hs, &hs.units[0], 0);
                    war_sim_award_xp(&hs, &hs.units[0], WAR_EXP_XP_RANK3);
                    hs.units[0].mana = 100;
                    /* Spearman starting adjacent in melee to Enemy 3 */
                    hs.units[1].active = 1;
                    hs.units[1].owner = 0;
                    hs.units[1].type = 0x09;
                    hs.units[1].hp = 60;
                    hs.units[1].tx = 20;
                    hs.units[1].ty = 20;
                    hs.units[1].px = 20 * 16;
                    hs.units[1].py = 20 * 16;
                    war_sim_init_exp_unit(&hs, &hs.units[1], 0);
                    hs.units[1].mana = 100;
                    hs.units[1].exp_autocast = 1u; /* Auto-cast Spear Throw */
                    /* Target enemy 2 for Archer */
                    hs.units[2].active = 1;
                    hs.units[2].owner = 1;
                    hs.units[2].type = 0x00;
                    hs.units[2].hp = 60;
                    hs.units[2].tx = 13;
                    hs.units[2].ty = 10;
                    hs.units[2].px = 13 * 16;
                    hs.units[2].py = 10 * 16;
                    /* Target enemy 3 adjacent to Spearman (melee dist 1) */
                    hs.units[3].active = 1;
                    hs.units[3].owner = 1;
                    hs.units[3].type = 0x00;
                    hs.units[3].hp = 120;
                    hs.units[3].tx = 21;
                    hs.units[3].ty = 20;
                    hs.units[3].px = 21 * 16;
                    hs.units[3].py = 20 * 16;

                    sel[0] = 0;
                    war_sim_select(&hs, sel, 1);
                    war_sim_order(&hs, (int16_t)((0 << 8) | 13), 10, 3,
                                  WAR_ORDER_EXP_CAST);
                    int r_aim = 0;
                    int can_aim = war_sim_can_cast_exp_ability(&hs, &hs.units[0], 1, &r_aim);
                    if (!check(!can_aim && r_aim == 3 &&
                                   hs.units[2].exp_eff_ticks[WAR_EXP_EFF_POISON] > 0,
                               "new experience: Archer shots share cooldown & apply Poison")) {
                        free(war);
                        return 1;
                    }
                    int spr_melee_init =
                        (war_sim_unit_range_for(&hs, &hs.units[1]) == 1 &&
                         war_sim_unit_damage(&hs, &hs.units[1]) == 11);
                    sel[0] = 1;
                    war_sim_select(&hs, sel, 1);
                    war_sim_order(&hs, 21, 20, 4, WAR_ORDER_ATTACK);
                    int saw_retreat_cast = 0;
                    int saw_poison = 0;
                    for (int t = 0; t < 80; t++) {
                        war_sim_tick(&hs);
                        if (hs.units[1].order == WAR_ORDER_EXP_CAST &&
                            abs(hs.units[1].tx - hs.units[3].tx) >= 1) {
                            saw_retreat_cast = 1;
                        }
                        if (hs.units[3].exp_eff_ticks[WAR_EXP_EFF_POISON] > 0) {
                            saw_poison = 1;
                        }
                        if (saw_poison && hs.units[1].order == WAR_ORDER_ATTACK &&
                            abs(hs.units[1].tx - hs.units[3].tx) <= 1 &&
                            abs(hs.units[1].ty - hs.units[3].ty) <= 1) {
                            break;
                        }
                    }
                    hs.units[1].exp_cd[0] = 0;
                    int r_spr = 0;
                    int can_spr_again = war_sim_can_cast_exp_ability(&hs, &hs.units[1], 0, &r_spr);
                    if (!check(spr_melee_init && saw_retreat_cast && saw_poison &&
                                   hs.units[1].order == WAR_ORDER_ATTACK &&
                                   abs(hs.units[1].tx - hs.units[3].tx) <= 1 &&
                                   abs(hs.units[1].ty - hs.units[3].ty) <= 1 &&
                                   can_spr_again,
                               "new experience: Spearman is melee, auto-steps back to throw Spear & returns to melee (repeatable)")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10f. Mage Arcane Blast stacking, AoE max-1-caster limit, Warlock Ignite spread, Raise Dead Skeletons & Wither */
                {
                    static WarSim cs;
                    uint16_t sel[1];

                    war_sim_init(&cs, 45u);
                    war_sim_set_gameplay_new(&cs, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    cs.count = 8;
                    /* Mage 0 (Frost) */
                    cs.units[0].active = 1; cs.units[0].owner = 0; cs.units[0].type = 0x0a;
                    cs.units[0].hp = 40; cs.units[0].tx = 10; cs.units[0].ty = 10;
                    war_sim_init_exp_unit(&cs, &cs.units[0], 0);
                    war_sim_award_xp(&cs, &cs.units[0], WAR_EXP_XP_RANK3);
                    cs.units[0].exp_spec = 1; cs.units[0].mana = 120;
                    /* Mage 1 (Frost) */
                    cs.units[1].active = 1; cs.units[1].owner = 0; cs.units[1].type = 0x0a;
                    cs.units[1].hp = 40; cs.units[1].tx = 11; cs.units[1].ty = 10;
                    war_sim_init_exp_unit(&cs, &cs.units[1], 0);
                    war_sim_award_xp(&cs, &cs.units[1], WAR_EXP_XP_RANK3);
                    cs.units[1].exp_spec = 1; cs.units[1].mana = 120;
                    /* Mage 2 (Arcane) */
                    cs.units[2].active = 1; cs.units[2].owner = 0; cs.units[2].type = 0x0a;
                    cs.units[2].hp = 40; cs.units[2].tx = 10; cs.units[2].ty = 11;
                    war_sim_init_exp_unit(&cs, &cs.units[2], 0);
                    war_sim_award_xp(&cs, &cs.units[2], WAR_EXP_XP_RANK3);
                    cs.units[2].exp_spec = 3; cs.units[2].mana = 120;
                    /* Warlock 3 (Destruction = 2) */
                    cs.units[3].active = 1; cs.units[3].owner = 0; cs.units[3].type = 0x0b;
                    cs.units[3].hp = 40; cs.units[3].tx = 10; cs.units[3].ty = 12;
                    war_sim_init_exp_unit(&cs, &cs.units[3], 0);
                    war_sim_award_xp(&cs, &cs.units[3], WAR_EXP_XP_RANK3);
                    cs.units[3].exp_spec = 2; cs.units[3].mana = 120;
                    /* Necrolyte 4 (Warlock(Demonology), fixed spec = 1) */
                    cs.units[4].active = 1; cs.units[4].owner = 0; cs.units[4].type = 0x0d;
                    cs.units[4].hp = 40; cs.units[4].tx = 11; cs.units[4].ty = 12;
                    war_sim_init_exp_unit(&cs, &cs.units[4], 0);
                    war_sim_award_xp(&cs, &cs.units[4], WAR_EXP_XP_RANK3);
                    cs.units[4].mana = 120;
                    /* Enemy 5 & adjacent Enemy 6 (touching!) */
                    cs.units[5].active = 1; cs.units[5].owner = 1; cs.units[5].type = 0x00;
                    cs.units[5].hp = 200; cs.units[5].tx = 14; cs.units[5].ty = 11;
                    cs.units[5].px = 14 * 16; cs.units[5].py = 11 * 16;
                    cs.units[6].active = 1; cs.units[6].owner = 1; cs.units[6].type = 0x00;
                    cs.units[6].hp = 200; cs.units[6].tx = 14; cs.units[6].ty = 12;
                    cs.units[6].px = 14 * 16; cs.units[6].py = 12 * 16;
                    /* Corpse 7 near Warlock 4 */
                    cs.units[7].active = 1; cs.units[7].owner = 4; cs.units[7].type = WAR_SIM_CORPSE_TYPE;
                    cs.units[7].tx = 12; cs.units[7].ty = 12; cs.units[7].corpse_ticks = 200;

                    /* Blizzard limit: Mage 0 casts Blizzard -> Mage 1 is blocked */
                    sel[0] = 0;
                    war_sim_select(&cs, sel, 1);
                    war_sim_order(&cs, (int16_t)((2 << 8) | 14), 11, 0, WAR_ORDER_EXP_CAST);
                    int r_blz = 0;
                    int can_blz2 = war_sim_can_cast_exp_ability(&cs, &cs.units[1], 2, &r_blz);
                    if (!check(war_sim_has_active_aoe(&cs, 0, 1) && !can_blz2 && r_blz == 4,
                               "new experience: AoE Blizzard capped at 1 active caster per owner")) {
                        free(war);
                        return 1;
                    }
                    /* Arcane Blast: 2 consecutive casts increase mana cost & damage */
                    sel[0] = 2;
                    war_sim_select(&cs, sel, 1);
                    war_sim_order(&cs, (int16_t)((2 << 8) | 14), 11, 6, WAR_ORDER_EXP_CAST);
                    uint8_t mana_after_1 = cs.units[2].mana;
                    cs.units[2].exp_cd[2] = 0;
                    war_sim_order(&cs, (int16_t)((2 << 8) | 14), 11, 6, WAR_ORDER_EXP_CAST);
                    if (!check(mana_after_1 == 120 - 18 &&
                                   cs.units[2].mana < mana_after_1 - 18 &&
                                   cs.units[2].exp_arcane_stacks == 2,
                               "new experience: Arcane Blast scales mana cost & stacks on repeat cast")) {
                        free(war);
                        return 1;
                    }
                    /* Ignite on Enemy 5 spreads Burn to touching Enemy 6 */
                    sel[0] = 3;
                    war_sim_select(&cs, sel, 1);
                    war_sim_order(&cs, (int16_t)((1 << 8) | 14), 11, 6, WAR_ORDER_EXP_CAST);
                    war_sim_tick(&cs);
                    if (!check(cs.units[5].exp_eff_ticks[WAR_EXP_EFF_BURN] > 0 &&
                                   cs.units[6].exp_eff_ticks[WAR_EXP_EFF_BURN] > 0,
                               "new experience: Destruction Ignite spreads Burn on touch")) {
                        free(war);
                        return 1;
                    }
                    /* Necrolyte Warlock(Demonology) Raise Dead -> Skeleton locked at Rank 1 Warrior without spec menu */
                    sel[0] = 4;
                    war_sim_select(&cs, sel, 1);
                    war_sim_order(&cs, (int16_t)((2 << 8) | 12), 12, 0, WAR_ORDER_EXP_CAST);
                    war_sim_award_xp(&cs, &cs.units[7], 500);
                    if (!check(cs.units[7].active && cs.units[7].type == 0x1a &&
                                   cs.units[7].exp_is_skeleton == 1 &&
                                   cs.units[7].exp_xp == 0 &&
                                   cs.units[7].exp_rank == WAR_EXP_RANK_LOW &&
                                   cs.units[7].exp_autocast == 0x1u &&
                                   cs.units[0].exp_autocast == 0x7u &&
                                   war_exp_ability_for_unit(0x1a, 0, 1, 0) == WAR_EXP_AB_CHARGE &&
                                   war_exp_ability_for_unit(0x1a, 0, 1, 1) == WAR_EXP_AB_NONE,
                               "new experience: raised Skeleton is Rank-1 Warrior with Charge, 0 XP & no spec menu")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10g. Save/Load roundtrip preserves New Experience mode, XP, Spec, Autocast & Effects + Tooltip */
                {
                    static WarSession nx_src;
                    static WarSession nx_dst;
                    unsigned char buf[98304];
                    size_t nsz;
                    char tip[128];
                    const WarExpAbilityDef *fdef = war_exp_ability_def(WAR_EXP_AB_FIREBALL);

                    war_exp_format_ability_tooltip(fdef, 0, 1, 0, 0, 0, 0,
                                                   tip, sizeof(tip));
                    if (!check(strstr(tip, "DMG:26+16") != NULL &&
                                   strstr(tip, "4S") != NULL &&
                                   strstr(tip, "CD:6S") != NULL &&
                                   strstr(tip, "A:ON") != NULL,
                               "new experience: ability hover tooltip includes dmg/dot, duration, cd & autocast")) {
                        free(war);
                        return 1;
                    }
                    if (!check(war_session_init(&nx_src, war, war_size, 0x77u, 0, 0),
                               "new experience: session init for save/load")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&nx_src.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    {
                        int ui = -1;

                        for (int k = 0; k < nx_src.sim.count; k++) {
                            if (nx_src.sim.units[k].active &&
                                !war_sim_is_building(&nx_src.sim.units[k]) &&
                                war_exp_is_eligible_type(nx_src.sim.units[k].type)) {
                                ui = k;
                                break;
                            }
                        }
                        if (ui < 0) {
                            ui = 0;
                        }
                        nx_src.sim.units[ui].exp_xp = 135;
                        nx_src.sim.units[ui].exp_rank = WAR_EXP_RANK_NORMAL;
                        nx_src.sim.units[ui].exp_spec = 2;
                        nx_src.sim.units[ui].exp_autocast = 0x3u;
                        nx_src.sim.units[ui].exp_eff_ticks[WAR_EXP_EFF_SHIELD] = 120;
                        nsz = war_save_serialize(&nx_src, buf, sizeof(buf));
                        if (!check(nsz > 0 &&
                                       war_save_deserialize(&nx_dst, war, war_size,
                                                            buf, nsz) &&
                                       nx_dst.sim.gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                                       nx_dst.sim.units[ui].exp_xp == 135 &&
                                       nx_dst.sim.units[ui].exp_rank == WAR_EXP_RANK_NORMAL &&
                                       nx_dst.sim.units[ui].exp_spec == 2 &&
                                       nx_dst.sim.units[ui].exp_autocast == 0x3u &&
                                       nx_dst.sim.units[ui].exp_eff_ticks[WAR_EXP_EFF_SHIELD] == 120,
                                   "new experience: save/load roundtrip preserves mode, XP, rank, spec, autocast & effects")) {
                            war_session_shutdown(&nx_src);
                            war_session_shutdown(&nx_dst);
                            free(war);
                            return 1;
                        }
                    }
                    war_session_shutdown(&nx_src);
                    war_session_shutdown(&nx_dst);
                }

                /* 10h. Deterministic 2-peer lockstep checksum parity in New Experience */
                {
                    static WarSim p1;
                    static WarSim p2;
                    uint16_t s1[1] = {0};

                    war_sim_init(&p1, 999u);
                    war_sim_init(&p2, 999u);
                    war_sim_set_gameplay_new(&p1, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    war_sim_set_gameplay_new(&p2, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    p1.coop_mode = 1;
                    p2.coop_mode = 1;
                    p1.local_seat = 0;
                    p2.local_seat = 1;
                    p1.count = 2;
                    p2.count = 2;
                    for (int idx = 0; idx < 2; idx++) {
                        WarSimUnit *u1 = &p1.units[idx];
                        WarSimUnit *u2 = &p2.units[idx];

                        u1->active = 1; u1->owner = (uint8_t)idx;
                        u1->type = idx == 0 ? 0x0a : 0x01;
                        u1->hp = 60; u1->tx = (int16_t)(10 + idx * 3); u1->ty = 10;
                        u1->px = u1->tx * 16; u1->py = u1->ty * 16;
                        war_sim_init_exp_unit(&p1, u1, 0);
                        *u2 = *u1;
                    }
                    war_sim_select_for(&p1, 0, s1, 1);
                    war_sim_select_for(&p2, 0, s1, 1);
                    war_sim_order_for(&p1, 0, 1, 0, 0, WAR_ORDER_EXP_SPEC);
                    war_sim_order_for(&p2, 0, 1, 0, 0, WAR_ORDER_EXP_SPEC);
                    war_sim_order_for(&p1, 0, (int16_t)((0 << 8) | 13), 10, 2,
                                      WAR_ORDER_EXP_CAST);
                    war_sim_order_for(&p2, 0, (int16_t)((0 << 8) | 13), 10, 2,
                                      WAR_ORDER_EXP_CAST);
                    for (int t = 0; t < 40; t++) {
                        war_sim_tick(&p1);
                        war_sim_tick(&p2);
                    }
                    if (!check(war_sim_checksum(&p1) == war_sim_checksum(&p2) &&
                                   p1.units[1].exp_eff_ticks[WAR_EXP_EFF_CHILL] > 0,
                               "new experience: deterministic 2-peer lockstep checksum parity")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10i. WoW-style Church/Temple/Tower research upgrades (rows 3..8) */
                {
                    static WarSim us;
                    uint16_t sel[1] = {0};

                    war_sim_init(&us, 101u);
                    war_sim_set_gameplay_new(&us, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    us.count = 2;
                    /* Unit 0: Mage */
                    us.units[0].active = 1; us.units[0].owner = 0; us.units[0].type = 0x0a;
                    us.units[0].hp = 40; us.units[0].tx = 10; us.units[0].ty = 10;
                    war_sim_init_exp_unit(&us, &us.units[0], 0);
                    /* Unit 1: Enemy Footman */
                    us.units[1].active = 1; us.units[1].owner = 1; us.units[1].type = 0x00;
                    us.units[1].hp = 60; us.units[1].tx = 12; us.units[1].ty = 10;

                    us.upgrades[0][3] = 1; /* +25% max Mana: 120 -> 150 */
                    us.upgrades[0][4] = 1; /* +25% spell power */
                    us.upgrades[0][5] = 1; /* -20% cooldowns */
                    us.upgrades[0][7] = 1; /* +35% XP gain */
                    us.upgrades[0][8] = 1; /* +15% max HP */

                    us.units[0].mana = 150;
                    war_sim_award_xp(&us, &us.units[0], 100);
                    sel[0] = 0;
                    war_sim_select(&us, sel, 1);
                    war_sim_order(&us, (int16_t)((0 << 8) | 12), 10, 2,
                                  WAR_ORDER_EXP_CAST);
                    if (!check(war_sim_unit_max_resource_for(&us, &us.units[0]) == 150 &&
                                   war_sim_unit_max_hp_for(&us, &us.units[0]) == 46 &&
                                   us.units[0].exp_xp == 135 &&
                                   us.units[1].hp == 32 &&
                                   us.units[0].exp_cd[0] < 3 * WAR_EXP_TICKS_PER_SEC,
                               "new experience: Church/Temple/Tower WoW-style upgrades (mana, HP, XP, power, haste)")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10j. New Experience 6-slot cards (Move/Stop/Attack/Explore/Spec|Form/Casts) & single-col Casts submenu (0x3c) + 0x16b icons */
                {
                    const WarCommandCard *hc = war_command_card_ex(
                        0x00, 0, 0, 0, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    const WarCommandCard *gc = war_command_card_ex(
                        0x3b, 0, 0, 0, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    const WarCommandCard *sc = war_command_card_ex(
                        0x3c, 0, 0, 0, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    const WarCommandCard *sp = war_command_card_ex(
                        0x3a, 0, 0, 0, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    int all_icons_ok = 1;
                    int all_hotkeys_123 = 1;
                    char stip[96];

                    for (int a = 1; a < WAR_EXP_AB_COUNT; a++) {
                        const WarExpAbilityDef *d = war_exp_ability_def((WarExpAbilityId)a);

                        if (!d || d->icon_frame > 0x5c) {
                            all_icons_ok = 0;
                            break;
                        }
                        if (d->hotkey != '1' && d->hotkey != '2' && d->hotkey != '3') {
                            all_hotkeys_123 = 0;
                            break;
                        }
                    }
                    war_exp_format_spec_tooltip(WAR_EXP_CLASS_WARRIOR, 2, '2',
                                                stip, sizeof(stip));
                    if (!check(hc->count == 6 &&
                                   hc->buttons[0].kind == WAR_COMMAND_MOVE &&
                                   hc->buttons[1].kind == WAR_COMMAND_STOP &&
                                   hc->buttons[2].kind == WAR_COMMAND_ATTACK &&
                                   hc->buttons[3].kind == WAR_COMMAND_EXPLORE &&
                                   hc->buttons[4].kind == WAR_COMMAND_EXP_SPEC &&
                                   hc->buttons[5].kind == WAR_COMMAND_EXP_SKILLS_MENU &&
                                   gc->buttons[4].kind == WAR_COMMAND_FORM_MENU &&
                                   gc->buttons[5].kind == WAR_COMMAND_NONE &&
                                   sc->count == 6 &&
                                   sc->buttons[0].kind == WAR_COMMAND_EXP_ABILITY &&
                                   sc->buttons[0].arg == 0 &&
                                   sc->buttons[1].kind == WAR_COMMAND_NONE &&
                                   sc->buttons[2].kind == WAR_COMMAND_EXP_ABILITY &&
                                   sc->buttons[2].arg == 1 &&
                                   sc->buttons[3].kind == WAR_COMMAND_NONE &&
                                   sc->buttons[4].kind == WAR_COMMAND_EXP_ABILITY &&
                                   sc->buttons[4].arg == 2 &&
                                   sc->buttons[5].kind == WAR_COMMAND_CANCEL &&
                                   sp->buttons[0].kind == WAR_COMMAND_EXP_SPEC_PICK &&
                                   all_icons_ok && all_hotkeys_123 &&
                                   war_exp_spec_icon(WAR_EXP_CLASS_MAGE, 2, 0) <= 0x5c &&
                                   war_exp_class_spec_count(WAR_EXP_CLASS_WARLOCK) == 2 &&
                                   !war_exp_class_has_spec_choice(WAR_EXP_CLASS_WARLOCK_DEMO) &&
                                   strstr(stip, "Fury") != NULL &&
                                   strstr(stip, "Enrage") != NULL,
                               "new experience: Move/Stop/Attack/Explore/Spec|Form/Casts main card, single-col Casts submenu, 1/2/3 hotkeys & 0x16b icons")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10k. Keys 1/2/3 trigger New Exp abilities directly while Ctrl+1..3 keeps control groups */
                {
                    static WarSession ks;
                    static WarGameplay kg;
                    uint16_t sel[1] = {0};

                    if (!check(war_session_init(&ks, war, war_size, 0x77u, 0, 0),
                               "new experience: session init for 1/2/3 ability hotkey test")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&ks.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    war_gameplay_init(&kg, &ks);
                    war_gameplay_set_controls(&kg, 1);
                    war_gameplay_set_gameplay_mode(&kg, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    /* Replace unit 0 with a Mage (Arcane Explosion is instant self-AoE on slot 1 / key '2') */
                    ks.sim.units[0].active = 1;
                    ks.sim.units[0].owner = 0;
                    ks.sim.units[0].type = 0x0a;
                    ks.sim.units[0].hp = 40;
                    war_sim_init_exp_unit(&ks.sim, &ks.sim.units[0], 0);
                    war_sim_award_xp(&ks.sim, &ks.sim.units[0], WAR_EXP_XP_RANK3);
                    ks.sim.units[0].exp_spec = 3; /* Arcane */
                    ks.sim.units[0].mana = 100;
                    war_sim_select(&ks.sim, sel, 1);

                    /* Ctrl+1 still assigns control group 1 */
                    int g_ok = war_controls_handle_key_ex(&kg.controls, &kg, '1', 1, 0);
                    /* Plain '2' triggers Arcane Explosion (slot 1) without opening submenu */
                    int k2_ok = war_controls_handle_key_ex(&kg.controls, &kg, '2', 0, 0);
                    war_session_frame(&ks);
                    if (!check(g_ok && kg.controls.group_counts[0] == 1 &&
                                   k2_ok && ks.sim.units[0].mana == 78 &&
                                   ks.sim.units[0].exp_cd[1] > 0,
                               "new experience: 1/2/3 triggers ability while Ctrl+1..3 retains control groups")) {
                        war_session_shutdown(&ks);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&ks);
                }

                /* 10l. Modern (NEW) & New Experience: attacking unit walks around fighting blocker instead of getting stuck */
                for (int mode = WAR_GAMEPLAY_NEW; mode <= WAR_GAMEPLAY_NEW_EXPERIENCE; mode++) {
                    static WarSim ps;
                    uint16_t sel[1];

                    war_sim_init(&ps, 77u);
                    war_sim_set_gameplay_new(&ps, mode);
                    ps.count = 3;
                    /* Ally 0: already fighting Enemy 2 at (21, 20) */
                    ps.units[0].active = 1; ps.units[0].owner = 0; ps.units[0].type = 0x00;
                    ps.units[0].hp = 60; ps.units[0].tx = 21; ps.units[0].ty = 20;
                    ps.units[0].px = 21 * 16; ps.units[0].py = 20 * 16;
                    /* Ally 1: behind Ally 0 at (20, 20) */
                    ps.units[1].active = 1; ps.units[1].owner = 0; ps.units[1].type = 0x00;
                    ps.units[1].hp = 60; ps.units[1].tx = 20; ps.units[1].ty = 20;
                    ps.units[1].px = 20 * 16; ps.units[1].py = 20 * 16;
                    /* Enemy 2 at (22, 20) */
                    ps.units[2].active = 1; ps.units[2].owner = 1; ps.units[2].type = 0x00;
                    ps.units[2].hp = 200; ps.units[2].tx = 22; ps.units[2].ty = 20;
                    ps.units[2].px = 22 * 16; ps.units[2].py = 20 * 16;
                    if (mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                        war_sim_init_exp_unit(&ps, &ps.units[0], 0);
                        war_sim_init_exp_unit(&ps, &ps.units[1], 0);
                        ps.units[0].exp_autocast = 0;
                        ps.units[1].exp_autocast = 0;
                    }
                    sel[0] = 0;
                    war_sim_select(&ps, sel, 1);
                    war_sim_order(&ps, 22, 20, 3, WAR_ORDER_ATTACK);
                    sel[0] = 1;
                    war_sim_select(&ps, sel, 1);
                    war_sim_order(&ps, 22, 20, 3, WAR_ORDER_ATTACK);
                    for (int t = 0; t < 60; t++) {
                        war_sim_tick(&ps);
                    }
                    int b_dx = abs((int)ps.units[1].tx - (int)ps.units[2].tx);
                    int b_dy = abs((int)ps.units[1].ty - (int)ps.units[2].ty);
                    int not_stacked = !(ps.units[1].tx == ps.units[0].tx &&
                                        ps.units[1].ty == ps.units[0].ty);
                    if (!check(b_dx <= 1 && b_dy <= 1 && not_stacked,
                               "combat pathfinding: attacking unit walks around fighting blocker (NEW & New Experience)")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10m. Head-on crossing & 4-unit melee swarm surround without jitter/stuck (NEW & New Experience) */
                for (int mode = WAR_GAMEPLAY_NEW; mode <= WAR_GAMEPLAY_NEW_EXPERIENCE; mode++) {
                    static WarSim jm;
                    uint16_t sel[1];

                    war_sim_init(&jm, 88u);
                    war_sim_set_gameplay_new(&jm, mode);
                    jm.count = 2;
                    jm.units[0].active = 1; jm.units[0].owner = 0; jm.units[0].type = 0x00;
                    jm.units[0].hp = 60; jm.units[0].tx = 20; jm.units[0].ty = 20;
                    jm.units[0].px = 20 * 16; jm.units[0].py = 20 * 16;
                    jm.units[1].active = 1; jm.units[1].owner = 0; jm.units[1].type = 0x00;
                    jm.units[1].hp = 60; jm.units[1].tx = 26; jm.units[1].ty = 20;
                    jm.units[1].px = 26 * 16; jm.units[1].py = 20 * 16;
                    sel[0] = 0;
                    war_sim_select(&jm, sel, 1);
                    war_sim_order(&jm, 27, 20, 0, WAR_ORDER_MOVE);
                    sel[0] = 1;
                    war_sim_select(&jm, sel, 1);
                    war_sim_order(&jm, 19, 20, 0, WAR_ORDER_MOVE);
                    for (int t = 0; t < 160; t++) {
                        war_sim_tick(&jm);
                    }
                    if (!check(jm.units[0].tx == 27 && jm.units[0].ty == 20 &&
                                   jm.units[1].tx == 19 && jm.units[1].ty == 20,
                               "pathfinding: head-on units pass cleanly without jittering/stuck")) {
                        free(war);
                        return 1;
                    }

                    /* 4-unit line attacking 1 enemy: all 4 surround & reach melee */
                    war_sim_init(&jm, 89u);
                    war_sim_set_gameplay_new(&jm, mode);
                    jm.count = 5;
                    for (int k = 0; k < 4; k++) {
                        jm.units[k].active = 1; jm.units[k].owner = 0; jm.units[k].type = 0x00;
                        jm.units[k].hp = 60; jm.units[k].tx = (int16_t)(18 + k); jm.units[k].ty = 20;
                        jm.units[k].px = (18 + k) * 16; jm.units[k].py = 20 * 16;
                        if (mode == WAR_GAMEPLAY_NEW_EXPERIENCE) {
                            war_sim_init_exp_unit(&jm, &jm.units[k], 0);
                            jm.units[k].exp_autocast = 0;
                        }
                    }
                    jm.units[4].active = 1; jm.units[4].owner = 1; jm.units[4].type = 0x00;
                    jm.units[4].hp = 500; jm.units[4].tx = 22; jm.units[4].ty = 20;
                    jm.units[4].px = 22 * 16; jm.units[4].py = 20 * 16;
                    {
                        uint16_t all[4] = {0, 1, 2, 3};

                        war_sim_select(&jm, all, 4);
                        war_sim_order(&jm, 22, 20, 5, WAR_ORDER_ATTACK);
                    }
                    for (int t = 0; t < 120; t++) {
                        war_sim_tick(&jm);
                    }
                    int all_in_melee = 1;
                    for (int k = 0; k < 4; k++) {
                        int ddx = abs((int)jm.units[k].tx - (int)jm.units[4].tx);
                        int ddy = abs((int)jm.units[k].ty - (int)jm.units[4].ty);

                        if (ddx > 1 || ddy > 1) {
                            all_in_melee = 0;
                        }
                    }
                    if (!check(all_in_melee,
                               "combat pathfinding: 4-unit melee swarm surrounds enemy without getting stuck")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10n. New Experience AI: disallows CLASSIC AI, picks balanced Specs, heals/buffs & casts AoE on clusters */
                {
                    static WarSim ais;

                    war_sim_init(&ais, 123u);
                    war_sim_set_difficulty(&ais, WAR_AI_CLASSIC);
                    war_sim_set_gameplay_new(&ais, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    int classic_blocked_1 =
                        (ais.ai_difficulty == WAR_AI_EASY &&
                         war_sim_ai_difficulty(&ais, 1) == WAR_AI_EASY);
                    war_sim_set_difficulty(&ais, WAR_AI_CLASSIC);
                    war_sim_set_owner_difficulty(&ais, 1, WAR_AI_CLASSIC);
                    int classic_blocked_2 =
                        (ais.ai_difficulty == WAR_AI_EASY &&
                         war_sim_ai_difficulty(&ais, 1) == WAR_AI_EASY);
                    war_sim_set_difficulty(&ais, WAR_AI_HARD);

                    ais.ai_enabled = 1;
                    ais.ai_player_mask = 0x02u; /* owner 1 */
                    ais.count = 6;
                    /* AI Mage 0 (Rank 3, picks Frost = 1) */
                    ais.units[0].active = 1; ais.units[0].owner = 1; ais.units[0].type = 0x0a;
                    ais.units[0].hp = 40; ais.units[0].tx = 10; ais.units[0].ty = 10;
                    ais.units[0].px = 10 * 16; ais.units[0].py = 10 * 16;
                    war_sim_init_exp_unit(&ais, &ais.units[0], 0);
                    war_sim_award_xp(&ais, &ais.units[0], WAR_EXP_XP_RANK3);
                    ais.units[0].mana = 120;
                    /* AI Priest 1 (Rank 2, picks Holy = 1) */
                    ais.units[1].active = 1; ais.units[1].owner = 1; ais.units[1].type = 0x0c;
                    ais.units[1].hp = 40; ais.units[1].tx = 20; ais.units[1].ty = 20;
                    ais.units[1].px = 20 * 16; ais.units[1].py = 20 * 16;
                    war_sim_init_exp_unit(&ais, &ais.units[1], 0);
                    war_sim_award_xp(&ais, &ais.units[1], WAR_EXP_XP_RANK2);
                    ais.units[1].mana = 120;
                    /* Injured AI Warrior 2 near Priest 1 */
                    ais.units[2].active = 1; ais.units[2].owner = 1; ais.units[2].type = 0x00;
                    ais.units[2].hp = 15; ais.units[2].tx = 21; ais.units[2].ty = 20;
                    ais.units[2].px = 21 * 16; ais.units[2].py = 20 * 16;
                    war_sim_init_exp_unit(&ais, &ais.units[2], 0);
                    /* AI Mage 3 (picks Fire = 2 since Frost already picked) */
                    ais.units[3].active = 1; ais.units[3].owner = 1; ais.units[3].type = 0x0a;
                    ais.units[3].hp = 40; ais.units[3].tx = 22; ais.units[3].ty = 20;
                    ais.units[3].px = 22 * 16; ais.units[3].py = 20 * 16;
                    war_sim_init_exp_unit(&ais, &ais.units[3], 0);
                    /* Cluster of 2 Player 0 Footmen at (14,10) & (14,11) in range of Mage 0 */
                    ais.units[4].active = 1; ais.units[4].owner = 0; ais.units[4].type = 0x00;
                    ais.units[4].hp = 60; ais.units[4].tx = 14; ais.units[4].ty = 10;
                    ais.units[4].px = 14 * 16; ais.units[4].py = 10 * 16;
                    ais.units[5].active = 1; ais.units[5].owner = 0; ais.units[5].type = 0x00;
                    ais.units[5].hp = 60; ais.units[5].tx = 14; ais.units[5].ty = 11;
                    ais.units[5].px = 14 * 16; ais.units[5].py = 11 * 16;

                    for (int t = 0; t < 20; t++) {
                        war_sim_tick(&ais);
                    }
                    if (!check(classic_blocked_1 && classic_blocked_2 &&
                                   ais.units[0].exp_spec == 1 &&
                                   ais.units[3].exp_spec == 2 &&
                                   ais.units[1].exp_spec == 1 &&
                                   ais.units[2].exp_spec == 1 &&
                                   ais.units[2].hp > 15 &&
                                   war_sim_has_active_aoe(&ais, 1, 1),
                               "new experience: AI disallows CLASSIC, picks synergistic Specs, heals allies & casts Blizzard on enemy cluster")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10o. LAN & Online Skirmish init in New Experience clamps CLASSIC AI & initializes starting armies */
                {
                    static WarSession l1;
                    static WarSession l2;
                    WarLanConfig cfg;
                    unsigned int sc;
                    int has_exp_combat = 0;

                    memset(&cfg, 0, sizeof(cfg));
                    cfg.active[0] = 1; cfg.active[1] = 1;
                    cfg.active[2] = 1; cfg.active[3] = 0;
                    cfg.is_ai[0] = 0; cfg.is_ai[1] = 0; cfg.is_ai[2] = 1;
                    cfg.race[0] = 0; cfg.race[1] = 1; cfg.race[2] = 0;
                    cfg.team[0] = 0; cfg.team[1] = 0; cfg.team[2] = 1;
                    cfg.army[1] = 2; /* 2 Footmen/Grunts */
                    cfg.army[2] = 1; /* 1 Archer/Spearman */
                    cfg.map_group = 0;
                    cfg.map_index = 0;
                    cfg.difficulty = WAR_AI_HARD;
                    cfg.slot_diff[0] = WAR_AI_EASY;
                    cfg.slot_diff[1] = WAR_AI_EASY;
                    cfg.slot_diff[2] = WAR_AI_CLASSIC; /* must clamp to EASY in New Experience */
                    cfg.seed = 0x55aa1234u;
                    sc = war_lan_resolve_scenario(&cfg, cfg.seed);

                    if (!check(war_session_init_lan(&l1, war, war_size, sc, 0, &cfg, 1) &&
                                   war_session_init_lan(&l2, war, war_size, sc, 1, &cfg, 1),
                               "new experience: LAN/Online Skirmish init succeeds for P1 & P2")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&l1.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    war_sim_set_gameplay_new(&l2.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    for (int k = 0; k < l1.sim.count; k++) {
                        const WarSimUnit *u = &l1.sim.units[k];

                        if (u->active && !war_sim_is_building(u) &&
                            war_exp_is_eligible_type(u->type) &&
                            u->exp_autocast == 0x7u) {
                            has_exp_combat = 1;
                            break;
                        }
                    }
                    for (int t = 0; t < 10; t++) {
                        war_sim_tick(&l1.sim);
                        war_sim_tick(&l2.sim);
                    }
                    if (!check(has_exp_combat &&
                                   l1.sim.gameplay_new == WAR_GAMEPLAY_NEW_EXPERIENCE &&
                                   war_sim_ai_difficulty(&l1.sim, 2) == WAR_AI_EASY &&
                                   war_sim_checksum(&l1.sim) == war_sim_checksum(&l2.sim),
                               "new experience: LAN/Online Skirmish clamps CLASSIC AI, initializes starting units & stays lockstep-synced")) {
                        war_session_shutdown(&l1);
                        war_session_shutdown(&l2);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&l1);
                    war_session_shutdown(&l2);
                }

                /* 10p. Dungeon doors (0x86): RMB attacks door & Charge cannot dash through closed door */
                {
                    static WarSession ds;
                    static WarGameplay dg;
                    int dx = 28;
                    int dy = 49;
                    int wx;
                    int wy;
                    int sx;
                    int sy;
                    uint16_t gsel[1] = {0};

                    if (!check(war_session_init(&ds, war, war_size, 0x86u, 0, 0),
                               "init 0x86 for dungeon door & Charge path test")) {
                        free(war);
                        return 1;
                    }
                    war_gameplay_enter(&dg, &ds, 1);
                    war_gameplay_set_gameplay_mode(&dg, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    war_session_center_on_tile(&ds, dx, dy);
                    war_fog_reveal_unit(&ds.fog, 0, dx, dy, 0);
                    war_fog_rebuild(&ds.fog, &ds.sim, 0, 0);
                    /* Find an owner=0 Grunt (0x01) and move to (28,50) south of closed doors at (28,48)-(28,49) */
                    {
                        int gidx = -1;
                        int eidx = -1;

                        for (int k = 0; k < ds.sim.count; k++) {
                            if (ds.sim.units[k].active && ds.sim.units[k].owner == 0 &&
                                ds.sim.units[k].type == 0x01 && gidx < 0) {
                                gidx = k;
                            }
                            if (ds.sim.units[k].active && ds.sim.units[k].owner == 1 &&
                                !war_sim_is_building(&ds.sim.units[k]) && eidx < 0) {
                                eidx = k;
                            }
                        }
                        if (!check(gidx >= 0 && eidx >= 0,
                                   "0x86 has player grunt and enemy unit")) {
                            war_gameplay_leave(&dg);
                            war_session_shutdown(&ds);
                            free(war);
                            return 1;
                        }
                        ds.sim.units[gidx].tx = 27;
                        ds.sim.units[gidx].ty = 48;
                        ds.sim.units[gidx].px = 27 * 16;
                        ds.sim.units[gidx].py = 48 * 16;
                        ds.sim.units[eidx].tx = 30;
                        ds.sim.units[eidx].ty = 48;
                        ds.sim.units[eidx].px = 30 * 16;
                        ds.sim.units[eidx].py = 48 * 16;
                        ds.sim.units[eidx].hp = 100;
                        gsel[0] = (uint16_t)gidx;
                        war_sim_select(&ds.sim, gsel, 1);
                        wx = dx * 16 + 8 - war_session_view_px_x(&ds);
                        wy = dy * 16 + 8 - war_session_view_px_y(&ds);
                        sx = 144 + wx * 2;
                        sy = 24 + wy * 2;
                        war_controls_handle_click(&dg.controls, &dg, sx, sy, 1, 0, 0);
                        war_packet_tick(&ds.packets, &ds.sim, 0);
                        if (!check(ds.sim.units[gidx].order == WAR_ORDER_ATTACK &&
                                       ds.sim.units[gidx].dest_x == dx &&
                                       ds.sim.units[gidx].dest_y == dy,
                                   "RMB on visible dungeon door issues WAR_ORDER_ATTACK")) {
                            war_gameplay_leave(&dg);
                            war_session_shutdown(&ds);
                            free(war);
                            return 1;
                        }
                        /* Reset to idle & test Charge across closed door (28,48)-(28,49) */
                        ds.sim.units[gidx].order = WAR_ORDER_IDLE;
                        ds.sim.units[gidx].exp_cd[0] = 0;
                        if (!check(!war_sim_unit_exp_cast(&ds.sim, &ds.sim.units[gidx],
                                                          0, 30, 48,
                                                          (uint16_t)(eidx + 1)) &&
                                       ds.sim.units[gidx].tx == 27,
                                   "new experience: Warrior Charge blocked by closed door")) {
                            war_gameplay_leave(&dg);
                            war_session_shutdown(&ds);
                            free(war);
                            return 1;
                        }
                        /* Destroy doors at (28,48) and (28,49), then Charge succeeds */
                        for (int pass = 0; pass < 8; pass++) {
                            war_terrain_damage_wall(&ds.terrain, 28, 48, 20);
                            war_terrain_damage_wall(&ds.terrain, 28, 49, 20);
                        }
                        if (!check((ds.terrain.flags[48 * WAR_MAP_SIZE + 28] & 0x000cu) != 0x000cu &&
                                       (ds.terrain.flags[49 * WAR_MAP_SIZE + 28] & 0x000cu) != 0x000cu &&
                                       war_sim_unit_exp_cast(&ds.sim, &ds.sim.units[gidx],
                                                             0, 30, 48,
                                                             (uint16_t)(eidx + 1)) &&
                                       ds.sim.units[gidx].tx == 29,
                                   "new experience: Warrior Charge succeeds once door is destroyed")) {
                            war_gameplay_leave(&dg);
                            war_session_shutdown(&ds);
                            free(war);
                            return 1;
                        }
                    }
                    war_gameplay_leave(&dg);
                    war_session_shutdown(&ds);
                }

                /* 10q. Gold Mine & Enemy Building clickable in NEW Gameplay (with drag jitter) & Co-op */
                {
                    static WarSession ms;
                    static WarGameplay mg;
                    SDL_Rect mb;
                    SDL_Rect eb;
                    int mine_idx = -1;
                    int eb_idx = -1;

                    if (!check(war_session_init_coop(&ms, war, war_size, 0x84u,
                                                     0, 1u, WAR_AI_EASY, 0),
                               "init co-op 0x84 for mine & enemy building click test")) {
                        free(war);
                        return 1;
                    }
                    war_gameplay_enter(&mg, &ms, 1);
                    war_gameplay_set_gameplay_mode(&mg, WAR_GAMEPLAY_NEW);
                    for (int k = 0; k < ms.sim.count; k++) {
                        if (ms.sim.units[k].active &&
                            ms.sim.units[k].type == WAR_SIM_GOLD_MINE_TYPE &&
                            mine_idx < 0) {
                            mine_idx = k;
                        }
                        if (ms.sim.units[k].active &&
                            ms.sim.units[k].owner == 1 &&
                            war_sim_is_building(&ms.sim.units[k]) &&
                            eb_idx < 0) {
                            eb_idx = k;
                        }
                    }
                    if (!check(mine_idx >= 0 && eb_idx >= 0,
                               "0x84 has gold mine and enemy building")) {
                        war_gameplay_leave(&mg);
                        war_session_shutdown(&ms);
                        free(war);
                        return 1;
                    }
                    /* Reveal ONLY the bottom-center tile of the 3x3 gold mine */
                    war_fog_reveal_unit(&ms.fog, 0,
                                        ms.sim.units[mine_idx].tx + 1,
                                        ms.sim.units[mine_idx].ty + 2, 0);
                    war_session_center_on_tile(&ms,
                                               ms.sim.units[mine_idx].tx + 1,
                                               ms.sim.units[mine_idx].ty + 1);
                    war_gameplay_unit_screen_bounds(&mg, &ms.sim.units[mine_idx], &mb);
                    war_controls_handle_click(&mg.controls, &mg,
                                              mb.x + mb.w / 2, mb.y + mb.h / 2,
                                              0, 0, 0);
                    war_gameplay_selection_move(&mg, mb.x + mb.w / 2 + 12,
                                                mb.y + mb.h / 2 + 12);
                    war_gameplay_selection_finish(&mg);
                    if (!check(ms.sim.selected_count == 1 &&
                                   ms.sim.selected[0] == (uint16_t)mine_idx &&
                                   ms.sim.coop_selected_count[0] == 0,
                               "NEW gameplay & co-op: gold mine visible from bottom entrance & clickable even with slight drag")) {
                        war_gameplay_leave(&mg);
                        war_session_shutdown(&ms);
                        free(war);
                        return 1;
                    }
                    /* Put a friendly unit in sight of enemy building & rebuild fog */
                    {
                        int fi = -1;

                        for (int k = 0; k < ms.sim.count; k++) {
                            if (ms.sim.units[k].active &&
                                ms.sim.units[k].owner == 0 &&
                                !war_sim_is_building(&ms.sim.units[k])) {
                                fi = k;
                                break;
                            }
                        }
                        if (fi >= 0) {
                            ms.sim.units[fi].tx = ms.sim.units[eb_idx].tx;
                            ms.sim.units[fi].ty = ms.sim.units[eb_idx].ty + 4;
                        }
                    }
                    war_fog_rebuild(&ms.fog, &ms.sim, 0, 0);
                    war_session_center_on_tile(&ms, ms.sim.units[eb_idx].tx,
                                               ms.sim.units[eb_idx].ty);
                    war_gameplay_unit_screen_bounds(&mg, &ms.sim.units[eb_idx], &eb);
                    war_controls_handle_click(&mg.controls, &mg,
                                              eb.x + eb.w / 2, eb.y + eb.h / 2,
                                              0, 0, 0);
                    war_gameplay_selection_move(&mg, eb.x + eb.w / 2 + 12,
                                                eb.y + eb.h / 2 + 12);
                    war_gameplay_selection_finish(&mg);
                    if (!check(ms.sim.selected_count == 1 &&
                                   ms.sim.selected[0] == (uint16_t)eb_idx &&
                                   ms.sim.coop_selected_count[0] == 0,
                               "NEW gameplay & co-op: enemy building clickable even with slight drag")) {
                        war_gameplay_leave(&mg);
                        war_session_shutdown(&ms);
                        free(war);
                        return 1;
                    }
                    war_gameplay_leave(&mg);
                    war_session_shutdown(&ms);
                }

                /* 10r. AI opening wave sends small probe (<=3) and keeps defenders */
                {
                    static WarSession ws;
                    int attackers = 0;
                    int defenders = 0;

                    if (!check(war_session_init(&ws, war, war_size, 0x84u, 0, 0),
                               "init 0x84 for AI wave sizing test")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_difficulty(&ws.sim, WAR_AI_HARD);
                    for (int t = 0; t < 965; t++) {
                        war_sim_tick(&ws.sim);
                    }
                    for (int k = 0; k < ws.sim.count; k++) {
                        const WarSimUnit *u = &ws.sim.units[k];

                        if (!u->active || u->owner != 1 || war_sim_is_building(u) ||
                            u->type == 2 || u->type == 3) {
                            continue;
                        }
                        if ((u->ai_flags & 1u) != 0) {
                            attackers++;
                        } else if (u->order == WAR_ORDER_IDLE) {
                            defenders++;
                        }
                    }
                    if (!check(attackers >= 1 && attackers <= 3 && defenders >= 3,
                               "AI opening wave sends small probe (1..3) and retains >=3 base defenders")) {
                        war_session_shutdown(&ws);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&ws);
                }

                /* 10s. Orc Mission 7 (0x84) & Abbey Mission 8 (0x86) Rescue + Victory */
                {
                    static WarSession o7;
                    static WarSession o8;
                    int garona_idx = -1;
                    int grunt_idx = -1;

                    if (!check(war_session_init(&o7, war, war_size, 0x84u, 0, 0) &&
                                   war_session_init(&o8, war, war_size, 0x86u, 0, 0),
                               "init Orc 0x84 and 0x86 for victory tests")) {
                        free(war);
                        return 1;
                    }
                    for (int k = 0; k < o7.sim.count; k++) {
                        if (o7.sim.units[k].active && o7.sim.units[k].owner == 1) {
                            o7.sim.units[k].active = 0;
                        }
                    }
                    if (!check(war_mission_check(&o7.mission, &o7.sim) == WAR_MISSION_VICTORY,
                               "Orc 0x84 triggers victory when all enemies eliminated")) {
                        war_session_shutdown(&o7);
                        war_session_shutdown(&o8);
                        free(war);
                        return 1;
                    }
                    for (int k = 0; k < o8.sim.count; k++) {
                        if (o8.sim.units[k].active && o8.sim.units[k].owner == 1) {
                            o8.sim.units[k].active = 0;
                        } else if (o8.sim.units[k].active && o8.sim.units[k].type == 0x12) {
                            garona_idx = k;
                        } else if (o8.sim.units[k].active && o8.sim.units[k].owner == 0 &&
                                   !war_sim_is_building(&o8.sim.units[k]) &&
                                   grunt_idx < 0) {
                            grunt_idx = k;
                        }
                    }
                    if (!check(o8.mission.objective_count == 1 &&
                                   garona_idx >= 0 && grunt_idx >= 0,
                               "Orc 0x86 parses objective_count=1 and locates Garona")) {
                        war_session_shutdown(&o7);
                        war_session_shutdown(&o8);
                        free(war);
                        return 1;
                    }
                    /* Walk player unit next to Garona to rescue her */
                    o8.sim.units[grunt_idx].tx = o8.sim.units[garona_idx].tx;
                    o8.sim.units[grunt_idx].ty = o8.sim.units[garona_idx].ty + 1;
                    war_sim_tick(&o8.sim);
                    /* Move rescued Garona onto exit zone (33, 58) */
                    o8.sim.units[garona_idx].tx = 33;
                    o8.sim.units[garona_idx].ty = 58;
                    if (!check(o8.sim.units[garona_idx].owner == 0 &&
                                   war_mission_check(&o8.mission, &o8.sim) ==
                                       WAR_MISSION_VICTORY,
                               "Orc 0x86 rescues Garona and triggers victory at exit zone")) {
                        war_session_shutdown(&o7);
                        war_session_shutdown(&o8);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&o7);
                    war_session_shutdown(&o8);
                }

                /* 10t. New Experience: Casts menu rename, custom Spec! class icons & Class(Spec) unit names */
                {
                    static WarSession cs;
                    static WarGameplay cg;
                    char ubuf[32];
                    char sbuf[128];
                    WarCommandButton train_btn = {0x0b, 'S', WAR_COMMAND_TRAIN, 9};
                    int all_custom_icons = 1;
                    int idx_spear = -1;
                    int idx_foot = -1;
                    uint16_t sel1[1];

                    for (uint8_t sp = 1; sp <= 3; sp++) {
                        if (!war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_WARRIOR, sp)) ||
                            !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_PALADIN, sp)) ||
                            !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_PRIEST, sp)) ||
                            !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_MAGE, sp))) {
                            all_custom_icons = 0;
                        }
                    }
                    if (!war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_WARLOCK, 1)) ||
                        !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_WARLOCK, 2)) ||
                        war_exp_spec_custom_icon(WAR_EXP_CLASS_WARLOCK, 3) != WAR_EXP_ICON_NONE ||
                        !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_WARLOCK_DEMO, 1)) ||
                        !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_HUNTER_MARKSMAN, 1)) ||
                        !war_exp_icon_rgb(war_exp_spec_custom_icon(WAR_EXP_CLASS_HUNTER_SURVIVAL, 1)) ||
                        !war_exp_icon_rgb(WAR_EXP_ICON_CASTS_MENU) ||
                        !war_exp_icon_rgb(WAR_EXP_ICON_SPEC_MENU)) {
                        all_custom_icons = 0;
                    }
                    for (int a = 1; a < WAR_EXP_AB_COUNT; a++) {
                        if (a == WAR_EXP_AB_SPEAR_THROW) {
                            continue;
                        }
                        if (!war_exp_icon_rgb(war_exp_ability_custom_icon((WarExpAbilityId)a))) {
                            all_custom_icons = 0;
                        }
                    }
                    war_exp_format_unit_name(0x09, 1, 0, ubuf, sizeof(ubuf));
                    int spear_ok = (strcmp(ubuf, "Hunter(Survival)") == 0);
                    war_exp_format_unit_name(0x08, 1, 0, ubuf, sizeof(ubuf));
                    int arch_ok = (strcmp(ubuf, "Hunter(Marksmanship)") == 0);
                    war_exp_format_unit_name(0x00, 0, 0, ubuf, sizeof(ubuf));
                    int foot_unspecced_ok = (strcmp(ubuf, "Warrior") == 0);
                    war_exp_format_unit_name(0x01, 2, 0, ubuf, sizeof(ubuf));
                    int grunt_fury_ok = (strcmp(ubuf, "Warrior(Fury)") == 0);
                    war_exp_format_unit_name(0x1a, 0, 1, ubuf, sizeof(ubuf));
                    int skel_ok = (strcmp(ubuf, "Warrior") == 0);
                    war_exp_format_unit_name(0x06, 3, 0, ubuf, sizeof(ubuf));
                    int pala_ret_ok = (strcmp(ubuf, "Paladin(Retribution)") == 0);
                    war_exp_format_unit_name(0x07, 0, 0, ubuf, sizeof(ubuf));
                    int raider_ok = (strcmp(ubuf, "Paladin") == 0);
                    war_exp_format_unit_name(0x0c, 2, 0, ubuf, sizeof(ubuf));
                    int cleric_disc_ok = (strcmp(ubuf, "Priest(Discipline)") == 0);
                    war_exp_format_unit_name(0x0a, 1, 0, ubuf, sizeof(ubuf));
                    int conj_frost_ok = (strcmp(ubuf, "Mage(Frost)") == 0);
                    war_exp_format_unit_name(0x0d, 1, 0, ubuf, sizeof(ubuf));
                    int necro_demo_ok = (strcmp(ubuf, "Warlock(Demonology)") == 0);
                    war_exp_format_unit_name(0x0b, 0, 0, ubuf, sizeof(ubuf));
                    int lock_unspecced_ok = (strcmp(ubuf, "Warlock") == 0);
                    war_exp_format_unit_name(0x0b, 1, 0, ubuf, sizeof(ubuf));
                    int lock_affl_ok = (strcmp(ubuf, "Warlock(Affliction)") == 0);
                    war_exp_format_unit_name(0x0b, 2, 0, ubuf, sizeof(ubuf));
                    int lock_dest_ok = (strcmp(ubuf, "Warlock(Destruction)") == 0);

                    WarCommandButton necro_train = {0x0d, 'T', WAR_COMMAND_TRAIN, 0x0d};
                    WarCommandButton arch_train = {0x0a, 'A', WAR_COMMAND_TRAIN, 8};
                    int non_nexp_untouched =
                        (strcmp(war_command_button_help_text_ex(&train_btn, 1, WAR_GAMEPLAY_NEW),
                                "train @1s@2pearman") == 0 &&
                         strcmp(war_command_button_help_text_ex(&arch_train, 0, WAR_GAMEPLAY_CLASSIC),
                                "train @1a@2rcher") == 0);

                    if (!check(strcmp(war_command_label(WAR_COMMAND_EXP_SKILLS_MENU), "CASTS") == 0 &&
                                   strstr(war_command_label_text(WAR_COMMAND_EXP_SKILLS_MENU), "casts") != NULL &&
                                   strcmp(war_command_button_help_text_ex(&train_btn, 1, WAR_GAMEPLAY_NEW_EXPERIENCE),
                                          "train Hunter(Survival) [@1S@2]") == 0 &&
                                   strcmp(war_command_button_help_text_ex(&necro_train, 1, WAR_GAMEPLAY_NEW_EXPERIENCE),
                                          "@1t@2rain Warlock(Demonology)") == 0 &&
                                   non_nexp_untouched &&
                                   all_custom_icons && spear_ok && arch_ok &&
                                   foot_unspecced_ok && grunt_fury_ok && skel_ok &&
                                   pala_ret_ok && raider_ok && cleric_disc_ok &&
                                   conj_frost_ok && necro_demo_ok &&
                                   lock_unspecced_ok && lock_affl_ok && lock_dest_ok,
                               "new experience: Casts label, custom Spec! RGB icons, all Class(Spec) names, train tooltips & NEW/CLASSIC isolation")) {
                        free(war);
                        return 1;
                    }

                    if (!check(war_session_init(&cs, war, war_size, 0x77u, 0, 0),
                               "init 0x77 for Cast hover & inline Spec! button test")) {
                        free(war);
                        return 1;
                    }
                    war_gameplay_enter(&cg, &cs, 1);
                    war_gameplay_set_gameplay_mode(&cg, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    for (int k = 0; k < cs.sim.count; k++) {
                        if (cs.sim.units[k].active && cs.sim.units[k].owner == 0 &&
                            cs.sim.units[k].type == 0x00 && idx_foot < 0) {
                            idx_foot = k;
                        }
                    }
                    if (idx_foot < 0) {
                        idx_foot = 0;
                        cs.sim.units[0].active = 1;
                        cs.sim.units[0].owner = 0;
                        cs.sim.units[0].type = 0x00;
                        cs.sim.units[0].hp = 60;
                        war_sim_init_exp_unit(&cs.sim, &cs.sim.units[0], 0);
                    }
                    idx_spear = 1;
                    cs.sim.units[idx_spear].active = 1;
                    cs.sim.units[idx_spear].owner = 0;
                    cs.sim.units[idx_spear].type = 0x09;
                    cs.sim.units[idx_spear].hp = 60;
                    war_sim_init_exp_unit(&cs.sim, &cs.sim.units[idx_spear], 0);

                    sel1[0] = (uint16_t)idx_foot;
                    war_sim_select(&cs.sim, sel1, 1);
                    {
                        SDL_Rect r5 = war_command_slot_rect(5);

                        cg.mouse_x = r5.x + r5.w / 2;
                        cg.mouse_y = r5.y + r5.h / 2;
                        war_gameplay_hud_status_text(&cg, sbuf, sizeof(sbuf),
                                                     NULL, NULL, NULL);
                    }
                    int cast_hover_ok = (strstr(sbuf, "CASTS / ABILITIES") != NULL);
                    int spec_btn_unspecced =
                        war_gameplay_hud_exp_spec_hit(&cg, 100, 144 + 50);
                    cs.sim.units[idx_foot].exp_spec = 2;
                    int spec_btn_specced =
                        war_gameplay_hud_exp_spec_hit(&cg, 100, 144 + 50);
                    sel1[0] = (uint16_t)idx_spear;
                    war_sim_select(&cs.sim, sel1, 1);
                    int spec_btn_spear =
                        war_gameplay_hud_exp_spec_hit(&cg, 100, 144 + 50);
                    if (!check(cast_hover_ok && spec_btn_unspecced == 1 &&
                                   spec_btn_specced == 0 && spec_btn_spear == 0,
                               "new experience: Casts status hover & inline SPEC! hit hides after spec pick")) {
                        war_gameplay_leave(&cg);
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                    /* Verify mini [A] toggle button inside Casts submenu (0x3c) */
                    cg.command_menu = 0x3c;
                    {
                        SDL_Rect r0 = war_command_slot_rect(0);
                        int ax = r0.x + 4 + 56 - 6;
                        int ay = r0.y + 4 + 6;
                        uint8_t before_ac = cs.sim.units[idx_spear].exp_autocast;
                        int hit_slot = war_gameplay_hud_exp_autocast_slot_at(&cg, ax, ay);
                        int clicked = war_gameplay_command_click(&cg, ax, ay);

                        war_packet_tick(&cs.packets, &cs.sim, 0);
                        if (!check(hit_slot == 0 && clicked == 1 &&
                                       cs.sim.units[idx_spear].exp_autocast ==
                                           (uint8_t)(before_ac ^ 1u),
                                   "new experience: mini [A] button on Casts slot toggles auto-cast")) {
                            war_gameplay_leave(&cg);
                            war_session_shutdown(&cs);
                            free(war);
                            return 1;
                        }
                    }
                    /* Verify Warlock (0x0b) has only 2 Specs (Affliction/Destruction) and Necrolyte (0x0d) is fixed Warlock(Demonology) */
                    {
                        const WarCommandCard *sp_card = war_command_card_ex(
                            0x3a, 0, 0, 1, WAR_GAMEPLAY_NEW_EXPERIENCE);
                        WarSimUnit wlk = cs.sim.units[idx_spear];
                        WarSimUnit nec = cs.sim.units[idx_spear];

                        wlk.type = 0x0b;
                        nec.type = 0x0d;
                        war_sim_init_exp_unit(&cs.sim, &wlk, 0);
                        war_sim_init_exp_unit(&cs.sim, &nec, 0);
                        int wlk_av1 = war_command_button_available(
                            &cs.sim, &wlk, 0x3a, &sp_card->buttons[0]);
                        int wlk_av2 = war_command_button_available(
                            &cs.sim, &wlk, 0x3a, &sp_card->buttons[1]);
                        int wlk_av3 = war_command_button_available(
                            &cs.sim, &wlk, 0x3a, &sp_card->buttons[2]);
                        int wlk_rej3 = !war_sim_unit_exp_pick_spec(&cs.sim, &wlk, 3);
                        int wlk_ok1 = war_sim_unit_exp_pick_spec(&cs.sim, &wlk, 1);
                        int nec_ok = (nec.exp_spec == 1 &&
                                      !war_sim_unit_exp_pick_spec(&cs.sim, &nec, 2) &&
                                      war_exp_ability_for_unit(0x0d, nec.exp_spec, 0, 1) == WAR_EXP_AB_CORRUPTION &&
                                      war_exp_ability_for_unit(0x0d, nec.exp_spec, 0, 2) == WAR_EXP_AB_RAISE_DEAD_EXP);

                        if (!check(wlk_av1 && wlk_av2 && !wlk_av3 &&
                                       wlk_rej3 && wlk_ok1 && nec_ok,
                                   "new experience: Warlock 2 specs (Affliction/Destruction) & Necrolyte fixed Warlock(Demonology)")) {
                            war_gameplay_leave(&cg);
                            war_session_shutdown(&cs);
                            free(war);
                            return 1;
                        }
                    }
                    war_gameplay_leave(&cg);
                    war_session_shutdown(&cs);
                }

                /* 10u. Singleplayer 4-slot Custom Game (1P + 3x AI): Random Map picks 4-start Forest/Swamp & initializes 4 owners */
                {
                    static WarSession sp4;
                    WarLanConfig cfg4;
                    int all_4_ok = 1;
                    int owner_seen[4] = {0, 0, 0, 0};

                    memset(&cfg4, 0, sizeof(cfg4));
                    for (int sl = 0; sl < 4; sl++) {
                        cfg4.active[sl] = 1;
                        cfg4.is_ai[sl] = (sl > 0) ? 1u : 0u;
                        cfg4.race[sl] = (uint8_t)(sl & 1);
                        cfg4.team[sl] = (uint8_t)sl;
                        cfg4.slot_diff[sl] = WAR_AI_EASY;
                    }
                    cfg4.army[0] = 2; /* 1 worker */
                    cfg4.army[1] = 2; /* 1 footman/grunt */
                    cfg4.map_group = 3;
                    cfg4.map_index = 1; /* Random Map */
                    cfg4.difficulty = WAR_AI_EASY;
                    for (uint32_t sd = 1; sd <= 30; sd++) {
                        unsigned int sc_id = war_lan_resolve_scenario(&cfg4, sd * 0x10001u);

                        if (sc_id < 0x95u || sc_id >= 0xa3u) {
                            all_4_ok = 0;
                        }
                    }
                    cfg4.map_group = 0;
                    cfg4.map_index = 0; /* Forest 1 (4 starts) */
                    cfg4.seed = 42u;
                    if (!check(all_4_ok &&
                                   war_session_init_lan(&sp4, war, war_size,
                                                        war_lan_resolve_scenario(&cfg4, cfg4.seed),
                                                        0, &cfg4, 0),
                               "new experience / custom: 4-slot SP Custom Game resolves 4-start maps & initializes offline session")) {
                        free(war);
                        return 1;
                    }
                    for (int k = 0; k < sp4.sim.count; k++) {
                        if (sp4.sim.units[k].active && sp4.sim.units[k].owner < 4) {
                            owner_seen[sp4.sim.units[k].owner] = 1;
                        }
                    }
                    if (!check(owner_seen[0] && owner_seen[1] &&
                                   owner_seen[2] && owner_seen[3] &&
                                   sp4.sim.ai_player_mask == 0x0eu &&
                                   !sp4.packets.lockstep_enabled,
                               "4-slot SP Custom Game spawns Player + AI 1 + AI 2 + AI 3 offline")) {
                        war_session_shutdown(&sp4);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&sp4);
                }
            }
            /* 10v. NewExp portrait spec mini-icon badge helper */
            {
                WarSimUnit u;

                memset(&u, 0, sizeof(u));
                u.active = 1;
                u.type = 0x00; /* Footman / Warrior */
                u.exp_spec = 1; /* Protection */
                if (!check(war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW, &u) == WAR_EXP_ICON_NONE &&
                           war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_CLASSIC, &u) == WAR_EXP_ICON_NONE &&
                           war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW_EXPERIENCE, &u) ==
                               WAR_EXP_ICON_WARRIOR_PROT,
                           "NewExp portrait spec badge resolves only in NewExp mode for specced Warrior(Prot)")) {
                    free(war);
                    return 1;
                }
                u.exp_spec = 2; /* Fury */
                if (!check(war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW_EXPERIENCE, &u) ==
                               WAR_EXP_ICON_WARRIOR_FURY,
                           "NewExp portrait spec badge distinguishes Warrior(Fury)")) {
                    free(war);
                    return 1;
                }
                u.exp_spec = 0; /* Unskilled */
                if (!check(war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW_EXPERIENCE, &u) ==
                               WAR_EXP_ICON_NONE,
                           "NewExp portrait spec badge hidden when unit has not skilled a spec")) {
                    free(war);
                    return 1;
                }
                u.type = 0x1a; /* Skeleton */
                u.exp_is_skeleton = 1;
                u.exp_spec = 1;
                if (!check(war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW_EXPERIENCE, &u) ==
                               WAR_EXP_ICON_NONE,
                           "NewExp portrait spec badge hidden for Skeleton")) {
                    free(war);
                    return 1;
                }
                u.exp_is_skeleton = 0;
                u.type = 0x08; /* Archer (fixed Marksmanship) */
                u.exp_spec = 1;
                if (!check(war_gameplay_hud_exp_portrait_spec_icon(
                               WAR_GAMEPLAY_NEW_EXPERIENCE, &u) ==
                               WAR_EXP_ICON_NONE,
                           "NewExp portrait spec badge hidden for fixed-spec units")) {
                    free(war);
                    return 1;
                }
            }
            /* 10w. Shield bar info, conquest pre-specs, healing fixes, Skirmish building damage & Skirmish AI */
            {
                static WarSim s;
                uint16_t sh_cur = 0;
                uint16_t sh_max = 0;
                int sh_kind = -1;

                /* 1) Shield bar info helper */
                war_sim_init(&s, 77u);
                war_sim_set_gameplay_new(&s, WAR_GAMEPLAY_NEW_EXPERIENCE);
                s.count = 3;
                /* Priest (Disc = 2) */
                s.units[0].active = 1; s.units[0].owner = 0; s.units[0].type = 0x0c;
                s.units[0].hp = 40; s.units[0].tx = 10; s.units[0].ty = 10;
                s.units[0].px = 10 * 16; s.units[0].py = 10 * 16;
                war_sim_init_exp_unit(&s, &s.units[0], 0);
                war_sim_award_xp(&s, &s.units[0], WAR_EXP_XP_RANK3);
                war_sim_unit_exp_pick_spec(&s, &s.units[0], 2);
                s.units[0].mana = 100;
                /* Ally Footman */
                s.units[1].active = 1; s.units[1].owner = 0; s.units[1].type = 0x00;
                s.units[1].hp = 30; s.units[1].tx = 12; s.units[1].ty = 10;
                s.units[1].px = 12 * 16; s.units[1].py = 10 * 16;
                war_sim_init_exp_unit(&s, &s.units[1], 0);
                /* Enemy Grunt */
                s.units[2].active = 1; s.units[2].owner = 1; s.units[2].type = 0x01;
                s.units[2].hp = 60; s.units[2].tx = 13; s.units[2].ty = 10;
                s.units[2].px = 13 * 16; s.units[2].py = 10 * 16;
                war_sim_init_exp_unit(&s, &s.units[2], 0);

                if (!check(war_sim_unit_shield_info(&s, &s.units[1], &sh_cur,
                                                    &sh_max, &sh_kind) == 0,
                           "unshielded unit has no shield bar")) {
                    free(war);
                    return 1;
                }
                if (!check(war_sim_unit_exp_cast(&s, &s.units[0], 1, 12, 10, 2) &&
                           war_sim_unit_shield_info(&s, &s.units[1], &sh_cur,
                                                    &sh_max, &sh_kind) == 1 &&
                           sh_kind == 1 && sh_cur == 45 && sh_max == 45,
                           "PW: Shield activates dedicated shield bar (45/45)")) {
                    free(war);
                    return 1;
                }
                /* Full-HP heal guard & Holy Priest autocast priority */
                war_sim_init(&s, 88u);
                war_sim_set_gameplay_new(&s, WAR_GAMEPLAY_NEW_EXPERIENCE);
                s.count = 2;
                s.units[0].active = 1; s.units[0].owner = 0; s.units[0].type = 0x0c;
                s.units[0].hp = 40; s.units[0].tx = 10; s.units[0].ty = 10;
                s.units[0].px = 10 * 16; s.units[0].py = 10 * 16;
                war_sim_init_exp_unit(&s, &s.units[0], 0);
                war_sim_award_xp(&s, &s.units[0], WAR_EXP_XP_RANK3);
                war_sim_unit_exp_pick_spec(&s, &s.units[0], 1); /* Holy */
                s.units[0].mana = 100;
                s.units[1].active = 1; s.units[1].owner = 0; s.units[1].type = 0x00;
                s.units[1].hp = 60; s.units[1].tx = 15; s.units[1].ty = 10; /* dist 5 */
                s.units[1].px = 15 * 16; s.units[1].py = 10 * 16;
                war_sim_init_exp_unit(&s, &s.units[1], 0);
                if (!check(!war_sim_unit_exp_cast(&s, &s.units[0], 0, 15, 10, 2) &&
                           s.units[0].mana == 100,
                           "manual heal on full-HP target does not waste mana")) {
                    free(war);
                    return 1;
                }
                s.units[1].hp = 50; /* -10 HP at range 5 -> prefers Lesser Heal (15m), not Prayer (45m) */
                for (int t = 0; t < 16; t++) {
                    war_sim_tick(&s);
                }
                if (!check(s.units[1].hp == 60 && s.units[0].exp_cd[0] > 0 &&
                               s.units[0].exp_cd[1] == 0 &&
                               s.units[0].exp_cd[2] == 0 &&
                               s.units[0].mana >= 85,
                           "auto-heal picks mana-efficient Lesser Heal at range 5")) {
                    free(war);
                    return 1;
                }

                /* 2) Conquest mission pre-assigned AI/enemy specs even on EASY */
                {
                    static WarSession cs;
                    int ai_spec_units = 0;
                    int p0_specced = 0;

                    if (!check(war_session_init(&cs, war, war_size, 0x7au, 0, 0),
                               "init conquest 0x7a for pre-spec test")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_difficulty(&cs.sim, WAR_AI_EASY);
                    war_sim_set_gameplay_new(&cs.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    for (int k = 0; k < cs.sim.count; k++) {
                        const WarSimUnit *cu = &cs.sim.units[k];
                        WarExpClass cls;

                        if (!cu->active || war_sim_is_building(cu) ||
                            cu->exp_is_skeleton || cu->type == 0x1a) {
                            continue;
                        }
                        cls = war_exp_class_for_type(cu->type);
                        if (!war_exp_class_has_spec_choice(cls)) {
                            continue;
                        }
                        if (cu->owner >= 1 && cu->owner <= 3 && cu->exp_spec != 0) {
                            ai_spec_units++;
                        } else if (cu->owner == 0 && cu->exp_spec != 0) {
                            p0_specced++;
                        }
                    }
                    if (!check(ai_spec_units > 0 && p0_specced == 0,
                               "conquest mission pre-assigns AI/enemy specs while leaving player specs open")) {
                        war_session_shutdown(&cs);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&cs);
                }

                /* 3) Skirmish building damage boost vs campaign */
                {
                    uint16_t camp_left = 0;
                    uint16_t skir_left = 0;

                    for (int mode = 0; mode < 2; mode++) {
                        uint16_t sel0[1] = {0};

                        war_sim_init(&s, 99u);
                        s.lan_mode = (uint8_t)mode;
                        s.count = 2;
                        s.units[0].active = 1; s.units[0].owner = 0; s.units[0].type = 0x00;
                        s.units[0].hp = 60; s.units[0].tx = 10; s.units[0].ty = 13;
                        s.units[0].px = 10 * 16; s.units[0].py = 13 * 16;
                        s.units[1].active = 1; s.units[1].owner = 1; s.units[1].type = 0x28;
                        s.units[1].hp = 2500; s.units[1].tx = 10; s.units[1].ty = 10;
                        s.units[1].px = 10 * 16; s.units[1].py = 10 * 16;
                        war_sim_select(&s, sel0, 1);
                        war_sim_order(&s, 10, 10, 2, WAR_ORDER_ATTACK);
                        for (int t = 0; t < 35; t++) {
                            war_sim_tick(&s);
                        }
                        if (mode == 0) {
                            camp_left = s.units[1].hp;
                        } else {
                            skir_left = s.units[1].hp;
                        }
                    }
                    if (!check((2500u - skir_left) > (2500u - camp_left) * 2u,
                               "Skirmish (lan_mode) deals >2x damage to buildings vs campaign")) {
                        free(war);
                        return 1;
                    }
                }

                /* 4) Skirmish AI buildup (0x96 Forest) & Dungeon fast attack (0xa3) */
                {
                    static WarSession sk;
                    WarLanConfig lcfg;
                    int wrk = 0;
                    int cbt = 0;
                    int rax = 0;
                    int dng_act = 0;

                    memset(&lcfg, 0, sizeof(lcfg));
                    for (int si = 0; si < 3; si++) {
                        lcfg.active[si] = 1;
                        lcfg.is_ai[si] = (uint8_t)(si > 0);
                        lcfg.race[si] = (uint8_t)(si & 1);
                        lcfg.team[si] = (uint8_t)si;
                        lcfg.slot_diff[si] = WAR_AI_HARD;
                    }
                    lcfg.difficulty = WAR_AI_HARD;
                    for (int r = 0; r < 7; r++) {
                        lcfg.army[r] = 1;
                    }
                    lcfg.seed = 42u;
                    if (!check(war_session_init_lan(&sk, war, war_size, 0x96u,
                                                    0, &lcfg, 1),
                               "init 0x96 for Skirmish AI test")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&sk.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    for (int t = 0; t < 4500; t++) {
                        war_sim_tick(&sk.sim);
                        war_ai_tick(&sk.sim);
                    }
                    for (int k = 0; k < sk.sim.count; k++) {
                        const WarSimUnit *u = &sk.sim.units[k];

                        if (!u->active || u->owner != 1) {
                            continue;
                        }
                        if (u->type == 2 || u->type == 3) {
                            wrk++;
                        } else if (!war_sim_is_building(u) && u->type < 0x20) {
                            cbt++;
                        } else if (u->type == 0x22 || u->type == 0x23) {
                            rax++;
                        }
                    }
                    war_session_shutdown(&sk);
                    if (!check(rax >= 1 && wrk >= 3 && cbt >= 1,
                               "Skirmish AI builds Barracks, economy & combat units on 0x96")) {
                        free(war);
                        return 1;
                    }

                    lcfg.army[1] = 3;
                    if (!check(war_session_init_lan(&sk, war, war_size, 0xa3u,
                                                    0, &lcfg, 1),
                               "init 0xa3 for Dungeon AI wave test")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&sk.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    for (int t = 0; t < 260; t++) {
                        war_sim_tick(&sk.sim);
                        war_ai_tick(&sk.sim);
                    }
                    for (int k = 0; k < sk.sim.count; k++) {
                        const WarSimUnit *u = &sk.sim.units[k];

                        if (u->active && u->owner == 1 &&
                            !war_sim_is_building(u) && u->type < 0x20 &&
                            u->type != 2 && u->type != 3 &&
                            u->order != WAR_ORDER_IDLE) {
                            dng_act++;
                        }
                    }
                    war_session_shutdown(&sk);
                    if (!check(dng_act >= 2,
                               "Dungeon Skirmish AI activates combat waves promptly")) {
                        free(war);
                        return 1;
                    }
                }

                /* 10x. Co-op Orc M11 (0x8c) allies AI owners 1..3 & hides enemy fights/FX under fog */
                {
                    static WarSession m11;
                    static WarSession m11_loaded;
                    static uint8_t m11_blob[65536];
                    size_t m11_blob_len = 0;
                    int infight = 0;
                    int fog_leaked = 0;
                    int found_o1 = -1;
                    int found_o2 = -1;

                    if (!check(war_session_init_coop(&m11, war, war_size, 0x8cu,
                                                     0, 777u, WAR_AI_HARD, 1),
                               "init Co-op Orc M11 (0x8c)")) {
                        free(war);
                        return 1;
                    }
                    war_sim_set_gameplay_new(&m11.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                    if (!check(war_sim_are_allies(&m11.sim, 1, 2) &&
                                   war_sim_are_allies(&m11.sim, 1, 3) &&
                                   !war_sim_are_allies(&m11.sim, 0, 1) &&
                                   !war_sim_are_allies(&m11.sim, 0, 2),
                               "Co-op campaign allies AI owners 1..3 against player 0")) {
                        war_session_shutdown(&m11);
                        free(war);
                        return 1;
                    }
                    for (int k = 0; k < m11.sim.count; k++) {
                        if (m11.sim.units[k].active &&
                            !war_sim_is_building(&m11.sim.units[k]) &&
                            m11.sim.units[k].type != 2 &&
                            m11.sim.units[k].type != 3) {
                            if (m11.sim.units[k].owner == 1 && found_o1 < 0) {
                                found_o1 = k;
                            } else if (m11.sim.units[k].owner == 2 && found_o2 < 0) {
                                found_o2 = k;
                            }
                        }
                    }
                    if (found_o1 >= 0 && found_o2 >= 0) {
                        /* Place an owner 1 & owner 2 combat unit adjacent in fog to prove they never fight */
                        m11.sim.units[found_o1].tx = 30;
                        m11.sim.units[found_o1].ty = 15;
                        m11.sim.units[found_o1].px = 30 * 16;
                        m11.sim.units[found_o1].py = 15 * 16;
                        m11.sim.units[found_o2].tx = 31;
                        m11.sim.units[found_o2].ty = 15;
                        m11.sim.units[found_o2].px = 31 * 16;
                        m11.sim.units[found_o2].py = 15 * 16;
                        uint16_t hp1_before = m11.sim.units[found_o1].hp;
                        uint16_t hp2_before = m11.sim.units[found_o2].hp;
                        for (int t = 0; t < 160; t++) {
                            war_sim_tick(&m11.sim);
                            war_ai_tick(&m11.sim);
                            war_fog_rebuild(&m11.fog, &m11.sim, 0, 0);
                            if (m11.sim.units[found_o1].target_ref == (uint16_t)(found_o2 + 1) ||
                                m11.sim.units[found_o2].target_ref == (uint16_t)(found_o1 + 1)) {
                                infight = 1;
                            }
                        }
                        if (m11.sim.units[found_o1].hp < hp1_before ||
                            m11.sim.units[found_o2].hp < hp2_before) {
                            infight = 1;
                        }
                        if (war_fog_in_sight(&m11.fog, 30, 15) ||
                            war_fog_visible(&m11.fog, 30, 15, 0) ||
                            war_fog_in_sight(&m11.fog, 31, 15) ||
                            war_fog_visible(&m11.fog, 31, 15, 0)) {
                            fog_leaked = 1;
                        }
                    } else {
                        infight = 1;
                    }
                    if (!check(!infight && !fog_leaked,
                               "Co-op Orc M11 NewExp: human AI factions 1 & 2 do not fight each other and stay hidden under fog")) {
                        war_session_shutdown(&m11);
                        free(war);
                        return 1;
                    }
                    m11_blob_len = war_save_serialize(&m11, m11_blob, sizeof(m11_blob));
                    if (!check(m11_blob_len > 0 &&
                                   war_save_deserialize(&m11_loaded, war, war_size,
                                                        m11_blob, m11_blob_len) &&
                                   war_sim_are_allies(&m11_loaded.sim, 1, 2) &&
                                   war_sim_are_allies(&m11_loaded.sim, 1, 3),
                               "Co-op Orc M11 save/load preserves AI team alliance")) {
                        war_session_shutdown(&m11);
                        war_session_shutdown(&m11_loaded);
                        free(war);
                        return 1;
                    }
                    war_session_shutdown(&m11_loaded);

                    /* Fog isolation: enemy-vs-enemy combat, NewExp self/enemy casts, hazards & projectiles do not leak under fog */
                    {
                        static WarSession fs;
                        static WarGameplay fgp;
                        SDL_Surface *surf;
                        SDL_Renderer *sren;
                        uint16_t esel[1] = {1};
                        int non_black = 0;

                        if (!check(war_session_init(&fs, war, war_size, 0x77u, 0, 0),
                                   "init 0x77 for fog isolation test")) {
                            war_session_shutdown(&m11);
                            free(war);
                            return 1;
                        }
                        fs.sim.ai_enabled = 0;
                        fs.sim.team[1] = 1;
                        fs.sim.team[2] = 2; /* skirmish-style hostile enemies 1 vs 2 */
                        fs.sim.count = 3;
                        /* Owner 0 unit far away at (5,5) */
                        memset(&fs.sim.units[0], 0, sizeof(fs.sim.units[0]));
                        fs.sim.units[0].active = 1; fs.sim.units[0].owner = 0;
                        fs.sim.units[0].type = 0x00; fs.sim.units[0].hp = 60;
                        fs.sim.units[0].tx = 5; fs.sim.units[0].ty = 5;
                        fs.sim.units[0].px = 5 * 16; fs.sim.units[0].py = 5 * 16;
                        /* Owner 1 Archer at (40,40) */
                        memset(&fs.sim.units[1], 0, sizeof(fs.sim.units[1]));
                        fs.sim.units[1].active = 1; fs.sim.units[1].owner = 1;
                        fs.sim.units[1].type = 0x08; fs.sim.units[1].hp = 40;
                        fs.sim.units[1].tx = 40; fs.sim.units[1].ty = 40;
                        fs.sim.units[1].px = 40 * 16; fs.sim.units[1].py = 40 * 16;
                        /* Owner 2 Footman at (42,40) */
                        memset(&fs.sim.units[2], 0, sizeof(fs.sim.units[2]));
                        fs.sim.units[2].active = 1; fs.sim.units[2].owner = 2;
                        fs.sim.units[2].type = 0x00; fs.sim.units[2].hp = 60;
                        fs.sim.units[2].tx = 42; fs.sim.units[2].ty = 40;
                        fs.sim.units[2].px = 42 * 16; fs.sim.units[2].py = 40 * 16;
                        war_sim_set_gameplay_new(&fs.sim, WAR_GAMEPLAY_NEW_EXPERIENCE);
                        fs.sim.units[1].mana = 100;
                        for (int k = 0; k < WAR_FOG_MAP_SIZE; k++) {
                            fs.fog.map[k] = 0x0a0au;
                        }
                        war_fog_rebuild(&fs.fog, &fs.sim, 0, 0);

                        war_sim_select(&fs.sim, esel, 1);
                        war_sim_order(&fs.sim, 42, 40, 3, WAR_ORDER_ATTACK);
                        war_sim_unit_exp_cast(&fs.sim, &fs.sim.units[1], 0, 42, 40, 3);
                        for (int t = 0; t < 5; t++) {
                            war_sim_tick(&fs.sim);
                        }
                        /* Also spawn a Blizzard hazard at (41,40) in fog */
                        fs.sim.hazards[0].active = 1;
                        fs.sim.hazards[0].kind = WAR_HAZARD_BLIZZARD;
                        fs.sim.hazards[0].owner = 1;
                        fs.sim.hazards[0].tx = 41;
                        fs.sim.hazards[0].ty = 40;
                        fs.sim.hazards[0].ticks = 60;
                        war_fog_rebuild(&fs.fog, &fs.sim, 0, 0);

                        if (!check(!war_fog_in_sight(&fs.fog, 40, 40) &&
                                       !war_fog_visible(&fs.fog, 40, 40, 0) &&
                                       !war_fog_in_sight(&fs.fog, 42, 40),
                                   "enemy-vs-enemy combat & casts under fog do not uncover player fog")) {
                            war_session_shutdown(&fs);
                            war_session_shutdown(&m11);
                            free(war);
                            return 1;
                        }
                        war_gameplay_enter(&fgp, &fs, 1);
                        war_session_center_on_tile(&fs, 41, 40);
                        surf = SDL_CreateRGBSurfaceWithFormat(
                            0, 640, 400, 32, SDL_PIXELFORMAT_ARGB8888);
                        sren = surf ? SDL_CreateSoftwareRenderer(surf) : NULL;
                        if (surf && sren) {
                            const uint32_t *pix = (const uint32_t *)surf->pixels;
                            int total = 640 * 400;

                            SDL_SetRenderDrawColor(sren, 0, 0, 0, 255);
                            SDL_RenderClear(sren);
                            war_gameplay_units_render_scaled(sren, &fgp, 144, 24, 2);
                            for (int p = 0; p < total; p++) {
                                if ((pix[p] & 0x00ffffffu) != 0u) {
                                    non_black++;
                                }
                            }
                        }
                        if (sren) {
                            war_graphics_invalidate_renderer(sren);
                            war_terrain_invalidate_renderer(sren);
                            war_fog_invalidate_renderer(sren);
                            war_hud_invalidate_renderer(sren);
                            war_gameplay_hud_invalidate_renderer(sren);
                            SDL_DestroyRenderer(sren);
                        }
                        if (surf) {
                            SDL_FreeSurface(surf);
                        }
                        war_gameplay_leave(&fgp);
                        war_session_shutdown(&fs);
                        if (!check(non_black == 0,
                                   "projectiles, FX & hazards under fog render 0 pixels")) {
                            war_session_shutdown(&m11);
                            free(war);
                            return 1;
                        }
                    }
                    war_session_shutdown(&m11);
                }

                /* 10y. M11 forest spawn, wall siege-only & AI siege, wall demolish ground, pathing stability, gold mine inside/facing */
                {
                    /* 1) Orc M11 (0x8c) starting mobile units are never trapped in forest and can move out */
                    static WarSession o11;
                    int any_blocked_spawn = 0;
                    int warlock_idx = -1;

                    if (!check(war_session_init_coop(&o11, war, war_size, 0x8cu,
                                                     0, 555u, WAR_AI_HARD, 1),
                               "init 0x8c for starting unit forest check")) {
                        free(war);
                        return 1;
                    }
                    for (int k = 0; k < o11.sim.count; k++) {
                        const WarSimUnit *u = &o11.sim.units[k];

                        if (!u->active || war_sim_is_building(u) ||
                            u->type == WAR_SIM_CORPSE_TYPE) {
                            continue;
                        }
                        if ((o11.terrain.flags[u->ty * WAR_MAP_SIZE + u->tx] &
                             0x03ccu) != 0) {
                            any_blocked_spawn = 1;
                        }
                        if (u->owner == 0 && u->type == 0x0bu && warlock_idx < 0) {
                            warlock_idx = k;
                        }
                    }
                    if (warlock_idx >= 0) {
                        uint16_t wsel[1] = {(uint16_t)warlock_idx};

                        war_sim_select(&o11.sim, wsel, 1);
                        war_sim_order(&o11.sim, 34, 55, 0, WAR_ORDER_MOVE);
                        for (int t = 0; t < 160; t++) {
                            war_sim_tick(&o11.sim);
                        }
                    }
                    if (!check(!any_blocked_spawn && warlock_idx >= 0 &&
                                   o11.sim.units[warlock_idx].tx == 34 &&
                                   o11.sim.units[warlock_idx].ty == 55,
                               "Orc M11 starting units spawn outside forest and move freely")) {
                        war_session_shutdown(&o11);
                        free(war);
                        return 1;
                    }

                    /* 2) Wall demolish on both clear ground and chopped-tree tiles never produces tile 0 (black) */
                    {
                        int tree_x = -1;
                        int tree_y = -1;
                        int clear_x = -1;
                        int clear_y = -1;

                        for (int ty = 1; ty < 63; ty++) {
                            for (int tx = 1; tx < 63; tx++) {
                                uint16_t fl = o11.terrain.flags[ty * WAR_MAP_SIZE + tx];

                                if (tree_x < 0 && (fl & 0x0080u) != 0 &&
                                    war_terrain_is_tree(&o11.terrain, tx, ty)) {
                                    tree_x = tx;
                                    tree_y = ty;
                                }
                                if (clear_x < 0 && fl == 0 &&
                                    o11.terrain.tiles[ty * WAR_MAP_SIZE + tx] != 0) {
                                    clear_x = tx;
                                    clear_y = ty;
                                }
                            }
                        }
                        int wall_demolish_ok = 0;
                        if (tree_x >= 0 && clear_x >= 0) {
                            war_terrain_chop_tree(&o11.terrain, tree_x, tree_y);
                            o11.terrain.flags[tree_y * WAR_MAP_SIZE + tree_x] &=
                                (uint16_t)~0x0080u;
                            war_terrain_place_wall(&o11.terrain, tree_x, tree_y);
                            war_terrain_place_wall(&o11.terrain, clear_x, clear_y);
                            war_terrain_remove_road_or_wall(&o11.terrain, tree_x,
                                                            tree_y);
                            war_terrain_remove_road_or_wall(&o11.terrain,
                                                            clear_x, clear_y);
                            wall_demolish_ok =
                                ((o11.terrain.tiles[tree_y * WAR_MAP_SIZE + tree_x] &
                                  0x7ffu) != 0) &&
                                ((o11.terrain.flags[tree_y * WAR_MAP_SIZE + tree_x] &
                                  0x03ffu) == 0) &&
                                ((o11.terrain.tiles[clear_y * WAR_MAP_SIZE + clear_x] &
                                  0x7ffu) != 0) &&
                                ((o11.terrain.flags[clear_y * WAR_MAP_SIZE + clear_x] &
                                  0x03ffu) == 0);
                        }
                        if (!check(wall_demolish_ok,
                                   "demolishing wall on chopped tree or ground restores non-black tile")) {
                            war_session_shutdown(&o11);
                            free(war);
                            return 1;
                        }
                    }
                    war_session_shutdown(&o11);

                    /* 3) AI builds Catapults against walls on EASY/NORMAL/HARD, NOT on CLASSIC */
                    for (int ci = 0; ci < 2; ci++) {
                        static WarSession ws;
                        uint8_t diff = (ci == 0) ? WAR_AI_CLASSIC : WAR_AI_MEDIUM;
                        int ai_siege = 0;

                        if (!check(war_session_init(&ws, war, war_size, 0x77u,
                                                    0, 0),
                                   "init 0x77 for AI wall siege test")) {
                            free(war);
                            return 1;
                        }
                        war_sim_set_ai_enabled(&ws.sim, 1);
                        war_sim_set_difficulty(&ws.sim, diff);
                        /* Give AI (owner 1) a Town Hall, Barracks, Farm, Lumber Mill, Blacksmith + Gold/Lumber */
                        ws.sim.count = 6;
                        memset(ws.sim.units, 0, sizeof(ws.sim.units[0]) * 6);
                        /* Player 0 Town Hall + Wall at (12, 10) */
                        ws.sim.units[0].active = 1; ws.sim.units[0].owner = 0;
                        ws.sim.units[0].type = 0x28; ws.sim.units[0].hp = 1200;
                        ws.sim.units[0].tx = 10; ws.sim.units[0].ty = 10;
                        ws.sim.units[0].px = 10 * 16; ws.sim.units[0].py = 10 * 16;
                        war_terrain_place_wall(&ws.terrain, 14, 10);
                        ws.sim.wall_owner[10 * WAR_MAP_SIZE + 14] = 1u; /* owner 0 wall */
                        /* AI 1 base at (40, 40) */
                        ws.sim.units[1].active = 1; ws.sim.units[1].owner = 1;
                        ws.sim.units[1].type = 0x29; ws.sim.units[1].hp = 1200;
                        ws.sim.units[1].tx = 40; ws.sim.units[1].ty = 40;
                        ws.sim.units[1].px = 40 * 16; ws.sim.units[1].py = 40 * 16;
                        ws.sim.units[1].gold = 4000;
                        ws.sim.lumber[1] = 2000;
                        ws.sim.units[2].active = 1; ws.sim.units[2].owner = 1;
                        ws.sim.units[2].type = 0x23; ws.sim.units[2].hp = 800;
                        ws.sim.units[2].tx = 44; ws.sim.units[2].ty = 40;
                        ws.sim.units[2].px = 44 * 16; ws.sim.units[2].py = 40 * 16;
                        ws.sim.units[3].active = 1; ws.sim.units[3].owner = 1;
                        ws.sim.units[3].type = 0x2b; ws.sim.units[3].hp = 600;
                        ws.sim.units[3].tx = 40; ws.sim.units[3].ty = 44;
                        ws.sim.units[3].px = 40 * 16; ws.sim.units[3].py = 44 * 16;
                        ws.sim.units[4].active = 1; ws.sim.units[4].owner = 1;
                        ws.sim.units[4].type = 0x2f; ws.sim.units[4].hp = 775;
                        ws.sim.units[4].tx = 44; ws.sim.units[4].ty = 44;
                        ws.sim.units[4].px = 44 * 16; ws.sim.units[4].py = 44 * 16;
                        ws.sim.units[5].active = 1; ws.sim.units[5].owner = 1;
                        ws.sim.units[5].type = 0x21; ws.sim.units[5].hp = 400;
                        ws.sim.units[5].tx = 38; ws.sim.units[5].ty = 40;
                        ws.sim.units[5].px = 38 * 16; ws.sim.units[5].py = 40 * 16;
                        for (int t = 0; t < 400; t++) {
                            war_sim_tick(&ws.sim);
                        }
                        for (int k = 0; k < ws.sim.count; k++) {
                            const WarSimUnit *u = &ws.sim.units[k];

                            if (u->active && u->owner == 1 &&
                                (war_sim_is_siege(u->type) ||
                                 (u->train_queued &&
                                  war_sim_is_siege(u->train_type)))) {
                                ai_siege++;
                            }
                        }
                        war_session_shutdown(&ws);
                        if (ci == 0) {
                            if (!check(ai_siege == 0,
                                       "CLASSIC AI does not produce extra siege for enemy walls")) {
                                free(war);
                                return 1;
                            }
                        } else {
                            if (!check(ai_siege >= 1,
                                       "NORMAL AI produces siege weapons when enemy has walls")) {
                                free(war);
                                return 1;
                            }
                        }
                    }

                    /* 4) 12-unit squad moves cleanly without wandering backwards ("Wuseln") */
                    {
                        static WarSim sq;
                        uint16_t ssel[12];
                        int regressed = 0;
                        int arrived = 1;

                        war_sim_init(&sq, 333u);
                        sq.count = 12;
                        for (int k = 0; k < 12; k++) {
                            sq.units[k].active = 1;
                            sq.units[k].owner = 0;
                            sq.units[k].type = (k >= 8) ? 8u : 0u;
                            sq.units[k].hp = 60;
                            sq.units[k].tx = (int16_t)(10 + (k % 4));
                            sq.units[k].ty = (int16_t)(20 + (k / 4));
                            sq.units[k].px = sq.units[k].tx * 16;
                            sq.units[k].py = sq.units[k].ty * 16;
                            ssel[k] = (uint16_t)k;
                        }
                        war_sim_select(&sq, ssel, 12);
                        war_sim_order(&sq, 30, 21, 0, WAR_ORDER_MOVE);
                        for (int t = 0; t < 480; t++) {
                            war_sim_tick(&sq);
                            for (int k = 0; k < 12; k++) {
                                if (sq.units[k].tx < 9) {
                                    regressed = 1;
                                }
                            }
                        }
                        for (int k = 0; k < 12; k++) {
                            if (sq.units[k].tx < 26 || sq.units[k].tx > 34 ||
                                sq.units[k].ty < 16 || sq.units[k].ty > 25) {
                                arrived = 0;
                            }
                        }
                        if (!check(!regressed && arrived,
                                   "12-unit mixed squad marches cleanly without wandering backwards")) {
                            free(war);
                            return 1;
                        }
                    }

                    /* 5) Gold mining: active worker hides inside mine (no chop anim) & queued worker faces mine */
                    {
                        static WarSession gs;
                        static WarGameplay gg;
                        uint16_t wsel[2] = {0, 1};
                        int saw_inside_clean = 0;
                        int saw_queued_facing_mine = 0;

                        if (!check(war_session_init(&gs, war, war_size, 0x77u,
                                                    0, 0),
                                   "init 0x77 for gold mine inside/facing test")) {
                            free(war);
                            return 1;
                        }
                        gs.sim.ai_enabled = 0;
                        memset(gs.terrain.flags, 0, sizeof(gs.terrain.flags));
                        gs.sim.count = 4;
                        memset(gs.sim.units, 0, sizeof(gs.sim.units[0]) * 4);
                        gs.sim.units[0].active = 1; gs.sim.units[0].owner = 0;
                        gs.sim.units[0].type = 2; gs.sim.units[0].hp = 40;
                        gs.sim.units[0].tx = 11; gs.sim.units[0].ty = 13;
                        gs.sim.units[0].px = 11 * 16; gs.sim.units[0].py = 13 * 16;
                        gs.sim.units[1].active = 1; gs.sim.units[1].owner = 0;
                        gs.sim.units[1].type = 2; gs.sim.units[1].hp = 40;
                        gs.sim.units[1].tx = 11; gs.sim.units[1].ty = 15;
                        gs.sim.units[1].px = 11 * 16; gs.sim.units[1].py = 15 * 16;
                        gs.sim.units[2].active = 1; gs.sim.units[2].owner = 0;
                        gs.sim.units[2].type = WAR_SIM_TOWN_HALL_TYPE;
                        gs.sim.units[2].hp = 1200;
                        gs.sim.units[2].tx = 4; gs.sim.units[2].ty = 10;
                        gs.sim.units[2].px = 4 * 16; gs.sim.units[2].py = 10 * 16;
                        gs.sim.units[3].active = 1; gs.sim.units[3].owner = 4;
                        gs.sim.units[3].type = WAR_SIM_GOLD_MINE_TYPE;
                        gs.sim.units[3].hp = 25500;
                        gs.sim.units[3].gold = 5000;
                        gs.sim.units[3].tx = 10; gs.sim.units[3].ty = 10;
                        gs.sim.units[3].px = 10 * 16; gs.sim.units[3].py = 10 * 16;
                        war_gameplay_enter(&gg, &gs, 1);
                        war_session_center_on_tile(&gs, 11, 13);
                        war_fog_rebuild(&gs.fog, &gs.sim, 0, 0);
                        war_sim_select(&gs.sim, wsel, 2);
                        war_sim_order(&gs.sim, 10, 10, 4, WAR_ORDER_HARVEST);
                        for (int t = 0; t < 45; t++) {
                            war_sim_tick(&gs.sim);
                            if (gs.sim.units[0].inside_mine &&
                                gs.sim.units[0].frame == 0 &&
                                !war_gameplay_unit_visible(&gg,
                                                           &gs.sim.units[0])) {
                                saw_inside_clean = 1;
                            }
                            if (gs.sim.units[0].inside_mine &&
                                gs.sim.units[1].order == WAR_ORDER_HARVEST &&
                                (gs.sim.units[1].facing == 0 ||
                                 gs.sim.units[1].facing == 1 ||
                                 gs.sim.units[1].facing == 7) &&
                                gs.sim.units[1].frame == 0) {
                                saw_queued_facing_mine = 1;
                            }
                        }
                        war_gameplay_leave(&gg);
                        war_session_shutdown(&gs);
                        if (!check(saw_inside_clean && saw_queued_facing_mine,
                                   "gold miner enters mine without chop anim & queued worker faces mine")) {
                            free(war);
                            return 1;
                        }
                    }
                }
            }
        }
        free(war);
    }

    /* 11. BYOA Installer tests (SHA-256, LZSS encode, source probe, dry-run, install, re-import) */
    {
        uint8_t h[32];
        char hex[65];
        static const unsigned char sample_text[] =
            "Warcraft BYOA LZSS test string: Warcraft BYOA LZSS test string!";
        size_t enc_sz = 0;
        unsigned char *enc = NULL;
        unsigned char fake_war[512];

#ifdef _WIN32
        _putenv("WAR_BYOA_NO_REGISTRY=1");
#endif

        war_byoa_sha256_bytes((const unsigned char *)"", 0, h);
        war_byoa_sha256_to_hex(h, hex);
        if (!check(strcmp(hex,
                          "E3B0C44298FC1C149AFBF4C8996FB92427AE41E4649B934CA495991B7852B855") == 0,
                   "byoa sha256 empty vector")) {
            return 1;
        }
        war_byoa_sha256_bytes((const unsigned char *)"abc", 3, h);
        war_byoa_sha256_to_hex(h, hex);
        if (!check(strcmp(hex,
                          "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD") == 0,
                   "byoa sha256 abc vector")) {
            return 1;
        }

        enc = war_byoa_lzss_encode(sample_text, sizeof(sample_text), &enc_sz);
        if (!check(enc != NULL && enc_sz > 0 && enc_sz < sizeof(sample_text) &&
                       12u + 4u + enc_sz <= sizeof(fake_war),
                   "byoa lzss encode compresses repetitive buffer")) {
            free(enc);
            return 1;
        }
        /* Build minimal 1-entry DATA.WAR archive (id=2 -> index=0) and decode via war_load_resource */
        memset(fake_war, 0, sizeof(fake_war));
        fake_war[0] = 0x18u;
        fake_war[4] = 1u;
        fake_war[8] = 12u;
        {
            uint32_t hdr = ((uint32_t)sizeof(sample_text) & 0x1FFFFFFFu) | (1u << 29);
            size_t dec_sz = 0;
            unsigned char *dec = NULL;

            fake_war[12] = (unsigned char)(hdr & 0xffu);
            fake_war[13] = (unsigned char)((hdr >> 8) & 0xffu);
            fake_war[14] = (unsigned char)((hdr >> 16) & 0xffu);
            fake_war[15] = (unsigned char)((hdr >> 24) & 0xffu);
            memcpy(fake_war + 16, enc, enc_sz);
            dec = war_load_resource(fake_war, 16u + enc_sz, 2u, &dec_sz);
            if (!check(dec != NULL && dec_sz == sizeof(sample_text) &&
                           memcmp(dec, sample_text, sizeof(sample_text)) == 0,
                       "byoa lzss roundtrip via war_load_resource")) {
                free(dec);
                free(enc);
                return 1;
            }
            free(dec);
        }
        free(enc);

        {
            WarByoaDetectedSource found[WAR_BYOA_MAX_SOURCES];
            int fcnt = war_byoa_discover_sources(found, WAR_BYOA_MAX_SOURCES);
            int has_gog = 0;
            int has_bnet = 0;
            const char *gog_dir = NULL;
            const char *bnet_dir = NULL;

            for (int fi = 0; fi < fcnt; fi++) {
                if (found[fi].kind == WAR_BYOA_SOURCE_GOG && !has_gog) {
                    has_gog = 1;
                    gog_dir = found[fi].game_dir;
                } else if (found[fi].kind == WAR_BYOA_SOURCE_BATTLENET && !has_bnet) {
                    has_bnet = 1;
                    bnet_dir = found[fi].game_dir;
                }
            }
            if (has_gog) {
                WarByoaValidation val;
                if (!check(war_byoa_validate_source(gog_dir, &val, 0, NULL, NULL) &&
                               val.war_files_valid == WAR_BYOA_WAR_FILE_COUNT &&
                               val.driver_files_valid == WAR_BYOA_DRIVER_FILE_COUNT &&
                               val.war_exe_v122h,
                           "byoa validates GOG install")) {
                    return 1;
                }
            }
            if (has_bnet) {
                WarByoaValidation val;
                if (!check(war_byoa_validate_source(bnet_dir, &val, 0, NULL, NULL) &&
                               val.war_files_valid == WAR_BYOA_WAR_FILE_COUNT &&
                               val.driver_files_valid == WAR_BYOA_DRIVER_FILE_COUNT &&
                               val.war_exe_v122h,
                           "byoa validates Battle.net install")) {
                    return 1;
                }
            }
            if (has_gog || has_bnet) {
                const char *src_use = has_bnet ? bnet_dir : gog_dir;
                const char *local_app = getenv("LOCALAPPDATA");
                char tmp_out[WAR_BYOA_MAX_PATH];
                WarByoaOptions bopts;
                WarByoaInstallReport brep;

                if (local_app && *local_app) {
                    snprintf(tmp_out, sizeof(tmp_out),
                             "%s\\Temp\\opencode\\byoa-core-test", local_app);
                } else {
                    snprintf(tmp_out, sizeof(tmp_out), "byoa-test-out");
                }
                memset(&bopts, 0, sizeof(bopts));
                bopts.source_path = src_use;
                bopts.output_dir = tmp_out;
                bopts.mode = WAR_BYOA_MODE_STANDALONE;
                bopts.dry_run = 1;
                if (!check(war_byoa_install(&bopts, &brep) == WAR_BYOA_OK &&
                               brep.source_val.valid &&
                               brep.files_copied == 0,
                           "byoa dry-run validates without copying")) {
                    return 1;
                }
                bopts.dry_run = 0;
                bopts.force = 1;
                if (!check(war_byoa_install(&bopts, &brep) == WAR_BYOA_OK &&
                               brep.files_copied ==
                                   WAR_BYOA_WAR_FILE_COUNT +
                                       WAR_BYOA_DRIVER_FILE_COUNT &&
                               brep.target_val.data_war_status ==
                                   WAR_BYOA_DATA_PATCHED_5BTN,
                           "byoa install copies 59 assets and patches 5-button menu")) {
                    return 1;
                }
                bopts.force = 0;
                if (!check(war_byoa_install(&bopts, &brep) == WAR_BYOA_ERR_EXISTS,
                           "byoa refuses overwrite without --force")) {
                    return 1;
                }
                bopts.force = 1;
                if (!check(war_byoa_install(&bopts, &brep) == WAR_BYOA_OK &&
                               brep.target_val.valid,
                           "byoa --force re-imports cleanly")) {
                    return 1;
                }

                /* Uninstall standalone test dir back to clean state */
                {
                    WarByoaUninstallOptions uopts;
                    WarByoaUninstallReport urep;

                    memset(&uopts, 0, sizeof(uopts));
                    uopts.target_dir = tmp_out;
                    uopts.purge_saves = 1;
                    if (!check(war_byoa_uninstall(&uopts, &urep) == WAR_BYOA_OK &&
                                   urep.files_removed >= 60,
                               "byoa standalone uninstall removes manifest files")) {
                        return 1;
                    }
                    if (!check(war_byoa_uninstall(&uopts, &urep) ==
                                   WAR_BYOA_ERR_NOT_FOUND,
                               "byoa uninstall refuses dir without manifest")) {
                        return 1;
                    }
                }
            }
        }

        /* Payload asset-guard & pack/validate/integrate/uninstall tests */
        if (!check(war_byoa_payload_is_forbidden_rel("DATA\\DATA.WAR") &&
                       war_byoa_payload_is_forbidden_rel("DRIVERS\\WARCRAFT.OPL") &&
                       war_byoa_payload_is_forbidden_rel("WAR.EXE") &&
                       war_byoa_payload_is_forbidden_rel("saves\\slot.sav") &&
                       war_byoa_payload_is_forbidden_rel("..\\evil.exe") &&
                       !war_byoa_payload_is_forbidden_rel("localization\\en.json") &&
                       !war_byoa_payload_is_forbidden_rel("SDL2.dll"),
                   "byoa payload forbidden-asset guard")) {
            return 1;
        }
    }

    fprintf(stderr, "core tests: PASS\n");
    return 0;
}
