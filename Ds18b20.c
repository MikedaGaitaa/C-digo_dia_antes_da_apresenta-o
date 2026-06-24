/*
 * Ds18b20.c
 *
 *  Created on: Jun 9, 2026
 *      Author: ammro
 */


#include "ds18b20.h"
#include "main.h"
#include "tim.h"

extern TIM_HandleTypeDef htim4;  // mesmo timer que usaste no DHT11

/* ------------------------------------------------------------------ */
/*  Utilitários internos                                               */
/* ------------------------------------------------------------------ */

static void delay_us(uint16_t us)
{
    __HAL_TIM_SET_COUNTER(&htim4, 0);
    while (__HAL_TIM_GET_COUNTER(&htim4) < us);
}

static void Set_Pin_Output(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = DS18B20_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DS18B20_PORT, &gpio);
}

static void Set_Pin_Input(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = DS18B20_PIN;
    gpio.Mode  = GPIO_MODE_INPUT;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DS18B20_PORT, &gpio);
}

/* ------------------------------------------------------------------ */
/*  Sequência de Reset / Presence pulse  (protocolo 1-Wire)           */
/*                                                                     */
/*  1. Puxar linha a LOW durante >=480us                              */
/*  2. Libertar (input) e aguardar ~80us                              */
/*  3. Se o sensor estiver presente, puxa a linha a LOW               */
/*  4. Aguardar os restantes ~400us para completar o slot de 480us    */
/* ------------------------------------------------------------------ */
static uint8_t DS18B20_Start(void)
{
    uint8_t presence = 0;

    Set_Pin_Output();
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
    delay_us(480);                  // mínimo 480us segundo datasheet

    Set_Pin_Input();
    delay_us(80);                   // aguardar presença do sensor

    if (!HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN))
        presence = 1;               // linha LOW → sensor presente

    delay_us(400);                  // completar timing (80+400 = 480us)

    return presence;
}

/* ------------------------------------------------------------------ */
/*  Escrever 1 byte (LSB primeiro) – protocolo 1-Wire                 */
/*                                                                     */
/*  Bit 1: LOW 1us  → libertar → aguardar 50us                       */
/*  Bit 0: LOW 50us → libertar                                        */
/* ------------------------------------------------------------------ */
static void DS18B20_WriteByte(uint8_t data)
{
    Set_Pin_Output();

    for (int i = 0; i < 8; i++)
    {
        if (data & (1 << i))    // bit = 1
        {
            Set_Pin_Output();
            HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
            delay_us(1);
            Set_Pin_Input();
            delay_us(50);
        }
        else                    // bit = 0
        {
            Set_Pin_Output();
            HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
            delay_us(50);
            Set_Pin_Input();
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Ler 1 byte (LSB primeiro) – protocolo 1-Wire                      */
/*                                                                     */
/*  Para cada bit: puxar LOW >1us, libertar, amostrar ao 2us,         */
/*  aguardar 60us para completar o slot de leitura                    */
/* ------------------------------------------------------------------ */
static uint8_t DS18B20_ReadByte(void)
{
    uint8_t value = 0;

    for (int i = 0; i < 8; i++)
    {
        Set_Pin_Output();
        HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
        delay_us(2);            // pulso de arranque do slot de leitura

        Set_Pin_Input();
        delay_us(10);           // aguardar o sensor conduzir o bit

        if (HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN))
            value |= (1 << i);  // linha HIGH → bit = 1

        delay_us(50);           // completar o slot de 60us
    }

    return value;
}

/* ------------------------------------------------------------------ */
/*  API pública                                                        */
/* ------------------------------------------------------------------ */

/**
 * DS18B20_Init
 *   Coloca o pino em output alto (idle state do barramento 1-Wire).
 *   Retorna 1 se o sensor responder, 0 caso contrário.
 */
uint8_t DS18B20_Init(void)
{
    Set_Pin_Output();
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
    return DS18B20_Start();
}

/**
 * DS18B20_Read
 *   Lê a temperatura em °C com resolução de 0.0625°C (12-bit default).
 *
 *   Sequência:
 *     1ª transação: Reset → Skip ROM (0xCC) → Convert T (0x44)
 *     Aguardar conversão (~750ms para 12-bit)
 *     2ª transação: Reset → Skip ROM (0xCC) → Read Scratchpad (0xBE)
 *     Leitura dos 2 bytes de temperatura (LSB, MSB)
 *
 *   Retorna 1 em caso de sucesso, 0 se o sensor não responder.
 */
uint8_t DS18B20_Read(float *temperature)
{
    uint8_t byte1, byte2;
    int16_t raw;

    /* --- 1ª transação: arrancar conversão de temperatura --- */
    if (!DS18B20_Start())
        return 0;

    DS18B20_WriteByte(0xCC);    // Skip ROM  (um único sensor no barramento)
    DS18B20_WriteByte(0x44);    // Convert T (inicia medição)

    /* Aguardar conversão. O DS18B20 demora até 750ms a 12-bit.
       Usar HAL_Delay para não bloquear o timer de microssegundos. */
    HAL_Delay(800);

    /* --- 2ª transação: ler o scratchpad --- */
    if (!DS18B20_Start())
        return 0;

    DS18B20_WriteByte(0xCC);    // Skip ROM
    DS18B20_WriteByte(0xBE);    // Read Scratchpad

    byte1 = DS18B20_ReadByte(); // Byte 0 – LSB temperatura
    byte2 = DS18B20_ReadByte(); // Byte 1 – MSB temperatura

    /* Reconstruir valor de 16-bit com sinal e converter para °C.
       Resolução padrão (12-bit): 1 LSB = 0.0625°C  →  dividir por 16 */
    raw = (int16_t)((byte2 << 8) | byte1);
    *temperature = (float)raw / 16.0f;

    /* Devolver linha ao estado idle */
    Set_Pin_Output();
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);

    return 1;
}
