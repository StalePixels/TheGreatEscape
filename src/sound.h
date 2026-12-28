#ifndef SOUND_H
#define SOUND_H
void sound_start(u8 sixty);
void sound_end(void);           /* an interrupt */
void tune_step(void);
#endif
