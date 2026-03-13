#include "main.h"
#include <stdint.h>

#define MPU6500_ADDR (0x68 << 1)
#define TEMP_OUT_H   0x41

float temperature = 0.0f;

void MPU6500_ReadTemperature(I2C_HandleTypeDef *hi2c)
{
    uint8_t temp_data[2];
    int16_t temp_raw;

    // Sıcaklık register'ından 2 byte veri oku
    if(HAL_I2C_Mem_Read(hi2c,
                        MPU6500_ADDR,
                        TEMP_OUT_H,
                        I2C_MEMADD_SIZE_8BIT,
                        temp_data,
                        2,
                        100) == HAL_OK)
    {
        // High ve Low byte birleştirilir
        temp_raw = (int16_t)((temp_data[0] << 8) | temp_data[1]);

        // Datasheet formülü ile °C cinsine çevrilir
        temperature = ((float)temp_raw / 340.0f) + 36.53f;
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();

    while (1)
    {
        MPU6500_ReadTemperature(&hi2c1);

        // Live Expressions penceresinde temperature değişkeni izlenebilir
        HAL_Delay(200);
    }
}
