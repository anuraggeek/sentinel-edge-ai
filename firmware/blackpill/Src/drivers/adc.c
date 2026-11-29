/* src/drivers/adc.c */
#include "drivers/adc.h"
#include "drivers/stm32f411_regs.h"

static volatile uint16_t dma_adc_buffer[ADC_CHANNEL_COUNT];

void adc_init(void)
{
    RCC->AHB1ENR |= (1U << 22); /* Enable DMA2 clock */
    RCC->APB2ENR |= (1U << 8); /* Enable ADC1 clock */

    /* Configure DMA2_Stream0 (Channel 0 = ADC1): Circular, 16-bit mem/periph, MINC */
    DMA2_Stream0->CR = 0U;
    while (DMA2_Stream0->CR & 1U) { }
    DMA2_Stream0->PAR = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)dma_adc_buffer;
    DMA2_Stream0->NDTR = ADC_CHANNEL_COUNT;
    DMA2_Stream0->CR = (0U << 25) | (1U << 13) | (1U << 11) | (1U << 10) | (1U << 8) | (1U << 0);

    /* Configure ADC1: 12-bit, Scan Mode, Continuous + Continuous DMA requests */
    ADC1->SMPR2 = (4U << 0) | (4U << 3) | (4U << 6) | (4U << 9); /* 84 cycles per channel */
    ADC1->SQR1 = ((ADC_CHANNEL_COUNT - 1U) << 20); /* 4 conversions in sequence */
    ADC1->SQR3 = (0U << 0) | (1U << 5) | (2U << 10) | (3U << 15); /* CH0, CH1, CH2, CH3 */
    ADC1->CR1 = (1U << 8); /* SCAN = 1 */
    ADC1->CR2 = (1U << 9) | (1U << 8) | (1U << 1) | (1U << 0); /* DDS=1, DMA=1, CONT=1, ADON=1 */
    ADC1->CR2 |= (1U << 30); /* SWSTART = 1 */
}

void adc_get_channel_values(adc_channel_values_t values)
{
    for (uint8_t i = 0; i < ADC_CHANNEL_COUNT; i++) {
        values[i] = dma_adc_buffer[i];
    }
}
