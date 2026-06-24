/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "memorymap.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdlib.h>
#include <stdio.h>
#include "Terminal.h"
#include "FSM.h"
#include "relay.h"
#include "Ds18b20.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#ifndef HSEM_ID_0
#define HSEM_ID_0 (0U) /* HW semaphore 0*/
#endif

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t motor_enabled = 0;
volatile uint8_t flag_nova_amostra = 0;

// Novas flags para a máquina de lavar
volatile uint8_t flag_1ms_fsm = 0;
volatile uint8_t flag_200ms_temp = 0;
static uint16_t contador_temp = 0;

// Variáveis do Encoder e Cinemática
volatile int32_t inc_pos = 0;
volatile int32_t inc_speed = 0;
volatile float pos_rad = 0.0f;
volatile float pos_graus = 0.0f;
volatile float vel_rads = 0.0f;
volatile float vel_rpm = 0.0f;
uint8_t rx_byte_hw;

// --- VARIÁVEIS DO PID ---
volatile float y_r = 0.0f;            // Referência (setpoint)
volatile float sum_e = 0.0f, sum_e_bkp = 0.0f; // Integral do erro
volatile float e_ant = 0.0f, y_ant = 0.0f;     // Memórias da amostra anterior
// Valores de sintonia do PID (Devem ser ajustados fisicamente depois)
volatile float Kp_h = 0.002f;
volatile float Ki_h = 0.00004f;
volatile float U_sat_a = 12.0f;       // Saturação Máxima (Volts)
volatile float U_sat_b = -12.0f;      // Saturação Mínima (Volts)

// Instancia a estrutura da máquina de lavar
maquina_t minha_maquina;

volatile uint16_t ticks_1ms_fsm = 0;

volatile int8_t pwm_atual = 0; // Para podermos ver o esforço do motor

// Variáveis para extração de dados (Relatório)
volatile uint8_t flag_100ms_telemetria = 0;
volatile uint32_t tempo_ms_relatorio = 0;
static uint16_t contador_telemetria = 0;

uint8_t rx_byte_hw;
uint8_t rx_byte_bt; // NOVO: Para ouvir o módulo ESP

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Set_Motor_PWM(int8_t duty_cycle, uint8_t enabled);
void ISR_PID(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */
/* USER CODE BEGIN Boot_Mode_Sequence_0 */
  int32_t timeout;
/* USER CODE END Boot_Mode_Sequence_0 */

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
  /* Wait until CPU2 boots and enters in stop mode or timeout*/
  timeout = 0xFFFF;
  while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) != RESET) && (timeout-- > 0));
  if ( timeout < 0 )
  {
  Error_Handler();
  }
/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();
/* USER CODE BEGIN Boot_Mode_Sequence_2 */
/* When system initialization is finished, Cortex-M7 will release Cortex-M4 by means of
HSEM notification */
/*HW semaphore Clock enable*/
__HAL_RCC_HSEM_CLK_ENABLE();
/*Take HSEM */
HAL_HSEM_FastTake(HSEM_ID_0);
/*Release HSEM in order to notify the CPU2(CM4)*/
HAL_HSEM_Release(HSEM_ID_0,0);
/* wait until CPU2 wakes up from stop mode */
timeout = 0xFFFF;
while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0));
if ( timeout < 0 )
{
Error_Handler();
}
/* USER CODE END Boot_Mode_Sequence_2 */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_TIM7_Init();
  MX_TIM6_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
// Instancia a estrutura da máquina de lavar
//maquina_t minha_maquina;

// A variável de hardware para ler a UART
uint8_t rx_byte_hw;

fsm_inicializar(&minha_maquina);
Terminal_Init();
Relay_Init();    // INICIA OS RELÉS


  // Iniciar a receção UART e os Timers
HAL_UART_Receive_IT(&huart3, &rx_byte_hw, 1);
HAL_TIM_Base_Start_IT(&htim6); // O teu timer do motor
HAL_TIM_Base_Start_IT(&htim7); // O timer da máquina de lavar
HAL_TIM_Base_Start(&htim4);

HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

HAL_UART_Receive_IT(&huart3, &rx_byte_hw, 1);
HAL_UART_Receive_IT(&huart2, &rx_byte_bt, 1);

DS18B20_Init();  // INICIA O SENSOR DE TEMPERATURA

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  // 1. Processar Comandos da UART
	        Processar_Comandos_Terminal(&minha_maquina);

	        // 2. FSM: Recuperar o tempo perdido
	        while (ticks_1ms_fsm > 0) {
	            ticks_1ms_fsm--;
	            fsm_atualizar_temporizador(&minha_maquina, 1);
	        }

	        // 3. FSM: Ler Temperatura da água
	                if (flag_200ms_temp) {
	                    flag_200ms_temp = 0;
	                    fsm_verificar_aquecimento(&minha_maquina);

	                    // NOVO: Imprimir a temperatura real no terminal
	                    if (minha_maquina.estado_atual == ESTADO_AQUECER) {
	                        float temp_debug = hardware_ler_temperatura();
	                        static char msg_temp[60];
	                        sprintf(msg_temp, "[TESTE] Temp Atual: %.2f C | Alvo: 28.0 C\r\n", temp_debug);
	                        HAL_UART_Transmit(&huart3, (uint8_t*)msg_temp, strlen(msg_temp), 10);
	                    }
	                }

	        // NOVO BLOCO: Extração de Dados a 100ms (Formato CSV)
	                if (flag_100ms_telemetria) {
	                    flag_100ms_telemetria = 0;

	                    if (minha_maquina.estado_atual == ESTADO_LAVAR || minha_maquina.estado_atual == ESTADO_CENTRIFUGAR) {
	                        static char msg_debug[80];
	                        // Formato limpo: Tempo(ms), Alvo, Real, PWM
	                        sprintf(msg_debug, "%lu,%.1f,%.1f,%d\r\n",
	                                tempo_ms_relatorio, minha_maquina.setpoint_rpm, vel_rpm, pwm_atual);
	                        HAL_UART_Transmit(&huart3, (uint8_t*)msg_debug, strlen(msg_debug), 50);
	                    } else {
	                        // Reseta o cronómetro se o motor estiver parado,
	                        // para que cada fase (Lavar/Centrifugar) comece no Tempo = 0
	                        tempo_ms_relatorio = 0;
	                    }
	                }


	        // 4. Execução do PID
	        if (flag_nova_amostra) {
	            flag_nova_amostra = 0;
	            if (minha_maquina.estado_atual == ESTADO_LAVAR || minha_maquina.estado_atual == ESTADO_CENTRIFUGAR) {
	                y_r = minha_maquina.setpoint_rpm;
	                motor_enabled = 1;
	                ISR_PID();
	            } else {
	                y_r = 0;
	                motor_enabled = 0;
	                Set_Motor_PWM(0, 0);
	            }
	        }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void ISR_PID(void) {
    // 1. A variável medida passa a ser em RPM para bater certo com a FSM
    float y = vel_rpm;

    // Cálculo do Erro (Velocidade desejada - Velocidade real)
    float e = y_r - y;

    // Backup do somatório (Crucial para o Anti-Windup)
    sum_e_bkp = sum_e;

    // Aproximação Trapezoidal do Integral
    sum_e = sum_e + e + e_ant;

    // Variável de Comando (PI puro de velocidade)
    float u = (Kp_h * e) + (Ki_h * sum_e);

    // Atualização das memórias para a próxima amostra
    e_ant = e;
    y_ant = y;

    // Saturação e Anti-Windup
    if (u > U_sat_a) {
        u = U_sat_a;
        sum_e = sum_e_bkp;
    }
    else if (u < U_sat_b) {
        u = U_sat_b;
        sum_e = sum_e_bkp;
    }

    // Conversão de Volts para Duty Cycle do PWM (U_sat_a = 100%)
    float duty_float = (u / U_sat_a) * 100.0f;
    int8_t duty_cycle_pid = (int8_t)duty_float;

    pwm_atual = duty_cycle_pid; // Guarda globalmente para a telemetria

    // Injeção do sinal corrigido no atuador
    Set_Motor_PWM(duty_cycle_pid, motor_enabled);
}

