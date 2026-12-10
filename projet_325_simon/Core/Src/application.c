/******************************************************************************/
/**
 * @file       application.c
 * @date       2026-09-04
 * @author     Simon Boucher
 *
 * @brief
 * .
 *
 * @note
 *
 * @copyright
 * Copyright © Simon Boucher \n
 * Redistribution and use in source and binary forms, with or without modification, are permitted
 * provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions
 *    and the following disclaimer.
 * 2. Neither the name of the author or his organization may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 * .
 * THIS SOFTWARE IS PROVIDED `AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE C2T3 BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
 * TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/

/*==============================================================================
 = INCLUDE FILES
 =============================================================================*/

/* Standard header files */
#include <stdio.h>
#include <string.h>

/* Library header files */
#include "stm32f4xx_hal.h"
#include "lcd_1602_driver.h"

/* Application header files */
#include "application.h"
#include "main.h"
#include "standard_io.h"

/*==============================================================================
 = DEFINITIONS
 =============================================================================*/
#define ADC_MIN    0
#define ADC_MAX    4095

#define TEMPERATURE_MIN   20
#define TEMPERATURE_TRIG  90
#define TEMPERATURE_MAX   120

#define DUTY_CYCLE_MIN    0
#define DUTY_CYCLE_STOP   0
#define DUTY_CYCLE_IDLE   45
#define DUTY_CYCLE_START  60
#define DUTY_CYCLE_MAX    65

#define START_MOTOR_DELAY 500

#define BUZZER_INACTIVE_PWM_PULSE 0
#define BUZZER_ACTIVE_PWM_PULSE   375

#define LOGIC_ANALYSER_PIN_OUTPUT(PIN_MEMBER, PIN_STATE) HAL_GPIO_WritePin(gh_app->PIN_MEMBER.port, gh_app->PIN_MEMBER.pin, PIN_STATE)

/*==============================================================================
 = TYPE DEFINITIONS
 =============================================================================*/
typedef enum
{
  CONSOLE_LINE_PROJECT = 1,
  CONSOLE_LINE_SEPARATOR,
  CONSOLE_LINE_ADC_AVERAGE,
  CONSOLE_LINE_TEMPERATURE,
  CONSOLE_LINE_DUTY_CYCLE,
  CONSOLE_LINE_CAN_MSG,
  CONSOLE_LINE_CAN_MSG_QTY,
  CONSOLE_LINE_CAN_START_ERROR,
  CONSOLE_LINE_CAN_CONFIG_FILTER_ERR,
  CONSOLE_LINE_CAN_MAILBOX,
}
console_line_t;

/*==============================================================================
 = GLOBAL VARIABLES
 =============================================================================*/

static app_handle_t gh_app;

/*==============================================================================
 = PRIVATE FUNCTION PROTOTYPES
 =============================================================================*/

void app_lcd_init (app_handle_t h);
void app_lcd_process (app_handle_t h);
void process_temperature (app_handle_t h);
void process_motor (app_handle_t h);
void display_console (app_handle_t h);
void display_lcd (app_handle_t h);
void app_can_init (app_handle_t h);
void app_can_tx (app_handle_t h);
void start_car (app_handle_t h);
void stop_car (app_handle_t h);
void process_detector (app_handle_t h);
uint16_t calculate_average_16 (uint16_t *p_data, size_t size);
uint32_t calculate_average_32 (uint32_t *p_data, size_t size);
uint32_t map(uint32_t x, uint32_t in_min, uint32_t in_max, uint32_t out_min, uint32_t out_max);

/*==============================================================================
 = PUBLIC FUNCTIONS
 =============================================================================*/

void app_init (app_config_t *p_conf)
{
  /* Définition locale statique de la structure du descripteur.
   * L'espace mémoire de la structure est allouée pour toute la durée du programme */
  static app_descriptor_t g_app_descriptor_object;

  /* Affection de l'adresse du descripteur vers le handle du descripteur (pointeur) */
  gh_app = (app_handle_t) &g_app_descriptor_object;

  /* Fonction qui affecte une valeur à chaque octet d'un espace mémoire
   * à partir d'une adresse d'origine et pour une quantité déterminée en octets */
  memset(gh_app, 0, sizeof(app_descriptor_t));

  /* Enregistrement des éléments de configuration dans la structure du descripteur */
  gh_app->la_a3       = p_conf->la_a3;
  gh_app->la_a4       = p_conf->la_a4;
  gh_app->la_a5       = p_conf->la_a5;
  gh_app->motor_in2   = p_conf->motor_in2;
  gh_app->button_s3   = p_conf->button_s3;
  gh_app->button_s4   = p_conf->button_s4;
  gh_app->detector    = p_conf->detector;
  gh_app->led_blue    = p_conf->led_blue;
  gh_app->h_tim_adc   = p_conf->h_tim_adc;
  gh_app->h_pwm       = p_conf->h_pwm;
  gh_app->h_tim_mot   = p_conf->h_tim_mot;
  gh_app->h_adc       = p_conf->h_adc;
  gh_app->h_i2c       = p_conf->h_i2c;
  gh_app->h_can       = p_conf->h_can;
  gh_app->h_buzzer    = p_conf->h_buzzer;
  gh_app->pwm_ch      = p_conf->pwm_ch;
  gh_app->buzzer_ch   = p_conf->buzzer_ch;
}

