/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the kick, Expectation Reality's soft ones (see kick.h) */
#include "drums.h"
#include "kick.h"

const char *const KICK_NAME[NUM_KICKS] = { "808", "THUD", "TAPE" };
static const uint8_t KICK_ENG[NUM_KICKS] = { D_808, D_THUD, D_TAPE };
_Static_assert(sizeof(Hit) < sizeof(Kick), "Kick must hold Expectation Reality's Hit, its last byte spare (the print's mark)");

void kick_init(void) { drums_init(); }

void kick_start(Kick *k, int type, float note, float vel, float weight, float tone, uint32_t seed)
{
    HitP p;
    memset(&p, 0, sizeof p);
    p.engine = KICK_ENG[(unsigned)type % NUM_KICKS];
    p.note = note; p.vel = vel; p.weight = weight; p.entropy = 0.1f; p.bright = tone;
    p.decay = 1.0f; p.soft = 1.0f;               /* (the soft front: a low soft kick, the owner's) */
    p.seed = seed; p.gseed = seed * 2654435761u;
    hit_start((Hit *)k->mem, &p);
}

int kick_render(Kick *k, float *out, int n) { return hit_render((Hit *)k->mem, out, n); }
