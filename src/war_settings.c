#include "war_settings.h"

#include "war_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#endif

static int clamp_int(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

void war_settings_defaults(WarSettings *settings)
{
    if (!settings) {
        return;
    }
    memset(settings, 0, sizeof(*settings));
    settings->speed = WAR_SIM_SPEED_DEFAULT;
    settings->scroll_speed = 50;
    settings->controls_new = 1;
    settings->gameplay_new = 1;
    settings->difficulty = WAR_AI_CLASSIC;
    settings->pop_limit = 100;
    settings->volumes[0] = 80;
    settings->volumes[1] = 70;
    settings->volumes[2] = 80;
    settings->volumes[3] = 80;
    settings->language = 0;
    settings->graphics_mode = 2;
    settings->graphics_size = 4;
    settings->graphics_new = 1;
}

int war_settings_load(WarSettings *settings, const char *path)
{
    FILE *fp;
    char line[128];

    if (!settings) {
        return 0;
    }
    war_settings_defaults(settings);
    if (!path || !*path) {
        return 0;
    }
    fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *eq = strchr(line, '=');
        int val;

        if (!eq) {
            continue;
        }
        *eq = '\0';
        val = atoi(eq + 1);
        if (strcmp(line, "speed") == 0) {
            settings->speed = clamp_int(val, WAR_SIM_SPEED_MIN, WAR_SIM_SPEED_MAX);
        } else if (strcmp(line, "scroll_speed") == 0) {
            int s = ((clamp_int(val, 5, 100) + 2) / 5) * 5;
            settings->scroll_speed = clamp_int(s, 5, 100);
        } else if (strcmp(line, "controls_new") == 0) {
            settings->controls_new = val ? 1 : 0;
        } else if (strcmp(line, "gameplay_new") == 0) {
            settings->gameplay_new = val ? 1 : 0;
        } else if (strcmp(line, "difficulty") == 0) {
            settings->difficulty = clamp_int(val, WAR_AI_CLASSIC, WAR_AI_HARD);
        } else if (strcmp(line, "pop_limit") == 0) {
            settings->pop_limit = val <= 0 ? 0 : clamp_int(val, 10, 200);
        } else if (strcmp(line, "vol_master") == 0) {
            settings->volumes[0] = clamp_int(val, 0, 100);
        } else if (strcmp(line, "vol_music") == 0) {
            settings->volumes[1] = clamp_int(val, 0, 100);
        } else if (strcmp(line, "vol_sounds") == 0) {
            settings->volumes[2] = clamp_int(val, 0, 100);
        } else if (strcmp(line, "vol_voice") == 0) {
            settings->volumes[3] = clamp_int(val, 0, 100);
        } else if (strcmp(line, "language") == 0) {
            settings->language = clamp_int(val, 0, 1);
        } else if (strcmp(line, "graphics_mode") == 0) {
            settings->graphics_mode = clamp_int(val, 0, 2);
        } else if (strcmp(line, "graphics_size") == 0) {
            settings->graphics_size = clamp_int(val, 0, 10);
        } else if (strcmp(line, "graphics_new") == 0) {
            settings->graphics_new = val ? 1 : 0;
        } else if (strncmp(line, "key_building_", 13) == 0) {
            int idx = atoi(line + 13);

            if (idx >= 0 && idx < WAR_BUILDING_BIND_COUNT) {
                settings->building_keys[idx] =
                    (val >= 32 && val < 127) ? val : 0;
            }
        }
    }
    fclose(fp);
    return 1;
}

static void ensure_parent_dir(const char *path)
{
#ifdef _WIN32
    char buf[1024];
    size_t i;

    if (!path) {
        return;
    }
    snprintf(buf, sizeof(buf), "%s", path);
    for (i = 0; buf[i]; i++) {
        if (buf[i] == '\\' || buf[i] == '/') {
            char saved = buf[i];

            if (i == 0 || (i == 2 && buf[1] == ':')) {
                continue;
            }
            buf[i] = '\0';
            _mkdir(buf);
            buf[i] = saved;
        }
    }
#else
    (void)path;
#endif
}

int war_settings_save(const WarSettings *settings, const char *path)
{
    FILE *fp;

    if (!settings || !path || !*path) {
        return 0;
    }
    ensure_parent_dir(path);
    fp = fopen(path, "w");
    if (!fp) {
        return 0;
    }
    fprintf(fp, "speed=%d\n",
            clamp_int(settings->speed, WAR_SIM_SPEED_MIN, WAR_SIM_SPEED_MAX));
    fprintf(fp, "scroll_speed=%d\n",
            clamp_int(((settings->scroll_speed + 2) / 5) * 5, 5, 100));
    fprintf(fp, "controls_new=%d\n", settings->controls_new ? 1 : 0);
    fprintf(fp, "gameplay_new=%d\n", settings->gameplay_new ? 1 : 0);
    fprintf(fp, "difficulty=%d\n",
            clamp_int(settings->difficulty, WAR_AI_CLASSIC, WAR_AI_HARD));
    fprintf(fp, "pop_limit=%d\n",
            settings->pop_limit <= 0 ? 0 : clamp_int(settings->pop_limit, 10, 200));
    fprintf(fp, "vol_master=%d\n", clamp_int(settings->volumes[0], 0, 100));
    fprintf(fp, "vol_music=%d\n", clamp_int(settings->volumes[1], 0, 100));
    fprintf(fp, "vol_sounds=%d\n", clamp_int(settings->volumes[2], 0, 100));
    fprintf(fp, "vol_voice=%d\n", clamp_int(settings->volumes[3], 0, 100));
    fprintf(fp, "language=%d\n", clamp_int(settings->language, 0, 1));
    fprintf(fp, "graphics_mode=%d\n", clamp_int(settings->graphics_mode, 0, 2));
    fprintf(fp, "graphics_size=%d\n", clamp_int(settings->graphics_size, 0, 10));
    fprintf(fp, "graphics_new=%d\n", settings->graphics_new ? 1 : 0);
    {
        int i;

        for (i = 0; i < WAR_BUILDING_BIND_COUNT; i++) {
            fprintf(fp, "key_building_%d=%d\n", i,
                    (settings->building_keys[i] >= 32 &&
                     settings->building_keys[i] < 127)
                        ? settings->building_keys[i]
                        : 0);
        }
    }
    fclose(fp);
    return 1;
}
