#include "ultrasonic.h"
#include "Delay.h"

// 设备数组
static Ultrasonic_TypeDef Ultrasonic_Devices[ULTRASONIC_NUM];

// 获取引脚源(0~15)
static uint8_t Ultrasonic_GetPinSource(uint16_t pin)
{
    uint8_t pin_source = 0;
    while (!(pin & (1 << pin_source))) pin_source++;
    return pin_source;
}

// 初始化单个超声波模块
static void Ultrasonic_InitDevice(uint8_t idx,
                                  GPIO_TypeDef* trig_port, uint16_t trig_pin,
                                  GPIO_TypeDef* echo_port, uint16_t echo_pin,
                                  uint32_t exti_line, IRQn_Type irq_num)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC, ENABLE);

    // Trig 推挽输出
    GPIO_InitStructure.GPIO_Pin = trig_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(trig_port, &GPIO_InitStructure);
    GPIO_ResetBits(trig_port, trig_pin);

    // Echo 上拉输入
    GPIO_InitStructure.GPIO_Pin = echo_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(echo_port, &GPIO_InitStructure);

    // 配置EXTI
    uint8_t port_source = GPIO_PortSourceGPIOA;
    if (echo_port == GPIOB) port_source = GPIO_PortSourceGPIOB;
    if (echo_port == GPIOC) port_source = GPIO_PortSourceGPIOC;

    uint8_t pin_source = Ultrasonic_GetPinSource(echo_pin);
    GPIO_EXTILineConfig(port_source, pin_source);

    EXTI_InitStructure.EXTI_Line = exti_line;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // NVIC配置
    NVIC_InitStructure.NVIC_IRQChannel = irq_num;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 保存参数
    Ultrasonic_Devices[idx].trig_port = trig_port;
    Ultrasonic_Devices[idx].trig_pin = trig_pin;
    Ultrasonic_Devices[idx].echo_port = echo_port;
    Ultrasonic_Devices[idx].echo_pin = echo_pin;
    Ultrasonic_Devices[idx].exti_line = exti_line;
    Ultrasonic_Devices[idx].irq_num = irq_num;
    Ultrasonic_Devices[idx].flag = 0;
    Ultrasonic_Devices[idx].time = 0;
    Ultrasonic_Devices[idx].done = 0;
    Ultrasonic_Devices[idx].start = 0;
}

// 初始化所有超声波 + 定时器
void Ultrasonic_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 初始化3路模块
    Ultrasonic_InitDevice(0, US1_TRIG_PORT, US1_TRIG_PIN, US1_ECHO_PORT, US1_ECHO_PIN, US1_EXTI_LINE, US1_IRQn);
    Ultrasonic_InitDevice(1, US2_TRIG_PORT, US2_TRIG_PIN, US2_ECHO_PORT, US2_ECHO_PIN, US2_EXTI_LINE, US2_IRQn);
    Ultrasonic_InitDevice(2, US3_TRIG_PORT, US3_TRIG_PIN, US3_ECHO_PORT, US3_ECHO_PIN, US3_EXTI_LINE, US3_IRQn);

    // TIM2 1us 计数
    RCC_APB1PeriphClockCmd(US_TIM_RCC, ENABLE);
    TIM_TimeBaseStructure.TIM_Period = 65535;
    TIM_TimeBaseStructure.TIM_Prescaler = 71;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(US_TIM, &TIM_TimeBaseStructure);

    TIM_ITConfig(US_TIM, TIM_IT_Update, ENABLE);
    TIM_Cmd(US_TIM, ENABLE);

    // 定时器中断
    NVIC_InitStructure.NVIC_IRQChannel = US_TIM_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

// 启动测量（修复版：强制清空状态，根治卡死）
void Ultrasonic_StartMeasure(uint8_t index)
{
    if (index >= ULTRASONIC_NUM) return;
    Ultrasonic_TypeDef *dev = &Ultrasonic_Devices[index];

    // 强制重置所有状态
    dev->flag = 0;
    dev->time = 0;
    dev->done = 0;
    dev->start = 0;

    // 强制重置EXTI，清除挂起位
    EXTI->IMR &= ~dev->exti_line;
    EXTI->FTSR &= ~dev->exti_line;
    EXTI->RTSR |= dev->exti_line;
    EXTI->PR |= dev->exti_line;    // 关键：清除中断挂起
    EXTI->IMR |= dev->exti_line;

    // 发送12us脉冲
    GPIO_SetBits(dev->trig_port, dev->trig_pin);
    Delay_us(12);
    GPIO_ResetBits(dev->trig_port, dev->trig_pin);
}

// 获取距离(cm)
float Ultrasonic_GetDistance(uint8_t index)
{
    if (index >= ULTRASONIC_NUM) return -1.0f;

    float distance = -1.0f;
    if (Ultrasonic_Devices[index].done)
    {
        uint32_t t = Ultrasonic_Devices[index].time;
        if (t > 0)
        {
            distance = (t * 0.034f) / 2.0f;
            if (distance < 2.0f || distance > 400.0f) distance = -1.0f;
        }
        Ultrasonic_Devices[index].done = 0;
    }
    return distance;
}

// 查询是否完成
uint8_t Ultrasonic_IsMeasurementReady(uint8_t index)
{
    if (index >= ULTRASONIC_NUM) return 0;
    return Ultrasonic_Devices[index].done;
}

// 通用中断处理（修复版）
static void Ultrasonic_EXTI_Handler(uint8_t index)
{
    Ultrasonic_TypeDef *dev = &Ultrasonic_Devices[index];

    if (dev->flag == 0)
    {
        dev->start = US_TIM->CNT;
        dev->flag = 1;
        EXTI->RTSR &= ~dev->exti_line;
        EXTI->FTSR |= dev->exti_line;
    }
    else if (dev->flag == 1)
    {
        uint32_t end = US_TIM->CNT;
        if(end >= dev->start) dev->time = end - dev->start;
        else dev->time = (65535 - dev->start) + end;

        dev->flag = 0;
        dev->done = 1;
        EXTI->FTSR &= ~dev->exti_line;
        EXTI->RTSR |= dev->exti_line;
    }
    EXTI->PR |= dev->exti_line;
}

// 外部中断服务函数
void EXTI1_IRQHandler(void)
{
    if (EXTI_GetITStatus(US1_EXTI_LINE) != RESET)
    {
        Ultrasonic_EXTI_Handler(0);
        EXTI_ClearITPendingBit(US1_EXTI_LINE);
    }
}

void EXTI3_IRQHandler(void)
{
    if (EXTI_GetITStatus(US2_EXTI_LINE) != RESET)
    {
        Ultrasonic_EXTI_Handler(1);
        EXTI_ClearITPendingBit(US2_EXTI_LINE);
    }
}

void EXTI9_5_IRQHandler(void)
{
    if (EXTI_GetITStatus(US3_EXTI_LINE) != RESET)
    {
        Ultrasonic_EXTI_Handler(2);
        EXTI_ClearITPendingBit(US3_EXTI_LINE);
    }
}

// 定时器超时处理
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(US_TIM, TIM_IT_Update) != RESET)
    {
        for (uint8_t i = 0; i < ULTRASONIC_NUM; i++)
        {
            Ultrasonic_TypeDef *dev = &Ultrasonic_Devices[i];
            if (dev->flag == 1)
            {
                dev->flag = 0;
                dev->time = 0;
                dev->done = 1;
                EXTI->RTSR |= dev->exti_line;
                EXTI->FTSR &= ~dev->exti_line;
            }
        }
        TIM_ClearITPendingBit(US_TIM, TIM_IT_Update);
    }
}
