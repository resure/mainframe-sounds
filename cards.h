#pragma once
#include "machines.h"

typedef struct {
    uint32_t rng;
    int group, remaining, cadence, period, stack, bounce, release;
    float meter, position, duration, pressure, step, motor, drive, rumble, brush, edge, flutter, slap, bite, tooth;
    float casework[2], picker[2], stock[2], tray[2], wire[2];
} CardReader;

static inline float card_random(CardReader *c) {
    c->rng = c->rng * 1664525u + 1013904223u;
    return (c->rng >> 8) * (1.f / 16777216.f);
}

static inline void card_advance(CardReader *c, float activity, float *knock, float *flick) {
    if (!c->group) {
        int cards = 2 + (int)(card_random(c) * (2 + 11 * activity));
        c->group = workload_length(cards, c->duration, 1);
        c->cadence = 3870 + (int)(card_random(c) * 1750 + 3270 * (1 - activity));
        c->remaining = 1750 + (int)(card_random(c) * 2320);
        *knock = 1.f;
        *flick = -.56f;
    } else if (c->release) {
        c->release = c->group = 0;
        c->remaining = 0;
        c->position = 0;
        *knock = -.76f;
        *flick = .42f;
    } else if (c->period && c->group == 1) {
        c->period = 0;
        c->position = 1;
        c->release = 1;
        c->remaining = 1250 + (int)(card_random(c) * 2400);
        *flick = -.37f;
    } else {
        if (c->period) --c->group;
        c->period = c->remaining = (int)(c->cadence * (.96f + .08f * card_random(c)));
        c->step = 1.f / c->period;
        c->stack = (int)(c->period * (.17f + .07f * card_random(c)));
        c->bounce = c->stack - 135 - (int)(card_random(c) * 265);
        c->pressure = .47f + .53f * card_random(c);
        *knock = -.42f * c->pressure;
        *flick = .15f + .34f * card_random(c);
    }
}

static inline float card_sample(CardReader *c, float activity, float speed, float airflow) {
    float noise = 2.f * card_random(c) - 1.f;
    float knock = 0, flick = 0, drag = 0;
    if (activity <= .001f || speed <= .78f) {
        c->group = c->period = c->remaining = c->release = 0;
        c->position = 0;
    } else if (!c->remaining) {
        card_advance(c, activity, &knock, &flick);
    }
    if (c->period) {
        c->position = (c->period - c->remaining) * c->step;
        drag = c->pressure * fmaxf(0, 1.f - 3.6f * fabsf(c->position - .37f));
        c->tooth += 12.f * c->step;
        if (c->tooth >= 1.f) {
            c->tooth -= 1.f;
            c->bite = drag * card_random(c);
        }
        if (c->remaining == c->period * 7 / 8) {
            knock = .34f * c->pressure;
            flick = -.23f - .31f * card_random(c);
        } else if (c->remaining == c->stack) {
            knock = .85f * c->pressure;
            flick = .45f + .55f * c->pressure;
        } else if (c->remaining == c->bounce) {
            flick = -.16f - .48f * card_random(c);
        }
    }
    if (c->remaining) --c->remaining;
    c->meter = c->meter > .0001f ? c->meter * .99945f : 0;
    c->meter = fmaxf(c->meter, fmaxf(fabsf(knock), fabsf(flick)));
    if (c->group) c->drive += .0011f * (1.f - c->drive);
    else c->drive *= .99962f;
    c->rumble += .024f * (noise - c->rumble);
    c->brush += .14f * (noise - c->brush);
    c->edge += .47f * (noise - c->edge);
    float motor = machine_turn(&c->motor, speed * (58.6f + 1.6f * c->drive + 2.4f * c->rumble));
    float sound = airflow * (.005f * (machine_sine(motor * 2) + machine_sine(motor)) + .013f * (c->rumble + c->brush));
    if (!c->group && c->drive < .0001f) {
        c->drive = 0;
        return sound * speed;
    }
    sound += c->drive * (.014f * machine_sine(motor * 3) + .008f * machine_sine(motor * 6) + .08f * c->rumble);
    c->flutter = c->flutter > .00001f || drag ? c->flutter + .017f * (drag - c->flutter) : 0;
    c->slap = fmaxf(c->slap > .00001f ? .9966f * c->slap : 0, fabsf(flick));
    c->bite = c->bite > .00001f ? .987f * c->bite : 0;
    float paper = (c->edge - c->brush) + .78f * (c->brush - c->rumble);
    float texture = c->flutter * .104f + .134f * c->bite + .129f * c->slap + 1.e-15f;
    sound += texture * paper;
    float impulse = knock + .17f * flick;
    float bend = flick + texture * .66f * noise;
    sound += .0021f * machine_ring(c->casework, impulse + texture * noise * .19f, 1.9962462f, .9965338f);
    sound += .0069f * machine_ring(c->picker, impulse + texture * noise * .28f, 1.9912987f, .9938004f);
    sound += .0148f * machine_ring(c->stock, bend, 1.9723841f, .9846864f);
    sound += .0206f * machine_ring(c->tray, bend, 1.9288069f, .9771177f);
    sound += .0168f * machine_ring(c->wire, bend, 1.8160273f, .9422131f);
    return speed * sound;
}
