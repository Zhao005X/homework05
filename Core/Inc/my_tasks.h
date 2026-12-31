#ifndef MY_TASKS_H
#define MY_TASKS_H

#include "cmsis_os.h"
#include <stdint.h>
extern osMessageQueueId_t uartQueue;

typedef enum {
    MODE_FREE,//归中模式
    MODE_HANDLE,//手控模式
	MODE_UART//上位机模式
} WorkMode_t;

typedef enum {
    WAIT_HEADER,//等待帧头 0xA5
    WAIT_ANGLE,//等待角度数据字节
    WAIT_CRC//等待 CRC8 校验字节
} RxState_t;

extern WorkMode_t mode;
extern uint16_t angle;
extern uint8_t key_flag;

extern volatile RxState_t rx_state;
extern uint8_t rx_buf[3];
extern uint8_t tx_buf[5];

void Parse_Byte(uint8_t byte);

//任务函数原型
void InputTask(void* arg);
void ServoTask(void* arg);
void UartTask(void* arg);
void LedTask(void* arg);


#endif 