#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>
#include "main.h" // Para importar os nomes do CubeMX
#define DS18B20_PIN   DS18B20_Pin
#define DS18B20_PORT  DS18B20_GPIO_Port

/**
 * DS18B20 - Sensor de temperatura 1-Wire
 *
 * Ligação:
 *   - Definir DS18B20_PORT e DS18B20_PIN em config.h
 *   - Resistência pull-up de 4.7kΩ entre DATA e VCC (obrigatório!)
 *   - Timer htim6 configurado com prescaler para 1MHz (1 tick = 1us)
 */

uint8_t DS18B20_Init(void);
uint8_t DS18B20_Read(float *temperature);

#endif /* DS18B20_H */
