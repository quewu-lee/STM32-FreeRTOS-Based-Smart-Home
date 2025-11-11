#include "driver_dbg.h"
#include "stdio.h"

void HAL_UART1_MspInit(UART_HandleTypeDef *huart);

static UART_HandleTypeDef huart1;

int Driver_DBG_Init(void)
{
	huart1.Instance = USART1;
	huart1.Init.BaudRate = 115200;
	huart1.Init.WordLength = UART_WORDLENGTH_8B;
	huart1.Init.StopBits = UART_STOPBITS_1;
	huart1.Init.Parity = UART_PARITY_NONE;
	huart1.Init.Mode = UART_MODE_TX_RX;
	huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart1.Init.OverSampling = UART_OVERSAMPLING_16;
	
	HAL_UART1_MspInit(&huart1);
	
	if(HAL_UART_Init(&huart1) != HAL_OK)
	{
		return -1;
	}
	
	return 0;
}

void HAL_UART1_MspInit(UART_HandleTypeDef *huart)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	if(huart->Instance == USART1)
	{
		__HAL_RCC_USART1_CLK_ENABLE();
		
		__HAL_RCC_GPIOA_CLK_ENABLE();
		
		/*TX:PA9 RX: PA10*/
		
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
		
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	}
	
}

struct __FILE
{
	int handle;
};

FILE __stdout;
int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t*)&ch, 1, 0xffff);
	return ch;
}




