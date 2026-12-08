#include "war_input.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

void war_input_begin(WarInput *input)
{
    int ctrl_latched = input->ctrl_latched;
    int shift_latched = input->shift_latched;

    input->click = 0;
    input->right_click = 0;
    input->ctrl_held = ctrl_latched;
    input->ctrl_latched = ctrl_latched;
    input->shift_held = shift_latched;
    input->shift_latched = shift_latched;
    input->mouse_moved = 0;
    input->key = 0;
    input->pause_key = 0;
    input->debug_key = 0;
    input->help_key = 0;
    input->score_page_key = 0;
    input->speed_delta = 0;
    input->scroll_dx = 0;
    input->scroll_dy = 0;
    input->wheel_dy = 0;
    input->focus_lost = 0;
    input->focus_gained = 0;
    input->resized = 0;
    input->quit = 0;
    input->text_input[0] = '\0';
}

void war_input_pump(WarInput *input)
{
    SDL_Event event;
    Uint32 buttons;
    int x;
    int y;

    buttons = SDL_GetMouseState(&x, &y);
    input->mouse_x = x;
    input->mouse_y = y;
    input->mouse_held = (buttons & SDL_BUTTON_LMASK) != 0;
    input->ctrl_held = input->ctrl_latched;
    input->shift_held = input->shift_latched;
    if (getenv("WAR_NATIVE_DEBUG_DRAG") && input->mouse_held) {
        fprintf(stderr, "input pump: buttons=%u held=%d ctrl=%d x=%d y=%d\n",
                (unsigned)buttons, input->mouse_held, input->ctrl_held, x, y);
    }

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            input->quit = 1;
        } else if (event.type == SDL_MOUSEMOTION) {
            input->mouse_seen = 1;
            input->mouse_moved = 1;
            input->mouse_x = event.motion.x;
            input->mouse_y = event.motion.y;
        } else if (event.type == SDL_MOUSEBUTTONDOWN &&
                   event.button.button == SDL_BUTTON_LEFT) {
            input->mouse_seen = 1;
            input->mouse_x = event.button.x;
            input->mouse_y = event.button.y;
            input->mouse_held = 1;
            input->click = 1;
        } else if (event.type == SDL_MOUSEBUTTONUP &&
                   event.button.button == SDL_BUTTON_LEFT) {
            input->mouse_seen = 1;
            input->mouse_x = event.button.x;
            input->mouse_y = event.button.y;
            input->mouse_held = 0;
        } else if (event.type == SDL_MOUSEBUTTONDOWN &&
                   event.button.button == SDL_BUTTON_RIGHT) {
            input->mouse_seen = 1;
            input->mouse_x = event.button.x;
            input->mouse_y = event.button.y;
            input->right_click = 1;
        } else if (event.type == SDL_MOUSEWHEEL) {
            input->mouse_seen = 1;
            input->scroll_dx += event.wheel.x;
            input->scroll_dy -= event.wheel.y;
            input->wheel_dy -= event.wheel.y;
        } else if (event.type == SDL_TEXTINPUT) {
            size_t cur = 0;
            const char *src = event.text.text;

            while (cur < sizeof(input->text_input) - 1 &&
                   input->text_input[cur] != '\0') {
                cur++;
            }
            while (*src && cur < sizeof(input->text_input) - 1) {
                unsigned char ch = (unsigned char)*src++;

                if (ch >= 32 && ch < 127) {
                    input->text_input[cur++] = (char)ch;
                }
            }
            input->text_input[cur] = '\0';
        } else if (event.type == SDL_KEYDOWN) {
            SDL_Keycode key = event.key.keysym.sym;
            if (key == SDLK_LCTRL || key == SDLK_RCTRL) {
                input->ctrl_latched = 1;
                input->ctrl_held = 1;
            } else if (key == SDLK_LSHIFT || key == SDLK_RSHIFT) {
                input->shift_latched = 1;
                input->shift_held = 1;
            } else if (key == SDLK_F1) {
                input->help_key = 1;
            } else if (key == SDLK_F5) {
                input->score_page_key = 1;
            } else if (key == SDLK_F6) {
                input->score_page_key = 2;
            } else if (key == SDLK_F7) {
                input->score_page_key = 3;
            } else if (key == SDLK_F8) {
                input->score_page_key = 4;
            } else if (key == SDLK_F10) {
                input->pause_key = 1;
            } else if (key == SDLK_F12) {
                input->debug_key = 1;
            } else if (key == SDLK_ESCAPE) {
                input->key = 27;
            } else if (key == SDLK_TAB) {
                input->key = '\t';
            } else if (key == SDLK_DELETE) {
                input->key = 127;
            } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                input->key = '\r';
            } else if (key == SDLK_BACKSPACE) {
                input->key = '\b';
            } else if (key >= SDLK_KP_1 && key <= SDLK_KP_9) {
                input->key = '1' + (int)(key - SDLK_KP_1);
            } else if (key == SDLK_KP_0) {
                input->key = '0';
            } else if (key == SDLK_KP_PLUS) {
                input->speed_delta += 1;
            } else if (key == SDLK_KP_MINUS) {
                input->speed_delta -= 1;
            } else if (key == SDLK_KP_PERIOD) {
                input->key = '.';
            } else if (key == SDLK_LEFT) {
                if (!event.key.repeat) {
                    input->scroll_dx -= 1;
                }
                input->arrow_left = 1;
            } else if (key == SDLK_RIGHT) {
                if (!event.key.repeat) {
                    input->scroll_dx += 1;
                }
                input->arrow_right = 1;
            } else if (key == SDLK_UP) {
                if (!event.key.repeat) {
                    input->scroll_dy -= 1;
                }
                input->arrow_up = 1;
            } else if (key == SDLK_DOWN) {
                if (!event.key.repeat) {
                    input->scroll_dy += 1;
                }
                input->arrow_down = 1;
            } else {
                if (key >= SDLK_a && key <= SDLK_z) {
                    key -= 32;
                }
                if (key >= 32 && key < 127) {
                    input->key = (int)key;
                }
            }
        } else if (event.type == SDL_WINDOWEVENT &&
                   event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            input->ctrl_latched = 0;
            input->ctrl_held = 0;
            input->shift_latched = 0;
            input->shift_held = 0;
            input->mouse_held = 0;
            input->arrow_left = 0;
            input->arrow_right = 0;
            input->arrow_up = 0;
            input->arrow_down = 0;
            input->focus_lost = 1;
        } else if (event.type == SDL_WINDOWEVENT &&
                   event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
            input->focus_gained = 1;
        } else if (event.type == SDL_WINDOWEVENT &&
                   (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                    event.window.event == SDL_WINDOWEVENT_RESIZED)) {
            input->resized = 1;
        } else if (event.type == SDL_KEYUP) {
            SDL_Keycode key = event.key.keysym.sym;

            if (key == SDLK_LCTRL || key == SDLK_RCTRL) {
                input->ctrl_latched = 0;
                input->ctrl_held = 0;
            } else if (key == SDLK_LSHIFT || key == SDLK_RSHIFT) {
                input->shift_latched = 0;
                input->shift_held = 0;
            } else if (key == SDLK_LEFT) {
                input->arrow_left = 0;
            } else if (key == SDLK_RIGHT) {
                input->arrow_right = 0;
            } else if (key == SDLK_UP) {
                input->arrow_up = 0;
            } else if (key == SDLK_DOWN) {
                input->arrow_down = 0;
            }
        }
    }
}
