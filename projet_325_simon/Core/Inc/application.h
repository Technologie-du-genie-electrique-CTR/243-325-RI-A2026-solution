/**************************************************************************************************/
/**
 * @file       application.h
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
 **************************************************************************************************/

#ifndef INC_APPLICATION_H_
#define INC_APPLICATION_H_

/*==================================================================================================
 = INCLUDE FILES
 =================================================================================================*/

/* Standard header files */

/* Library header files */
#include "stm32f4xx_hal.h"
#include "custom_types.h"

/* Application header files */


/*==================================================================================================
 = DEFINITIONS
 =================================================================================================*/

#define ADC_SAMPLE_QTY 10
#define CAN_DATA_SIZE_MAX             8

/*==============================================================================
 = TYPE DEFINITIONS
 =============================================================================*/

/**
 * @brief
 * .
 */
typedef enum
{
  MOTOR_STOPPED = 0,
  MOTOR_STARTED,
  MOTOR_RUNNING
}
motor_state_t;

/**
 * @brief
 * Structure de configuration de l'application.
 */
typedef struct app_config
{
  gpio_t la_a3;
  gpio_t la_a4;
  gpio_t la_a5;
  gpio_t motor_in2;
  gpio_t button_s4;
  gpio_t button_s3;
  gpio_t led_blue;
  gpio_t detector;
  TIM_HandleTypeDef *h_tim_adc;
  TIM_HandleTypeDef *h_pwm;
  TIM_HandleTypeDef *h_tim_mot;
  TIM_HandleTypeDef *h_buzzer;
  ADC_HandleTypeDef *h_adc;
  I2C_HandleTypeDef *h_i2c;
  CAN_HandleTypeDef *h_can;
  uint32_t pwm_ch;
  uint32_t buzzer_ch;
} app_config_t;

/**
 * @brief
 * .
 */
typedef struct
{
  uint32_t average;
  uint16_t sample[ADC_SAMPLE_QTY];
} adc_t;

/**
 * @brief
 * Structure pour la réception du message CAN.
 */
typedef struct
{
  CAN_RxHeaderTypeDef header;
  uint8_t data[CAN_DATA_SIZE_MAX];
} can_rx_t;

/**
 * @brief
 * Structure du descripteur interne à l'application.
 */
typedef struct app_descriptor
{
  gpio_t la_a3;
  gpio_t la_a4;
  gpio_t la_a5;
  gpio_t motor_in2;
  gpio_t button_s4;
  gpio_t button_s3;
  gpio_t led_blue;
  gpio_t detector;
  TIM_HandleTypeDef *h_tim_adc;
  TIM_HandleTypeDef *h_pwm;
  TIM_HandleTypeDef *h_tim_mot;
  TIM_HandleTypeDef *h_buzzer;
  ADC_HandleTypeDef *h_adc;
  I2C_HandleTypeDef *h_i2c;
  CAN_HandleTypeDef *h_can;
  uint32_t pwm_ch;
  uint32_t buzzer_ch;
  uint32_t temperature;
  uint16_t duty_cycle;
  uint16_t buzzer_duty_cycle;
  adc_t adc;
  can_rx_t can_rx;
  char lcd_row_table[LCD_ROW_QTY][LCD_ROW_CHAR_QTY];
  volatile motor_state_t motor_state;
  volatile bool_t b_adc_evt_flag;
  volatile bool_t b_display_evt_flag;
  volatile bool_t b_motor_evt_flag;
  volatile bool_t b_button_s3_flag;
  volatile bool_t b_button_s4_flag;
  volatile bool_t b_detector_flag;
} app_descriptor_t;

/**
 * @brief
 * Type pointeur de descripteur (handle) de l'application.
 */
typedef app_descriptor_t* app_handle_t;

/*==================================================================================================
 = GLOBAL VARIABLES
 =================================================================================================*/

/*==================================================================================================
 = PUBLIC FUNCTION PROTOTYPES
 =================================================================================================*/

/**************************************************************************************************/
/**
 * @brief
 * Application initialization function.
 *
 * @param [in] p_conf
 * Pointer to configuration structure
 *
 * @return
 * none
 *
 **************************************************************************************************/
void app_init (app_config_t *p_conf);

/**************************************************************************************************/
/**
 * @brief
 * Application main processing function.
 *
 * @param [in,out]
 * none
 *
 * @return
 * none
 *
 **************************************************************************************************/
void app_process_loop (void);


#endif /* INC_APPLICATION_H_ */
