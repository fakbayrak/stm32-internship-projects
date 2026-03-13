#include "main.h"
#include "mpu6500.h"
#include "madgwick.h"
#include <math.h>
#include <stdint.h>

#define PWM_MAX 999

float pitch, roll, yaw;

void Set_RGB(uint16_t r, uint16_t g, uint16_t b)
{
    // Common Anode RGB LED için ters mantık:
    // 0   -> tam parlak
    // 999 -> sönük

    if (r > PWM_MAX) r = PWM_MAX;
    if (g > PWM_MAX) g = PWM_MAX;
    if (b > PWM_MAX) b = PWM_MAX;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, PWM_MAX - r); // Kırmızı
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, PWM_MAX - g); // Yeşil
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, PWM_MAX - b); // Mavi
}

void Update_LED_By_Angle(void)
{
    float ax, ay, az, gx, gy, gz;

    // MPU'dan veri oku
    MPU6500_Read_All(&ax, &ay, &az, &gx, &gy, &gz);

    // Madgwick ile güncelle
    MadgwickAHRSupdateIMU(gx, gy, gz, ax, ay, az);

    pitch = Madgwick_GetPitch();
    roll  = Madgwick_GetRoll();

    // Eşik kontrolü
    if (fabsf(pitch) > 20.0f)
    {
        Set_RGB(800, 0, 0);   // Kırmızı
    }
    else if (fabsf(roll) > 20.0f)
    {
        Set_RGB(0, 0, 800);   // Mavi
    }
    else
    {
        Set_RGB(0, 800, 0);   // Yeşil
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM2_Init();

    MPU6500_Init();
    Madgwick_Init(0.01f);   // 10 ms örnekleme süresi

    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);

    Set_RGB(0, 0, 0); // başlangıçta kapalı

    while (1)
    {
        Update_LED_By_Angle();
        HAL_Delay(10);
    }
}
