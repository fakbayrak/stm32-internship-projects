#include "main.h"
#include "math.h"
#include <stdint.h>

#define MPU_ADDR        (0x68 << 1)
#define PWR_MGMT_1_REG  0x6B
#define ACCEL_XOUT_H    0x3B
#define RAD_TO_DEG      57.2957795f

uint8_t accel_data[6];
int16_t ax, ay, az;
float pitch, roll;

void MPU6500_Init(void)
{
    uint8_t data = 0x00;   // Sleep modundan çık
    HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, PWR_MGMT_1_REG, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    HAL_Delay(100);
}

void MPU6500_ReadAccel(void)
{
    if (HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT, accel_data, 6, 100) == HAL_OK)
    {
        ax = (int16_t)((accel_data[0] << 8) | accel_data[1]);
        ay = (int16_t)((accel_data[2] << 8) | accel_data[3]);
        az = (int16_t)((accel_data[4] << 8) | accel_data[5]);

        roll  = atan2f((float)ay, (float)az) * RAD_TO_DEG;
        pitch = atan2f((float)(-ax),
                       sqrtf((float)ay * (float)ay + (float)az * (float)az)) * RAD_TO_DEG;
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();

    MPU6500_Init();

    while (1)
    {
        MPU6500_ReadAccel();
        HAL_Delay(200);
    }
}
