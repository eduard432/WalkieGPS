#include "TWI.h"

// --- FUNCIONES I2C (OLED) ---
void TWI_Init(void) { 
	PORTC |= (1 << PC0) | (1 << PC1); // Activa las resistencias pull-up internas en SDA y SCL
	TWBR = 72; // Configura la velocidad del bus I2C
	TWSR = 0x00; // Configura el prescaler del bus I2C a 1
	TWCR = (1 << TWEN); // Habilita el m�dulo I2C
}

void TWI_Start(void) { 
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); 
	while(!(TWCR & (1 << TWINT))); 
}

void TWI_Stop(void) { 
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN); 
}

void TWI_Write(uint8_t data) { 
	TWDR = data; 
	TWCR = (1 << TWINT) | (1 << TWEN); 
	while(!(TWCR & (1 << TWINT))); 
}