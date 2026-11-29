/* src/drivers/pwm.c */
#include "pwm.h"
#include "stm32f411_regs.h"
#include "assert_handler.h"

void pwm_init(void)
{
    RCC->APB1ENR |= (1U << 2); /* TIM4 clock enable */
    /* 16 MHz / (PSC=15 + 1) = 1 MHz timer tick; ARR=100 -> 10 kHz PWM */
    TIM4->PSC = 15U;
    TIM4->ARR = 100U;
    /* CH3 (PB8) and CH4 (PB9) in PWM Mode 1 (OC3M=110, OC4M=110) with Preload */
    TIM4->CCMR2 = (6U << 4) | (1U << 3) | (6U << 12) | (1U << 11);
    TIM4->CCER = (1U << 8) | (1U << 12); /* Enable CH3 and CH4 outputs */
    TIM4->CCR3 = 0U;
    TIM4->CCR4 = 0U;
    TIM4->CR1 = (1U << 7) | (1U << 0); /* ARPE + CEN */
}

void pwm_set_duty_cycle(pwm_e ch, uint8_t duty_cycle_percent)
{
    ASSERT(duty_cycle_percent <= 100U);
    if (ch == PWM_TB6612FNG_LEFT) {
        TIM4->CCR3 = duty_cycle_percent;
    }
    if (ch == PWM_TB6612FNG_RIGHT) {
        TIM4->CCR4 = duty_cycle_percent;
    }
}
