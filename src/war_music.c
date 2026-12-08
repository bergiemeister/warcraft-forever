#include "war_music.h"

#include "war_archive.h"

#include <SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define OPL_VOICES 18
#define MAX_OPL_PATCHES 256
#define MIDI_CHANNELS 16

typedef struct {
    uint8_t valid;
    int8_t transpose;
    uint8_t mod_ave;
    uint8_t mod_ksl;
    uint8_t mod_ad;
    uint8_t mod_sr;
    uint8_t mod_ws;
    uint8_t fb_conn;
    uint8_t car_ave;
    uint8_t car_ksl;
    uint8_t car_ad;
    uint8_t car_sr;
    uint8_t car_ws;
} OplPatch;

typedef enum {
    ENV_OFF = 0,
    ENV_ATTACK,
    ENV_DECAY,
    ENV_SUSTAIN,
    ENV_RELEASE
} EnvStage;

typedef struct {
    EnvStage stage;
    double level;
    double attack_rate;
    double decay_rate;
    double sustain_level;
    double release_rate;
} OplEnv;

typedef struct {
    int active;
    uint8_t midi_ch;
    uint8_t note;
    uint8_t velocity;
    int sustain_held;
    int32_t duration_samples;
    double mod_phase;
    double car_phase;
    double mod_prev;
    double base_freq;
    OplEnv mod_env;
    OplEnv car_env;
    OplPatch patch;
    int is_drum;
    uint32_t noise_state;
} OplVoice;

typedef struct {
    uint8_t program;
    uint8_t volume;
    uint8_t expression;
    uint8_t sustain;
    int16_t pitch_bend;
} MidiChannelState;

typedef struct {
    int active;
    size_t pos;
    int32_t remaining;
    int count;
} XmidiLoopFrame;

static OplPatch melodic_patches[MAX_OPL_PATCHES];
static OplPatch drum_patches[128];
static int patches_loaded = 0;

static unsigned char *xmidi_data = NULL;
static size_t xmidi_size = 0;
static const unsigned char *evnt_ptr = NULL;
static size_t evnt_size = 0;
static size_t evnt_pos = 0;
static int music_playing = 0;
static int music_loop = 1;
static unsigned int music_track_id = 0;
static int music_volume_pct = 70;
static double samples_until_event = 0.0;
static double samples_per_xmidi_tick = 22050.0 / 120.0;
static MidiChannelState midi_ch[MIDI_CHANNELS];
static OplVoice voices[OPL_VOICES];
static XmidiLoopFrame loop_stack[4];
static int loop_sp = 0;
static uint32_t voice_age = 1;
static uint32_t voice_ages[OPL_VOICES];

#ifdef _WIN32
static HMIDIOUT midi_out = NULL;
static SDL_Thread *midi_thread = NULL;
static SDL_mutex *midi_mutex = NULL;
static volatile int midi_thread_stop = 0;
static int32_t midi_note_ticks[MIDI_CHANNELS][128];
static uint32_t midi_delay_ticks = 0;
#endif

