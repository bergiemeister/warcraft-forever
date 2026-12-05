#ifndef WAR_MUSIC_H
#define WAR_MUSIC_H

#include <stddef.h>
#include <stdint.h>

void war_music_init(const char *opl_path);
void war_music_shutdown(void);
int war_music_play_resource(const unsigned char *war, size_t war_size,
                            unsigned int resource_id, int loop);
void war_music_stop(void);
void war_music_set_volume(int volume_pct);
int war_music_active_track(void);
void war_music_render(int16_t *out, int samples, int sample_rate,
                      int volume_pct);

#endif
