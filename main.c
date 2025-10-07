#include <stdint.h>
#include "tm4c123gh6pm.h"

#define LOAD_VALUE 319          // For 50 kHz with 16 MHz system clock
volatile float duty = 50.0;     // Start with 50% duty cycle

void delay_ms(uint32_t ms) {
    uint32_t i;
    for (i = 0; i < (ms * 4000); i++);  // Simple software delay
}

int main(void) {
    // 1. Enable clocks for Timer0, Port B, and Port F
    SYSCTL_RCGCTIMER_R |= (1 << 0);     // Enable Timer0 clock
    SYSCTL_RCGCGPIO_R |= (1 << 1);      // Enable Port B clock
    SYSCTL_RCGCGPIO_R |= (1 << 5);      // Enable Port F clock
    volatile int delay = SYSCTL_RCGCGPIO_R;  // Dummy read to allow clocks to stabilize

    // 2. Configure PB6 for Timer0 CCP (PWM output)
    GPIO_PORTB_AFSEL_R |= (1 << 6);     // Enable alternate function on PB6
    GPIO_PORTB_PCTL_R &= ~0x0F000000;   // Clear PCTL bits for PB6
    GPIO_PORTB_PCTL_R |= 0x07000000;    // Set PB6 -> T0CCP0
    GPIO_PORTB_DEN_R  |= (1 << 6);      // Enable digital function on PB6
    GPIO_PORTB_DIR_R  |= (1 << 6);      // Set PB6 as output

    // 3. Configure PF4 (SW1) and PF0 (SW2) as input with pull-ups
    GPIO_PORTF_LOCK_R = 0x4C4F434B;     // Unlock PF0
    GPIO_PORTF_CR_R  |= 0x11;           // Allow changes to PF0 and PF4
    GPIO_PORTF_DIR_R &= ~0x11;          // Set PF0, PF4 as inputs
    GPIO_PORTF_PUR_R |= 0x11;           // Enable pull-up resistors
    GPIO_PORTF_DEN_R |= 0x11;           // Enable digital function

    // 4. Configure Timer0A for PWM generation
    TIMER0_CTL_R &= ~0x01;              // Disable Timer0A during setup
    TIMER0_CFG_R = 0x4;                 // 16-bit timer mode
    TIMER0_TAMR_R = 0x0A;               // PWM mode (periodic, down-count, match interrupt enabled)
    TIMER0_TAILR_R = LOAD_VALUE;        // Set the load value for 50 kHz
    TIMER0_TAMATCHR_R = LOAD_VALUE / 2; // 50% duty cycle initially
    TIMER0_CTL_R |= 0x01;               // Enable Timer0A

    // 5. Main loop — adjust duty cycle using push buttons
    while (1) {
        // Increase duty (SW1 - PF4 pressed)
        if ((GPIO_PORTF_DATA_R & 0x10) == 0) {
            if (duty < 95) duty += 5;
            TIMER0_TAMATCHR_R = (uint32_t)(LOAD_VALUE * (1 - duty / 100.0));
            delay_ms(200);  // Simple debounce delay
        }

        // Decrease duty (SW2 - PF0 pressed)
        if ((GPIO_PORTF_DATA_R & 0x01) == 0) {
            if (duty > 5) duty -= 5;
            TIMER0_TAMATCHR_R = (uint32_t)(LOAD_VALUE * (1 - duty / 100.0));
            delay_ms(200);  // Simple debounce delay
        }
    }
}
