#ifndef __DRIVER_LED_KEY_H
#define __DRIVER_LED_KEY_H

#include "stm32f1xx_hal.h"
#include "dev_io.h"
/* LED */
#define LED_PORT	GPIOA
#define LED_PIN	GPIO_PIN_7
#define LED(STATUS)	HAL_GPIO_WritePin(LED_PORT, LED_PIN, STATUS?GPIO_PIN_RESET:GPIO_PIN_SET)
#define LED_SHINE()	HAL_GPIO_TogglePin(LED_PORT, LED_PIN)

/* Key */
#define KEY_PORT	GPIOB
#define KEY_PIN	GPIO_PIN_15
#define KEY_STATUE()	HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN)



int Driver_LED_Init(void);
int Driver_LED_WriteStatus(uint8_t status);

int Driver_Key_Init(void);
int Driver_Key_Read(uint8_t *buf, uint16_t len);
#endif
