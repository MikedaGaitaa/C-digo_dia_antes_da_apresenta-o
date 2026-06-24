#ifndef HARDWARE_H
#define HARDWARE_H

#include <stdbool.h>
#include <stdint.h>

// Atuadores On/Off (Relés)
void hardware_valvula_entrada(bool estado);
void hardware_bomba_drenagem(bool estado);
void hardware_resistencia(bool estado);
void hardware_solenoide_porta(bool estado);

// Controlo do Motor (Ponte-H)
void hardware_motor_ligar(bool estado, int sentido);
void hardware_motor_velocidade(float pwm);

// Sensores
float hardware_ler_rpm(void);
float hardware_ler_temperatura(void);

#endif /* HARDWARE_H */
