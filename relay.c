/*
 * relay.c
 *
 *  Created on: Jun 11, 2026
 *      Author: ammro
 */

#include "relay.h"

/* Relé activo LOW:
 *   GPIO_PIN_RESET → relé fecha → carga ligada
 *   GPIO_PIN_SET   → relé abre  → carga desligada
 */

static uint8_t resist_state = 0;
static uint8_t bomba_state  = 0;
static uint8_t solenoide_state = 0;
static uint8_t bomba12_state = 0;

/**
 * Relay_Init
 *   Garante que todos os relés arrancam desligados (linha HIGH).
 *   Exceção: solenoide começa ligado (fechadura aberta)
 */
void Relay_Init(void)
{
    HAL_GPIO_WritePin(RELE1_RESIST_GPIO_Port, RELE1_RESIST_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(RELE1_BOMBA_GPIO_Port,  RELE1_BOMBA_Pin,  GPIO_PIN_SET);

    HAL_GPIO_WritePin(RELE2_SOLENOIDE_GPIO_Port, RELE2_SOLENOIDE_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(RELE2_BOMBA12_GPIO_Port, RELE2_BOMBA12_Pin, GPIO_PIN_SET);

    resist_state = 0;
    bomba_state  = 0;
    solenoide_state = 0;  // começa ligado
    bomba12_state = 0;
}

/**
 * Relay_Resist_Set
 *   state = 1 → liga resistência térmica
 *   state = 0 → desliga resistência térmica
 */
void Relay_Resist_Set(uint8_t state)
{
    if (state) {
        HAL_GPIO_WritePin(RELE1_RESIST_GPIO_Port, RELE1_RESIST_Pin, GPIO_PIN_RESET);
        resist_state = 1;
    } else {
        HAL_GPIO_WritePin(RELE1_RESIST_GPIO_Port, RELE1_RESIST_Pin, GPIO_PIN_SET);
        resist_state = 0;
    }
}

/**
 * Relay_Bomba_Set
 *   state = 1 → liga bomba de água 6V
 *   state = 0 → desliga bomba de água 6V
 */
void Relay_Bomba_Set(uint8_t state)
{
    if (state) {
        HAL_GPIO_WritePin(RELE1_BOMBA_GPIO_Port, RELE1_BOMBA_Pin, GPIO_PIN_RESET);
        bomba_state = 1;
    } else {
        HAL_GPIO_WritePin(RELE1_BOMBA_GPIO_Port, RELE1_BOMBA_Pin, GPIO_PIN_SET);
        bomba_state = 0;
    }
}

/**
 * Relay_Solenoide_Set
 *   state = 1 → liga solenoide (abre fechadura)
 *   state = 0 → desliga solenoide (mola fecha fechadura)
 */
void Relay_Solenoide_Set(uint8_t state)
{
    if (state) {
        HAL_GPIO_WritePin(RELE2_SOLENOIDE_GPIO_Port, RELE2_SOLENOIDE_Pin, GPIO_PIN_RESET);
        solenoide_state = 1;
    } else {
        HAL_GPIO_WritePin(RELE2_SOLENOIDE_GPIO_Port, RELE2_SOLENOIDE_Pin, GPIO_PIN_SET);
        solenoide_state = 0;
    }
}

/**
 * Relay_Bomba12_Set
 *   state = 1 → liga bomba de água 12V
 *   state = 0 → desliga bomba de água 12V
 */
void Relay_Bomba12_Set(uint8_t state)
{
    if (state) {
        HAL_GPIO_WritePin(RELE2_BOMBA12_GPIO_Port, RELE2_BOMBA12_Pin, GPIO_PIN_RESET);
        bomba12_state = 1;
    } else {
        HAL_GPIO_WritePin(RELE2_BOMBA12_GPIO_Port, RELE2_BOMBA12_Pin, GPIO_PIN_SET);
        bomba12_state = 0;
    }
}

uint8_t Relay_Resist_GetState(void)   { return resist_state; }
uint8_t Relay_Bomba_GetState(void)    { return bomba_state; }
uint8_t Relay_Solenoide_GetState(void) { return solenoide_state; }
uint8_t Relay_Bomba12_GetState(void)  { return bomba12_state; }
