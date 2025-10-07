#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"

volatile int duty_percent = 50;   // Start at 50%

void update_duty(int duty_percent) {
    if(duty_percent > 100) duty_percent = 100;
    if(duty_percent < 0) duty_percent = 0;

    int period = TIMER0_TAILR_R + 1;
    int match_value = period - ((duty_percent * period) / 100);

    TIMER0_TAMATCHR_R = match_value - 1;
}

int main(void)
{
    // ===== Timer0 + PWM setup on PB6 =====
    SYSCTL_RCGCTIMER_R |= (1 << 0);   // Timer0
    SYSCTL_RCGCGPIO_R  |= (1 << 1);   // Port B
    while((SYSCTL_PRGPIO_R & (1 << 1)) == 0);

    GPIO_PORTB_AFSEL_R |= (1 << 6);
    GPIO_PORTB_PCTL_R &= ~(0xF << 24);
    GPIO_PORTB_PCTL_R |= (0x7 << 24);  // PB6 = T0CCP0
    GPIO_PORTB_DEN_R  |= (1 << 6);

    TIMER0_CTL_R &= ~(1 << 0);    // Disable Timer0A
    TIMER0_CFG_R = 0x4;           // 16-bit
    TIMER0_TAMR_R = (0x2) | (1 << 3);  // Periodic + PWM
    TIMER0_CTL_R &= ~(1 << 6);    // Non-inverted
    TIMER0_TAPR_R = 0;
    TIMER0_TAILR_R = 319;         // 50 kHz @ 16 MHz
    update_duty(duty_percent);
    TIMER0_CTL_R |= (1 << 0);     // Enable Timer0A

    // ===== Push Button setup on PF0, PF4 =====
    SYSCTL_RCGCGPIO_R |= (1 << 5);    // Port F
    while((SYSCTL_PRGPIO_R & (1 << 5)) == 0);

    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R  |= (1 << 0);

    GPIO_PORTF_DIR_R &= ~((1 << 4) | (1 << 0)); // PF4, PF0 input
    GPIO_PORTF_DEN_R |= (1 << 4) | (1 << 0);
    GPIO_PORTF_PUR_R |= (1 << 4) | (1 << 0);   // Pull-ups

    // ===== Main Loop =====
    while(1) {
        if((GPIO_PORTF_DATA_R & (1 << 4)) == 0) {   // SW1 pressed
            duty_percent += 5;
            update_duty(duty_percent);
            while((GPIO_PORTF_DATA_R & (1 << 4)) == 0); // Wait release
        }
        if((GPIO_PORTF_DATA_R & (1 << 0)) == 0) {   // SW2 pressed
            duty_percent -= 5;
            update_duty(duty_percent);
            while((GPIO_PORTF_DATA_R & (1 << 0)) == 0); // Wait release
        }
    }
}
