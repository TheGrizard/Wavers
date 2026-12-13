/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: track 1's kick, Expectation Reality's drum voices (drums.c: its 808, THUD, TAPE), behind a small door so their
 * names don't meet After Images' voices'. Mono */
#ifndef WV_KICK_H
#define WV_KICK_H
#include <stdint.h>
enum { KICK_808, KICK_THUD, KICK_TAPE, NUM_KICKS };
extern const char *const KICK_NAME[NUM_KICKS];
typedef struct { uint32_t mem[424]; } Kick;      /* (Expectation Reality's Hit, opaque: 1.7 KB; v0.11: was 2.5 KB, 0.9 KB
                                                    of each never used, out of the tape) */
void kick_init(void);
void kick_start(Kick *k, int type, float note, float vel, float weight, float tone, uint32_t seed);
int kick_render(Kick *k, float *out, int n);    /* added into out; 1 while it sounds */
#endif
