#ifndef INC_FUNCAOSINTATICA_H_
#define INC_FUNCAOSINTATICA_H_

#include <stdint.h>
#include "FSM.h" // Importação da FSM da máquina de lavar

// Definição dos IDs dos Comandos
typedef enum {
    CMD_START,
    CMD_PARAR,
    CMD_NORMAL,
    CMD_RAPIDO,
    CMD_STATUS,
	CMD_ABRIR,
	CMD_FECHAR,
    CMD_UNKNOWN
} cmd_id_t;

// Definição dos Códigos de Erro
typedef enum {
    SINTAXE_OK,
    ERRO_CMD_DESCONHECIDO,
    ERRO_NUM_ARGS,
    ERRO_ARG_LIMITES,
    ERRO_ESTADO_PROIBIDO
} sintaxe_erro_t;

// Protótipos das funções
cmd_id_t IdentificarComando(char* token_cmd);
sintaxe_erro_t AnaliseSintatica(char** tokens, int n_tokens, maquina_t *m);

#endif /* INC_FUNCAOSINTATICA_H_ */
