#include "hardware.h"
#include "main.h" // Para ter acesso aos nomes dos pinos (ex: GPIO_PIN_SET)
#include "relay.h"
#include "Ds18b20.h"

// --- LIGAÇÕES AO CÓDIGO DO MOTOR (main.c e funcaosintatica.c) ---
extern void Set_Motor_PWM(int8_t duty_cycle, uint8_t enabled);
extern volatile float vel_rpm;
extern volatile uint8_t motor_enabled;

// --- VARIÁVEIS PARA SIMULAÇÃO ---
static float temp_simulada = 20.0f; // Começa à temperatura ambiente
static bool resistencia_ativa = false;


// ==========================================================
// 1. ATUADORES ON/OFF (RELÉS / LEDs)
// ==========================================================
void hardware_valvula_entrada(bool estado) {
	Relay_Bomba12_Set(estado ? 1 : 0);
}

void hardware_bomba_drenagem(bool estado) {
	Relay_Bomba_Set(estado ? 1 : 0);
}

void hardware_solenoide_porta(bool estado) {
	Relay_Solenoide_Set(estado ? 1 : 0);
}

void hardware_resistencia(bool estado) {
    resistencia_ativa = estado;
    Relay_Resist_Set(estado ? 1 : 0);}


// ==========================================================
// 2. CONTROLO DO MOTOR (LIGADO À TUA PONTE H)
// ==========================================================
void hardware_motor_ligar(bool estado, int sentido) {
    if (estado) {
        motor_enabled = 1;
        // Não aplicamos PWM aqui, apenas ativamos a flag de segurança
    } else {
        motor_enabled = 0;
        Set_Motor_PWM(0, 0); // Trava o motor imediatamente
    }
}

void hardware_motor_velocidade(float pwm) {
    // O PID do teu colega gera um float (ex: 45.5%).
    // A tua função Set_Motor_PWM espera um int8_t (-100 a 100).
    int8_t duty_cycle = (int8_t)pwm;

    // Proteção de limites
    if (duty_cycle > 100) duty_cycle = 100;
    if (duty_cycle < -100) duty_cycle = -100;

    Set_Motor_PWM(duty_cycle, motor_enabled);
}


// ==========================================================
// 3. SENSORES (ENCODER E TEMPERATURA)
// ==========================================================
float hardware_ler_rpm(void) {
    // Devolve a variável calculada na interrupção do teu TIM6/7
    return vel_rpm;
}

float hardware_ler_temperatura(void) {
	float temp_real = 0.0f;
	    DS18B20_Read(&temp_real);

	    return temp_real;
}
