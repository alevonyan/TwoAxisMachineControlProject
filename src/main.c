/**
  ******************************************************************************
  * @file    main.c
  * @brief   Main program body
  ******************************************************************************
  * COPYRIGHT(c) 2014 STMicroelectronics
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "example.h"
#include "example_usart.h"
#include "L6470.h"
#include "config.h"
#include "limit_switch_flags.h"

/* Private defines -----------------------------------------------------------*/
#define MIN_MOTOR_SPEED_PARAM   0       // ~100 steps/sec
#define MAX_MOTOR_SPEED_PARAM   38223   // ~1500 steps/sec

/* Uncomment only one example */
//#define MICROSTEPPING_MOTOR_EXAMPLE
#define MICROSTEPPING_MOTOR_USART_EXAMPLE

#if ((defined(MICROSTEPPING_MOTOR_EXAMPLE)) && (defined(MICROSTEPPING_MOTOR_USART_EXAMPLE)))
  #error "Please select only one example!"
#elif ((!defined(MICROSTEPPING_MOTOR_EXAMPLE)) && (!defined(MICROSTEPPING_MOTOR_USART_EXAMPLE)))
  #error "Please select an example!"
#endif

#if (defined(MICROSTEPPING_MOTOR_USART_EXAMPLE) && (!defined(NUCLEO_USE_USART)))
  #error "Please define NUCLEO_USE_USART in stm32fxxx_x-nucleo-ihm02a1.h!"
#endif

/* Private variables ---------------------------------------------------------*/
GPIO_PinState prev_signal = 0;
GPIO_PinState current_signal = 0;

/* Default direction for both motors */
eL6470_DirId_t motor_x_dir = L6470_DIR_FWD_ID;
eL6470_DirId_t motor_y_dir = L6470_DIR_FWD_ID;

/* Private function prototypes -----------------------------------------------*/
uint32_t Read_ADC_PA0(void);
uint32_t Read_ADC_PA1(void);
uint32_t Map_ADC_To_Speed(uint8_t adcValue);

/* Private functions ---------------------------------------------------------*/
uint32_t Read_ADC_PA0(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 100);
    uint32_t val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    return val;
}

uint32_t Read_ADC_PA1(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 100);
    uint32_t val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    return val;
}

uint32_t Map_ADC_To_Speed(uint8_t adcValue)
{
    float scale = adcValue / 255.0f;
    return (uint32_t)(MIN_MOTOR_SPEED_PARAM + scale * (MAX_MOTOR_SPEED_PARAM - MIN_MOTOR_SPEED_PARAM));
}

/* Main function -------------------------------------------------------------*/
int main(void)
{
    /* Initialize NUCLEO board */
    NUCLEO_Board_Init();
    BSP_Init();

#ifdef NUCLEO_USE_USART
    /* Send welcome message via USART */
    USART_TxWelcomeMessage();
    USART_Transmit(&huart2, " X-CUBE-SPN2 v1.0.0\n\r");
#endif

#if defined(MICROSTEPPING_MOTOR_EXAMPLE)
    MicrosteppingMotor_Example_01();
    while (1);  // Infinite loop for standalone example

#elif defined(MICROSTEPPING_MOTOR_USART_EXAMPLE)
    Fill_L6470_DaisyChainMnemonic();
    Motor_Param_Reg_Init();

    /* Enable EXTI interrupts for lim switches */
    HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

    /* Main control loop */
    while (1)
    {
        /* Motor X control via switches */
        if (switch_4_flag)
        {
            L6470_HardStop(MOTOR_X);
            HAL_Delay(20);

            uint8_t adcValue_x = Read_ADC_PA0();
            uint32_t speed_x = Map_ADC_To_Speed(adcValue_x);
            L6470_Run(MOTOR_X, L6470_DIR_FWD_ID, speed_x);
            HAL_Delay(20);

            switch_4_flag = false;
        }

        if (switch_6_flag)
        {
            L6470_HardStop(MOTOR_X);
            HAL_Delay(20);

            uint8_t adcValue_x = Read_ADC_PA0();
            uint32_t speed_x = Map_ADC_To_Speed(adcValue_x);
            L6470_Run(MOTOR_X, L6470_DIR_REV_ID, speed_x);
            HAL_Delay(20);

            switch_6_flag = false;
        }

        /* Motor Y control via switches */
        if (switch_9_flag)
        {
            L6470_HardStop(MOTOR_Y);

            uint8_t adcValue_y = Read_ADC_PA1();
            uint32_t speed_y = Map_ADC_To_Speed(adcValue_y);
            L6470_Run(MOTOR_Y, L6470_DIR_FWD_ID, speed_y);
            HAL_Delay(20);

            switch_9_flag = false;
        }

        if (switch_10_flag)
        {
            L6470_HardStop(MOTOR_Y);

            uint8_t adcValue_y = Read_ADC_PA1();
            uint32_t speed_y = Map_ADC_To_Speed(adcValue_y);
            L6470_Run(MOTOR_Y, L6470_DIR_REV_ID, speed_y);
            HAL_Delay(20);

            switch_10_flag = false;
        }

        /* Motor characterization */
        HAL_Delay(20);

        uint16_t status_x = L6470_GetStatus(MOTOR_X);
        uint8_t dir_x = (status_x & 0x0010) >> 4;

        uint16_t status_y = L6470_GetStatus(MOTOR_Y);
        uint8_t dir_y = (status_y & 0x0010) >> 4;

        /* ADC polling */
        uint8_t adcValue_x = Read_ADC_PA0();
        uint8_t adcValue_y = Read_ADC_PA1();

        uint32_t speed_x = Map_ADC_To_Speed(adcValue_x);
        uint32_t speed_y = Map_ADC_To_Speed(adcValue_y);

        L6470_Run(MOTOR_X, dir_x, speed_x);
        L6470_Run(MOTOR_Y, dir_y, speed_y);

        USART_CheckAppCmd();
    }
#endif
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{
    /* User can add implementation to report the file name and line number */
}
#endif

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
