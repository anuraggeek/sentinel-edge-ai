#ifndef STM32F411_REGS_H
#define STM32F411_REGS_H

#include <stdint.h>

#define __IO volatile

typedef struct
{
    __IO uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2];
} GPIO_TypeDef;

typedef struct
{
    __IO uint32_t CR, PLLCFGR, CFGR, CIR, AHB1RSTR, AHB2RSTR, RESERVED0[2], APB1RSTR, APB2RSTR,
        RESERVED1[2], AHB1ENR, AHB2ENR, RESERVED2[2], APB1ENR, APB2ENR;
} RCC_TypeDef;

typedef struct
{
    __IO uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_TypeDef;

typedef struct
{
    __IO uint32_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER, CNT, PSC, ARR, RCR, CCR1, CCR2,
        CCR3, CCR4, BDTR, DCR, DMAR;
} TIM_TypeDef;

typedef struct
{
    __IO uint32_t SR, CR1, CR2, SMPR1, SMPR2, JOFR1, JOFR2, JOFR3, JOFR4, HTR, LTR, SQR1, SQR2,
        SQR3, JSQR, JDR1, JDR2, JDR3, JDR4, DR;
} ADC_TypeDef;

typedef struct
{
    __IO uint32_t CR, NDTR, PAR, M0AR, M1AR, FCR;
} DMA_Stream_TypeDef;

typedef struct
{
    __IO uint32_t LISR, HISR, LIFCR, HIFCR;
} DMA_TypeDef;

typedef struct
{
    __IO uint32_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE, FLTR;
} I2C_TypeDef;

typedef struct
{
    __IO uint32_t CTRL, LOAD, VAL, CALIB;
} SysTick_TypeDef;

#define GPIOA ((GPIO_TypeDef *)0x40020000UL)
#define GPIOB ((GPIO_TypeDef *)0x40020400UL)
#define GPIOC ((GPIO_TypeDef *)0x40020800UL)
#define RCC ((RCC_TypeDef *)0x40023800UL)
#define DMA2 ((DMA_TypeDef *)0x40026400UL)
#define DMA2_Stream0 ((DMA_Stream_TypeDef *)0x40026410UL)
#define TIM3 ((TIM_TypeDef *)0x40000400UL)
#define TIM4 ((TIM_TypeDef *)0x40000800UL)
#define I2C1 ((I2C_TypeDef *)0x40005400UL)
#define USART1 ((USART_TypeDef *)0x40011000UL)
#define USART6 ((USART_TypeDef *)0x40011400UL)
#define ADC1 ((ADC_TypeDef *)0x40012000UL)
#define SYSTICK ((SysTick_TypeDef *)0xE000E010UL)
#define NVIC_ISER ((__IO uint32_t *)0xE000E100UL)

static inline void __enable_irq(void)
{
    __asm volatile("cpsie i" : : : "memory");
}
static inline void __disable_irq(void)
{
    __asm volatile("cpsid i" : : : "memory");
}

#endif
