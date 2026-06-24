#include "terminal.h"
#include "funcaoLexica.h"
#include "funcaoSintatica.h"
#include "usart.h" // Necessário para a huart3
#include <string.h>
#include <stdio.h>

#define MAX_TOKENS 4
#define MAX_CMD_SIZE 100
#define RX_BUFFER_SIZE 32

// Buffers e controlo interno (agora são 'static' para estarem protegidos neste ficheiro)
static char rx_buffer[MAX_CMD_SIZE];
static uint16_t rx_length = 0;
static uint8_t comando_pronto = 0;

static uint8_t fila_rx[RX_BUFFER_SIZE];
static uint8_t fila_head = 0;
static uint8_t fila_tail = 0;
static uint8_t byte_recebido = 0;
static uint8_t rx_byte;

// Controlo da transmissão (exportada para a funcaoSintatica.c a poder ler)
volatile uint8_t tx_pronto = 1;

void Terminal_Init(void) {
    uint8_t msg_inicial[] = "\r\n[SISTEMA] Maquina de Lavar Iniciada. Aguardando comandos...\r\n";
    HAL_UART_Transmit(&huart3, msg_inicial, sizeof(msg_inicial)-1, 100);
}

void Terminal_GuardaByte(uint8_t byte) {
    fila_rx[fila_head] = byte;
    fila_head = (fila_head + 1) % RX_BUFFER_SIZE;
}

void Terminal_LibertaTX(void) {
    tx_pronto = 1;
}

void Processar_Comandos_Terminal(maquina_t *m) {
    // 1. Desempacota a fila circular
    if (fila_tail != fila_head) {
        rx_byte = fila_rx[fila_tail];
        fila_tail = (fila_tail + 1) % RX_BUFFER_SIZE;
        byte_recebido = 1;
    }

    // 2. Constrói a string do comando
        if (byte_recebido) {
            byte_recebido = 0;

            // Se detetar ENTER (\r) ou Nova Linha (\n)
            if (rx_byte == '\r' || rx_byte == '\n') {
                if (rx_length > 0) { // Só processa se realmente houver uma palavra escrita!
                    rx_buffer[rx_length] = '\0';
                    comando_pronto = 1;
                    HAL_UART_Transmit(&huart3, (uint8_t*)"\r\n", 2, 10);
                }
            }
            else if (rx_byte == '\b' || rx_byte == 0x7F) { // Backspace
                if (rx_length > 0) {
                    rx_length--;
                    HAL_UART_Transmit(&huart3, (uint8_t*)"\b \b", 3, 10);
                }
            }
            else { // Adiciona letra ao buffer
                // FILTRO DE SEGURANÇA: Só aceita caracteres de texto válidos (Tabela ASCII)
                // Ignora lixo como \0, bips ou interferências de rádio
                if (rx_byte >= 32 && rx_byte <= 126) {
                    if (rx_length < MAX_CMD_SIZE - 1) {
                        rx_buffer[rx_length++] = (char)rx_byte;
                        HAL_UART_Transmit(&huart3, &rx_byte, 1, 10); // Echo
                    }
                }
            }
        }

    // 3. Processa o comando se estiver pronto
    if (comando_pronto) {
        comando_pronto = 0;
        char* tokens[MAX_TOKENS];
        int n_tokens = AnaliseLexica(rx_buffer, tokens, MAX_TOKENS, " \r\n");

        if (n_tokens > 0) {
            // Passamos a máquina 'm' para o parser saber quem está a manipular
            sintaxe_erro_t resultado = AnaliseSintatica(tokens, n_tokens, m);

            static char msg[100];
            switch (resultado) {
                case SINTAXE_OK:
                    // Opcional: Podem remover o "Comando aceite" mais tarde se a App não precisar dele
                    sprintf(msg, "\r\n[OK] Comando aceite.\r\n");
                    break;
                case ERRO_CMD_DESCONHECIDO: sprintf(msg, "\r\n[ERRO] Comando invalido.\r\n"); break;
                case ERRO_NUM_ARGS: sprintf(msg, "\r\n[ERRO] Parametros incorretos.\r\n"); break;
                case ERRO_ARG_LIMITES: sprintf(msg, "\r\n[ERRO] Limites invalidos.\r\n"); break;
                case ERRO_ESTADO_PROIBIDO: sprintf(msg, "\r\n[ERRO] Bloqueado no estado atual.\r\n"); break;
                default: sprintf(msg, "\r\n[ERRO] Falha critica no interpretador.\r\n"); break;
            }

            while (tx_pronto == 0);
            tx_pronto = 0;
            HAL_UART_Transmit_IT(&huart3, (uint8_t*)msg, strlen(msg));
        }
        rx_length = 0; // Prepara para receber o próximo comando
    }
}
