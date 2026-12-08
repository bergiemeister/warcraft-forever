#include "war_audio.h"

#include "war_archive.h"
#include "war_music.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WAR_AUDIO_RATE 22050
#define WAR_AUDIO_CHANNELS 12
#define WAR_AUDIO_MAX_SFX_ACTIVE 4
#define WAR_AUDIO_SFX_DEDUP_SAMPLES 1600u
#define WAR_AUDIO_CACHE_MAX 128

typedef struct {
    unsigned int resource_id;
    int16_t *samples;
    size_t sample_count;
} CachedSound;

typedef struct {
    int active;
    int category;
    unsigned int resource_id;
    const int16_t *samples;
    size_t sample_count;
    size_t pos;
    uint32_t age;
} MixChannel;

static SDL_AudioDeviceID audio_device = 0;
static int vol_master = 80;
static int vol_music = 70;
static int vol_sfx = 80;
static int vol_voice = 80;
static CachedSound sound_cache[WAR_AUDIO_CACHE_MAX];
static int sound_cache_count = 0;
static MixChannel mix_channels[WAR_AUDIO_CHANNELS];
static uint32_t channel_age = 1;
static int music_suppressed = 0;

static int clamp_vol(int v)
{
    if (v < 0) {
        return 0;
    }
    if (v > 100) {
        return 100;
    }
    return v;
}

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int decode_wav_ex(const unsigned char *data, size_t size,
                         unsigned char **out, size_t *out_size,
                         uint32_t *sample_rate, uint16_t *bits)
{
    const unsigned char *fmt = NULL;
    const unsigned char *body = NULL;
    size_t body_size = 0;
    size_t offset = 12;

    if (size < 44 || memcmp(data, "RIFF", 4) != 0 ||
        memcmp(data + 8, "WAVE", 4) != 0) {
        return 0;
    }
    while (offset + 8 <= size) {
        uint32_t chunk_size = rd32(data + offset + 4);
        size_t chunk_start = offset + 8;
        size_t next;

        if (chunk_size > size - chunk_start) {
            break;
        }
        if (memcmp(data + offset, "fmt ", 4) == 0 && chunk_size >= 16) {
            fmt = data + chunk_start;
        } else if (memcmp(data + offset, "data", 4) == 0) {
            body = data + chunk_start;
            body_size = chunk_size;
        }
        next = chunk_start + chunk_size + (chunk_size & 1u);
        if (next <= offset) {
            break;
        }
        offset = next;
    }
    if (!fmt || !body || body_size == 0 || rd16(fmt) != 1 ||
        rd16(fmt + 2) != 1 || (rd16(fmt + 14) != 8 && rd16(fmt + 14) != 16)) {
        return 0;
    }
    if (sample_rate) {
        *sample_rate = rd32(fmt + 4);
    }
    if (bits) {
        *bits = rd16(fmt + 14);
    }
    *out = (unsigned char *)malloc(body_size);
    if (!*out) {
        return 0;
    }
    memcpy(*out, body, body_size);
    *out_size = body_size;
    return 1;
}

static int decode_voc_ex(const unsigned char *data, size_t size,
                         unsigned char **out, size_t *out_size,
                         uint32_t *sample_rate)
{
    unsigned char *pcm;
    size_t offset;
    size_t written = 0;
    uint32_t rate = 11025;

    if (size < 26 || memcmp(data, "Creative Voice File", 19) != 0) {
        return 0;
    }
    pcm = (unsigned char *)malloc(size);
    if (!pcm) {
        return 0;
    }
    offset = 0x1a;
    while (offset < size) {
        unsigned char type = data[offset++];
        uint32_t length;

        if (type == 0) {
            break;
        }
        if (offset + 3 > size) {
            break;
        }
        length = (uint32_t)data[offset] | ((uint32_t)data[offset + 1] << 8) |
                 ((uint32_t)data[offset + 2] << 16);
        offset += 3;
        if (length > size - offset) {
            break;
        }
        if (type == 1 && length >= 2) {
            unsigned char sr_div = data[offset];

            if (sr_div < 255) {
                rate = 1000000u / (256u - (uint32_t)sr_div);
            }
            memcpy(pcm + written, data + offset + 2, length - 2);
            written += length - 2;
        } else if (type == 2) {
            memcpy(pcm + written, data + offset, length);
            written += length;
        }
        offset += length;
    }
    if (written == 0) {
        free(pcm);
        return 0;
    }
    if (sample_rate) {
        *sample_rate = rate;
    }
    *out = pcm;
    *out_size = written;
    return 1;
}

