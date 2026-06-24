#include "FSM.h"
#include "hardware.h"

// Configurações dos modos
static const modo_config_t modos_config[2] = {
    {   // MODO_1 (NORMAL)
        .temp_alvo = 30.0f,
        .tempo_lavar_ms = 15000,
        .tempo_centri_ms = 30000,
        .rpm_lavar = 90,
        .rpm_centri = 250
    },
    {   // MODO_2 (RÁPIDO)
        .temp_alvo = 45.0f,
        .tempo_lavar_ms = 15000,
        .tempo_centri_ms = 30000,
        .rpm_lavar = 120,
        .rpm_centri = 300
    }
};

// Função auxiliar: desliga todos os atuadores (inclui destravar porta)
static void desligar_tudo(void) {
    hardware_valvula_entrada(false);
    hardware_bomba_drenagem(false);
    hardware_resistencia(false);
    hardware_motor_ligar(false, 0);
    hardware_solenoide_porta(false); // ATENÇÃO: Destranca a porta!
}

// Transição de estado com ações de entrada
static void mudar_estado(maquina_t *m, estado_t novo_estado) {
    // Ações de saída do estado atual
    switch (m->estado_atual) {
        case ESTADO_AQUECER:
            hardware_resistencia(false);
            break;
        case ESTADO_ENCHER:
            hardware_valvula_entrada(false);
            break;
        case ESTADO_LAVAR:
            hardware_motor_ligar(false, 0);
            break;
        case ESTADO_DRENAR:
            hardware_bomba_drenagem(false);
            break;
        case ESTADO_CENTRIFUGAR:
            hardware_motor_ligar(false, 0);
            break;
        default:
            break;
    }

    m->estado_atual = novo_estado;
    m->temporizador_estado = 0;

    // Ações de entrada do novo estado
    switch (novo_estado) {
        case ESTADO_IDLE:
            // O ciclo acabou de vez e é seguro abrir a máquina
            desligar_tudo();
            m->duracao_estado = 0;
            m->ciclo_ativo = false; // Só no IDLE é que o ciclo é morto
            break;

        case ESTADO_AQUECER:
            hardware_resistencia(true);
            m->duracao_estado = 60000;
            break;

        case ESTADO_ENCHER:
            hardware_valvula_entrada(true);
            m->duracao_estado = 2000;
            break;

        case ESTADO_LAVAR:
            m->setpoint_rpm = (float)modos_config[m->modo].rpm_lavar;
            hardware_motor_ligar(true, 0);
            m->duracao_estado = modos_config[m->modo].tempo_lavar_ms;
            break;

        case ESTADO_DRENAR:
            hardware_bomba_drenagem(true);
            m->duracao_estado = 10000;
            break;

        case ESTADO_CENTRIFUGAR:
            m->setpoint_rpm = (float)modos_config[m->modo].rpm_centri;
            hardware_motor_ligar(true, 0);
            m->duracao_estado = modos_config[m->modo].tempo_centri_ms;
            break;

        case ESTADO_FIM:
            // CRÍTICO: Desliga funções perigosas, mas NÃO usamos desligar_tudo()
            // porque queremos a porta (solenoide) TRANCADA.
            hardware_valvula_entrada(false);
            hardware_bomba_drenagem(false);
            hardware_resistencia(false);
            hardware_motor_ligar(false, 0);

            m->duracao_estado = 3000; // Os 3 segundos de espera de segurança
            // O m->ciclo_ativo continua 'true' para o relógio continuar a contar!
            break;
    }
}

void fsm_inicializar(maquina_t *m) {
    m->estado_atual = ESTADO_IDLE;
    m->ciclo_ativo = false;
    m->temporizador_estado = 0;
    m->duracao_estado = 0;
    m->modo = MODO_1;
    m->setpoint_rpm = 0;

    desligar_tudo();
}

void fsm_iniciar_modo(maquina_t *m, modo_t modo) {
    if (m->estado_atual == ESTADO_IDLE && !m->ciclo_ativo) {
        m->modo = modo;
        m->ciclo_ativo = true;
        hardware_solenoide_porta(true);   // Tranca a porta logo no arranque
        mudar_estado(m, ESTADO_AQUECER);
    }
}

void fsm_parar(maquina_t *m) {
    if (m->ciclo_ativo) {
        mudar_estado(m, ESTADO_IDLE);
    }
}

// Chamar a cada 1 ms (por exemplo, no SysTick)
void fsm_atualizar_temporizador(maquina_t *m, uint32_t delta_ms) {
    if (!m->ciclo_ativo) return;

    // --- INTERLOCK DE SEGURANÇA DA PORTA ---
    // Impede o relógio de contar os 3 segundos se o motor não estiver fisicamente parado
    if (m->estado_atual == ESTADO_FIM) {
        float rpm_atual = hardware_ler_rpm();
        if (rpm_atual > 2.0f || rpm_atual < -2.0f) {
            m->temporizador_estado = 0;
        }
    }

    if (m->duracao_estado > 0) {
        m->temporizador_estado += delta_ms;
        if (m->temporizador_estado >= m->duracao_estado) {
            // Timeout: avançar para o próximo estado
            switch (m->estado_atual) {
                case ESTADO_AQUECER:
                    mudar_estado(m, ESTADO_ENCHER);
                    break;
                case ESTADO_ENCHER:
                    mudar_estado(m, ESTADO_LAVAR);
                    break;
                case ESTADO_LAVAR:
                    mudar_estado(m, ESTADO_DRENAR);
                    break;
                case ESTADO_DRENAR:
                    mudar_estado(m, ESTADO_CENTRIFUGAR);
                    break;
                case ESTADO_CENTRIFUGAR:
                    mudar_estado(m, ESTADO_FIM);
                    break;
                case ESTADO_FIM:
                    // Os 3 segundos de inércia a zero passaram. Pode ir para IDLE.
                    mudar_estado(m, ESTADO_IDLE);
                    break;
                default:
                    break;
            }
        }
    }
}

// Chamar frequentemente (ex: cada 200 ms) para verificar temperatura
void fsm_verificar_aquecimento(maquina_t *m) {
    if (m->estado_atual == ESTADO_AQUECER && m->ciclo_ativo) {
        float temp_atual = hardware_ler_temperatura();
        float temp_alvo = modos_config[m->modo].temp_alvo;
        if (temp_atual >= temp_alvo) {
            mudar_estado(m, ESTADO_ENCHER);
        }
    }
}
