#pragma once

#include <avr/io.h>
#include <avr/pgmspace.h>
#include "TWI.h"
#include <util/delay.h> 


#define OLED_ADDR 0x78 // Define la direcci�n I2C por defecto de la pantalla OLED

void OLED_Cmd(uint8_t cmd);

void OLED_SetCursor(uint8_t p, uint8_t c);

void OLED_Init(void);

void OLED_Fill(uint8_t pat);

// --- MOTOR DE TEXTO GIGANTE (Escala x4) ---
uint8_t OLED_Expandir_Pixeles(uint8_t bits);

void OLED_PrintGigante(const char *str, uint8_t offset_x);