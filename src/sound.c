#include "sound.h"

#include "common.h"

#include <pspaudio.h>
#include <pspthreadman.h>

#define AUDIO_RATE    44100
#define AUDIO_SAMPLES 1024
#define MAX_NOTES     12

typedef struct {
    volatile int active;
    float phase;
    int pos;
    int delay;
    int dur;
    float f0, f1, vol;
    int wave; /* 0 sine, 1 square, 2 noise */
} Note;

static Note notes[MAX_NOTES];
static volatile int audio_run = 0;
static volatile int audio_lock = 0;
static int audio_ch = -1;
static int audio_thid = -1;
static unsigned int noise_state = 12345u;

static void lock(void)
{
    while (audio_lock) {
    }
    audio_lock = 1;
}

static void unlock(void)
{
    audio_lock = 0;
}

static int audio_thread(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    short buf[AUDIO_SAMPLES];

    while (audio_run) {
        for (int i = 0; i < AUDIO_SAMPLES; i++) {
            float mix = 0.0f;

            for (int n = 0; n < MAX_NOTES; n++) {
                Note *nt = &notes[n];
                if (!nt->active)
                    continue;

                if (nt->delay > 0) {
                    nt->delay--;
                    continue;
                }

                if (nt->pos >= nt->dur) {
                    nt->active = 0;
                    continue;
                }

                float t = (float)nt->pos / (float)nt->dur;
                float f = nt->f0 + (nt->f1 - nt->f0) * t;

                nt->phase += 6.2831853f * f / (float)AUDIO_RATE;
                if (nt->phase > 6.2831853f)
                    nt->phase -= 6.2831853f;

                float s;
                if (nt->wave == 0) {
                    s = sinf(nt->phase);
                } else if (nt->wave == 1) {
                    s = (nt->phase < 3.1415926f) ? 1.0f : -1.0f;
                } else {
                    noise_state = noise_state * 1103515245u + 12345u;
                    s = (float)((noise_state >> 16) & 0x7FFF) / 16384.0f - 1.0f;
                }

                float env = 1.0f - t;
                mix += s * env * nt->vol;
                nt->pos++;
            }

            if (mix > 1.0f)
                mix = 1.0f;
            if (mix < -1.0f)
                mix = -1.0f;

            buf[i] = (short)(mix * 12000.0f);
        }

        sceAudioOutputBlocking(audio_ch, PSP_AUDIO_VOLUME_MAX, buf);
    }

    return 0;
}

void sound_play(float f0, float f1, float dur, float vol, int wave, float delay)
{
    if (audio_ch < 0)
        return;

    lock();
    for (int i = 0; i < MAX_NOTES; i++) {
        Note *nt = &notes[i];
        if (nt->active)
            continue;

        nt->phase = 0.0f;
        nt->pos = 0;
        nt->delay = (int)(delay * (float)AUDIO_RATE);
        nt->dur = (int)(dur * (float)AUDIO_RATE);
        if (nt->dur < 1)
            nt->dur = 1;
        nt->f0 = f0;
        nt->f1 = f1;
        nt->vol = vol;
        nt->wave = wave;
        nt->active = 1;
        break;
    }
    unlock();
}

void sound_init(void)
{
    for (int i = 0; i < MAX_NOTES; i++)
        notes[i].active = 0;

    for (int ch = 0; ch < 8; ch++) {
        int res = sceAudioChReserve(ch, AUDIO_SAMPLES, PSP_AUDIO_FORMAT_MONO);
        if (res >= 0) {
            audio_ch = res;
            break;
        }
    }
    if (audio_ch < 0)
        return;

    audio_run = 1;
    audio_thid = sceKernelCreateThread("audio", audio_thread, 0x12, 0x2000, 0, 0);
    if (audio_thid < 0) {
        audio_run = 0;
        sceAudioChRelease(audio_ch);
        audio_ch = -1;
        return;
    }

    sceKernelStartThread(audio_thid, 0, 0);
}

void sound_catch(int golden)
{
    if (golden) {
        sound_play(900.0f, 1800.0f, 0.12f, 0.5f, 1, 0.0f);
        sound_play(1800.0f, 1800.0f, 0.10f, 0.35f, 0, 0.09f);
        sound_play(2400.0f, 2400.0f, 0.10f, 0.30f, 0, 0.17f);
    } else {
        sound_play(700.0f, 1400.0f, 0.08f, 0.45f, 1, 0.0f);
        sound_play(1400.0f, 1400.0f, 0.05f, 0.30f, 0, 0.05f);
    }
}

void sound_miss(void)
{
    sound_play(180.0f, 90.0f, 0.20f, 0.6f, 1, 0.0f);
    sound_play(2500.0f, 400.0f, 0.12f, 0.35f, 2, 0.0f);
}

void sound_over(void)
{
    sound_play(660.0f, 660.0f, 0.16f, 0.5f, 1, 0.0f);
    sound_play(520.0f, 520.0f, 0.16f, 0.5f, 1, 0.18f);
    sound_play(390.0f, 330.0f, 0.30f, 0.5f, 1, 0.36f);
}

void sound_start(void)
{
    sound_play(500.0f, 900.0f, 0.12f, 0.4f, 1, 0.0f);
}

void sound_pause(void)
{
    sound_play(600.0f, 500.0f, 0.08f, 0.3f, 1, 0.0f);
}
