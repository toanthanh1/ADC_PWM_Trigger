#include "stm32f4xx.h"

volatile uint16_t adc_value = 0;

/* ============================================================================
 * 1. Cấu hình Timer 2 làm nguồn Trigger (10Hz)
 * ============================================================================ */
void TIM2_Trigger_Init(void) {
    // Cấp xung nhịp cho TIM2 (APB1)
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // Cấu hình tần số: 16MHz -> 10Hz
    // PSC = 1600 - 1 => Timer clock = 10kHz
    // ARR = 1000 - 1 => Chu kỳ = 1000 nhịp (0.1s)
    TIM2->PSC = 1600 - 1;
    TIM2->ARR = 1000 - 1;

    // Cấu hình TRGO (Trigger Output) khi có sự kiện Update (MMS = 010)
    // Bits 6:4 trong CR2
    TIM2->CR2 &= ~TIM_CR2_MMS;
    TIM2->CR2 |= (0x2 << 4);

    // Bật Timer 2
    TIM2->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 2. Cấu hình ADC1 (Chế độ Trigger từ Timer 2)
 * ============================================================================ */
void ADC1_Trigger_Init(void) {
    // Cấp xung và cấu hình GPIO PA1 như cũ
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    GPIOA->MODER |= (3 << 2); // PA1 Analog

    // Tắt ADC để cấu hình
    ADC1->CR2 &= ~ADC_CR2_ADON;

    // --- CẤU HÌNH QUAN TRỌNG ---
    // 1. Chọn nguồn Trigger (EXTSEL): Timer 2 TRGO (0110 cho ADC1 trên F407)
    // Lưu ý: Tra bảng EXTSEL trong Reference Manual (Bits 27:24)
    ADC1->CR2 &= ~(0xF << 24);
    ADC1->CR2 |=  (0x6 << 24);

    // 2. Kích hoạt Trigger ở cạnh lên (EXTEN = 01)
    ADC1->CR2 &= ~(0x3 << 28);
    ADC1->CR2 |=  (0x1 << 28);

    // 3. Cho phép ngắt khi đo xong (EOCIE = 1)
    ADC1->CR1 |= ADC_CR1_EOCIE;

    // Chọn kênh 1 (PA1)
    ADC1->SQR3 = 1;

    // Bật ngắt ADC trong NVIC (Hệ thống quản lý ngắt)
    NVIC_EnableIRQ(ADC_IRQn);

    // Bật ADC
    ADC1->CR2 |= ADC_CR2_ADON;
}

/* ============================================================================
 * 3. Cấu hình PWM Timer 4 (Điều khiển LED PD12) - Giữ nguyên như cũ
 * ============================================================================ */
void TIM4_PWM_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    GPIOD->MODER &= ~(3 << 24);
    GPIOD->MODER |=  (2 << 24);
    GPIOD->AFR[1] |= (0x2 << 16);

    TIM4->PSC = 0;
    TIM4->ARR = 4095;
    TIM4->CCMR1 |= (6 << 4) | (1 << 3);
    TIM4->CCER |= (1 << 0);
    TIM4->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 4. Hàm xử lý ngắt ADC (Tự động chạy khi đo xong)
 * ============================================================================ */
void ADC_IRQHandler(void) {
    // Kiểm tra cờ EOC
    if (ADC1->SR & ADC_SR_EOC) {
        // Đọc giá trị và xóa cờ EOC
        adc_value = ADC1->DR;

        // Cập nhật độ sáng đèn ngay lập tức
        TIM4->CCR1 = adc_value;
    }
}

int main(void) {
    TIM4_PWM_Init();      // Bật đèn
    ADC1_Trigger_Init();  // Bật ADC (đang chờ Trigger)
    TIM2_Trigger_Init();  // Bật Timer 2 -> Bắt đầu gửi tín hiệu Trigger định kỳ

    while (1) {
        // CPU rảnh rỗi hoàn toàn!
        // Bạn có thể thêm code nháy đèn LED khác ở đây để chứng minh CPU không bị chặn.
    }
}