#ifndef MACHINES_H
#define MACHINES_H

#include <math.h>
#include <stdint.h>

typedef struct Machine {
    uint32_t rng;
    int remaining, stage, group, direction, ringing, cadence, column, columns, blanks;
    float load, speed, flutter, motor, blade, fan, mains, roller, capstan, pin;
    float air, draft, bass, edge, body[2], shell[2], contact[2];
    float hit, meter, drive, tone, response;
    int sparse, lineSamples;
    float gapScale;
} Machine;

static inline float machine_rand(Machine *m) {
    m->rng = 1664525u * m->rng + 1013904223u;
    return (float)(m->rng >> 8) * (1.f / 16777216.f);
}

static inline float machine_turn(float *phase, float hz) {
    *phase += hz * (1.f / 48000.f);
    if (*phase >= 1.f) *phase -= 1.f;
    return *phase;
}

static inline float machine_sine(float phase) {
    return sinf(6.2831853f * phase);
}

static inline float machine_ring(float y[2], float force, float feedback, float decay) {
    float sample = force + feedback * y[0] - decay * y[1];
    y[1] = y[0];
    return y[0] = sample;
}

static inline void machine_strike(Machine *m, float force) {
    m->hit = force;
    m->ringing = 9600;
    m->meter = fmaxf(m->meter, fabsf(force));
}

static inline int gap_samples(float activity, float scale, float extra) {
    float idle = 1.f - activity;
    return (int)(48000.f * (.035f + (idle * idle * 4.f + .05f + extra) * scale));
}

static inline int machine_gap(Machine *m, float activity) {
    return gap_samples(activity, .3f + machine_rand(m), 0);
}

static inline int print_interval(float activity, float scale) {
    float sparse = fmaxf(0, .35f - activity);
    if (!scale) return (int)(48000.f * 48.f * sparse * sparse);
    return gap_samples(activity, scale, 450.f * sparse * sparse);
}

static inline float printer_position(const Machine *m) {
    float travel;
    if (m->stage == 1) travel = m->lineSamples - m->remaining;
    else if (m->stage == 2) travel = m->lineSamples * ((float)m->remaining / m->cadence);
    else return 0;
    return fminf(1.f, travel * m->drive / 28000.f);
}

static inline void machine_event(Machine *m, int model, float activity) {
    float random = machine_rand(m);
    if (model == 2) {
        if (!m->group) {
            m->stage = (int)(4 * random);
            m->group = 1 + (int)((3 + 12 * activity) * machine_rand(m));
            m->cadence = 820 + (int)(machine_rand(m) * 4300);
            m->tone = .45f + .34f * m->stage;
            m->drive = .42f + .58f * machine_rand(m);
        }
        m->direction ^= 1;
        m->load = m->drive;
        float accent = m->direction ? .7f + .3f * machine_rand(m) : -.55f;
        machine_strike(m, accent * (.5f + .5f * m->drive));
        if (!--m->group) {
            m->load = 0;
            m->remaining = machine_gap(m, activity);
        } else if (m->stage == 0) {
            m->remaining = 540 + (int)(random * random * 7500);
        } else if (m->stage == 1) {
            m->remaining = m->direction ? 360 : 2 * m->cadence;
        } else {
            m->remaining = m->cadence + (int)(machine_rand(m) * 240);
        }
    } else if (model == 3) {
        if (!m->stage) {
            if (!m->group) {
                m->direction = random < .23f ? -1 : 1;
                m->group = m->direction < 0 ? 1 : 1 + (int)(machine_rand(m) * 6);
                m->drive = m->direction < 0 ? .98f : .44f + .34f * machine_rand(m);
                m->cadence = 2600 + (int)(machine_rand(m) * 18000);
                m->response = .00023f + .00062f * machine_rand(m);
            }
            m->load = m->drive;
            m->remaining = m->direction < 0 ? 9000 + (int)(machine_rand(m) * 95000)
                                           : (int)(m->cadence * (.4f + 3.f * random * random));
            m->stage = 1;
            machine_strike(m, .55f + .37f * machine_rand(m));
        } else {
            m->load = 0;
            m->remaining = --m->group ? 2400 + (int)(random * 7800) : 4300 + machine_gap(m, activity);
            m->stage = 0;
            machine_strike(m, -.62f - .35f * random);
        }
    } else {
        switch (m->stage) {
            case 0:
                if (!m->group) {
                    m->group = 1 + (int)(machine_rand(m) * (2 + 5 * activity));
                    m->drive = .37f + .29f * machine_rand(m);
                    m->tone = .6f + .38f * machine_rand(m);
                    m->columns = 6 + (int)(machine_rand(m) * 4);
                }
                m->remaining = 3900 + (int)(random * 25500 / m->drive);
                m->lineSamples = m->remaining;
                m->cadence = 2800 + (int)(m->remaining * m->drive * .47f);
                m->load = m->drive;
                m->stage = 1;
                machine_strike(m, .68f);
                break;
            case 1:
                m->remaining = m->cadence;
                m->load = .77f + .22f * random;
                m->stage = 2;
                machine_strike(m, -.77f);
                break;
            case 2:
                m->remaining = random < .88f ? 3450 : 7900 + (int)(machine_rand(m) * 16000);
                m->load = 0;
                m->stage = 3;
                machine_strike(m, .9f);
                break;
            default:
                if (--m->group) m->remaining = 1200 + (int)(random * 3600);
                else if (m->sparse) {
                    m->gapScale = .3f + machine_rand(m);
                    m->remaining = 0;
                } else m->remaining = machine_gap(m, activity);
                m->stage = 0;
                machine_strike(m, -.5f);
        }
    }
}

