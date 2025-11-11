#include "driver_net.h"
#include "driver_buffer.h"
#include "string.h"
#include "stdio.h"

static void HAL_UART2_MspInit(UART_HandleTypeDef *huart);
void NetDataProcess_Callback(uint8_t data);
static UART_HandleTypeDef huart2;
static RingBuffer CMDRetBuffer;
static RingBuffer NetDataBuffer;

static int Driver_Net_UART_Init(void)
{
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	
	HAL_UART2_MspInit(&huart2);
	
	if(HAL_UART_Init(&huart2) != HAL_OK)
	{
		return -1;
	}
	
	__HAL_UART_ENABLE_IT(&huart2, UART_IT_RXNE);
	
	return 0;
}

static void HAL_UART2_MspInit(UART_HandleTypeDef *huart)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	if(huart->Instance == USART2)
	{
		__HAL_RCC_USART2_CLK_ENABLE();
		
		__HAL_RCC_GPIOA_CLK_ENABLE();
		
		/*TX:PA9 RX: PA10*/
		
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
		
		GPIO_InitStruct.Pin = GPIO_PIN_3;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
		
		HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
		HAL_NVIC_EnableIRQ(USART2_IRQn);
	}
}

void USART2_IRQHandler(void)
{
	uint8_t rx_data = 0;
	if(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_RXNE) == SET)
	{
		__HAL_UART_CLEAR_FLAG(&huart2, UART_FLAG_RXNE);
		rx_data = USART2->DR;
		Driver_Buffer_Write(&CMDRetBuffer, rx_data);
		NetDataProcess_Callback(rx_data);
	}
}

static int Driver_Net_TransmitCmd(const char *cmd, const char *reply, uint16_t timeout)
{
	uint8_t i = 0;
	char buf[128] = {0};
	strcat(buf, cmd);
	if(strstr(buf, "\r\n") == NULL)
	{
		strcat(buf, "\r\n");
	}
	Driver_Buffer_Clean(&CMDRetBuffer);
	HAL_UART_Transmit(&huart2, (uint8_t *)buf, strlen(buf), 500);
	memset(buf, 0, 128);
	while(timeout != 0)
	{
		if(Driver_Buffer_Read(&CMDRetBuffer, (uint8_t*)&buf[i]) == 0)
		{
			i = (i + 1) % 128;
			if(strstr(buf, reply) != 0)
			{
				//printf("buf = %s\r\n", buf);
				return 0;
			}
		}
		else
		{
			timeout--;
			HAL_Delay(1);
		}
	}
	//printf("buf = %s\r\n", buf);
	return -1;
}

int Driver_Net_TransmitSocket(const char *socket, int len, int timeout)
{
	uint8_t i = 0;
	char buf[64] = {0};
	char cmd[16] = {0};
	
	sprintf(cmd, "AT+CIPSEND=%d\r\n", len);
	HAL_UART_Transmit(&huart2, (uint8_t *)cmd, strlen(cmd), 500);
	HAL_Delay(100);
	Driver_Buffer_Clean(&CMDRetBuffer);
	HAL_UART_Transmit(&huart2, (uint8_t *)socket, len, 500);
	
	while(timeout != 0)
	{
		if(Driver_Buffer_Read(&CMDRetBuffer, (uint8_t*)&buf[i]) == 0)
		{
			i = (i + 1)%64;
			if(strstr(buf, "SEND OK") != 0)
			{
				return 0;
			}
		}
		else
		{
			timeout--;
			HAL_Delay(1);
		}
	}
	return -1;
}

int Driver_Net_RecvSocket(char *buf, int len, int timeout)
{

	static int tmp = 0;

	tmp += Driver_Buffer_ReadBytes(&NetDataBuffer, (uint8_t*)&buf[tmp], len);
	if(tmp == len)
	{
		tmp = 0;
		return 0;
	}
	return 1;
}


int Driver_Net_ConnectWiFi(const char *ssid, const char *pwd, int timeout)
{
	char buf[50] = "AT+CWJAP_CUR=\"";
	strcat(buf, ssid);
	strcat(buf, "\",\"");
	strcat(buf, pwd);
	strcat(buf, "\"");
	return Driver_Net_TransmitCmd(buf, "GOT IP\r\n", timeout);
}

int Driver_Net_DisconnectWiFi(void)
{
	return Driver_Net_TransmitCmd("AT+CWQAP", "OK\r\n", 500);
}

int Driver_Net_ConnectTCP(const char *ip, int port, int timeout)
{
	Driver_Net_TransmitCmd("AT+CIPMUX=0", "OK\r\n", 500);
	HAL_Delay(1);
	Driver_Net_TransmitCmd("AT+CIPMODE=1", "OK\r\n", 500);
	HAL_Delay(1);
	char buf[128] = "AT+CIPSTART=\"TCP\",\"";
	sprintf(&buf[19], "%s\",%d", ip, port);
	return Driver_Net_TransmitCmd(buf, "OK\r\n", timeout);
}

int Driver_Net_Disconnect_TCP_UDP(void)
{
	return Driver_Net_TransmitCmd("AT+CIPCLOSE", "OK\r\n", 500);
}




typedef enum AT_STATUS{
	INIT_STATUS,
	 LEN_STATUS,
	DATA_STATUS	
}AT_STATUS;
static uint8_t g_DataBuff[256] = {0};
void NetDataProcess_Callback(uint8_t data)
{
	uint8_t *buf = g_DataBuff;
    static AT_STATUS g_status = INIT_STATUS;
    static int g_DataBuffIndex = 0;		//索引
    static int g_DataLen = 0;
    int i = g_DataBuffIndex;
    int m = 0;
	
	buf[i] = data;
    g_DataBuffIndex++;
	
	switch(g_status)
	{
		case INIT_STATUS:
		{
			if (buf[0] != '+')
			{
				g_DataBuffIndex = 0;
			}			
			else if (i == 4)
			{
				if (strncmp((char*)buf, "+IPD,", 5) == 0)
				{
					g_status = LEN_STATUS;
				}
				g_DataBuffIndex = 0;
			}
			break;
		}

		case LEN_STATUS:
		{
			if (buf[i] == ':')
			{
				/* 计算长度 */
				for (m = 0; m < i; m++)
				{
					g_DataLen = g_DataLen * 10 + buf[m] - '0';
				}
				g_status = DATA_STATUS;
				g_DataBuffIndex = 0;
			}
			else if (i >= 9)  /* ESP8266数据buffer大小是2920,  4位数: +IPD,YYYY:xxxxxx */
			{
				/* 都没有接收到':' */
				g_status = INIT_STATUS;
				g_DataBuffIndex = 0;
			}
			break;
		}

		case DATA_STATUS:
		{
			if (g_DataBuffIndex == g_DataLen)
			{
                /* 接收完数据 */
				Driver_Buffer_WriteBytes(&NetDataBuffer, buf, g_DataLen);
                /* 恢复初始状态 */
				g_status = INIT_STATUS;
				g_DataBuffIndex = 0;
				g_DataLen = 0;
			}
			break;
		}
        default:break;
	}
}


int Driver_Net_Init(void)
{
	if(Driver_Net_UART_Init() != 0)
		return -1;
	
	if(Driver_Buffer_Init(&CMDRetBuffer, 128) != 0)return -1;
	if(Driver_Buffer_Init(&NetDataBuffer, 1024) != 0)return -1;
	
	Driver_Net_TransmitCmd("AT+RST", "OK\r\n", 10000);
	HAL_Delay(500);
	Driver_Net_TransmitCmd("AT+CWMODE_CUR=1", "OK\r\n", 500);
	
	return 0;
}
