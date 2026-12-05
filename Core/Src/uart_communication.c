/*
 * uart_communication.c
 *
 *  Created on: Lab 5
 */

#include "uart_communication.h"
#include "command_parser.h"
#include "main.h"
#include <stdio.h>

#define UART_ACK_TIMEOUT_MS 3000U

typedef enum {
    UART_IDLE = 0,
    UART_WAIT_OK
} UartCommState;

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

static UartCommState comm_state = UART_IDLE;
static uint32_t adc_value = 0;
static uint32_t last_send_tick = 0;
static char tx_buffer[32];

static void send_adc_packet(uint32_t value)
{
    int len = sprintf(tx_buffer, "!ADC=%lu#\r\n", (unsigned long)value);
    if (len > 0)
    {
        HAL_UART_Transmit(&huart2, (uint8_t *)tx_buffer, (uint16_t)len, 1000);
    }
}

void uart_communiation_fsm(void)
{
    switch (comm_state)
    {
        case UART_IDLE:
            if (command_flag == 1)
            {
                command_flag = 0;
                if (command_data == CMD_RST)
                {
                    adc_value = HAL_ADC_GetValue(&hadc1);
                    send_adc_packet(adc_value);
                    last_send_tick = HAL_GetTick();
                    comm_state = UART_WAIT_OK;
                }
            }
            break;

        case UART_WAIT_OK:
            if (command_flag == 1)
            {
                command_flag = 0;
                if (command_data == CMD_OK)
                {
                    comm_state = UART_IDLE;
                    break;
                }
            }

            if ((HAL_GetTick() - last_send_tick) >= UART_ACK_TIMEOUT_MS)
            {
                /* Re-send the previous packet without re-reading ADC */
                send_adc_packet(adc_value);
                last_send_tick = HAL_GetTick();
            }
            break;

        default:
            comm_state = UART_IDLE;
            break;
    }
}

