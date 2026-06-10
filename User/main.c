#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "ultrasonic.h"
#include "LED.h"
#include "usart.h"
#include "Beep.h"

// 配置
#define PARK_OCCUPY_DIST  15.0f   // 占用距离阈值
#define FAULT_MAX_CNT     60      // 连续60次-1判定故障

int main(void)
{
	// 外设初始化
	OLED_Init();
	Ultrasonic_Init();
	Beep_Init();
	LED_Init();
	Usart1_Init(115200);
	
	// OLED静态界面
	OLED_ShowString(0, 0, "车位占用情况",OLED_8X16);
	OLED_ShowString(0,16,"A区1:",OLED_8X16);
	OLED_ShowString(0,32,"A区2:",OLED_8X16);
	OLED_ShowString(0,48,"A区3:",OLED_8X16);
	OLED_Update();
	
	float dist0, dist1, dist2;
	
	// 故障计数 + 故障标志
	uint16_t cnt0 = 0, cnt1 = 0, cnt2 = 0;
	uint8_t  fault0 = 0, fault1 = 0, fault2 = 0;

	while (1)
	{
		// 测量三路
		Ultrasonic_StartMeasure(0);
		Delay_ms(60);
		dist0 = Ultrasonic_GetDistance(0);
		
		Ultrasonic_StartMeasure(1);
		Delay_ms(60);
		dist1 = Ultrasonic_GetDistance(1);
		
		Ultrasonic_StartMeasure(2);
		Delay_ms(60);
		dist2 = Ultrasonic_GetDistance(2);
		
		// 串口打印
		UsartPrintf(USART_DEBUG,"1:%.1f 2:%.1f 3:%.1f\r\n",dist0,dist1,dist2);

		//==================== 车位1 故障逻辑 ====================
		if(dist0 < 0)
		{
			cnt0++;
			if(cnt0 >= FAULT_MAX_CNT)
			{
				fault0 = 1;
			}
		}
		else
		{
			cnt0 = 0;   // 读到正常距离，计数清零
			fault0 = 0; // 解除故障
		}

		//==================== 车位2 故障逻辑 ====================
		if(dist1 < 0)
		{
			cnt1++;
			if(cnt1 >= FAULT_MAX_CNT)
			{
				fault1 = 1;
			}
		}
		else
		{
			cnt1 = 0;
			fault1 = 0;
		}

		//==================== 车位3 故障逻辑 ====================
		if(dist2 < 0)
		{
			cnt2++;
			if(cnt2 >= FAULT_MAX_CNT)
			{
				fault2 = 1;
			}
		}
		else
		{
			cnt2 = 0;
			fault2 = 0;
		}
		// ===================== 蜂鸣器报警：任意故障就响 =====================
		if(fault0 || fault1 || fault2)
		{
			GPIO_ResetBits(GPIOA, GPIO_Pin_6); // 低电平 → 蜂鸣器响
		}
		else
		{
			GPIO_SetBits(GPIOA, GPIO_Pin_6);   // 高电平 → 蜂鸣器关
		}

		//==================== OLED + LED 显示逻辑 ====================
		// 车位1
		if(fault0)
		{
			OLED_ShowString(48,16,"已故障",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_12);  // 故障灭灯
			GPIO_ResetBits(GPIOA, GPIO_Pin_6);
			Delay_ms(500);
		}
		else if(dist0 > 0 && dist0 < PARK_OCCUPY_DIST)
		{
			OLED_ShowString(48,16,"已占用",OLED_8X16);
			GPIO_ResetBits(GPIOB, GPIO_Pin_12);
		}
		else
		{
			OLED_ShowString(48,16,"空闲   ",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_12);
		}

		// 车位2
		if(fault1)
		{
			OLED_ShowString(48,32,"已故障",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_13);
		}
		else if(dist1 > 0 && dist1 < PARK_OCCUPY_DIST)
		{
			OLED_ShowString(48,32,"已占用",OLED_8X16);
			GPIO_ResetBits(GPIOB, GPIO_Pin_13);
		}
		else
		{
			OLED_ShowString(48,32,"空闲   ",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_13);
		}

		// 车位3
		if(fault2)
		{
			OLED_ShowString(48,48,"已故障",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_14);
		}
		else if(dist2 > 0 && dist2 < PARK_OCCUPY_DIST)
		{
			OLED_ShowString(48,48,"已占用",OLED_8X16);
			GPIO_ResetBits(GPIOB, GPIO_Pin_14);
		}
		else
		{
			OLED_ShowString(48,48,"空闲   ",OLED_8X16);
			GPIO_SetBits(GPIOB, GPIO_Pin_14);
		}
		
		OLED_Update();
		Delay_ms(1000);
	}
}
