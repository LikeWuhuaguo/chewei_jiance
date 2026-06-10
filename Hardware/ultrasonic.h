#ifndef __ULTRASONIC_H
#define __ULTRASONIC_H

#include "stm32f10x.h"

// 配置参数
#define ULTRASONIC_NUM     3       // 3路超声波
#define US_TIM             TIM2
#define US_TIM_RCC         RCC_APB1Periph_TIM2
#define US_TIM_IRQn        TIM2_IRQn

// 超声波1引脚
#define US1_TRIG_PORT      GPIOA
#define US1_TRIG_PIN       GPIO_Pin_0
#define US1_ECHO_PORT      GPIOA
#define US1_ECHO_PIN       GPIO_Pin_1
#define US1_EXTI_LINE      EXTI_Line1
#define US1_IRQn           EXTI1_IRQn

// 超声波2引脚
#define US2_TRIG_PORT      GPIOA
#define US2_TRIG_PIN       GPIO_Pin_2
#define US2_ECHO_PORT      GPIOA
#define US2_ECHO_PIN       GPIO_Pin_3
#define US2_EXTI_LINE      EXTI_Line3
#define US2_IRQn           EXTI3_IRQn

// 超声波3引脚
#define US3_TRIG_PORT      GPIOA
#define US3_TRIG_PIN       GPIO_Pin_4
#define US3_ECHO_PORT      GPIOA
#define US3_ECHO_PIN       GPIO_Pin_5
#define US3_EXTI_LINE      EXTI_Line5
#define US3_IRQn           EXTI9_5_IRQn

// 设备结构体
typedef struct {
    GPIO_TypeDef* trig_port;
    uint16_t trig_pin;
    GPIO_TypeDef* echo_port;
    uint16_t echo_pin;
    uint32_t exti_line;
    IRQn_Type irq_num;

    uint8_t  flag;    // 0=空闲 1=等待下降沿
    uint32_t time;    // 高电平时间(us)
    uint8_t  done;    // 测量完成标志
    uint16_t start;   // 计时起点
} Ultrasonic_TypeDef;

// 对外接口
void Ultrasonic_Init(void);
void Ultrasonic_StartMeasure(uint8_t index);
float Ultrasonic_GetDistance(uint8_t index);
uint8_t Ultrasonic_IsMeasurementReady(uint8_t index);

#endif
