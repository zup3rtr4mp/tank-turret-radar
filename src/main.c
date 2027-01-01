/*
 * FRDM-KL25Z tank turret radar, bare metal.
 *
 *   HC-SR04 TRIG   PTD4
 *   HC-SR04 ECHO   PTA12  (TPM1_CH0) through a voltage divider, ECHO is 5 V
 *   Pan servo      PTC1   (TPM0_CH0)
 *   Tilt servo     PTC2   (TPM0_CH1)
 *   Joystick X, Y  PTB0, PTB1 (ADC0_SE8, SE9), powered from 3V3
 *   Joystick SW    PTD5   (pull-up, interrupt)
 *   RGB LED        PTB18, PTB19, PTD1 (on board, active low)
 *   Telemetry      UART0 over OpenSDA USB, 115200 8N1
 *
 * Clock: reset default (FLL), 20.97 MHz.
 */
#include "MKL25Z4.h"
#include "radar.h"

#define CORE_HZ   20971520u
#define TIMER_HZ  (CORE_HZ / 16u)                   /* TPM prescaler 16 */
#define PWM_MOD   (TIMER_HZ / 50u - 1u)             /* 50 Hz for servos */
#define TICK_MS   60u                               /* one ping per tick */

uint32_t SystemCoreClock = CORE_HZ;

static volatile uint32_t ms;
static volatile uint32_t echo_ticks;                /* 0 = no echo */
static volatile bool button_flag;

void SysTick_Handler(void) { ms++; }

void TPM1_IRQHandler(void)
{
    static uint16_t rise;
    uint16_t now = (uint16_t)TPM1->CONTROLS[0].CnV;
    TPM1->CONTROLS[0].CnSC |= TPM_CnSC_CHF_MASK;    /* clear flag */
    if (PTA->PDIR & (1u << 12))
        rise = now;
    else
        echo_ticks = (uint16_t)(now - rise);        /* wrap safe */
}

void PORTD_IRQHandler(void)
{
    static uint32_t last;
    PORTD->ISFR = 1u << 5;
    if (ms - last > 250u) { button_flag = true; last = ms; }   /* debounce */
}

static void gpio_init(void)
{
    SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK | SIM_SCGC5_PORTB_MASK |
                  SIM_SCGC5_PORTC_MASK | SIM_SCGC5_PORTD_MASK;

    PORTB->PCR[18] = PORT_PCR_MUX(1);
    PORTB->PCR[19] = PORT_PCR_MUX(1);
    PORTD->PCR[1]  = PORT_PCR_MUX(1);
    PTB->PDDR |= (1u << 18) | (1u << 19);
    PTD->PDDR |= (1u << 1);

    PORTD->PCR[4] = PORT_PCR_MUX(1);                /* TRIG */
    PTD->PDDR |= (1u << 4);

    PORTD->PCR[5] = PORT_PCR_MUX(1) | PORT_PCR_PE_MASK | PORT_PCR_PS_MASK |
                    PORT_PCR_IRQC(0xA);             /* falling edge */

    PORTC->PCR[1] = PORT_PCR_MUX(4);
    PORTC->PCR[2] = PORT_PCR_MUX(4);
    PORTA->PCR[12] = PORT_PCR_MUX(3);
    PORTA->PCR[1] = PORT_PCR_MUX(2);
    PORTA->PCR[2] = PORT_PCR_MUX(2);
    PORTB->PCR[0] = PORT_PCR_MUX(0);                /* analog */
    PORTB->PCR[1] = PORT_PCR_MUX(0);
}

static void timers_init(void)
{
    SIM->SCGC6 |= SIM_SCGC6_TPM0_MASK | SIM_SCGC6_TPM1_MASK;
    SIM->SOPT2 |= SIM_SOPT2_TPMSRC(1);

    /* TPM0: edge aligned PWM on two channels */
    TPM0->MOD = PWM_MOD;
    TPM0->CONTROLS[0].CnSC = TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK;
    TPM0->CONTROLS[1].CnSC = TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK;
    TPM0->SC = TPM_SC_CMOD(1) | TPM_SC_PS(4);

    /* TPM1: input capture on both edges of ECHO */
    TPM1->MOD = 0xFFFF;
    TPM1->CONTROLS[0].CnSC = TPM_CnSC_ELSA_MASK | TPM_CnSC_ELSB_MASK |
                             TPM_CnSC_CHIE_MASK;
    TPM1->SC = TPM_SC_CMOD(1) | TPM_SC_PS(4);
}