void app_process_loop (void)
{
  uint32_t rx_msg_qty;

  printf("\033[2J\033[H");  // Clear terminal.
  fflush(stdout);           // Force printf to send data even if character "line feed" (\n) was not detected.
  printf("Projet 325\r\n");
  printf("----------------------------------------\r\n");

  app_lcd_init(gh_app);
  app_can_init(gh_app);


  while(1)
  {
    if (gh_app->b_adc_evt_flag)
    {
      gh_app->b_adc_evt_flag = FALSE;

      process_temperature(gh_app);
      app_can_tx(gh_app);
      gh_app->b_display_evt_flag = TRUE;
    }

    rx_msg_qty = HAL_CAN_GetRxFifoFillLevel(gh_app->h_can, CAN_RX_FIFO0);  //uint32_t RxFifo = CAN_RX_FIFO0 => énumération?

    if (rx_msg_qty)
    {
      static int msg_qty = 0;
      HAL_CAN_GetRxMessage(gh_app->h_can, CAN_RX_FIFO0, &gh_app->can_rx.header, gh_app->can_rx.data);

      gh_app->b_motor_evt_flag = TRUE;

      printf("\033[%d;1H", CONSOLE_LINE_CAN_CONFIG_FILTER_ERR);  //Positionne le curseur à la ligne 3, colonne 1
      printf("Quantité de message reçu: %04X", ++msg_qty);
    }

    if (gh_app->b_button_s4_flag)
    {
      gh_app->b_button_s4_flag = FALSE;

      start_car(gh_app);
    }

    if (gh_app->b_button_s3_flag)
    {
      gh_app->b_button_s3_flag = FALSE;

      stop_car(gh_app);
    }

    if (gh_app->b_detector_flag)
    {
      gh_app->b_detector_flag = FALSE;

      process_detector(gh_app);
    }

    if (gh_app->b_motor_evt_flag)
    {
      gh_app->b_motor_evt_flag = FALSE;

      process_motor(gh_app);
    }

    if (gh_app->b_display_evt_flag)
    {
      gh_app->b_display_evt_flag = FALSE;

      display_lcd(gh_app);
      display_console(gh_app);
    }

    HAL_SuspendTick();
    HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
    HAL_ResumeTick();
  }
}

/*==============================================================================
 = PRIVATE FUNCTIONS
 =============================================================================*/

void app_lcd_init (app_handle_t h)
{
  init_lcd(h->h_i2c);
  clear_lcd();
}

void app_lcd_process (app_handle_t h)
{
  // Example test usage
  set_lcd_cursor(LCD_ROW_1, 0);
  send_lcd_string("Hello World");
  HAL_Delay(2000);
  clear_lcd();

  snprintf(h->lcd_row_table[LCD_ROW_1], LCD_ROW_CHAR_QTY, "TopRow: %d", LCD_ROW_1);
  snprintf(h->lcd_row_table[LCD_ROW_2], LCD_ROW_CHAR_QTY, "Bottom row: %d", LCD_ROW_2);

  set_lcd_cursor(LCD_ROW_1, 0);
  send_lcd_string(h->lcd_row_table[LCD_ROW_1]);
  set_lcd_cursor(LCD_ROW_2, 0);
  send_lcd_string(h->lcd_row_table[LCD_ROW_2]);
  HAL_Delay(2000);
  clear_lcd();
}

void process_temperature (app_handle_t h)
{
  h->adc.average = calculate_average_16(h->adc.sample, ADC_SAMPLE_QTY);
  gh_app->temperature = map(h->adc.average, ADC_MIN, ADC_MAX, TEMPERATURE_MIN, TEMPERATURE_MAX);
}

