#pragma once
#include <math.h>
#include <stdint.h>

typedef struct {
    uint32_t rng;
    int remaining, kind, age, stop;
    float pitch;
} ControlSound;

static inline float control_random(ControlSound *s) {
    s->rng = 1664525u * s->rng + 1013904223u;
    return (s->rng >> 8) * (1.f / 8388608.f) - 1.f;
}

static inline void control_trigger(ControlSound *s, int kind) {
    s->kind = kind;
    s->remaining = kind == 3 ? 720 : 3360;
    s->age = 0;
    s->stop = (kind == 2 ? 790 : 415) + (int)(68 * control_random(s));
    s->pitch = (kind == 2 ? .76f : kind == 3 ? 1.52f : 1.f) + .04f * control_random(s);
}

static inline float control_contact(int age, float pitch, float noise) {
    if (age < 0 || age >= 2200) return 0;
    float t = age * pitch;
    float decay = expf(-.005f * t);
    float shell = decay * (.46f * sinf(.044f * t) + .32f * sinf(.116f * t) * decay);
    float snap = expf(-.026f * t) * (.51f * sinf(.289f * t) + .31f * sinf(.611f * t) + .49f * noise);
    return shell + snap;
}

static inline float control_sample(ControlSound *s) {
    if (!s->remaining) return 0;
    --s->remaining;
    int t = s->age++;
    float noise = control_random(s);
    float click = control_contact(t, 1.3f * s->pitch, noise);
    if (s->kind == 3) return .0537f * click;
    int stop = t - s->stop;
    float body = control_contact(stop, s->pitch, noise);
    float bounce = control_contact(stop - 149, 1.09f * s->pitch, noise);
    if (s->kind == 2) return .21f * (.78f * click - body + .33f * bounce);
    return .15f * (.53f * click - body + .24f * bounce);
}
