#pragma once

#include "machines.h"

typedef struct {
    float arm[2], leaf[2], tip[2];
    float armPole, leafPole, tipPole;
    float armGain, leafGain, tipGain;
    float force, bounce;
    int delay;
} RelayStrike;

typedef struct {
    uint32_t rng, contacts, pending;
    int group, remaining, cadence, circuit, bit, voice, ringing;
    float meter, mains, mount[2], tray[2], grit, edge, duration;
    RelayStrike strikes[4];
} RelayComputer;

static inline float relay_random(RelayComputer *r) {
    r->rng = 1664525u * r->rng + 1013904223u;
    return (r->rng >> 8) * (1.f / 16777216.f);
}

static inline void relay_clock(RelayComputer *r, float activity) {
    if (!r->group) {
        int cycles = 1 + (int)(activity * (4 + 18 * relay_random(r)));
        r->group = workload_length(cycles, r->duration, 1) + 1;
        r->cadence = (int)((1.2f - .62f * activity) * (1750 + 3440 * relay_random(r)));
        r->circuit = (int)(3 * relay_random(r));
        r->bit = (int)(28 * relay_random(r));
    }
    if (r->group == 1) {
        r->pending = r->contacts;
    } else if (r->circuit == 0) {
        uint32_t sum = r->contacts + (1u << r->bit);
        r->pending = sum ^ r->contacts;
    } else if (r->circuit == 1) {
        uint32_t trailing = 1u << ((r->bit + 29) & 31);
        r->pending = (1u << r->bit) | (r->contacts & trailing);
        r->bit = (r->bit + 1) & 31;
    } else {
        for (int i = 0; i < 3; i++)
            r->pending |= 1u << ((r->bit + (int)(8 * relay_random(r))) & 31);
    }
}

static inline void relay_event(RelayComputer *r, float activity) {
    if (!r->pending) relay_clock(r, activity);
    int index = __builtin_ctz(r->pending);
    r->pending &= r->pending - 1;
    r->contacts ^= 1u << index;
    int pull = (r->contacts >> index) & 1;
    float size = (float)((index * 13) & 31) / 31;
    float strength = (.64f + .36f * relay_random(r)) * (pull ? 1.f : .72f);
    RelayStrike *s = &r->strikes[r->voice];
    r->voice = (r->voice + 1) & 3;
    float arm = .121f + .056f * size;
    float leaf = .232f + .144f * (1.f - size) + (pull ? 0 : .028f);
    float tip = .367f + .385f * relay_random(r);
    s->armPole = 1.975f * cosf(arm);
    s->leafPole = 1.978f * cosf(leaf);
    s->tipPole = 1.949f * cosf(tip);
    s->armGain = .062f * arm;
    s->leafGain = (pull ? .054f : .069f) * leaf;
    s->tipGain = .096f * tip;
    s->force = ((index & 1) == pull ? 1.f : -1.f) * strength;
    s->bounce = -s->force * (.27f + .37f * relay_random(r));
    s->delay = 51 + (int)(124 * relay_random(r));
    r->ringing = 2500;
    r->meter = fmaxf(r->meter, strength);
    if (r->pending) r->remaining = 62 + (int)(235 * relay_random(r));
    else if (--r->group > 1 || r->contacts)
        r->remaining = (int)(r->cadence * (.72f + .55f * relay_random(r)));
    else {
        r->group = 0;
        r->remaining = 0;
    }
}

static inline float relay_sample(RelayComputer *r, float activity, float speed, float airflow) {
    if (activity <= .001f || speed <= .78f) {
        r->group = r->remaining = 0;
        r->contacts = r->pending = 0;
    } else if (--r->remaining <= 0) relay_event(r, activity);
    r->meter = r->meter > .0001f ? .9995f * r->meter : 0;
    float hum = machine_turn(&r->mains, 60.f);
    float sound = .0042f * machine_sine(hum) + (.002f + .0014f * airflow) * machine_sine(2 * hum);
    if (!r->ringing) return sound * speed;
    --r->ringing;
    float impact = 0;
    for (int i = 0; i < 4; i++) {
        RelayStrike *s = &r->strikes[i];
        if (s->delay && !--s->delay) s->force = s->bounce;
        impact += s->force;
        sound += machine_ring(s->arm, s->armGain * s->force, s->armPole, .97516f);
        sound += machine_ring(s->leaf, s->leafGain * s->force, s->leafPole, .97812f);
        sound += machine_ring(s->tip, s->tipGain * s->force, s->tipPole, .94965f);
        s->force = 0;
    }
    r->grit = .988f * r->grit + .172f * impact;
    float friction = r->grit * (2 * relay_random(r) - 1);
    r->edge += .47f * (friction - r->edge);
    sound += r->edge;
    sound += .00138f * machine_ring(r->mount, impact + .6f * r->edge, 1.9929f, .994f);
    sound += .0021f * machine_ring(r->tray, impact + 1.2f * r->edge, 1.9866f, .992f);
    return speed * sound;
}
