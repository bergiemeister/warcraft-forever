#ifndef WAR_AUDIO_H
#define WAR_AUDIO_H

#include <stddef.h>

#define WAR_AUDIO_VOL_MASTER 0
#define WAR_AUDIO_VOL_MUSIC 1
#define WAR_AUDIO_VOL_SFX 2
#define WAR_AUDIO_VOL_VOICE 3

#define WAR_AUDIO_CAT_SFX 0
#define WAR_AUDIO_CAT_VOICE 1

int war_audio_init(void);
int war_audio_init_ex(const char *opl_path);
void war_audio_shutdown(void);
void war_audio_set_volumes(int master, int music, int sfx, int voice);
void war_audio_get_volumes(int *master, int *music, int *sfx, int *voice);
int war_audio_decode(const unsigned char *war, size_t war_size,
                     unsigned int resource_id, unsigned char **pcm,
                     size_t *pcm_size);
int war_audio_play_sfx(const unsigned char *war, size_t war_size,
                       unsigned int resource_id);
int war_audio_play_voice(const unsigned char *war, size_t war_size,
                         unsigned int resource_id);
int war_audio_play(const unsigned char *war, size_t war_size,
                   unsigned int resource_id);
void war_audio_stop_voices(void);
void war_audio_stop_sfx(void);
int war_audio_voice_active(void);
int war_audio_play_music(const unsigned char *war, size_t war_size,
                         unsigned int resource_id, int loop);
void war_audio_set_music_suppressed(int suppressed);
void war_audio_stop_music(void);
int war_audio_music_track(void);

#endif
