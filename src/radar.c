#include "radar.h"

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

uint16_t median3(uint16_t a, uint16_t b, uint16_t c)
{
    if (a > b) { uint16_t t = a; a = b; b = t; }
    if (b > c) b = c;
    return a > b ? a : b;
}

uint16_t echo_us_to_cm(uint32_t us)
{
    uint32_t cm = us / 58u;                 /* speed of sound, there and back */
    return (cm < 2u || cm > RANGE_MAX_CM) ? 0 : (uint16_t)cm;
}

uint32_t servo_pulse_us(int degrees)
{
    return 1000u + (uint32_t)clamp(degrees, 0, 180) * 1000u / 180u;
}

int joystick_step(uint16_t adc)
{
    int d = (int)adc - ADC_MID;
    int mag = d < 0 ? -d : d;
    if (mag <= ADC_DEADZONE) return 0;
    int step = 1 + (mag - ADC_DEADZONE) / 700;
    if (step > 3) step = 3;
    return d < 0 ? -step : step;
}

void radar_init(radar_t *r)
{
    *r = (radar_t){ .mode = MODE_MANUAL, .pan = CENTER, .tilt = CENTER, .dir = 1 };
}

void radar_button(radar_t *r)
{
    r->mode = (r->mode == MODE_MANUAL) ? MODE_SCAN : MODE_MANUAL;
    r->hits = r->misses = 0;
}

/* Back and forth between lo and hi. */
static void sweep(radar_t *r, int lo, int hi)
{
    r->pan += r->dir * SCAN_STEP;
    if (r->pan >= hi) { r->pan = hi; r->dir = -1; }
    if (r->pan <= lo) { r->pan = lo; r->dir = 1; }
}

void radar_step(radar_t *r, uint16_t raw_cm, uint16_t joy_x, uint16_t joy_y)
{
    r->hist[0] = r->hist[1];
    r->hist[1] = r->hist[2];
    r->hist[2] = raw_cm ? raw_cm : RANGE_MAX_CM + 1;   /* no echo = far */
    uint16_t m = median3(r->hist[0], r->hist[1], r->hist[2]);
    r->distance = (m > RANGE_MAX_CM) ? 0 : m;
    bool target = r->distance != 0 && r->distance < LOCK_CM;

    switch (r->mode) {
    case MODE_MANUAL:
        r->pan = clamp(r->pan + joystick_step(joy_x), PAN_MIN, PAN_MAX);
        r->tilt = clamp(r->tilt + joystick_step(joy_y), TILT_MIN, TILT_MAX);
        break;
    case MODE_SCAN:
        r->hits = target ? r->hits + 1 : 0;
        if (r->hits >= LOCK_HITS) {
            r->mode = MODE_LOCK;
            r->anchor = r->pan;
            r->misses = 0;
        } else if (r->hits == 0) {
            sweep(r, PAN_MIN, PAN_MAX);     /* hold still while confirming */
        }
        break;
    case MODE_LOCK:
        if (target) {
            r->misses = 0;
            r->anchor = r->pan;
        } else if (++r->misses >= LOST_MISSES) {
            r->mode = MODE_SEARCH;
            r->misses = 0;
        }
        break;
    case MODE_SEARCH: {
        if (target) {
            r->mode = MODE_LOCK;
            r->anchor = r->pan;
            r->misses = 0;
            break;
        }
        sweep(r, clamp(r->anchor - SEARCH_SPAN, PAN_MIN, PAN_MAX),
                 clamp(r->anchor + SEARCH_SPAN, PAN_MIN, PAN_MAX));
        if (++r->misses >= 4 * SEARCH_SPAN / SCAN_STEP) {  /* both sides covered */
            r->mode = MODE_SCAN;
            r->hits = 0;
        }
        break;
    }
    }
}