void Set_Motor_PWM(int8_t duty_cycle, uint8_t enabled) {
    // 1. Se não estiver ativado, desliga tudo imediatamente
    if (!enabled) {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);


        HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_RESET);
        return;
    }

    // 2. Calcula o valor do registo de comparação (Duty Cycle -> CCR)
    uint32_t arr_val = __HAL_TIM_GET_AUTORELOAD(&htim3);
    uint32_t ccr_val = (abs(duty_cycle) * arr_val) / 100;

    // 3. Aplica o PWM no sentido correto
    if (duty_cycle > 0) {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr_val);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
    }
    else if (duty_cycle < 0) {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, ccr_val);
    }
    else {
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
    }


    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == CANAL_A_Pin)
    {

        GPIO_PinState estado_B = HAL_GPIO_ReadPin(CANAL_B_GPIO_Port, CANAL_B_Pin);

        if (estado_B == GPIO_PIN_RESET) {
            inc_pos++;
            inc_speed++;
        } else {
            inc_pos--;
            inc_speed--;
        }

        // Limite de segurança de 10 voltas ajustado ao novo rácio (374 * 10 = 3740)
        if (inc_pos > 3740 || inc_pos < -3740) {
            inc_pos = 0;
        }
    }
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    // Cérebro da Máquina de Lavar (TIM7 a 1 ms)
    if (htim->Instance == TIM7)
    {
        //flag_1ms_fsm = 1; // Levanta a flag para a FSM atualizar
    	ticks_1ms_fsm++;
        contador_temp++;
    	tempo_ms_relatorio++; // <-- O nosso novo Eixo X para o gráfico
        if (contador_temp >= 2000) {
            flag_200ms_temp = 1; // Levanta a flag da temperatura a cada 200ms
            contador_temp = 0;
        }

        // NOVO: Dispara a telemetria a cada 100 ms (10 vezes por segundo)
                contador_telemetria++;
                if (contador_telemetria >= 100) {
                    flag_100ms_telemetria = 1;
                    contador_telemetria = 0;
                }
    }

    // Cérebro do Motor (O teu TIM6)
    if (htim->Instance == TIM6)
    {
    	int32_t pulsos_neste_ciclo = inc_speed;
    	inc_speed = 0;
    	int32_t pulsos_totais = inc_pos;

    	const float dt = 0.01f; // 10 ms fixos

    	// O novo motor gera 374 pulsos por volta no eixo de saída
    	pos_rad = (float)pulsos_totais * ((2.0f * M_PI) / 374.0f);
    	pos_graus = (float)pulsos_totais * (360.0f / 374.0f);

    	float taxa_pulsos = (float)pulsos_neste_ciclo / dt;

    	vel_rads = taxa_pulsos * ((2.0f * M_PI) / 374.0f);
    	vel_rpm = taxa_pulsos * (60.0f / 374.0f);

        flag_nova_amostra = 1; // Levanta a flag para calcular o PID no main
    }
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    // Se a mensagem vier do Cabo USB (PC)
    if (huart->Instance == USART3) {
        Terminal_GuardaByte(rx_byte_hw);
        HAL_UART_Receive_IT(&huart3, &rx_byte_hw, 1);
    }
    // Se a mensagem vier do Bluetooth (App MIT App Inventor)
    else if (huart->Instance == USART2) {
        Terminal_GuardaByte(rx_byte_bt);
        HAL_UART_Receive_IT(&huart2, &rx_byte_bt, 1);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART3) {
        // Avisa o terminal que a linha de transmissão já está livre
        Terminal_LibertaTX();
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