static void SDLCALL audio_callback(void *userdata, Uint8 *stream, int len)
{
    int16_t *out = (int16_t *)stream;
    int samples = len / (int)sizeof(int16_t);
    int s;
    int i;
    int music_pct = (vol_master * vol_music + 50) / 100;
    int sfx_pct = (vol_master * vol_sfx + 50) / 100;
    int voice_pct = (vol_master * vol_voice + 50) / 100;

    static const int sfx_norm[WAR_AUDIO_MAX_SFX_ACTIVE] = {100, 71, 58, 50};

    (void)userdata;
    memset(stream, 0, (size_t)len);
    war_music_render(out, samples, WAR_AUDIO_RATE, music_pct);
    for (s = 0; s < samples; s++) {
        int32_t acc = out[s];
        int32_t sfx_acc = 0;
        int32_t voice_acc = 0;
        int n_sfx = 0;
        int n_voice = 0;

        for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
            MixChannel *ch = &mix_channels[i];

            if (!ch->active) {
                continue;
            }
            if (ch->pos >= ch->sample_count) {
                ch->active = 0;
                continue;
            }
            if (ch->category == WAR_AUDIO_CAT_VOICE) {
                voice_acc += (int32_t)ch->samples[ch->pos++];
                n_voice++;
            } else {
                sfx_acc += (int32_t)ch->samples[ch->pos++];
                n_sfx++;
            }
            if (ch->pos >= ch->sample_count) {
                ch->active = 0;
            }
        }
        if (n_sfx > 0) {
            int norm = sfx_norm[n_sfx <= WAR_AUDIO_MAX_SFX_ACTIVE
                                    ? (n_sfx - 1)
                                    : (WAR_AUDIO_MAX_SFX_ACTIVE - 1)];
            acc += (sfx_acc * norm / 100) * sfx_pct / 100;
        }
        if (n_voice > 0) {
            int vnorm = n_voice > 1 ? 71 : 100;
            acc += (voice_acc * vnorm / 100) * voice_pct / 100;
        }
        if (acc > 32767) {
            acc = 32767;
        } else if (acc < -32768) {
            acc = -32768;
        }
        out[s] = (int16_t)acc;
    }
}

int war_audio_init_ex(const char *opl_path)
{
    SDL_AudioSpec want;

    if (getenv("WAR_NATIVE_NO_SOUND")) {
        fprintf(stderr, "audio: disabled by WAR_NATIVE_NO_SOUND\n");
        return 0;
    }
    memset(&want, 0, sizeof(want));
    want.freq = WAR_AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audio_callback;
    audio_device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!audio_device) {
        fprintf(stderr, "audio: SDL_OpenAudioDevice failed: %s\n",
                SDL_GetError());
        return 0;
    }
    war_music_init(opl_path);
    SDL_PauseAudioDevice(audio_device, 0);
    fprintf(stderr, "audio: mixer opened freq=%d format=s16 channels=1\n",
            want.freq);
    return 1;
}

int war_audio_init(void)
{
    return war_audio_init_ex(NULL);
}

void war_audio_shutdown(void)
{
    int i;

    if (audio_device) {
        SDL_LockAudioDevice(audio_device);
        war_music_shutdown();
        memset(mix_channels, 0, sizeof(mix_channels));
        SDL_UnlockAudioDevice(audio_device);
        SDL_CloseAudioDevice(audio_device);
        audio_device = 0;
    } else {
        war_music_shutdown();
    }
    for (i = 0; i < sound_cache_count; i++) {
        free(sound_cache[i].samples);
        sound_cache[i].samples = NULL;
        sound_cache[i].sample_count = 0;
    }
    sound_cache_count = 0;
}

void war_audio_set_volumes(int master, int music, int sfx, int voice)
{
    int music_pct;

    if (audio_device) {
        SDL_LockAudioDevice(audio_device);
    }
    vol_master = clamp_vol(master);
    vol_music = clamp_vol(music);
    vol_sfx = clamp_vol(sfx);
    vol_voice = clamp_vol(voice);
    music_pct = (vol_master * vol_music + 50) / 100;
    if (audio_device) {
        SDL_UnlockAudioDevice(audio_device);
    }
    war_music_set_volume(music_pct);
}

void war_audio_get_volumes(int *master, int *music, int *sfx, int *voice)
{
    if (master) {
        *master = vol_master;
    }
    if (music) {
        *music = vol_music;
    }
    if (sfx) {
        *sfx = vol_sfx;
    }
    if (voice) {
        *voice = vol_voice;
    }
}

