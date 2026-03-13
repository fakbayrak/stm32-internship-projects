#include "main.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#define MPU_ADDR            (0x68 << 1)
#define EEPROM_ADDR         (0x50 << 1)
#define EEPROM_PAGE_SIZE    8
#define EEPROM_WRITE_DELAY  5
#define EEPROM_LOG_SIZE     64

uint8_t accel_data[6];
uint8_t eeprom_buffer[EEPROM_LOG_SIZE];
volatile uint8_t button_pressed = 0;

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart2;

void EXTI15_10_IRQHandler(void)
{
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_13) != RESET)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_13);
        button_pressed = 1;
    }
}

void UART_Print(const char *msg)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
}

HAL_StatusTypeDef EEPROM_WriteBytes(uint16_t mem_addr, uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;
    uint16_t bytes_to_write;
    uint16_t offset = 0;

    while (len > 0)
    {
        uint16_t page_offset = mem_addr % EEPROM_PAGE_SIZE;
        uint16_t space_in_page = EEPROM_PAGE_SIZE - page_offset;

        bytes_to_write = (len < space_in_page) ? len : space_in_page;

        uint8_t buf[EEPROM_PAGE_SIZE + 1];
        buf[0] = (uint8_t)(mem_addr & 0xFF);
        memcpy(&buf[1], &data[offset], bytes_to_write);

        status = HAL_I2C_Master_Transmit(&hi2c1,
                                         EEPROM_ADDR,
                                         buf,
                                         bytes_to_write + 1,
                                         HAL_MAX_DELAY);
        if (status != HAL_OK)
            return status;

        HAL_Delay(EEPROM_WRITE_DELAY);

        mem_addr += bytes_to_write;
        offset   += bytes_to_write;
        len      -= bytes_to_write;
    }

    return HAL_OK;
}

HAL_StatusTypeDef EEPROM_Read(uint16_t mem_addr, uint8_t *data, uint16_t len)
{
    uint8_t addr = (uint8_t)(mem_addr & 0xFF);

    HAL_StatusTypeDef status;

    status = HAL_I2C_Master_Transmit(&hi2c1, EEPROM_ADDR, &addr, 1, HAL_MAX_DELAY);
    if (status != HAL_OK)
        return status;

    status = HAL_I2C_Master_Receive(&hi2c1, EEPROM_ADDR, data, len, HAL_MAX_DELAY);
    return status;
}

/* Daha önce tanımlandığı varsayılan fonksiyonlar:
   void MPU_Init(void);
   void MPU_ReadAccel(uint8_t *accel_data);
*/

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART2_UART_Init();

    MPU_Init();

    uint16_t eeprom_addr = 0;

    while (1)
    {
        MPU_ReadAccel(accel_data);   // 6 byte: axH axL ayH ayL azH azL

        EEPROM_WriteBytes(eeprom_addr, accel_data, 6);
        eeprom_addr += 6;

        if (eeprom_addr >= EEPROM_LOG_SIZE)
            eeprom_addr = 0;

        HAL_Delay(100);

        if (button_pressed)
        {
            button_pressed = 0;

            UART_Print("EEPROM'daki veriler:\r\n");

            if (EEPROM_Read(0, eeprom_buffer, EEPROM_LOG_SIZE) == HAL_OK)
            {
                for (int i = 0; i <= EEPROM_LOG_SIZE - 6; i += 6)
                {
                    char msg[64];

                    int16_t ax = (int16_t)((eeprom_buffer[i] << 8) | eeprom_buffer[i + 1]);
                    int16_t ay = (int16_t)((eeprom_buffer[i + 2] << 8) | eeprom_buffer[i + 3]);
                    int16_t az = (int16_t)((eeprom_buffer[i + 4] << 8) | eeprom_buffer[i + 5]);

                    snprintf(msg, sizeof(msg), "X:%d Y:%d Z:%d\r\n", ax, ay, az);
                    UART_Print(msg);
                }
            }
            else
            {
                UART_Print("EEPROM okuma hatasi\r\n");
            }
        }
    }
}
