#ifndef SOUND_H
#define SOUND_H

void sound_init(void);
void sound_play(float f0, float f1, float dur, float vol, int wave, float delay);

/* named effects */
void sound_catch(int golden);
void sound_miss(void);
void sound_over(void);
void sound_start(void);
void sound_pause(void);

#endif