int war_audio_decode(const unsigned char *war, size_t war_size,
                     unsigned int resource_id, unsigned char **pcm,
                     size_t *pcm_size)
{
    unsigned char *data;
    size_t size = 0;
    int ok;

    if (!war || !pcm || !pcm_size) {
        return 0;
    }
    data = war_load_resource(war, war_size, resource_id, &size);
    if (!data) {
        return 0;
    }
    ok = decode_wav_ex(data, size, pcm, pcm_size, NULL, NULL) ||
         decode_voc_ex(data, size, pcm, pcm_size, NULL);
    free(data);
    return ok;
}

static const CachedSound *load_cached_sound(const unsigned char *war,
                                            size_t war_size,
                                            unsigned int resource_id)
{
    int i;
    unsigned char *raw;
    size_t raw_size = 0;
    unsigned char *pcm = NULL;
    size_t pcm_size = 0;
    uint32_t src_rate = 11025;
    uint16_t bits = 8;
    size_t src_samples;
    size_t dst_samples;
    int16_t *out_s16;

    if (!war || resource_id == 0) {
        return NULL;
    }
    for (i = 0; i < sound_cache_count; i++) {
        if (sound_cache[i].resource_id == resource_id) {
            return &sound_cache[i];
        }
    }
    raw = war_load_resource(war, war_size, resource_id, &raw_size);
    if (!raw) {
        return NULL;
    }
    if (!decode_wav_ex(raw, raw_size, &pcm, &pcm_size, &src_rate, &bits) &&
        !decode_voc_ex(raw, raw_size, &pcm, &pcm_size, &src_rate)) {
        free(raw);
        return NULL;
    }
    free(raw);
    if (src_rate < 4000 || src_rate > 48000) {
        src_rate = 11025;
    }
    src_samples = bits == 16 ? (pcm_size / 2u) : pcm_size;
    if (src_samples == 0) {
        free(pcm);
        return NULL;
    }
    dst_samples = (size_t)(((uint64_t)src_samples * WAR_AUDIO_RATE) / src_rate);
    if (dst_samples == 0) {
        dst_samples = 1;
    }
    out_s16 = (int16_t *)malloc(dst_samples * sizeof(int16_t));
    if (!out_s16) {
        free(pcm);
        return NULL;
    }
    for (size_t j = 0; j < dst_samples; j++) {
        double pos = ((double)j * (double)src_rate) / (double)WAR_AUDIO_RATE;
        size_t i0 = (size_t)pos;
        size_t i1 = i0 + 1 < src_samples ? i0 + 1 : i0;
        double frac = pos - (double)i0;
        int32_t s0;
        int32_t s1;

        if (bits == 16) {
            s0 = (int16_t)rd16(pcm + i0 * 2u);
            s1 = (int16_t)rd16(pcm + i1 * 2u);
        } else {
            s0 = ((int32_t)pcm[i0] - 128) * 256;
            s1 = ((int32_t)pcm[i1] - 128) * 256;
        }
        out_s16[j] = (int16_t)((double)s0 + (double)(s1 - s0) * frac);
    }
    free(pcm);
    if (sound_cache_count >= WAR_AUDIO_CACHE_MAX) {
        free(sound_cache[0].samples);
        memmove(&sound_cache[0], &sound_cache[1],
                sizeof(CachedSound) * (WAR_AUDIO_CACHE_MAX - 1));
        sound_cache_count = WAR_AUDIO_CACHE_MAX - 1;
    }
    sound_cache[sound_cache_count].resource_id = resource_id;
    sound_cache[sound_cache_count].samples = out_s16;
    sound_cache[sound_cache_count].sample_count = dst_samples;
    return &sound_cache[sound_cache_count++];
}

