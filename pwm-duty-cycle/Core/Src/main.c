#include "stm32g4xx.h"
#include <stdint.h>

void GPIO_Init(void);
void Timer_Init(uint32_t psc, uint32_t arr, uint16_t duty_percent);
void Set_PWM_Freq(uint32_t psc, uint32_t arr);
void Set_PWM_Duty(uint16_t duty_percent);
void Delay(volatile uint32_t time);

void GPIO_Init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    // PA5 -> Alternate Function Mode
    GPIOA->MODER &= ~(3U << (5 * 2));
    GPIOA->MODER |=  (2U << (5 * 2));

    // PA5 -> AF1 = TIM2_CH1
    GPIOA->AFR[0] &= ~(0xFU << (5 * 4));
    GPIOA->AFR[0] |=  (1U   << (5 * 4));
}

void Timer_Init(uint32_t psc, uint32_t arr, uint16_t duty_percent)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;

    // Timer durdur
    TIM2->CR1 &= ~TIM_CR1_CEN;

    // Timer parametreleri
    TIM2->PSC = psc;
    TIM2->ARR = arr;

    // PWM Mode 1, CH1 output
    TIM2->CCMR1 &= ~(TIM_CCMR1_CC1S | TIM_CCMR1_OC1M);
    TIM2->CCMR1 |=  (6U << TIM_CCMR1_OC1M_Pos);
    TIM2->CCMR1 |=  TIM_CCMR1_OC1PE;

    TIM2->CCER |= TIM_CCER_CC1E;
    TIM2->CR1  |= TIM_CR1_ARPE;

    Set_PWM_Duty(duty_percent);

    // Register değerlerini yükle
    TIM2->EGR = TIM_EGR_UG;

    // Timer başlat
    TIM2->CR1 |= TIM_CR1_CEN;
}

void Set_PWM_Freq(uint32_t psc, uint32_t arr)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;   // Timer durdur

    TIM2->PSC = psc;
    TIM2->ARR = arr;

    // Yeni frekansa göre mevcut duty oranını korumak için
    // CCR1 değeri ARR'ye bağlı olduğundan tekrar ayarlanmalı.
    // Burada örnek olarak %50 korunuyor:
    TIM2->CCR1 = (arr + 1) / 2;

    TIM2->EGR = TIM_EGR_UG;      // Yeni değerleri yükle
    TIM2->CR1 |= TIM_CR1_CEN;    // Timer tekrar başlat
}

void Set_PWM_Duty(uint16_t duty_percent)
{
    if (duty_percent > 100)
        duty_percent = 100;

    uint32_t period = TIM2->ARR + 1;
    uint32_t ccr = (period * duty_percent) / 100;

    if (ccr > TIM2->ARR)
        ccr = TIM2->ARR;

    TIM2->CCR1 = ccr;
}

void Delay(volatile uint32_t time)
{
    while(time--)
    {
    }
}

int main(void)
{
    GPIO_Init();

    // Başlangıç: 1 kHz, %50 duty
    Timer_Init(169, 999, 50);

    while (1)
    {
        // 1 kHz, %50
        Set_PWM_Freq(169, 999);
        Set_PWM_Duty(50);
        Delay(1000000);

        // 2 kHz, %50
        Set_PWM_Freq(169, 499);
        Set_PWM_Duty(50);
        Delay(1000000);

        // 5 kHz, %50
        Set_PWM_Freq(169, 199);
        Set_PWM_Duty(50);
        Delay(1000000);

        // 1 kHz, %75
        Set_PWM_Freq(169, 999);
        Set_PWM_Duty(75);
        Delay(1000000);
    }
}