static inline float machine_sample(Machine *m, int model, float activity, float speed, float airflow) {
    if (!m->rng) m->rng = (uint32_t)model;
    float noise = 2.f * machine_rand(m) - 1.f;
    m->air += .24f * (noise - m->air);
    m->draft += .059f * (m->air - m->draft);
    m->bass += .011f * (m->draft - m->bass);
    m->flutter += .00052f * (noise - m->flutter);
    float fan = machine_turn(&m->fan, 28.8f * speed);
    float blade = machine_turn(&m->blade, speed * (198.7f + 5.f * m->flutter));
    float mains = machine_turn(&m->mains, 60.f);
    float power = .028f * machine_sine(mains * 2.f) + .009f * machine_sine(mains * 4.f + .21f);
    float wind = .82f * (m->draft - m->bass) + .115f * (m->air - m->draft);
    wind *= 1.f + .13f * machine_sine(fan);
    wind *= airflow;
    wind += (.23f + .77f * airflow) * (.036f * machine_sine(blade) + .026f * machine_sine(7.f * fan));
    float sound = power + wind * speed;
    if (model != 2) sound *= model == 3 ? .69f : .32f;
    if (activity <= .001f || speed <= .78f) {
        m->load = 0;
        m->stage = m->remaining = m->group = 0;
        m->gapScale = 0;
    } else if (model == 4 && m->sparse && !m->group) {
        if (++m->remaining >= print_interval(activity, m->gapScale)) machine_event(m, model, activity);
    } else if (--m->remaining <= 0) {
        machine_event(m, model, activity);
    } else if (model == 4 && m->stage == 2 && m->remaining == 2200) {
        m->load = 0;
    }

    m->meter = m->meter > .0001f ? .99956f * m->meter : 0;
    m->speed += (model == 2 ? .00011f : model == 3 ? m->response : .00091f) * (m->load - m->speed);
    if (m->speed < .00001f) m->speed = 0;
    float v = m->speed;
    if (model == 2) {
        sound += v * (.021f * machine_sine(mains * 3) + .013f * machine_sine(mains * 10));
    } else if (model == 3) {
        float reel = machine_turn(&m->roller, (m->direction < 0 ? 12.8f : 15.3f) * v);
        float whirr = 1.f + .013f * machine_sine(reel) + .18f * m->flutter;
        float motor = machine_turn(&m->motor, 482.f * v * whirr);
        float head = machine_turn(&m->capstan, 1723.f * v * whirr);
        float hiss = (m->air - m->draft) * (.12f + .04f * machine_sine(reel));
        sound += v * (hiss + .086f * machine_sine(motor) + .039f * machine_sine(head));
        sound += .33f * v * fabsf(m->load - v) * machine_sine(reel * 16.f);
        m->meter = fmaxf(m->meter, v * (.71f + .18f * machine_sine(reel)));
    } else if (model == 4) {
        float motor = machine_turn(&m->motor, (808.f + 180.f * m->flutter) * v);
        float belt = machine_turn(&m->roller, 41.f * v);
        float tooth = motor + .085f * machine_sine(belt);
        float carriage = .046f * machine_sine(tooth) + .019f * machine_sine(3.f * tooth);
        sound += v * (carriage + .036f * machine_sine(5.f * belt) + .11f * m->air);
        if (m->stage == 1 && v > .30f) {
            m->pin += .0335f * v;
            if (m->pin >= 1.f) {
                m->pin -= 1.f;
                if (m->blanks) --m->blanks;
                else {
                    if (++m->column >= m->columns) {
                        m->column = 0;
                        m->blanks = machine_rand(m) < .2f ? m->columns : 1;
                    } else if (machine_rand(m) < m->tone)
                        machine_strike(m, .32f + .5f * machine_rand(m));
                }
            }
        } else if (m->stage == 3 && m->remaining % 373 == 0)
            machine_strike(m, -.51f);
    }
    if (!m->ringing) return speed * sound;
    --m->ringing;
    float force = m->hit;
    m->hit = fabsf(force) > .000001f ? .89f * force : 0;
    float impact = force - m->edge + 1.e-15f * noise;
    m->edge = force;
    float grain = force * noise;
    float body = machine_ring(m->body, impact + .12f * grain, 1.9943f, .9963f);
    float shell = machine_ring(m->shell, impact + .19f * grain, 1.959f, .991f);
    float contact = machine_ring(m->contact, impact + .36f * grain, 1.781f, .975f);
    float brightness = model == 2 ? m->tone : 1.f;
    sound += (.024f - .012f * brightness) * body + .026f * shell
           + brightness * (.037f * contact + .095f * grain);
    float excess = fabsf(sound) - .48f;
    if (excess > 0) sound = copysignf(.48f + excess / (1.f + 6.f * excess), sound);
    return speed * sound;
}

static inline float machine_meter(Machine *m) {
    return m->meter;
}

#endif