static uint32_t rd32be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint32_t rd32le(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void init_default_patches(void)
{
    int i;

    memset(melodic_patches, 0, sizeof(melodic_patches));
    memset(drum_patches, 0, sizeof(drum_patches));
    for (i = 0; i < MAX_OPL_PATCHES; i++) {
        OplPatch *p = &melodic_patches[i];

        p->valid = 1;
        p->mod_ave = 0x01;
        p->mod_ksl = 0x1a;
        p->mod_ad = 0xc4;
        p->mod_sr = 0x65;
        p->fb_conn = 0x04;
        p->car_ave = 0x01;
        p->car_ksl = 0x00;
        p->car_ad = 0xc3;
        p->car_sr = 0x74;
    }
    for (i = 0; i < 128; i++) {
        OplPatch *p = &drum_patches[i];

        p->valid = 1;
        p->mod_ave = 0x01;
        p->mod_ksl = 0x10;
        p->mod_ad = 0xf8;
        p->mod_sr = 0x6a;
        p->fb_conn = 0x04;
        p->car_ave = 0x01;
        p->car_ksl = 0x04;
        p->car_ad = 0xf8;
        p->car_sr = 0x4a;
    }
}

static void load_opl_gtl(const char *path)
{
    FILE *fp;
    long len;
    unsigned char *buf;
    size_t i;

    init_default_patches();
    patches_loaded = 1;
    if (!path || !*path) {
        return;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return;
    }
    len = ftell(fp);
    if (len <= 6 || len > 65536 || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return;
    }
    buf = (unsigned char *)malloc((size_t)len);
    if (!buf) {
        fclose(fp);
        return;
    }
    if (fread(buf, 1, (size_t)len, fp) != (size_t)len) {
        free(buf);
        fclose(fp);
        return;
    }
    fclose(fp);
    for (i = 0; i + 6 <= (size_t)len; i += 6) {
        uint8_t patch = buf[i];
        uint8_t bank = buf[i + 1];
        uint32_t off = rd32le(buf + i + 2);
        OplPatch *dst = NULL;

        if (patch == 0xff && bank == 0xff) {
            break;
        }
        if ((size_t)off + 14 > (size_t)len) {
            continue;
        }
        if (bank == 127 && patch < 128) {
            dst = &drum_patches[patch];
        } else if (bank == 0) {
            dst = &melodic_patches[patch];
        }
        if (dst) {
            const unsigned char *rec = buf + off;

            dst->valid = 1;
            dst->transpose = (int8_t)rec[2];
            dst->mod_ave = rec[3];
            dst->mod_ksl = rec[4];
            dst->mod_ad = rec[5];
            dst->mod_sr = rec[6];
            dst->mod_ws = rec[7] & 3u;
            dst->fb_conn = rec[8];
            dst->car_ave = rec[9];
            dst->car_ksl = rec[10];
            dst->car_ad = rec[11];
            dst->car_sr = rec[12];
            dst->car_ws = rec[13] & 3u;
        }
    }
    free(buf);
}

static double opl_rate_sec(int nibble, double min_s, double max_s)
{
    double t;

    if (nibble <= 0) {
        return max_s;
    }
    if (nibble >= 15) {
        return min_s;
    }
    t = (double)(15 - nibble) / 14.0;
    return min_s + (max_s - min_s) * t * t;
}

static void init_env(OplEnv *env, uint8_t ad, uint8_t sr, int sample_rate,
                     int is_drum)
{
    int ar = (ad >> 4) & 0x0f;
    int dr = ad & 0x0f;
    int sl = (sr >> 4) & 0x0f;
    int rr = sr & 0x0f;
    double a_s = opl_rate_sec(ar, 0.002, is_drum ? 0.03 : 1.2);
    double d_s = opl_rate_sec(dr, 0.015, is_drum ? 0.14 : 2.0);
    double r_s = opl_rate_sec(rr, 0.025, is_drum ? 0.12 : 1.6);

    env->stage = ENV_ATTACK;
    env->level = 0.0;
    env->attack_rate = 1.0 / (a_s * (double)sample_rate);
    env->decay_rate = 1.0 / (d_s * (double)sample_rate);
    env->sustain_level = is_drum ? 0.0 : (1.0 - (double)sl / 15.0);
    if (env->sustain_level < 0.0) {
        env->sustain_level = 0.0;
    }
    env->release_rate = 1.0 / (r_s * (double)sample_rate);
}

static double step_env(OplEnv *env)
{
    switch (env->stage) {
    case ENV_ATTACK:
        env->level += env->attack_rate;
        if (env->level >= 1.0) {
            env->level = 1.0;
            env->stage = ENV_DECAY;
        }
        break;
    case ENV_DECAY:
        env->level -= env->decay_rate;
        if (env->level <= env->sustain_level) {
            env->level = env->sustain_level;
            env->stage = env->sustain_level <= 0.0 ? ENV_OFF : ENV_SUSTAIN;
        }
        break;
    case ENV_SUSTAIN:
        break;
    case ENV_RELEASE:
        env->level -= env->release_rate;
        if (env->level <= 0.0005) {
            env->level = 0.0;
            env->stage = ENV_OFF;
        }
        break;
    default:
        env->level = 0.0;
        break;
    }
    return env->level;
}

static double opl_wave(double phase, uint8_t ws)
{
    double p = phase - floor(phase);
    double s;

    switch (ws & 3u) {
    case 1:
        return p < 0.5 ? sin(2.0 * M_PI * p) : 0.0;
    case 2:
        s = sin(2.0 * M_PI * p);
        return s < 0.0 ? -s : s;
    case 3:
        if (p < 0.25 || (p >= 0.5 && p < 0.75)) {
            s = sin(2.0 * M_PI * p);
            return s < 0.0 ? -s : s;
        }
        return 0.0;
    default:
        return sin(2.0 * M_PI * p);
    }
}

static double opl_mult(uint8_t ave)
{
    static const double mult_tbl[16] = {
        0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0,
        8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0
    };

    return mult_tbl[ave & 0x0fu];
}

static double opl_tl_gain(uint8_t ksl)
{
    int tl = ksl & 0x3fu;

    return pow(10.0, -(double)tl * 0.75 / 20.0);
}

static void reset_midi_state(int sample_rate)
{
    int i;

    for (i = 0; i < MIDI_CHANNELS; i++) {
        midi_ch[i].program = 0;
        midi_ch[i].volume = 100;
        midi_ch[i].expression = 127;
        midi_ch[i].sustain = 0;
        midi_ch[i].pitch_bend = 0;
    }
    memset(voices, 0, sizeof(voices));
    memset(voice_ages, 0, sizeof(voice_ages));
    memset(loop_stack, 0, sizeof(loop_stack));
    loop_sp = 0;
    evnt_pos = 0;
    samples_until_event = 0.0;
    samples_per_xmidi_tick = (double)sample_rate / 120.0;
#ifdef _WIN32
    memset(midi_note_ticks, 0, sizeof(midi_note_ticks));
    midi_delay_ticks = 0;
#endif
}

static uint32_t read_vlq(const unsigned char *buf, size_t size, size_t *pos)
{
    uint32_t v = 0;
    int i;

    for (i = 0; i < 4 && *pos < size; i++) {
        unsigned char b = buf[(*pos)++];

        v = (v << 7) | (b & 0x7fu);
        if ((b & 0x80u) == 0) {
            break;
        }
    }
    return v;
}

static int parse_xmidi_evnt(const unsigned char *data, size_t size,
                            const unsigned char **out_ptr, size_t *out_size)
{
    size_t pos = 0;

    while (pos + 8 <= size) {
        uint32_t tag = rd32be(data + pos);
        uint32_t len = rd32be(data + pos + 4);
        size_t body = pos + 8;

        if (tag == 0x464f524du || tag == 0x43415420u) {
            if (body + 4 <= size) {
                pos = body + 4;
                continue;
            }
            break;
        }
        if (tag == 0x45564e54u) {
            if (len <= size - body) {
                *out_ptr = data + body;
                *out_size = len;
                return 1;
            }
            return 0;
        }
        pos = body + len + (len & 1u);
    }
    return 0;
}

#ifdef _WIN32
static void midi_send_short(uint8_t status, uint8_t d1, uint8_t d2)
{
    DWORD msg;

    if (!midi_out) {
        return;
    }
    msg = (DWORD)status | ((DWORD)d1 << 8) | ((DWORD)d2 << 16);
    midiOutShortMsg(midi_out, msg);
}

static void midi_apply_channel_volumes(void)
{
    int ch;

    if (!midi_out) {
        return;
    }
    for (ch = 0; ch < MIDI_CHANNELS; ch++) {
        uint8_t scaled = (uint8_t)(((int)midi_ch[ch].volume *
                                    music_volume_pct + 50) / 100);
        if (scaled > 127) {
            scaled = 127;
        }
        midi_send_short((uint8_t)(0xb0u | ch), 7, scaled);
    }
}

static void midi_all_notes_off(void)
{
    int ch;
    int n;

    if (!midi_out) {
        return;
    }
    for (ch = 0; ch < MIDI_CHANNELS; ch++) {
        for (n = 0; n < 128; n++) {
            if (midi_note_ticks[ch][n] != 0) {
                midi_send_short((uint8_t)(0x80u | ch), (uint8_t)n, 0);
                midi_note_ticks[ch][n] = 0;
            }
        }
        midi_send_short((uint8_t)(0xb0u | ch), 64, 0);
        midi_send_short((uint8_t)(0xb0u | ch), 123, 0);
    }
}

static void midi_step_tick(void)
{
    int ch;
    int n;
    int safety = 0;

    for (ch = 0; ch < MIDI_CHANNELS; ch++) {
        for (n = 0; n < 128; n++) {
            if (midi_note_ticks[ch][n] > 0) {
                midi_note_ticks[ch][n]--;
                if (midi_note_ticks[ch][n] == 0) {
                    midi_send_short((uint8_t)(0x80u | ch), (uint8_t)n, 0);
                }
            }
        }
    }
    if (midi_delay_ticks > 0) {
        midi_delay_ticks--;
        return;
    }
    while (music_playing && evnt_ptr && midi_delay_ticks == 0 &&
           safety++ < 256) {
        uint32_t delay = 0;
        unsigned char status;

        while (evnt_pos < evnt_size && (evnt_ptr[evnt_pos] & 0x80u) == 0) {
            delay += evnt_ptr[evnt_pos++];
        }
        if (delay > 0) {
            midi_delay_ticks = delay - 1u;
            break;
        }
        if (evnt_pos >= evnt_size) {
            if (music_loop) {
                evnt_pos = 0;
                loop_sp = 0;
                continue;
            }
            music_playing = 0;
            break;
        }
        status = evnt_ptr[evnt_pos++];
        if (status == 0xff) {
            unsigned char meta;
            uint32_t mlen;

            if (evnt_pos >= evnt_size) {
                music_playing = 0;
                break;
            }
            meta = evnt_ptr[evnt_pos++];
            mlen = read_vlq(evnt_ptr, evnt_size, &evnt_pos);
            if (meta == 0x2f) {
                if (music_loop) {
                    evnt_pos = 0;
                    loop_sp = 0;
                    continue;
                }
                music_playing = 0;
                break;
            }
            if (mlen <= evnt_size - evnt_pos) {
                evnt_pos += mlen;
            } else {
                evnt_pos = evnt_size;
            }
        } else if (status == 0xf0 || status == 0xf7) {
            uint32_t slen = read_vlq(evnt_ptr, evnt_size, &evnt_pos);

            if (slen <= evnt_size - evnt_pos) {
                evnt_pos += slen;
            } else {
                evnt_pos = evnt_size;
            }
        } else {
            uint8_t cmd = status & 0xf0u;
            uint8_t mch = status & 0x0fu;

            if (cmd == 0x80 && evnt_pos + 2 <= evnt_size) {
                uint8_t note = evnt_ptr[evnt_pos++];
                uint8_t vel = evnt_ptr[evnt_pos++];

                midi_note_ticks[mch][note] = 0;
                midi_send_short((uint8_t)(0x80u | mch), note, vel);
            } else if (cmd == 0x90 && evnt_pos + 2 <= evnt_size) {
                uint8_t note = evnt_ptr[evnt_pos++];
                uint8_t vel = evnt_ptr[evnt_pos++];
                uint32_t dur = read_vlq(evnt_ptr, evnt_size, &evnt_pos);

                if (vel == 0 || music_volume_pct <= 0) {
                    midi_note_ticks[mch][note] = 0;
                    midi_send_short((uint8_t)(0x80u | mch), note, 0);
                } else {
                    int svel = ((int)vel * music_volume_pct + 50) / 100;

                    if (svel < 1) {
                        svel = 1;
                    } else if (svel > 127) {
                        svel = 127;
                    }
                    midi_send_short((uint8_t)(0x90u | mch), note, (uint8_t)svel);
                    midi_note_ticks[mch][note] =
                        dur > 0 ? (int32_t)dur : -1;
                }
            } else if (cmd == 0xb0 && evnt_pos + 2 <= evnt_size) {
                uint8_t cc = evnt_ptr[evnt_pos++];
                uint8_t val = evnt_ptr[evnt_pos++];

                if (cc == 7) {
                    uint8_t scaled;

                    midi_ch[mch].volume = val;
                    scaled = (uint8_t)(((int)val * music_volume_pct + 50) / 100);
                    if (scaled > 127) {
                        scaled = 127;
                    }
                    midi_send_short((uint8_t)(0xb0u | mch), 7, scaled);
                } else if (cc == 121) {
                    uint8_t scaled;

                    midi_send_short((uint8_t)(0xb0u | mch), cc, val);
                    scaled = (uint8_t)(((int)midi_ch[mch].volume *
                                        music_volume_pct + 50) / 100);
                    if (scaled > 127) {
                        scaled = 127;
                    }
                    midi_send_short((uint8_t)(0xb0u | mch), 7, scaled);
                } else if (cc == 116 && loop_sp < 4) {
                    loop_stack[loop_sp].active = 1;
                    loop_stack[loop_sp].pos = evnt_pos;
                    loop_stack[loop_sp].count = (int)val;
                    loop_stack[loop_sp].remaining =
                        val == 0 ? 1 : (int32_t)val;
                    loop_sp++;
                } else if (cc == 117 && loop_sp > 0) {
                    XmidiLoopFrame *lf = &loop_stack[loop_sp - 1];

                    if (val >= 64 && lf->active) {
                        if (lf->count == 0 && music_loop) {
                            evnt_pos = lf->pos;
                        } else if (lf->remaining > 1) {
                            lf->remaining--;
                            evnt_pos = lf->pos;
                        } else {
                            loop_sp--;
                        }
                    } else {
                        loop_sp--;
                    }
                } else {
                    midi_send_short((uint8_t)(0xb0u | mch), cc, val);
                }
            } else if (cmd == 0xc0 && evnt_pos < evnt_size) {
                uint8_t prog = evnt_ptr[evnt_pos++];

                midi_ch[mch].program = prog;
                midi_send_short((uint8_t)(0xc0u | mch), prog, 0);
            } else if (cmd == 0xd0 && evnt_pos < evnt_size) {
                uint8_t pressure = evnt_ptr[evnt_pos++];

                midi_send_short((uint8_t)(0xd0u | mch), pressure, 0);
            } else if ((cmd == 0xa0 || cmd == 0xe0) &&
                       evnt_pos + 2 <= evnt_size) {
                uint8_t d1 = evnt_ptr[evnt_pos++];
                uint8_t d2 = evnt_ptr[evnt_pos++];

                midi_send_short((uint8_t)(cmd | mch), d1, d2);
            }
        }
    }
}

static int SDLCALL midi_thread_main(void *unused)
{
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 last = SDL_GetPerformanceCounter();
    double acc = 0.0;

    (void)unused;
    while (!midi_thread_stop) {
        Uint64 now = SDL_GetPerformanceCounter();
        double dt = freq > 0 ? (double)(now - last) / (double)freq : 0.004;

        last = now;
        if (dt > 0.05) {
            dt = 0.05;
        }
        acc += dt * 120.0;
        SDL_LockMutex(midi_mutex);
        if (music_playing && midi_out) {
            int ticks = 0;

            while (acc >= 1.0 && ticks < 8) {
                midi_step_tick();
                acc -= 1.0;
                ticks++;
            }
        } else {
            acc = 0.0;
        }
        SDL_UnlockMutex(midi_mutex);
        SDL_Delay(4);
    }
    return 0;
}
#endif

static void voice_note_off(OplVoice *v)
{
    if (!v || !v->active) {
        return;
    }
    v->mod_env.stage = ENV_RELEASE;
    v->car_env.stage = ENV_RELEASE;
}

static void start_voice(uint8_t ch, uint8_t note, uint8_t vel,
                        uint32_t duration_ticks, int sample_rate)
{
    int slot = -1;
    uint32_t oldest = 0xffffffffu;
    int i;
    OplVoice *v;
    int semi;

    for (i = 0; i < OPL_VOICES; i++) {
        if (!voices[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        for (i = 0; i < OPL_VOICES; i++) {
            if (voices[i].car_env.stage == ENV_RELEASE &&
                voice_ages[i] < oldest) {
                oldest = voice_ages[i];
                slot = i;
            }
        }
    }
    if (slot < 0) {
        oldest = 0xffffffffu;
        for (i = 0; i < OPL_VOICES; i++) {
            if (voice_ages[i] < oldest) {
                oldest = voice_ages[i];
                slot = i;
            }
        }
    }
    if (slot < 0) {
        return;
    }
    v = &voices[slot];
    memset(v, 0, sizeof(*v));
    v->active = 1;
    v->midi_ch = ch;
    v->note = note;
    v->velocity = vel;
    v->is_drum = (ch == 9);
    if (v->is_drum) {
        v->patch = drum_patches[note & 0x7fu];
        v->base_freq = (note == 36 || note == 35) ? 65.0 : 140.0;
        v->noise_state = 0x12345678u ^ ((uint32_t)note << 8);
    } else {
        uint8_t prog = midi_ch[ch].program;

        v->patch = melodic_patches[prog];
        semi = (int)note + (int)v->patch.transpose;
        if (semi < 12) {
            semi = 12;
        } else if (semi > 115) {
            semi = 115;
        }
        v->base_freq = 440.0 * pow(2.0, ((double)semi - 69.0) / 12.0);
    }
    v->duration_samples =
        duration_ticks > 0
            ? (int32_t)((double)duration_ticks * samples_per_xmidi_tick)
            : -1;
    init_env(&v->mod_env, v->patch.mod_ad, v->patch.mod_sr, sample_rate,
             v->is_drum);
    init_env(&v->car_env, v->patch.car_ad, v->patch.car_sr, sample_rate,
             v->is_drum);
    voice_ages[slot] = voice_age++;
}

static void process_xmidi_events(int sample_rate)
{
    int safety = 0;

    while (music_playing && evnt_ptr && samples_until_event <= 0.0 &&
           safety++ < 512) {
        uint32_t delay = 0;
        unsigned char status;

        while (evnt_pos < evnt_size && (evnt_ptr[evnt_pos] & 0x80u) == 0) {
            delay += evnt_ptr[evnt_pos++];
        }
        if (delay > 0) {
            samples_until_event += (double)delay * samples_per_xmidi_tick;
            break;
        }
        if (evnt_pos >= evnt_size) {
            if (music_loop) {
                evnt_pos = 0;
                loop_sp = 0;
                continue;
            }
            music_playing = 0;
            break;
        }
        status = evnt_ptr[evnt_pos++];
        if (status == 0xff) {
            unsigned char meta;
            uint32_t mlen;

            if (evnt_pos >= evnt_size) {
                music_playing = 0;
                break;
            }
            meta = evnt_ptr[evnt_pos++];
            mlen = read_vlq(evnt_ptr, evnt_size, &evnt_pos);
            if (meta == 0x2f) {
                if (music_loop) {
                    evnt_pos = 0;
                    loop_sp = 0;
                    continue;
                }
                music_playing = 0;
                break;
            }
            if (mlen <= evnt_size - evnt_pos) {
                evnt_pos += mlen;
            } else {
                evnt_pos = evnt_size;
            }
        } else if (status == 0xf0 || status == 0xf7) {
            uint32_t slen = read_vlq(evnt_ptr, evnt_size, &evnt_pos);

            if (slen <= evnt_size - evnt_pos) {
                evnt_pos += slen;
            } else {
                evnt_pos = evnt_size;
            }
        } else {
            uint8_t cmd = status & 0xf0u;
            uint8_t ch = status & 0x0fu;

            if (cmd == 0x80 && evnt_pos + 2 <= evnt_size) {
                uint8_t note = evnt_ptr[evnt_pos++];
                int i;

                evnt_pos++;
                for (i = 0; i < OPL_VOICES; i++) {
                    if (voices[i].active && voices[i].midi_ch == ch &&
                        voices[i].note == note) {
                        if (midi_ch[ch].sustain >= 64) {
                            voices[i].sustain_held = 1;
                        } else {
                            voice_note_off(&voices[i]);
                        }
                    }
                }
            } else if (cmd == 0x90 && evnt_pos + 2 <= evnt_size) {
                uint8_t note = evnt_ptr[evnt_pos++];
                uint8_t vel = evnt_ptr[evnt_pos++];
                uint32_t dur = read_vlq(evnt_ptr, evnt_size, &evnt_pos);

                if (vel == 0) {
                    int i;

                    for (i = 0; i < OPL_VOICES; i++) {
                        if (voices[i].active && voices[i].midi_ch == ch &&
                            voices[i].note == note) {
                            voice_note_off(&voices[i]);
                        }
                    }
                } else {
                    start_voice(ch, note, vel, dur, sample_rate);
                }
            } else if (cmd == 0xb0 && evnt_pos + 2 <= evnt_size) {
                uint8_t cc = evnt_ptr[evnt_pos++];
                uint8_t val = evnt_ptr[evnt_pos++];

                if (cc == 7) {
                    midi_ch[ch].volume = val;
                } else if (cc == 11) {
                    midi_ch[ch].expression = val;
                } else if (cc == 64) {
                    midi_ch[ch].sustain = val;
                    if (val < 64) {
                        int i;

                        for (i = 0; i < OPL_VOICES; i++) {
                            if (voices[i].active && voices[i].midi_ch == ch &&
                                voices[i].sustain_held) {
                                voices[i].sustain_held = 0;
                                voice_note_off(&voices[i]);
                            }
                        }
                    }
                } else if (cc == 116 && loop_sp < 4) {
                    loop_stack[loop_sp].active = 1;
                    loop_stack[loop_sp].pos = evnt_pos;
                    loop_stack[loop_sp].count = (int)val;
                    loop_stack[loop_sp].remaining =
                        val == 0 ? 1 : (int32_t)val;
                    loop_sp++;
                } else if (cc == 117 && loop_sp > 0) {
                    XmidiLoopFrame *lf = &loop_stack[loop_sp - 1];

                    if (val >= 64 && lf->active) {
                        if (lf->count == 0 && music_loop) {
                            evnt_pos = lf->pos;
                        } else if (lf->remaining > 1) {
                            lf->remaining--;
                            evnt_pos = lf->pos;
                        } else {
                            loop_sp--;
                        }
                    } else {
                        loop_sp--;
                    }
                } else if (cc == 120 || cc == 123) {
                    int i;

                    for (i = 0; i < OPL_VOICES; i++) {
                        if (voices[i].active && voices[i].midi_ch == ch) {
                            voice_note_off(&voices[i]);
                        }
                    }
                }
            } else if (cmd == 0xc0 && evnt_pos < evnt_size) {
                midi_ch[ch].program = evnt_ptr[evnt_pos++];
            } else if (cmd == 0xd0 && evnt_pos < evnt_size) {
                evnt_pos++;
            } else if (cmd == 0xa0 && evnt_pos + 2 <= evnt_size) {
                evnt_pos += 2;
            } else if (cmd == 0xe0 && evnt_pos + 2 <= evnt_size) {
                uint8_t lsb = evnt_ptr[evnt_pos++];
                uint8_t msb = evnt_ptr[evnt_pos++];

                midi_ch[ch].pitch_bend =
                    (int16_t)(((int)(msb << 7) | lsb) - 8192);
            }
        }
    }
}

void war_music_init(const char *opl_path)
{
    load_opl_gtl(opl_path);
#ifdef _WIN32
    {
        const char *drv = SDL_GetCurrentAudioDriver();

        if (!getenv("WAR_NATIVE_NO_SOUND") && !getenv("WAR_NATIVE_MUSIC_OPL") &&
            (!drv || strcmp(drv, "dummy") != 0)) {
            if (midiOutOpen(&midi_out, MIDI_MAPPER, 0, 0, CALLBACK_NULL) ==
                MMSYSERR_NOERROR) {
                midi_mutex = SDL_CreateMutex();
                midi_thread_stop = 0;
                midi_thread = SDL_CreateThread(midi_thread_main,
                                               "war-midi", NULL);
                midi_apply_channel_volumes();
                fprintf(stderr, "music: Windows MIDI device opened\n");
            } else {
                midi_out = NULL;
            }
        }
    }
#endif
}

void war_music_shutdown(void)
{
    war_music_stop();
#ifdef _WIN32
    if (midi_thread) {
        midi_thread_stop = 1;
        SDL_WaitThread(midi_thread, NULL);
        midi_thread = NULL;
    }
    if (midi_out) {
        midi_all_notes_off();
        midiOutReset(midi_out);
        midiOutClose(midi_out);
        midi_out = NULL;
    }
    if (midi_mutex) {
        SDL_DestroyMutex(midi_mutex);
        midi_mutex = NULL;
    }
#endif
    free(xmidi_data);
    xmidi_data = NULL;
    xmidi_size = 0;
}

int war_music_play_resource(const unsigned char *war, size_t war_size,
                            unsigned int resource_id, int loop)
{
    unsigned char *res = NULL;
    size_t size = 0;
    const unsigned char *evnt = NULL;
    size_t esize = 0;
    unsigned int load_id = resource_id;

    if (!patches_loaded) {
        init_default_patches();
        patches_loaded = 1;
    }
#ifdef _WIN32
    if (midi_out && resource_id >= 0x11u && resource_id <= 0x1fu) {
        load_id = resource_id - 0x0fu;
    }
#endif
    if (music_playing && music_track_id == resource_id) {
        return 1;
    }
    if (!war || war_size == 0) {
        return 0;
    }
    res = war_load_resource(war, war_size, load_id, &size);
    if ((!res || !parse_xmidi_evnt(res, size, &evnt, &esize)) &&
        load_id != resource_id) {
        free(res);
        load_id = resource_id;
        res = war_load_resource(war, war_size, load_id, &size);
    }
    if (!res || !parse_xmidi_evnt(res, size, &evnt, &esize)) {
        free(res);
        return 0;
    }
#ifdef _WIN32
    if (midi_mutex) {
        SDL_LockMutex(midi_mutex);
    }
    if (midi_out) {
        midi_all_notes_off();
    }
#endif
    music_playing = 0;
    free(xmidi_data);
    xmidi_data = res;
    xmidi_size = size;
    evnt_ptr = evnt;
    evnt_size = esize;
    music_loop = loop ? 1 : 0;
    music_track_id = resource_id;
    reset_midi_state(22050);
#ifdef _WIN32
    if (midi_out) {
        midi_apply_channel_volumes();
    }
#endif
    music_playing = 1;
#ifdef _WIN32
    if (midi_mutex) {
        SDL_UnlockMutex(midi_mutex);
    }
#endif
    return 1;
}

void war_music_stop(void)
{
#ifdef _WIN32
    if (midi_mutex) {
        SDL_LockMutex(midi_mutex);
    }
    if (midi_out) {
        midi_all_notes_off();
        midiOutReset(midi_out);
    }
#endif
    music_playing = 0;
    music_track_id = 0;
    evnt_ptr = NULL;
    evnt_size = 0;
    evnt_pos = 0;
    memset(voices, 0, sizeof(voices));
#ifdef _WIN32
    if (midi_mutex) {
        SDL_UnlockMutex(midi_mutex);
    }
#endif
}

void war_music_set_volume(int volume_pct)
{
    if (volume_pct < 0) {
        volume_pct = 0;
    } else if (volume_pct > 100) {
        volume_pct = 100;
    }
#ifdef _WIN32
    if (midi_mutex) {
        SDL_LockMutex(midi_mutex);
    }
#endif
    music_volume_pct = volume_pct;
#ifdef _WIN32
    if (midi_out) {
        if (music_volume_pct <= 0) {
            midi_all_notes_off();
        }
        midi_apply_channel_volumes();
    }
    if (midi_mutex) {
        SDL_UnlockMutex(midi_mutex);
    }
#endif
}

int war_music_active_track(void)
{
    return music_playing ? (int)music_track_id : 0;
}

void war_music_render(int16_t *out, int samples, int sample_rate, int volume_pct)
{
    int s;
    double master_gain;

    if (!out || samples <= 0 || sample_rate <= 0 || !music_playing ||
        volume_pct <= 0) {
        return;
    }
#ifdef _WIN32
    if (midi_out) {
        return;
    }
#endif
    if (volume_pct > 100) {
        volume_pct = 100;
    }
    master_gain = (double)volume_pct / 100.0;
    for (s = 0; s < samples; s++) {
        double mix = 0.0;
        int i;

        if (samples_until_event <= 0.0) {
            process_xmidi_events(sample_rate);
        }
        samples_until_event -= 1.0;
        for (i = 0; i < OPL_VOICES; i++) {
            OplVoice *v = &voices[i];
            double m_env;
            double c_env;
            double freq;
            double fb;
            double mod_out;
            double car_out;
            double ch_gain;

            if (!v->active) {
                continue;
            }
            if (v->duration_samples > 0) {
                v->duration_samples--;
                if (v->duration_samples == 0) {
                    voice_note_off(v);
                }
            }
            m_env = step_env(&v->mod_env);
            c_env = step_env(&v->car_env);
            if (v->car_env.stage == ENV_OFF) {
                v->active = 0;
                continue;
            }
            freq = v->base_freq;
            if (!v->is_drum && midi_ch[v->midi_ch].pitch_bend != 0) {
                double semis =
                    (double)midi_ch[v->midi_ch].pitch_bend / 8192.0 * 2.0;

                freq *= pow(2.0, semis / 12.0);
            }
            ch_gain = ((double)v->velocity / 127.0) *
                      ((double)midi_ch[v->midi_ch].volume / 127.0) *
                      ((double)midi_ch[v->midi_ch].expression / 127.0);
            if (v->is_drum) {
                v->noise_state = v->noise_state * 1664525u + 1013904223u;
                {
                    double noise =
                        ((double)((int32_t)(v->noise_state >> 16)) / 32768.0) -
                        1.0;
                    double tone = sin(2.0 * M_PI * v->car_phase);

                    v->car_phase += freq / (double)sample_rate;
                    if (v->note == 35 || v->note == 36) {
                        car_out = tone * 0.85 + noise * 0.15;
                    } else {
                        car_out = tone * 0.65 + noise * 0.25;
                    }
                    mix += car_out * c_env * ch_gain * 0.25;
                }
            } else {
                double m_freq = freq * opl_mult(v->patch.mod_ave);
                double c_freq = freq * opl_mult(v->patch.car_ave);
                int fb_bits = (v->patch.fb_conn >> 1) & 7;
                double fb_amt = fb_bits > 0 ? (double)(1 << fb_bits) * 0.002
                                            : 0.0;
                double m_amp = opl_tl_gain(v->patch.mod_ksl) * m_env * 0.28;
                double c_amp = opl_tl_gain(v->patch.car_ksl) * c_env;

                fb = v->mod_prev * fb_amt;
                mod_out = opl_wave(v->mod_phase + fb, v->patch.mod_ws) * m_amp;
                v->mod_prev = mod_out;
                if (v->patch.fb_conn & 1u) {
                    car_out = (opl_wave(v->car_phase, v->patch.car_ws) +
                               mod_out * 0.35) *
                              c_amp;
                } else {
                    car_out = opl_wave(v->car_phase + mod_out,
                                       v->patch.car_ws) *
                              c_amp;
                }
                v->mod_phase += m_freq / (double)sample_rate;
                v->car_phase += c_freq / (double)sample_rate;
                if (v->mod_phase >= 1.0) {
                    v->mod_phase -= floor(v->mod_phase);
                }
                if (v->car_phase >= 1.0) {
                    v->car_phase -= floor(v->car_phase);
                }
                mix += car_out * ch_gain * 0.30;
            }
        }
        {
            double sample = (double)out[s] + mix * master_gain * 6500.0;

            if (sample > 32767.0) {
                sample = 32767.0;
            } else if (sample < -32768.0) {
                sample = -32768.0;
            }
            out[s] = (int16_t)sample;
        }
    }
}
