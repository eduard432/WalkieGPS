#include "NRF.h"

void NRF_WriteReg(uint8_t reg, uint8_t val) { 
	CSN_LOW(); 
	SPI_Trx(0x20 | (reg & 0x1F)); 
	SPI_Trx(val); 
	CSN_HIGH(); 
}

void NRF_WriteBuf(uint8_t reg, const uint8_t *buf, uint8_t len) { 
	CSN_LOW(); 
	SPI_Trx(0x20 | (reg & 0x1F)); 
	while(len--) { 
		SPI_Trx(*buf++); 
	}
	CSN_HIGH(); 
}

uint8_t NRF_ReadReg(uint8_t reg) { 
	CSN_LOW(); 
	SPI_Trx(reg & 0x1F); 
	uint8_t v = SPI_Trx(0xFF); 
	CSN_HIGH(); 
	return v; 
}

void NRF_Init_Base(void) { 
	CE_LOW(); 
	_delay_ms(11); 
	
	NRF_WriteReg(0x01, 0x00); 
	NRF_WriteReg(0x04, 0x00); 
	NRF_WriteReg(0x05, 100);  
	NRF_WriteReg(0x06, 0x00); 
	
	const uint8_t addr[5] = {'W','L','K','0','1'}; 
	NRF_WriteBuf(0x10, addr, 5); 
	
	CSN_LOW(); 
	SPI_Trx(0x20 | 0x0A); 
	for(int i = 0; i < 5; i++) { 
		SPI_Trx(addr[i]); 
	}
	CSN_HIGH(); 
	
	NRF_WriteReg(0x11, 1); 
}