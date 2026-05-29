#include "SPI.h"

// --- FUNCIONES SPI Y NRF24L01+ ---
void SPI_Init(void) { 
	DDRB |= (1 << PB5) | (1 << PB7) | (1 << PB4) | (1 << PB0); 
	DDRB &= ~(1 << PB6); 
	CSN_HIGH(); 
	CE_LOW(); 
	SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0); 
}

uint8_t SPI_Trx(uint8_t data) { 
	SPDR = data; 
	while(!(SPSR & (1 << SPIF))); 
	return SPDR; 
}