void process_motor (app_handle_t h)
{
  switch (h->motor_state)
  {
  case MOTOR_STOPPED:
    if (TEMPERATURE_TRIG <= h->temperature)
    {
      h->motor_state = MOTOR_STARTED;
      h->duty_cycle = DUTY_CYCLE_START;
      HAL_TIM_Base_Start_IT(h->h_tim_mot);
    }
    else
    {
      h->duty_cycle = DUTY_CYCLE_STOP;
    }
    break;
  case MOTOR_STARTED:
    h->duty_cycle = DUTY_CYCLE_START;
    break;
  case MOTOR_RUNNING:
    if (TEMPERATURE_TRIG > h->temperature)
    {
      h->motor_state = MOTOR_STOPPED;
    }
    else
    {
      h->duty_cycle = (uint16_t) map(h->temperature, TEMPERATURE_TRIG, TEMPERATURE_MAX, DUTY_CYCLE_IDLE, DUTY_CYCLE_MAX);
    }
    break;
  default:
    h->motor_state = MOTOR_STOPPED;
    h->duty_cycle  = DUTY_CYCLE_STOP;
    break;
  }

  __HAL_TIM_SET_COMPARE(h->h_pwm, h->pwm_ch, h->duty_cycle);
}

void display_console (app_handle_t h)
{
  printf("\033[%d;1H", CONSOLE_LINE_ADC_AVERAGE);  //Positionne le curseur à la ligne %d, colonne 1
  printf("ADC average: %4u\n", (unsigned int)h->adc.average);
  printf("\033[%d;1H", CONSOLE_LINE_TEMPERATURE);  //Positionne le curseur à la ligne %d, colonne 1
  printf("Temperature: %4u°C\n", (unsigned int)h->temperature);
  printf("\033[%d;1H", CONSOLE_LINE_DUTY_CYCLE);  //Positionne le curseur à la ligne %d, colonne 1
  printf("Ra cyclique: %4u%%\n", (unsigned int)h->duty_cycle);
  printf("\033[%d;1H", CONSOLE_LINE_CAN_MSG);  //Positionne le curseur à la ligne %d, colonne 1
  printf("CAN message: %s        ", h->can_rx.data);
  fflush(stdout);
}

void display_lcd (app_handle_t h)
{
  snprintf(h->lcd_row_table[LCD_ROW_1], LCD_ROW_CHAR_QTY, "Temperature%4uC", (unsigned int)h->temperature);
  set_lcd_cursor(LCD_ROW_1, 0);
  send_lcd_string(h->lcd_row_table[LCD_ROW_1]);

  snprintf(h->lcd_row_table[LCD_ROW_2], LCD_ROW_CHAR_QTY, "DutyCycle  %4u%%", (unsigned int)h->duty_cycle);
  set_lcd_cursor(LCD_ROW_2, 0);
  send_lcd_string(h->lcd_row_table[LCD_ROW_2]);
}

void app_can_init (app_handle_t h)
{
  HAL_StatusTypeDef status;
  CAN_FilterTypeDef sFilterConfig;

  sFilterConfig.FilterBank = 0;
  sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
  sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;

  sFilterConfig.FilterIdHigh = 0x0000;
  sFilterConfig.FilterIdLow = 0x0000;

  sFilterConfig.FilterMaskIdHigh = 0x0000;
  sFilterConfig.FilterMaskIdLow = 0x0000;

  sFilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0;

  sFilterConfig.FilterActivation = ENABLE;

  sFilterConfig.SlaveStartFilterBank = 14;

  status = HAL_CAN_ConfigFilter(h->h_can, &sFilterConfig);
  if (HAL_OK  != status)
  {
    uint32_t err = HAL_CAN_GetError(gh_app->h_can);
    printf("\033[%d;1HHAL_CAN_ConfigFilter: 0x%08X", CONSOLE_LINE_CAN_CONFIG_FILTER_ERR, (unsigned int)err);
    fflush(stdout);           // Force printf to send data even if character "line feed" (\n) was not detected.
  }
}

void app_can_tx (app_handle_t h)
{
  static CAN_TxHeaderTypeDef TxHeader;
  static uint8_t data[CAN_DATA_SIZE_MAX];
  static uint16_t tx_ctr = 0;
  snprintf((char*)data, sizeof(data), "0x%04X", ++tx_ctr);
  uint32_t mailbox = HAL_CAN_GetTxMailboxesFreeLevel (h->h_can);
  printf("\033[%d;1HHAL_CAN_GetTxMailboxesFreeLevel: 0x%u", CONSOLE_LINE_CAN_MAILBOX, (unsigned int)mailbox);

  if (mailbox)
  {
    TxHeader.StdId = 0x123;
    TxHeader.IDE = CAN_ID_STD;
    TxHeader.RTR = CAN_RTR_DATA;
    TxHeader.DLC = 8;
    TxHeader.TransmitGlobalTime = DISABLE;

    HAL_CAN_AddTxMessage(gh_app->h_can, &TxHeader, data, &mailbox);
  }
}

