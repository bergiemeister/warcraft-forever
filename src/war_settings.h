#ifndef WAR_SETTINGS_H
#define WAR_SETTINGS_H

#define WAR_BUILDING_BIND_COUNT 6
#define WAR_PLAYER_NAME_MAX 12

enum {
    WAR_GRAPHICS_SCALE_OFF = 0,
    WAR_GRAPHICS_SCALE_INTEGER = 1,
    WAR_GRAPHICS_SCALE_SHARP = 2
};

typedef struct {
    int speed;
    int scroll_speed;
    int key_scroll_speed;
    int controls_new;
    int gameplay_new;
    int difficulty;
    int pop_limit;
    int volumes[4];
    int language;
    int graphics_mode;
    int graphics_size;
    int graphics_new;
    int graphics_scale;
    int building_keys[WAR_BUILDING_BIND_COUNT];
    char player_name[WAR_PLAYER_NAME_MAX + 1];
    int unlocked_human;
    int unlocked_orc;
} WarSettings;

void war_settings_defaults(WarSettings *settings);
int war_settings_load(WarSettings *settings, const char *path);
int war_settings_save(const WarSettings *settings, const char *path);
void war_settings_compute_viewport(int out_w, int out_h,
                                   int logical_w, int logical_h,
                                   int scale_mode,
                                   int *dest_x, int *dest_y,
                                   int *dest_w, int *dest_h);

#endif
