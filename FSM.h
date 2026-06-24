#ifndef INC_FSM_H_
#define INC_FSM_H_

#include <stdint.h>
#include <stdbool.h>


// Estados da máquina
typedef enum {
    ESTADO_IDLE,
    ESTADO_AQUECER,
    ESTADO_ENCHER,
    ESTADO_LAVAR,
    ESTADO_DRENAR,
    ESTADO_CENTRIFUGAR,
    ESTADO_FIM
} estado_t;

// Modos de lavagem
typedef enum {
    MODO_1,   // 40°C, centrifugação X RPM
    MODO_2    // 45°C, centrifugação X+100 RPM
} modo_t;

// Parâmetros de cada modo
typedef struct {
    float temp_alvo;        // °C
    uint32_t tempo_lavar_ms; // duração da lavagem
    uint32_t tempo_centri_ms; // duração da centrifugação
    uint16_t rpm_centri;     // RPM na centrifugação
    uint16_t rpm_lavar;       // <-- NOVO: RPM durante a lavagem
} modo_config_t;

// Estrutura principal da máquina
typedef struct {
    estado_t estado_atual;
    modo_t modo;
    uint32_t temporizador_estado;  // contagem para timeout
    uint32_t duracao_estado;       // duração configurada para o estado atual
    bool ciclo_ativo;
    float setpoint_rpm;
} maquina_t;

// Funções públicas
void fsm_inicializar(maquina_t *m);
void fsm_iniciar_modo(maquina_t *m, modo_t modo);
void fsm_parar(maquina_t *m);
void fsm_atualizar_temporizador(maquina_t *m, uint32_t delta_ms);
void fsm_verificar_aquecimento(maquina_t *m); // chamar frequentemente

#endif /* INC_FSM_H_ */
