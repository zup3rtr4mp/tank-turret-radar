/* Vector table, flash configuration field and reset code for the MKL25Z128. */
#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
int main(void);

void Reset_Handler(void);
void Default_Handler(void) { for (;;) { } }
void SysTick_Handler(void);
void TPM1_IRQHandler(void);
void PORTD_IRQHandler(void);

__attribute__((section(".isr_vector"), used))
void (*const vectors[48])(void) = {
    (void (*)(void))&_estack, Reset_Handler,
    [2 ... 14] = Default_Handler,
    [15] = SysTick_Handler,
    [16 ... 33] = Default_Handler,
    [34] = TPM1_IRQHandler,      /* IRQ 18 */
    [35 ... 46] = Default_Handler,
    [47] = PORTD_IRQHandler,     /* IRQ 31 */
};

/* Read by the chip at reset. Wrong values can lock the device: do not edit. */
__attribute__((section(".flash_config"), used))
const uint8_t flash_config[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,   /* backdoor key */
    0xFF, 0xFF, 0xFF, 0xFF,                           /* no flash protection */
    0xFE,                                             /* FSEC: unsecured */
    0xFF, 0xFF, 0xFF
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;
    main();
    for (;;) { }
}
