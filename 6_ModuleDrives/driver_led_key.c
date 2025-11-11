#include "driver_led_key.h"
#include "driver_buffer.h"

static RingBuffer KeyBuffer;
volatile static uint32_t KeyTrigerTime = 0;


int Driver_LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = LED_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	
	HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);
	return 0;
}

int Driver_LED_WriteStatus(uint8_t status)
{
	LED(status);
	return 0;
}

int Driver_Key_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	Driver_Buffer_Init(&KeyBuffer, sizeof(KeyEvent)<<4);
	
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = KEY_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	
	HAL_GPIO_Init(KEY_PORT, &GPIO_InitStruct);
	
	HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);//0是最高
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	return 0;
}

void EXTI15_10_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(KEY_PIN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	KeyTrigerTime = HAL_GetTick() + 50;
}

int Driver_Key_Read(uint8_t *buf, uint16_t len)
{
	//len要大于0且不能小于按键属性结构体的大小且是其整数倍
	if(len == 0 || len < sizeof(KeyEvent) || (len % sizeof(KeyEvent) != 0)) return -1;
	if(buf == NULL)	return -1;
	
	if(Driver_Buffer_ReadBytes(&KeyBuffer, buf, len))
		return 0;
	return -1;
}

void KeyShakeProcess_Callback(void)
{
	KeyEvent nKeyEvent = {0};
	static uint32_t press_time = 0;
	static uint32_t release_time = 0;
	uint32_t tick = HAL_GetTick();
	if(tick == KeyTrigerTime)
	{
		if(KEY_STATUE() == 0) //press
		{
			press_time = tick;
		}
		else
		{
			release_time = tick;
		}
		if(press_time != 0 && release_time != 0)
		{
			nKeyEvent.num = 1;
			nKeyEvent.time = release_time - press_time;
			release_time = press_time = 0;
			Driver_Buffer_WriteBytes(&KeyBuffer, (uint8_t*)&nKeyEvent.num, sizeof(KeyEvent));
		}
	}
}



