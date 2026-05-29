#include "OLED.h"


// --- MICRO-FUENTE OLED ---
const uint8_t font[][5] PROGMEM = { 
	{0x00,0x00,0x00,0x00,0x00}, {0x7E,0x11,0x11,0x11,0x7E}, {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
	{0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x63,0x14,0x08,0x14,0x63},
	{0x00,0x36,0x36,0x00,0x00}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46},
	{0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30},
	{0x01,0x71,0x09,0x05,0x03}, {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E} 
};


void OLED_Cmd(uint8_t cmd) { 
	TWI_Start(); 
	TWI_Write(OLED_ADDR); 
	TWI_Write(0x00); // 0x00 indica COMANDO
	TWI_Write(cmd); 
	TWI_Stop(); 
}

void OLED_SetCursor(uint8_t p, uint8_t c) { 
	OLED_Cmd(0xB0 | p); 
	OLED_Cmd(0x00 | (c & 0x0F)); 
	OLED_Cmd(0x10 | ((c >> 4) & 0x0F)); 
}

void OLED_Init(void) { 
	_delay_ms(100); 
	OLED_Cmd(0xAE); // Display OFF
	OLED_Cmd(0x20); // Addressing mode
	OLED_Cmd(0x00); // Horizontal addressing mode
	OLED_Cmd(0xA8); // Multiplex ratio
	OLED_Cmd(0x1F); // 32 lines
	OLED_Cmd(0xDA); // COM pins
	OLED_Cmd(0x02); 
	OLED_Cmd(0xA1); // Segment remap
	OLED_Cmd(0xC8); // COM output scan direction
	OLED_Cmd(0x8D); // Charge pump
	OLED_Cmd(0x14); // Enable charge pump
	OLED_Cmd(0xAF); // Display ON
}

void OLED_Fill(uint8_t pat) { 
	OLED_SetCursor(0, 0); 
	TWI_Start(); 
	TWI_Write(OLED_ADDR); 
	TWI_Write(0x40); // 0x40 indica DATOS
	
	for(int i = 0; i < 512; i++) { 
		TWI_Write(pat); 
	}
	
	TWI_Stop(); 
}

// --- MOTOR DE TEXTO GIGANTE (Escala x4) ---
uint8_t OLED_Expandir_Pixeles(uint8_t bits) { 
	uint8_t res = 0; 
	if (bits & 0x01) res |= 0x0F; 
	if (bits & 0x02) res |= 0xF0; 
	return res; 
}

void OLED_PrintGigante(const char *str, uint8_t offset_x) { 
	uint8_t col = offset_x; 
	
	while(*str) { 
		char c = *str++; 
		uint8_t idx = 0; 
		
		if (c == 'R') idx = 4; 
		else if (c == 'T') idx = 6; 
		else if (c == 'X') idx = 7; 
		
		for (uint8_t page = 0; page < 4; page++) { 
			OLED_SetCursor(page, col); 
			
			TWI_Start(); 
			TWI_Write(OLED_ADDR); 
			TWI_Write(0x40); 
			
			for (int i = 0; i < 5; i++) { 
				uint8_t col_original = pgm_read_byte(&(font[idx][i])); 
				uint8_t bits = (col_original >> (page * 2)) & 0x03; 
				uint8_t pixel_expandido = OLED_Expandir_Pixeles(bits); 
				
				TWI_Write(pixel_expandido); 
				TWI_Write(pixel_expandido); 
				TWI_Write(pixel_expandido); 
				TWI_Write(pixel_expandido); 
			}
			
			TWI_Write(0x00); 
			TWI_Write(0x00); 
			TWI_Write(0x00); 
			TWI_Write(0x00); 
			TWI_Stop(); 
		}
		col += 24; 
	}
}