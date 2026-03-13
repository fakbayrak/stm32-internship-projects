#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define MPU_ADDR        0xD0      // 0x68 << 1
#define PWR_MGMT_1_REG  0x6B
#define ACCEL_XOUT_H    0x3B

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart2;

int16_t accel_x, accel_y, accel_z;
int16_t gyro_x, gyro_y, gyro_z;
uint8_t rawData[14];
char buffer[128];

void MPU6500_Init(void)
{
    uint8_t data = 0x00;   // Sleep modundan çık

    if (HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, PWR_MGMT_1_REG, I2C_MEMADD_SIZE_8BIT, &data, 1, 100) != HAL_OK)
    {
        snprintf(buffer, sizeof(buffer), "MPU init failed\r\n");
        HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 100);
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "MPU init OK\r\n");
        HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 100);
    }
}

void MPU6500_Read_Accel_Gyro(void)
{
    if (HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT, rawData, 14, 100) == HAL_OK)
    {
        accel_x = (int16_t)((rawData[0] << 8) | rawData[1]);
        accel_y = (int16_t)((rawData[2] << 8) | rawData[3]);
        accel_z = (int16_t)((rawData[4] << 8) | rawData[5]);

        gyro_x  = (int16_t)((rawData[8] << 8) | rawData[9]);
        gyro_y  = (int16_t)((rawData[10] << 8) | rawData[11]);
        gyro_z  = (int16_t)((rawData[12] << 8) | rawData[13]);

        snprintf(buffer, sizeof(buffer),
                 "Accel: X=%d Y=%d Z=%d | Gyro: X=%d Y=%d Z=%d\r\n",
                 accel_x, accel_y, accel_z,
                 gyro_x, gyro_y, gyro_z);

        HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 100);
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "MPU read failed\r\n");
        HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 100);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART2_UART_Init();

    MPU6500_Init();

    while (1)
    {
        MPU6500_Read_Accel_Gyro();
        HAL_Delay(500);
    }
}
