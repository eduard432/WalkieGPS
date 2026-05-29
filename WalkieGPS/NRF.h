#pragma once
#define NRF_H

#include <avr/io.h>
#include "SPI.h"
#include <util/delay.h>

void NRF_WriteReg(uint8_t reg, uint8_t val);

void NRF_WriteBuf(uint8_t reg, const uint8_t *buf, uint8_t len);

uint8_t NRF_ReadReg(uint8_t reg);

void NRF_Init_Base(void);