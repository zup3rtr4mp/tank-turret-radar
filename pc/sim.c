/* Runs the real turret logic against a made-up room and prints telemetry. */
#include <stdio.h>
#include "radar.h"

int main(void)
{
    radar_t r;
    radar_init(&r);
    radar_button(&r);                                   /* automatic mode */
    unsigned seed = 7;
    for (int t = 0; t < 260; t++) {
        uint16_t cm = 0;
        if (r.pan >= 30 && r.pan <= 45) cm = 120;       /* box far away */
        if (r.pan >= 141 && r.pan <= 156) cm = 75;      /* second obstacle */
        int c = t < 170 ? 105 : 117;                    /* target moves */
        if (t >= 70 && t < 220 && r.pan >= c - 6 && r.pan <= c + 6) cm = 28;
        seed = seed * 1103515245u + 12345u;
        if (cm) cm = (uint16_t)(cm + (seed >> 16) % 3); /* noise */
        radar_step(&r, cm, ADC_MID, ADC_MID);
        printf("R,%d,%d,%u,%d\n", r.pan, r.tilt, (unsigned)r.distance, (int)r.mode);
    }
    return 0;
}
