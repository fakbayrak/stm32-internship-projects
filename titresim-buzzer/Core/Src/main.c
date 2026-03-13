#include "main.h"
#include <math.h>
#include <stdint.h>

#define MPU6500_ADDR       (0x68 << 1)
#define PWR_MGMT_1_REG     0x6B
#define ACCEL_XOUT_H       0x3B
#define ACC_SENSITIVITY    16384.0f   // ±2g için

extern I2C_HandleTypeDef hi2c1;
extern TIM_HandleTypeDef htim2;

int16_t raw_ax, raw_ay, raw_az;
float acc_x, acc_y, acc_z;
float shock_magnitude;
uint32_t pwm_duty = 0;

/* MPU-6500 uyandırma */
void MPU6500_Init(void)
{
    uint8_t data = 0x00;
    HAL_I2C_Mem_Write(&hi2c1,
                      MPU6500_ADDR,
                      PWR_MGMT_1_REG,
                      I2C_MEMADD_SIZE_8BIT,
                      &data,
                      1,
                      100);
    HAL_Delay(100);
}

/* MPU-6500 ham ivme verisi okuma */
HAL_StatusTypeDef Read_MPU6500_Raw(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t rawData[6];

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1,
                                                MPU6500_ADDR,
                                                ACCEL_XOUT_H,
                                                I2C_MEMADD_SIZE_8BIT,
                                                rawData,
                                                6,
                                                100);

    if (status == HAL_OK)
    {
        *ax = (int16_t)((rawData[0] << 8) | rawData[1]);
        *ay = (int16_t)((rawData[2] << 8) | rawData[3]);
        *az = (int16_t)((rawData[4] << 8) | rawData[5]);
    }

    return status;
}

/* PWM başlat */
void Start_Buzzer_PWM(void)
{
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
}

/* PWM durdur */
void Stop_Buzzer_PWM(void)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
    HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
}

/* Duty ayarla */
void Set_Buzzer_Duty(uint32_t duty)
{
    if (duty > __HAL_TIM_GET_AUTORELOAD(&htim2))
    {
        duty = __HAL_TIM_GET_AUTORELOAD(&htim2);
    }

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty);
}

/* Sarsıntı algılama ve uyarı */
void Check_Shock_And_Alert(void)
{
    if (Read_MPU6500_Raw(&raw_ax, &raw_ay, &raw_az) == HAL_OK)
    {
        acc_x = (float)raw_ax / ACC_SENSITIVITY;
        acc_y = (float)raw_ay / ACC_SENSITIVITY;
        acc_z = (float)raw_az / ACC_SENSITIVITY;

        /* Toplam ivme büyüklüğü */
        shock_magnitude = sqrtf(acc_x * acc_x + acc_y * acc_y + acc_z * acc_z);

        /*
         * Normalde durgun halde yaklaşık 1g görülür.
         * Darbe/sarsıntı algısı için 1g'den sapmaya bakmak daha mantıklı.
         */
        if (fabsf(shock_magnitude - 1.0f) > 0.5f)
        {
            /* Şiddete göre duty belirleme */
            if (fabsf(shock_magnitude - 1.0f) > 1.0f)
            {
                pwm_duty = 750;   // güçlü uyarı
            }
            else
            {
                pwm_duty = 400;   // orta uyarı
            }

            Start_Buzzer_PWM();
            Set_Buzzer_Duty(pwm_duty);
            HAL_Delay(200);
            Set_Buzzer_Duty(0);
            HAL_Delay(50);
        }
        else
        {
            Set_Buzzer_Duty(0);
        }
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
    Start_Buzzer_PWM();
    Set_Buzzer_Duty(0);

    while (1)
    {
        Check_Shock_And_Alert();
        HAL_Delay(20);
    }
}
