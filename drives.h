#pragma once

#include <math.h>
#include <stdint.h>

typedef struct {
    float x, y;
} DriveMode;

enum DriveTask { RandomSeek, TrackRead, Sweep, Retry };

typedef struct Drive {
    uint32_t rng;
    float spindle, flutter, air, hiss, rumble, strike, scrape, meter;
    enum DriveTask task;
    float force, position, tone, drift;
    int cadence, interval;
    int loaded, delay, burst, steps, direction;
    float idle;
    DriveMode modes[5];
} Drive;

static inline float drive_random(Drive *d) {
    d->rng = d->rng * 1664525u + 1013904223u;
    return (d->rng >> 8) * (1.0f / 16777216.0f);
}

static inline float drive_meter(Drive *d) {
    return d->meter;
}

static inline float drive_seek(Drive *d, int scsi, float activity) {
    float hit;
    if (!d->steps) {
        if (!d->burst) {
            if (activity <= 0.0f) return 0;
            if (d->idle > 0) {
                d->idle -= (.12f + activity) / (1.02f - activity);
                return 0;
            }
            float choice = drive_random(d);
            d->task = choice < .43f ? RandomSeek : choice < .74f ? TrackRead :
                      choice < .91f ? Sweep : Retry;
            d->burst = 2 + (int)((3 + activity * (scsi ? 19 : 7)) * drive_random(d));
            d->cadence = (scsi ? 400 : 800) * (1 + (int)(drive_random(d) * 5));
            if (d->task == Retry) d->burst = 2 + (int)(4 * drive_random(d));
        }
        float target = drive_random(d);
        switch (d->task) {
            case TrackRead:
                target = d->position + .006f + target * .026f;
                if (target > 1.f) target -= 1.f;
                break;
            case Sweep:
                target = d->position > .5f ? .18f * target : 1.f - .18f * target;
                break;
            case Retry:
                target = d->position > .5f ? .34f : .57f;
                break;
            case RandomSeek:
                break;
        }
        float travel = fabsf(target - d->position);
        d->direction = target < d->position ? -1 : 1;
        d->position = target;
        d->tone = .52f + .72f * target + .18f * drive_random(d);
        d->force = .39f + .58f * sqrtf(travel);
        d->steps = scsi ? 1 : 1 + (int)(travel * 26);
        d->interval = 106 + (int)(drive_random(d) * 40);
        d->delay = scsi ? 90 + (int)(480 * sqrtf(travel)) : d->interval + 58;
        hit = d->force;
    } else if (--d->steps) {
        d->delay = d->interval + (d->steps < 4 ? 19 * (4 - d->steps) : 0);
        hit = .2f + .2f * drive_random(d);
    } else {
        hit = -1.12f * d->force;
        float pause = drive_random(d);
        if (--d->burst > 0 && activity > 0) {
            if (d->task == TrackRead) d->delay = d->cadence + (int)(pause * 80);
            else if (d->task == Retry) d->delay = 4 * d->cadence + 1650;
            else d->delay = (scsi ? 185 : 950) + (int)(pause * pause * (scsi ? 1250 : 5100));
        } else {
            d->burst = 0;
            d->delay = 1700;
            d->idle = 500 + 47000 * pause;
        }
    }
    d->strike = fabsf(hit);
    d->meter = fmaxf(d->meter, .48f + .46f * d->strike);
    return hit * d->direction;
}

static inline float drive_sample(Drive *d, int model, float activity, float speed, float airflow, int linked) {
    const float tau = 6.28318530718f;
    float noise = 2 * drive_random(d) - 1;
    d->rumble += .016f * (noise - d->rumble);
    d->air += .135f * (noise - d->air);
    d->hiss += .56f * (noise - d->hiss);
    d->drift += .000016f * (noise - d->drift);
    d->flutter += (.71f + 28.f * d->drift) / 48000;
    if (d->flutter >= 1) d->flutter -= 1;
    d->spindle += speed * (model ? 120 : 60) / 48000 *
                  (1 + .00068f * sinf(tau * d->flutter) + .003f * d->rumble);
    if (d->spindle >= 1) d->spindle -= 1;
    float angle = tau * d->spindle;
    float rotor = sinf(angle);
    float hum = .050f * rotor + .040f * sinf(2 * angle + .4f)
              + .026f * sinf(3 * angle) + .016f * sinf(6 * angle);
    float bearing = (.019f + 2.2f * d->drift) * sinf(12 * angle + .3f * rotor)
                  + .012f * sinf((model ? 24 : 34) * angle);
    float wash = .58f * d->rumble + .118f * d->air + .048f * d->hiss;
    float motor = speed * (hum + (airflow * wash + .65f * bearing) * (.93f + .07f * rotor));

    if (speed < .88f) {
        d->loaded = d->burst = d->steps = 0;
    } else if (!d->loaded && speed > .96f) {
        d->loaded = 1;
        d->task = Sweep;
        d->cadence = 800;
        d->burst = linked ? 0 : model ? 6 : 3;
        d->delay = 0;
    }
    float impulse = 0;
    if (linked && activity <= 0) d->burst = d->steps = 0;
    else if (d->loaded && d->delay <= 0) impulse = drive_seek(d, model, activity);
    if (d->delay > 0) --d->delay;
    d->meter *= .99952f;
    d->strike *= model ? .975f : .984f;
    d->scrape += .012f * ((d->steps ? d->force : 0) - d->scrape);
    float impact = impulse + noise * (.136f * d->strike + .017f * d->scrape);

    static const float modes[2][5][3] = {
        {{.99904522f,.02053452f,.090f}, {.99570272f,.06290602f,.085f},
         {.98568926f,.13436545f,.115f}, {.94435192f,.29594195f,.117f},
         {.82657608f,.52532032f,.077f}},
        {{.99746990f,.03984457f,.070f}, {.99148355f,.09306811f,.073f},
         {.97056014f,.21028585f,.085f}, {.89762246f,.41238578f,.12f},
         {.71743946f,.66668589f,.087f}}
    };
    float sound = motor + (.18f * d->strike + .04f * d->scrape) * noise;
    for (int i = 0; i < 5; ++i) {
        DriveMode *m = &d->modes[i];
        const float *c = modes[model][i];
        float weight = i < 2 ? 1.45f - .5f * d->tone : d->tone;
        float x = m->x + impact * c[2] * weight;
        m->x = c[0] * x - c[1] * m->y;
        m->y = c[1] * x + c[0] * m->y;
        sound += m->y;
    }
    return 1.11f * sound / (1 + 1.3f * sound * sound);
}
