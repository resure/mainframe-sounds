#pragma once
#include <stdint.h>

typedef struct {
    uint32_t rng;
    float mist, air, body, low, drift, swell;
    float decay, impact, patter, pitch, dropLow, dropBand;
} Fan;

static inline float fan_sample(Fan *s) {
    uint32_t bits = s->rng ? s->rng : 1;
    bits ^= bits << 13;
    bits ^= bits >> 17;
    bits ^= bits << 5;
    s->rng = bits;
    float noise = (bits >> 8) * (1.f / 8388608.f) - 1.f;

    s->mist += .46f * (noise - s->mist);
    s->air += .38f * (s->mist - s->air);
    s->body += .093f * (s->air - s->body);
    s->low += .021f * (s->body - s->low);
    s->drift += .000028f * (noise - s->drift);
    s->swell += .00014f * (s->drift - s->swell);
    float wash = .55f * (s->body - s->low) + .12f * (s->air - s->body);

    if ((bits >> 21) == 0) {
        float size = (bits & 1023u) / 1024.f;
        s->impact = .18f + .82f * size * size;
        s->decay = .995f + .003f * size;
        s->pitch = .10f + .39f * (bits >> 10) / 2048.f;
    }
    s->impact *= s->decay;
    s->patter += .022f * (s->impact - s->patter);
    s->dropLow += s->pitch * s->dropBand;
    s->dropBand += s->pitch * (s->mist - s->dropLow - .52f * s->dropBand);
    return (wash + .40f * s->patter * s->dropBand) * (1.f + 44.f * s->swell);
}
