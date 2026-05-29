/*
 * Transceptor Half-Duplex.c
 *
 * Configurado para ATmega16A / ATmega32A
 * Modificado: Agregado LED intermitente a 1Hz en PC4, Bot�n a PD3.
 */ 

#include "config.h"

#include <avr/io.h> // Incluye las definiciones de los pines y puertos del ATmega
#include <util/delay.h> // Incluye la librer�a para usar funciones de pausa como _delay_ms
#include <avr/interrupt.h> // Incluye la librer�a para manejar las interrupciones del sistema


// Utils:
#include "SPI.h"
#include "TWI.h"

// Devices:
#include "OLED.h"

// --- VARIABLES GLOBALES ---
volatile uint8_t audio_tick_flag = 0; // Bandera para procesar audio
volatile int16_t haptic_pulse_counter = 0; // Contador del motor
volatile uint16_t blink_counter = 0; // Contador para el parpadeo del LED a 1Hz

// --- INTERRUPCIONES ---
ISR(TIMER0_COMP_vect) { // Se ejecuta 7,812 veces por segundo
	audio_tick_flag = 1; 
	
	// Control del motor vibrador
	if (haptic_pulse_counter > 0) { 
		haptic_pulse_counter--; 
		if (haptic_pulse_counter == 0) { 
			PORTD &= ~(1 << PD0); // Apaga el motor (Ahora en PD0)
		}
	}
	
	// Control del LED Parpadeante a 1Hz (500ms ON / 500ms OFF)
	// 7812 ticks por segundo / 2 = 3906 ticks para medio segundo
	blink_counter++;
	if (blink_counter >= 3906) {
		PORTC ^= (1 << PC4); // Invierte el estado del LED en PC4
		blink_counter = 0;   // Reinicia el contador
	}
}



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

void Set_RX_Mode(void) { 
	CE_LOW(); 
	NRF_WriteReg(0x07, 0x7E); 
	NRF_WriteReg(0x00, 0x0F); 
	CE_HIGH(); 
	_delay_us(130); 
}

void Set_TX_Mode(void) { 
	CE_LOW(); 
	NRF_WriteReg(0x07, 0x7E); 
	NRF_WriteReg(0x00, 0x0E); 
	CE_HIGH(); 
	_delay_us(130); 
}

// --- FUNCIONES ADC (Micr�fono) ---
void ADC_Init(void) { 
	ADMUX = (1 << REFS1) | (1 << REFS0) | (1 << ADLAR); 
	ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1); 
}

// --- BUCLE PRINCIPAL ---
int main(void) { 
	// Deshabilitar JTAG por software (opcional, por si no lo has hecho en los fusibles)
	// para asegurar que PC4 funcione como I/O digital.
	MCUCSR |= (1<<JTD);
	MCUCSR |= (1<<JTD); 
	
	_delay_ms(1000); // Pausa para estabilizaci�n el�ctrica
	
	SPI_Init(); 
	ADC_Init(); 
	NRF_Init_Base(); 
	TWI_Init(); 
	OLED_Init(); 
	
	// --- PINES DE I/O ACTUALIZADOS ---
	
	// Configuraci�n del LED parpadeante (1Hz)
	DDRC |= (1 << PC4);   // Define PC4 como salida
	PORTC &= ~(1 << PC4); // Asegura que inicie apagado
	
	// Salidas del Puerto D (Audio, LED TX, y Motor)
	DDRD |= (1 << PD7) | (1 << PD6) | (1 << PD0); // PD7=Audio, PD6=LED TX, PD0=Motor movido
	PORTD &= ~(1 << PD0); // Motor arranca apagado
	PORTD &= ~(1 << PD6); // LED TX arranca apagado
	
	// Configuraci�n del bot�n PTT (Movido a PD3)
	DDRD &= ~(1 << PD3); // Define el pin PD3 como entrada
	PORTD |= (1 << PD3); // Conecta la resistencia pull-up interna al bot�n (5V suaves)
	
	TCCR2 = (1 << WGM20) | (1 << WGM21) | (1 << COM21) | (1 << CS20); 
	TCCR0 = (1 << WGM01) | (1 << CS01) | (1 << CS00); 
	OCR0 = 31; 
	TIMSK |= (1 << OCIE0); 
	
	sei(); 

	uint8_t current_mode = 0; 
	uint8_t last_button_state = (1 << PD3); // Inicializa con el estado ALTO del nuevo pin
	uint16_t audio_suavizado = 128; 
	
	Set_RX_Mode(); 
	OLED_Fill(0x00); 
	OLED_PrintGigante("RX", 40); 

	while (1) { 
		// --- 1. M�QUINA DE ESTADOS DEL BOT�N ---
		uint8_t current_button_state = (PIND & (1 << PD3)); // Lee el voltaje en el pin PD3

		if (!current_button_state && last_button_state) { // FLANCO DE BAJADA: Bot�n presionado
			Set_TX_Mode(); 
			current_mode = 1; 
			
			OLED_Fill(0x00); 
			OLED_PrintGigante("TX", 40); 
			
			PORTD |= (1 << PD6); // Enciende el LED de confirmaci�n de env�o (TX)
		}
		else if (current_button_state && !last_button_state) { // FLANCO DE SUBIDA: Bot�n suelto
			Set_RX_Mode(); 
			current_mode = 0; 
			
			OLED_Fill(0x00); 
			OLED_PrintGigante("RX", 40); 
			
			PORTD &= ~(1 << PD6); // Apaga el LED de confirmaci�n de env�o (TX)
			
			// --- ACTIVA EL MOTOR VIBRADOR ---
			PORTD |= (1 << PD0); // Manda 5V al transistor del motor (Ahora en PD0)
			haptic_pulse_counter = 1562; // 200 ms de vibraci�n
		}
		
		last_button_state = current_button_state; 

		// --- 2. PROCESAMIENTO DE AUDIO SINCRONIZADO ---
		if (audio_tick_flag) { 
			audio_tick_flag = 0; 
			
			if (current_mode == 1) { 
				ADCSRA |= (1 << ADSC); 
				while (ADCSRA & (1 << ADSC)); 
				uint8_t adc_val = ADCH; 
				
				CSN_LOW(); 
				SPI_Trx(0xA0); 
				SPI_Trx(adc_val); 
				CSN_HIGH(); 
				
				NRF_WriteReg(0x07, 0x20); 
			}
			else { 
				uint8_t status = NRF_ReadReg(0x07); 
				
				if (status & (1 << 6)) { 
					CSN_LOW(); 
					SPI_Trx(0x61); 
					uint8_t payload = SPI_Trx(0xFF); 
					CSN_HIGH(); 
					
					NRF_WriteReg(0x07, 0x40); 
					
					audio_suavizado = ((audio_suavizado * 3) + payload) / 4; 
					OCR2 = (uint8_t)audio_suavizado; 
				}
			}
		}
	}
	return 0; 
}