#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdint.h>
#include "FSM.h" // Necessário para conhecer a estrutura maquina_t

// Inicializa o terminal (envia a mensagem de boas-vindas)
void Terminal_Init(void);

// Processa os comandos recebidos (deve ser chamado no while(1))
void Processar_Comandos_Terminal(maquina_t *m);

// Funções para ligar às Callbacks da HAL no main.c
void Terminal_GuardaByte(uint8_t byte);
void Terminal_LibertaTX(void);

#endif /* TERMINAL_H */
