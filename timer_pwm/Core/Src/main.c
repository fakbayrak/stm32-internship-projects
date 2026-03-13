#include "stm32g4xx.h"

void GPIO_Init(void);
void Timer_Init(void);
void Timer_Stop(void);

int main(void)
{
    GPIO_Init();

    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;

    TIM2->PSC  = 169;
    TIM2->ARR  = 999;
    TIM2->CCR1 = 500;

    Timer_Init();

    volatile uint32_t i;
    for (i = 0; i < 500000000; i++)
    {
    }

    Timer_Stop();

    while (1)
    {
    }
}

void Timer_Init(void)
{
    TIM2->CCMR1 &= ~(TIM_CCMR1_OC1M | TIM_CCMR1_CC1S);
    TIM2->CCMR1 |=  (6 << TIM_CCMR1_OC1M_Pos);
    TIM2->CCMR1 |=  TIM_CCMR1_OC1PE;

    TIM2->CCER |= TIM_CCER_CC1E;
    TIM2->CR1  |= TIM_CR1_ARPE;
    TIM2->EGR   = TIM_EGR_UG;
    TIM2->CR1  |= TIM_CR1_CEN;
}

void Timer_Stop(void)
{
    TIM2->CR1  &= ~TIM_CR1_CEN;
    TIM2->CCER &= ~TIM_CCER_CC1E;
}

void GPIO_Init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    GPIOA->MODER &= ~(3U << (5 * 2));
    GPIOA->MODER |=  (2U << (5 * 2));

    GPIOA->AFR[0] &= ~(0xFU << (5 * 4));
    GPIOA->AFR[0] |=  (1U   << (5 * 4));
}