static int play_category(const unsigned char *war, size_t war_size,
                         unsigned int resource_id, int category)
{
    const CachedSound *snd;
    int slot = -1;
    uint32_t oldest = 0xffffffffu;
    int cat_pct;
    int i;

    if (!audio_device || !war) {
        return 0;
    }
    cat_pct = category == WAR_AUDIO_CAT_VOICE
                  ? ((vol_master * vol_voice + 50) / 100)
                  : ((vol_master * vol_sfx + 50) / 100);
    if (cat_pct <= 0) {
        return 0;
    }
    snd = load_cached_sound(war, war_size, resource_id);
    if (!snd || !snd->samples || snd->sample_count == 0) {
        return 0;
    }
    SDL_LockAudioDevice(audio_device);
    if (category == WAR_AUDIO_CAT_VOICE) {
        int active_voices = 0;

        for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
            if (mix_channels[i].active &&
                mix_channels[i].category == WAR_AUDIO_CAT_VOICE) {
                active_voices++;
                if (mix_channels[i].age < oldest) {
                    oldest = mix_channels[i].age;
                    slot = i;
                }
            }
        }
        if (active_voices < 2) {
            slot = -1;
        }
    } else {
        int active_sfx = 0;

        for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
            if (mix_channels[i].active &&
                mix_channels[i].category == WAR_AUDIO_CAT_SFX) {
                if (mix_channels[i].resource_id == resource_id &&
                    mix_channels[i].pos < WAR_AUDIO_SFX_DEDUP_SAMPLES) {
                    SDL_UnlockAudioDevice(audio_device);
                    return 1;
                }
                active_sfx++;
                if (mix_channels[i].age < oldest) {
                    oldest = mix_channels[i].age;
                    slot = i;
                }
            }
        }
        if (active_sfx < WAR_AUDIO_MAX_SFX_ACTIVE) {
            slot = -1;
        }
    }
    if (slot < 0) {
        for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
            if (!mix_channels[i].active) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) {
        oldest = 0xffffffffu;
        for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
            if (mix_channels[i].age < oldest) {
                oldest = mix_channels[i].age;
                slot = i;
            }
        }
    }
    if (slot >= 0) {
        mix_channels[slot].active = 1;
        mix_channels[slot].category = category;
        mix_channels[slot].resource_id = resource_id;
        mix_channels[slot].samples = snd->samples;
        mix_channels[slot].sample_count = snd->sample_count;
        mix_channels[slot].pos = 0;
        mix_channels[slot].age = channel_age++;
    }
    SDL_UnlockAudioDevice(audio_device);
    return slot >= 0;
}

int war_audio_play_sfx(const unsigned char *war, size_t war_size,
                       unsigned int resource_id)
{
    return play_category(war, war_size, resource_id, WAR_AUDIO_CAT_SFX);
}

int war_audio_play_voice(const unsigned char *war, size_t war_size,
                         unsigned int resource_id)
{
    return play_category(war, war_size, resource_id, WAR_AUDIO_CAT_VOICE);
}

int war_audio_play(const unsigned char *war, size_t war_size,
                   unsigned int resource_id)
{
    int is_voice = (resource_id >= 0x1f1u && resource_id <= 0x214u) ||
                   (resource_id >= 0x224u && resource_id <= 0x246u);

    return play_category(war, war_size, resource_id,
                         is_voice ? WAR_AUDIO_CAT_VOICE : WAR_AUDIO_CAT_SFX);
}

void war_audio_stop_voices(void)
{
    int i;

    if (!audio_device) {
        return;
    }
    SDL_LockAudioDevice(audio_device);
    for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
        if (mix_channels[i].category == WAR_AUDIO_CAT_VOICE) {
            mix_channels[i].active = 0;
        }
    }
    SDL_UnlockAudioDevice(audio_device);
}

void war_audio_stop_sfx(void)
{
    int i;

    if (!audio_device) {
        return;
    }
    SDL_LockAudioDevice(audio_device);
    for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
        if (mix_channels[i].category == WAR_AUDIO_CAT_SFX) {
            mix_channels[i].active = 0;
        }
    }
    SDL_UnlockAudioDevice(audio_device);
}

int war_audio_voice_active(void)
{
    int i;
    int active = 0;

    if (!audio_device) {
        return 0;
    }
    SDL_LockAudioDevice(audio_device);
    for (i = 0; i < WAR_AUDIO_CHANNELS; i++) {
        if (mix_channels[i].active &&
            mix_channels[i].category == WAR_AUDIO_CAT_VOICE) {
            active = 1;
            break;
        }
    }
    SDL_UnlockAudioDevice(audio_device);
    return active;
}

void war_audio_set_music_suppressed(int suppressed)
{
    music_suppressed = suppressed ? 1 : 0;
}

int war_audio_play_music(const unsigned char *war, size_t war_size,
                         unsigned int resource_id, int loop)
{
    int ok;

    if (music_suppressed) {
        return 1;
    }
    if (!audio_device) {
        return war_music_play_resource(war, war_size, resource_id, loop);
    }
    SDL_LockAudioDevice(audio_device);
    ok = war_music_play_resource(war, war_size, resource_id, loop);
    SDL_UnlockAudioDevice(audio_device);
    return ok;
}

void war_audio_stop_music(void)
{
    if (!audio_device) {
        war_music_stop();
        return;
    }
    SDL_LockAudioDevice(audio_device);
    war_music_stop();
    SDL_UnlockAudioDevice(audio_device);
}

int war_audio_music_track(void)
{
    return war_music_active_track();
}
