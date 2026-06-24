#include "funcaoSintatica.h"
#include "usart.h"
#include "main.h"
#include "hardware.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// Acesso à UART para podermos imprimir o STATUS
extern UART_HandleTypeDef huart3;
extern volatile uint8_t tx_pronto;

// Variável global do Hardware Timer (para o comando HW)
extern volatile uint16_t periodo_amostragem;

// Recebe String -> Devolve ID numérico
cmd_id_t IdentificarComando(char* token_cmd) {
    if (token_cmd == NULL) return CMD_UNKNOWN;

    if (strcmp(token_cmd, "START") == 0) return CMD_START;
    if (strcmp(token_cmd, "ABRIR") == 0) return CMD_ABRIR;
    if (strcmp(token_cmd, "FECHAR") == 0) return CMD_FECHAR;
    if (strcmp(token_cmd, "PARAR") == 0) return CMD_PARAR;
    if (strcmp(token_cmd, "NORMAL") == 0) return CMD_NORMAL;
    if (strcmp(token_cmd, "RAPIDO") == 0) return CMD_RAPIDO;
    if (strcmp(token_cmd, "STATUS") == 0) return CMD_STATUS;

    return CMD_UNKNOWN;
}

sintaxe_erro_t AnaliseSintatica(char** tokens, int n_tokens, maquina_t *m) {
    if (n_tokens == 0) return SINTAXE_OK; // Linha vazia, ignorar

    cmd_id_t cmd = IdentificarComando(tokens[0]);

    switch (cmd) {
        case CMD_START:
            if (n_tokens != 1) return ERRO_NUM_ARGS;

            // Só permite iniciar se a máquina estiver parada (Idle)
            if (!m->ciclo_ativo && m->estado_atual == ESTADO_IDLE) {
                fsm_iniciar_modo(m, m->modo);
            } else {
                return ERRO_ESTADO_PROIBIDO;
            }
            break;

        case CMD_PARAR:
            if (n_tokens != 1) return ERRO_NUM_ARGS;

            // Mais tarde adaptaremos a FSM para que o "fsm_parar"
            // faça a drenagem segura antes de destrancar a porta.
            fsm_parar(m);
            break;

        case CMD_NORMAL:
            if (n_tokens != 1) return ERRO_NUM_ARGS;

            // Não permite alterar o modo se o ciclo já estiver a decorrer
            if (m->ciclo_ativo) return ERRO_ESTADO_PROIBIDO;

            m->modo = MODO_1;
            break;

        case CMD_RAPIDO:
            if (n_tokens != 1) return ERRO_NUM_ARGS;

            if (m->ciclo_ativo) return ERRO_ESTADO_PROIBIDO;

            m->modo = MODO_2;
            break;

        case CMD_STATUS:
        	if (n_tokens != 1) return ERRO_NUM_ARGS;

        	// 1. Dicionário para traduzir o número do estado para a Palavra da App
        	const char* nomes_estados[] = {
        			"IDLE", "AQUECER", "ENCHER", "LAVAR", "DRENAR", "CENTRIFUGAR", "FIM"
        	};

        	// 2. Lê os valores reais dos sensores
        	float temp_atual = hardware_ler_temperatura();
        	float rpm_atual = hardware_ler_rpm();

        	// 3. Monta a string exatamente no formato exigido: STATUS;Temp;RPM;Estado
            static char msg_status[64];
            sprintf(msg_status, "STATUS;%.1f;%.1f;%s\r\n",
                    temp_atual,
					rpm_atual,
					nomes_estados[m->estado_atual]);

            // 4. Espera a linha libertar e transmite para o BLUETOOTH (huart2)
            while (tx_pronto == 0);
            tx_pronto = 0;
            HAL_UART_Transmit_IT(&huart2, (uint8_t*)msg_status, strlen(msg_status));

            // Opcional: Transmite também para o PC (huart3) para tu veres no Termite o que a App recebeu
            HAL_UART_Transmit_IT(&huart3, (uint8_t*)msg_status, strlen(msg_status));
            break;

        case CMD_ABRIR:
                    if (n_tokens != 1) return ERRO_NUM_ARGS;

                    // INTERLOCK DE SEGURANÇA: A placa recusa-se a abrir se não estiver em repouso
                    if (m->estado_atual != ESTADO_IDLE) {
                        return ERRO_ESTADO_PROIBIDO;
                    }

                    hardware_solenoide_porta(false); // Corta energia -> Destranca
                    break;

                case CMD_FECHAR:
                    if (n_tokens != 1) return ERRO_NUM_ARGS;

                    // Só permite forçar a tranca se a máquina não estiver já a correr um ciclo
                    if (m->estado_atual != ESTADO_IDLE) {
                        return ERRO_ESTADO_PROIBIDO;
                    }

                    hardware_solenoide_porta(true); // Dá energia -> Tranca
                    break;

        case CMD_UNKNOWN:
            return ERRO_CMD_DESCONHECIDO;
    }

    return SINTAXE_OK;
}
