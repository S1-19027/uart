//systick.c
#include "stm32f10x.h"                  // Device header
#include "stm32f10x_dma.h"
extern volatile u16 RecvTimeOver;
extern volatile u16 RXPos;

int TimeSecond = 0;
int Time1msConunt = 0  ;


void time_handle()
{
		Time1msConunt ++ ;
		if ( Time1msConunt >= 1000)
		{ 
			Time1msConunt -= 1000;
			TimeSecond ++ ;
		}

}
volatile uint32_t tickCount = 0;
volatile int time1ms ;


void systick_init(void)
{
    RCC_ClocksTypeDef RCC_Clocks;
	
    /* SystTick configuration: an interrupt every 1ms */
    RCC_GetClocksFreq(&RCC_Clocks);
    SysTick_Config(RCC_Clocks.HCLK_Frequency / 1000);
    /* Configure Systick clock source as HCLK */
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);
}