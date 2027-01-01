/* Hardware independent turret logic. Runs on the board and on a PC (tests, simulator). */
#ifndef RADAR_H
#define RADAR_H
#include <stdbool.h>
#include <stdint.h>

#define PAN_MIN 15
#define PAN_MAX 165
#define TILT_MIN 60
#define TILT_MAX 120
#define CENTER 90

#define RANGE_MAX_CM 400
#define LOCK_CM 40          /* closer than this is a target */
#define LOCK_HITS 3         /* consecutive hits needed to lock */
#define LOST_MISSES 4       /* consecutive misses before searching */
#define SEARCH_SPAN 15      /* degrees searched on each side */
#define SCAN_STEP 3         /* degrees per tick */
#define ADC_MID 2048
#define ADC_DEADZONE 250

typedef enum { MODE_MANUAL, MODE_SCAN, MODE_LOCK, MODE_SEARCH } radar_mode_t;

typedef struct {
    radar_mode_t mode;
    int pan, tilt;          /* degrees */
    int dir;                /* scan direction, +1 or -1 */
    int hits, misses;
    int anchor;             /* pan angle where the target was last seen */
    uint16_t hist[3];       /* last distance readings */
    uint16_t distance;      /* filtered, cm; 0 = no echo */
} radar_t;

void radar_init(radar_t *r);
/* Joystick button: manual <-> automatic. */
void radar_button(radar_t *r);
/* One control step. raw_cm is the latest reading (0 = no echo). */
void radar_step(radar_t *r, uint16_t raw_cm, uint16_t joy_x, uint16_t joy_y);

uint16_t median3(uint16_t a, uint16_t b, uint16_t c);
uint16_t echo_us_to_cm(uint32_t us);
uint32_t servo_pulse_us(int degrees);   /* 0..180 -> 1000..2000 us */
int joystick_step(uint16_t adc);        /* -3..3 degrees per tick */
#endif