static void adc_init(void)
{
    SIM->SCGC6 |= SIM_SCGC6_ADC0_MASK;
    ADC0->CFG1 = ADC_CFG1_ADIV(3) | ADC_CFG1_ADLSMP_MASK | ADC_CFG1_MODE(1); /* 12 bit */
}

static uint16_t adc_read(uint32_t channel)
{
    ADC0->SC1[0] = ADC_SC1_ADCH(channel);
    while (!(ADC0->SC1[0] & ADC_SC1_COCO_MASK)) { }
    return (uint16_t)ADC0->R[0];
}

static void uart_init(void)
{
    SIM->SCGC4 |= SIM_SCGC4_UART0_MASK;
    SIM->SOPT2 |= SIM_SOPT2_UART0SRC(1);
    UART0->C2 = 0;
    UART0->BDH = 0;
    UART0->BDL = 7;                                 /* 20971520 / (26 * 7) = 115228 */
    UART0->C4 = UARTLP_C4_OSR(25);
    UART0->C2 = UARTLP_C2_TE_MASK;
}

static void put(char c)
{
    while (!(UART0->S1 & UARTLP_S1_TDRE_MASK)) { }
    UART0->D = (uint8_t)c;
}

static void put_num(unsigned v)
{
    char buf[10];
    int n = 0;
    do { buf[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) put(buf[--n]);
}

static void send_telemetry(const radar_t *r)        /* R,pan,tilt,cm,mode */
{
    put('R'); put(',');
    put_num((unsigned)r->pan); put(',');
    put_num((unsigned)r->tilt); put(',');
    put_num(r->distance); put(',');
    put_num((unsigned)r->mode); put('\n');
}

static void servo_write(uint32_t channel, int degrees)
{
    TPM0->CONTROLS[channel].CnV = servo_pulse_us(degrees) * (TIMER_HZ / 1000u) / 1000u;
}

static void led(bool red, bool green, bool blue)    /* active low */
{
    if (red)   PTB->PCOR = 1u << 18; else PTB->PSOR = 1u << 18;
    if (green) PTB->PCOR = 1u << 19; else PTB->PSOR = 1u << 19;
    if (blue)  PTD->PCOR = 1u << 1;  else PTD->PSOR = 1u << 1;
}

/* Colour shows distance; blinking red = locked; blue = no echo. */
static void show_status(const radar_t *r)
{
    if (r->mode == MODE_LOCK)      led((ms / 120u) & 1u, 0, 0);
    else if (r->distance == 0)     led(0, 0, 1);
    else if (r->distance < 20)     led(1, 0, 0);
    else if (r->distance < LOCK_CM) led(1, 1, 0);
    else                           led(0, 1, 0);
}

static void trigger_ping(void)
{
    PTD->PSOR = 1u << 4;
    for (volatile int i = 0; i < 40; i++) { }       /* at least 10 us */
    PTD->PCOR = 1u << 4;
}

int main(void)
{
    radar_t radar;

    SIM->COPC = 0;                                  /* watchdog off */
    gpio_init();
    timers_init();
    adc_init();
    uart_init();
    radar_init(&radar);
    servo_write(0, radar.pan);
    servo_write(1, radar.tilt);

    SysTick_Config(CORE_HZ / 1000u);
    NVIC_EnableIRQ(TPM1_IRQn);
    NVIC_EnableIRQ(PORTD_IRQn);

    uint32_t next = TICK_MS;
    trigger_ping();

    for (;;) {
        while ((int32_t)(ms - next) < 0) {
            show_status(&radar);
            __WFI();
        }
        next += TICK_MS;

        __disable_irq();
        uint32_t ticks = echo_ticks;
        echo_ticks = 0;
        __enable_irq();

        if (button_flag) { button_flag = false; radar_button(&radar); }

        uint32_t us = (uint32_t)((uint64_t)ticks * 1000000u / TIMER_HZ);
        radar_step(&radar, echo_us_to_cm(us), adc_read(8), adc_read(9));

        servo_write(0, radar.pan);
        servo_write(1, radar.tilt);
        send_telemetry(&radar);
        trigger_ping();
    }
}
