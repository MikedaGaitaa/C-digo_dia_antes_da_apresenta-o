#ifndef RELAY_H
#define RELAY_H

#include "main.h"
#include "gpio.h"

void Relay_Init(void);
void Relay_Resist_Set(uint8_t state);
void Relay_Bomba_Set(uint8_t state);
void Relay_Solenoide_Set(uint8_t state);
void Relay_Bomba12_Set(uint8_t state);
uint8_t Relay_Resist_GetState(void);
uint8_t Relay_Bomba_GetState(void);
uint8_t Relay_Solenoide_GetState(void);
uint8_t Relay_Bomba12_GetState(void);

#endif
