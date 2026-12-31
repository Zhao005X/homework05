#include "my_tasks.h"
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "CRCs.h"
#include "string.h"
#include "stdio.h" 

WorkMode_t mode = MODE_FREE;
uint16_t angle = 90;

void LedTask(void* arg)
{
    uint32_t t;
    while (1) {
        switch (mode) {
        case MODE_FREE:
            HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);//慢闪
            t = 500;
            break;
        case MODE_HANDLE:
            HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);//常亮
            t = 50;//常亮模式下要给个延时，避免忙等霸占CPU导致灯常亮
            break;
        case MODE_UART:
            HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);//快闪
            t = 100;
            break;
        }
        osDelay(t);
    }
}

void ServoTask(void* arg)
{
    uint16_t cur = 90;
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);//启动舵机 PWM 输出
	while (1) {//舵机角度控制任务
        if (cur < angle) {
            cur++;
        }
        else if (cur > angle) {
            cur--;
        }
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1,500 + (uint32_t)cur * 2000 / 180);
        osDelay(20);
    }
}

void InputTask(void* arg)
{
    
    while (1) {
        if (mode == MODE_HANDLE) {
            //adc值读取
            uint16_t adc = 0;
            HAL_ADC_Start(&hadc1);
            if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
                adc = HAL_ADC_GetValue(&hadc1);
                angle = (uint16_t)(adc * 180 / 4095);
            }
        }
		//按键消抖与模式切换
        if (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == 0) {
			osDelay(20);//消抖延时
            if (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == 0) {
				switch (mode) {//按键切换模式
                    case MODE_FREE:
                    mode = MODE_HANDLE;
                    break;
                    case MODE_HANDLE:
                    mode = MODE_UART;
                    break;
                    case MODE_UART:
                    mode = MODE_FREE;
					angle = 90;
                    break;
                }
                while (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == 0) {
					osDelay(10);
                }
            }
        }
        osDelay(10);
    }
}

void UartTask(void* arg)
{
    uint8_t b;
    while (1) {
        if (mode != MODE_UART) {
			osDelay(10);//如果不是上位机模式，直接跳过接收处理
            continue;
        }
		if (osMessageQueueGet(uartQueue, &b, NULL, 10) == osOK) {
            Parse_Byte(b);
        }
    }
}


//复制以前代码
volatile RxState_t rx_state = WAIT_HEADER;
uint8_t rx_buf[3];
uint8_t tx_buf[5];

void Parse_Byte(uint8_t byte)
{
    switch (rx_state)
    {
    case WAIT_HEADER:
        // 只有收到帧头 0xA5 才进入下一状态，否则继续等待
        if (byte == 0xA5)
        {
            rx_buf[0] = byte;//保存帧头到缓冲区
            rx_state = WAIT_ANGLE;//切换到等待角度状态
        }
        break;

    case WAIT_ANGLE:
        rx_buf[1] = byte;//保存角度字节
        rx_state = WAIT_CRC;//切换到等待 CRC 状态
        break;

    case WAIT_CRC:
        rx_buf[2] = byte;//保存 CRC 字节
        //使用crc08验证整帧,返回1校验通过，0校验失败
        if (CRC08_Verify(rx_buf, 3))
        {
            angle = rx_buf[1];//校验通过，提取角度数据
            //角度发送
            sprintf((char*)tx_buf, "%d ", angle);//格式化角度写入发送
            HAL_UART_Transmit_IT(&huart1, tx_buf, strlen((char*)tx_buf));//发送收到的角度命令
        }
        //回到等待帧头状态
        rx_state = WAIT_HEADER;
        break;

    }
}