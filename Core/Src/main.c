#include "stm32f4xx.h"

volatile uint16_t adc_value = 0;

/* ============================================================================
 * 1. Configure Timer 2 as Trigger Source (10Hz)
 * ============================================================================ */
void TIM2_Trigger_Init(void) {
    // Enable clock for TIM2 (APB1)
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // Frequency config: 16MHz -> 10Hz
    // PSC = 1600 - 1 => Timer clock = 10kHz
    // ARR = 1000 - 1 => Period = 1000 ticks (0.1s)
    TIM2->PSC = 1600 - 1;
    TIM2->ARR = 1000 - 1;

    // Configure TRGO (Trigger Output) on Update event (MMS = 010)
    // Bits 6:4 in CR2
    TIM2->CR2 &= ~TIM_CR2_MMS;
    TIM2->CR2 |= (0x2 << 4);

    // Enable Timer 2
    TIM2->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 2. Configure ADC1 (Trigger mode from Timer 2)
 * ============================================================================ */
void ADC1_Trigger_Init(void) {
    // Enable clock and configure GPIO PA1 as needed
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    GPIOA->MODER |= (3 << 2); // PA1 Analog

    // Turn off ADC for configuration
    ADC1->CR2 &= ~ADC_CR2_ADON;

    // --- IMPORTANT CONFIGURATION ---
    // 1. Select Trigger source (EXTSEL): Timer 2 TRGO (0110 for ADC1 on F407)
    // Note: Check EXTSEL table in Reference Manual (Bits 27:24)
    ADC1->CR2 &= ~(0xF << 24);
    ADC1->CR2 |=  (0x6 << 24);

    // 2. Enable trigger on rising edge (EXTEN = 01)
    ADC1->CR2 &= ~(0x3 << 28);
    ADC1->CR2 |=  (0x1 << 28);

    // 3. Enable interrupt when conversion done (EOCIE = 1)
    ADC1->CR1 |= ADC_CR1_EOCIE;

    // Select channel 1 (PA1)
    ADC1->SQR3 = 1;

    // Enable ADC interrupt in NVIC (interrupt controller)
    NVIC_EnableIRQ(ADC_IRQn);

    // Enable ADC
    ADC1->CR2 |= ADC_CR2_ADON;
}

/* ============================================================================
 * 3. Configure PWM Timer 4 (control LED PD12) - keep as needed
 * ============================================================================ */
void TIM4_PWM_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    // Configure PD12 as alternate function (AF2) for TIM4_CH1 (PWM output)
    GPIOD->MODER &= ~(3 << 24); // Clear mode bits for PD12
    GPIOD->MODER |=  (2 << 24); // Set PD12 to alternate function mode (10)
    GPIOD->AFR[1] |= (0x2 << 16); // Set AF2 for PD12

    TIM4->PSC = 0;
    TIM4->ARR = 4095;
    TIM4->CCMR1 |= (6 << 4) | (1 << 3);
    TIM4->CCER |= (1 << 0);
    TIM4->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 4. ADC interrupt handler (runs automatically when conversion is done)
 * ============================================================================ */
void ADC_IRQHandler(void) {
    // Check EOC flag
    if (ADC1->SR & ADC_SR_EOC) {
        // Read value and clear EOC flag
        adc_value = ADC1->DR;

        // Update PWM duty cycle immediately
        TIM4->CCR1 = adc_value;
    }
}

int main(void) {
    TIM4_PWM_Init();      // Enable PWM
    ADC1_Trigger_Init();  // Enable ADC (in trigger mode)
    TIM2_Trigger_Init();  // Enable Timer 2 -> start sending periodic trigger signal

    while (1) {
        // CPU is completely idle!
        // You can add code to blink another LED here to prove CPU is not busy.
    }
}
