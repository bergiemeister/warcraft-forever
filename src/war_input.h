#ifndef WAR_INPUT_H
#define WAR_INPUT_H

typedef struct {
    int mouse_x;
    int mouse_y;
    int mouse_held;
    int mouse_seen;
    int mouse_moved;
    int click;
    int right_click;
    int ctrl_held;
    int ctrl_latched;
    int shift_held;
    int shift_latched;
    int key;
    int pause_key;
    int debug_key;
    int help_key;
    int score_page_key;
    int speed_delta;
    int scroll_dx;
    int scroll_dy;
    int wheel_dy;
    int arrow_left;
    int arrow_right;
    int arrow_up;
    int arrow_down;
    int focus_lost;
    int focus_gained;
    int resized;
    int quit;
    char text_input[32];
} WarInput;

void war_input_begin(WarInput *input);
void war_input_pump(WarInput *input);

#endif