void start_car (app_handle_t h)
{
  HAL_StatusTypeDef status;

  HAL_GPIO_WritePin(gh_app->led_blue.port, gh_app->led_blue.pin, LED_ON);

  status = HAL_CAN_Start(gh_app->h_can);
  if (HAL_OK  != status)
  {
    uint32_t err = HAL_CAN_GetError(gh_app->h_can);
    printf("\033[%d;1HHAL_CAN_Start: 0x%08X", CONSOLE_LINE_CAN_START_ERROR, (unsigned int) err);
    fflush(stdout);           // Force printf to send data even if character "line feed" (\n) was not detected.
  }

  HAL_ADC_Start_DMA(gh_app->h_adc, (uint32_t*)gh_app->adc.sample, ADC_SAMPLE_QTY);
  HAL_TIM_Base_Start(gh_app->h_tim_adc);
  HAL_TIM_PWM_Start(gh_app->h_pwm, gh_app->pwm_ch);
  HAL_TIM_PWM_Start(gh_app->h_buzzer, gh_app->buzzer_ch);

//  turn_lcd_backlight_on();
}

void stop_car (app_handle_t h)
{
  HAL_StatusTypeDef status;

  HAL_GPIO_WritePin(gh_app->led_blue.port, gh_app->led_blue.pin, LED_OFF);

  HAL_TIM_Base_Stop(gh_app->h_tim_adc);
  HAL_ADC_Stop_DMA(gh_app->h_adc);
  HAL_TIM_PWM_Stop(gh_app->h_pwm, gh_app->pwm_ch);
  HAL_TIM_PWM_Stop(gh_app->h_buzzer, gh_app->buzzer_ch);

  status = HAL_CAN_Stop(gh_app->h_can);
  if (HAL_OK  != status)
  {
    uint32_t err = HAL_CAN_GetError(gh_app->h_can);
    printf("\033[%d;1HHAL_CAN_Stop: 0x%08X", CONSOLE_LINE_CAN_START_ERROR, (unsigned int) err);
    fflush(stdout);           // Force printf to send data even if character "line feed" (\n) was not detected.
  }

  clear_lcd();
//  turn_lcd_backlight_off();

  gh_app->b_display_evt_flag = FALSE;
  gh_app->motor_state = MOTOR_STOPPED;
  gh_app->temperature = TEMPERATURE_MIN;
  gh_app->b_motor_evt_flag = TRUE;
}

void process_detector (app_handle_t h)
{
  if (HAL_GPIO_ReadPin(gh_app->detector.port, gh_app->detector.pin))
  {
    gh_app->buzzer_duty_cycle = BUZZER_ACTIVE_PWM_PULSE;
  }
  else
  {
    gh_app->buzzer_duty_cycle = BUZZER_INACTIVE_PWM_PULSE;
  }
  __HAL_TIM_SET_COMPARE(gh_app->h_buzzer, gh_app->buzzer_ch, gh_app->buzzer_duty_cycle);
}

uint32_t calculate_average_32 (uint32_t *p_data, size_t size)
{
  uint32_t average = 0;

  for(int i = 0; i < size; i++)
  {
    average += p_data[i];
  }

  average = average / size;

  return average;
}

uint16_t calculate_average_16 (uint16_t *p_data, size_t size)
{
  uint16_t average = 0;

  for(int i = 0; i < size; i++)
  {
    average += p_data[i];
  }

  average = average / size;

  return average;
}

uint32_t map(uint32_t x, uint32_t in_min, uint32_t in_max, uint32_t out_min, uint32_t out_max)
{
  uint32_t result = (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;

  return result;
}

/*==============================================================================
 = CALLBACKS
 =============================================================================*/

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  HAL_GPIO_WritePin(LA_A3_GPIO_Port, LA_A3_Pin, GPIO_PIN_SET);
  if(hadc == gh_app->h_adc)
  {
    gh_app->b_adc_evt_flag = TRUE;
  }
  HAL_GPIO_WritePin(LA_A3_GPIO_Port, LA_A3_Pin, GPIO_PIN_RESET);
}

void HAL_TIM_PeriodElapsedCallback (TIM_HandleTypeDef *htim)
{
  if (htim == gh_app->h_tim_mot)
  {
    gh_app->motor_state = MOTOR_RUNNING;
    gh_app->b_motor_evt_flag = TRUE;
    HAL_TIM_Base_Stop_IT(gh_app->h_tim_mot);
  }
}

void HAL_CAN_RxFIFO0MsgPendingCallback (CAN_HandleTypeDef *h_can)
{
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == gh_app->button_s3.pin)
  {
    gh_app->b_button_s3_flag = TRUE;
  }

  if (GPIO_Pin == gh_app->button_s4.pin)
  {
    gh_app->b_button_s4_flag = TRUE;
  }

  if (GPIO_Pin == gh_app->detector.pin)
  {
    gh_app->b_detector_flag = TRUE;
  }
}
