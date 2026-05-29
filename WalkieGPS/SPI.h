#pragma once

#include <avr/io.h>

#define CSN_LOW()  PORTB &= ~(1 << PB4) // Macro para poner el pin CSN de la radio en estado BAJO (0V)
#define CSN_HIGH() PORTB |=  (1 << PB4) // Macro para poner el pin CSN de la radio en estado ALTO (5V)
#define CE_LOW()   PORTB &= ~(1 << PB0) // Macro para poner el pin CE de la radio en estado BAJO (Apaga antena)
#define CE_HIGH()  PORTB |=  (1 << PB0) // Macro para poner el pin CE de la radio en estado ALTO (Enciende antena)

// --- FUNCIONES SPI Y NRF24L01+ ---
void SPI_Init(void);

uint8_t SPI_Trx(uint8_t data);
