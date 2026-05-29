#pragma once

#include <avr/io.h>


// --- FUNCIONES I2C (OLED) ---
void TWI_Init(void);

void TWI_Start(void);

void TWI_Stop(void);

void TWI_Write(uint8_t data);
