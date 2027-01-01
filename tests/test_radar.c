#include <assert.h>
#include <stdio.h>
#include "radar.h"

static void run(radar_t *r, int n, uint16_t cm)
{
    while (n--) radar_step(r, cm, ADC_MID, ADC_MID);
}

int main(void)
{
    assert(median3(1, 2, 3) == 2 && median3(3, 1, 2) == 2 && median3(5, 5, 1) == 5);
    assert(echo_us_to_cm(580) == 10 && echo_us_to_cm(0) == 0 && echo_us_to_cm(38000) == 0);
    assert(servo_pulse_us(0) == 1000 && servo_pulse_us(180) == 2000 && servo_pulse_us(999) == 2000);
    assert(joystick_step(ADC_MID + 100) == 0 && joystick_step(4095) == 3 && joystick_step(0) == -3);

    radar_t r;
    radar_init(&r);
    for (int i = 0; i < 100; i++) radar_step(&r, 0, 4095, 4095);
    assert(r.pan == PAN_MAX && r.tilt == TILT_MAX);           /* limits hold */

    radar_init(&r);
    radar_button(&r);
    assert(r.mode == MODE_SCAN);
    for (int i = 0; i < 500; i++) {                           /* empty room */
        radar_step(&r, 0, ADC_MID, ADC_MID);
        assert(r.pan >= PAN_MIN && r.pan <= PAN_MAX && r.mode == MODE_SCAN);
    }

    radar_step(&r, 10, ADC_MID, ADC_MID);                     /* single glitch */
    run(&r, 5, 0);
    assert(r.mode == MODE_SCAN);

    run(&r, 6, 25);                                           /* real target */
    assert(r.mode == MODE_LOCK);
    int locked = r.pan;
    run(&r, 20, 25);
    assert(r.pan == locked);                                  /* stays on it */

    run(&r, 5, 0);
    assert(r.mode == MODE_SEARCH);
    run(&r, 2, 25);
    assert(r.mode == MODE_LOCK);                              /* found again */

    run(&r, 60, 0);
    assert(r.mode == MODE_SCAN);                               /* gave up */

    radar_button(&r);
    assert(r.mode == MODE_MANUAL);
    puts("all tests passed");
    return 0;
}
