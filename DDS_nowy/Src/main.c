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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "ssd1306_conf.h"
#include <stdio.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;

/* USER CODE BEGIN PV */

uint8_t current_mode = 0;
uint8_t output_enabled = 0;
uint8_t current_multiplier_state = 0;
uint8_t current_duty_step = 0;

uint32_t step_value = 1;
uint32_t target_frequency = 100000;
uint32_t current_frequency = 0xFFFFFFFF;
float target_duty = 50.0f;
float current_duty = -1.0f;

uint32_t button_press_start = 0;
uint32_t last_click_time = 0;
uint8_t button_state = 1;
uint8_t click_count = 0;
uint16_t last_count = 0;
uint32_t last_action_time = 0;

const uint16_t dac_lut[21][6] = {
//   0.5M, 1.0M, 2.0M, 3.0M, 4.0M, 5.0M
    {3521, 3506, 3449, 3362, 3260, 3156}, // 0%
    {3467, 3453, 3399, 3315, 3215, 3104}, // 5%
    {3413, 3400, 3349, 3268, 3170, 3052}, // 10%
    {3329, 3316, 3268, 3194, 3100, 3000}, // 15%
    {3212, 3202, 3158, 3090, 3003, 2900}, // 20%
    {3068, 3058, 3020, 2960, 2884, 2766}, // 25%
    {2894, 2885, 2854, 2806, 2744, 2662}, // 30%
    {2703, 2696, 2673, 2635, 2588, 2529}, // 35%
    {2494, 2490, 2476, 2451, 2420, 2376}, // 40%
    {2273, 2275, 2268, 2255, 2239, 2209}, // 45%
    {2053, 2055, 2056, 2057, 2059, 2059}, // 50%
    {1827, 1830, 1842, 1857, 1875, 1900}, // 55%
    {1608, 1614, 1634, 1663, 1697, 1737}, // 60%
    {1404, 1411, 1438, 1477, 1528, 1582}, // 65%
    {1209, 1218, 1254, 1306, 1372, 1445}, // 70%
    {1041, 1051, 1090, 1154, 1230, 1317}, // 75%
    { 896,  908,  953, 1024, 1111, 1205}, // 80%
    { 780,  792,  842,  919, 1018, 1119}, // 85%
    { 694,  707,  761,  841,  943, 1055}, // 90%
    { 643,  657,  710,  792,  897,  991}, // 95%
    { 592,  607,  659,  743,  851,  927}, // 100%
};

const uint32_t freq_points[6] = {500000, 1000000, 2000000, 3000000, 4000000, 5000000};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */
void AD9833_Write(uint16_t data);
void AD9833_SetFrequency(uint32_t frequency);
void MCP4921_Write(uint16_t dac_value);
void Set_Duty_Cycle(float percent);
void Set_LED(uint8_t r, uint8_t g, uint8_t b);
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

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET);
  HAL_Delay(1000);

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);

  HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
  last_count = TIM1->CNT;

  HAL_Delay(100);
  ssd1306_Init();

  // 1. Ekran początkowy
  ssd1306_Fill(Black);
  ssd1306_SetCursor(15, 15);
  ssd1306_WriteString("GENERATOR", Font_11x18, White);
  ssd1306_SetCursor(30, 35);
  ssd1306_WriteString("GOTOWY", Font_11x18, White);
  ssd1306_UpdateScreen();
  HAL_Delay(1000);

  // 2. Ekran instrukcji
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);  ssd1306_WriteString("-- INSTRUKCJA --", Font_7x10, White);
  ssd1306_SetCursor(0, 15); ssd1306_WriteString("Klik: Krok edycji", Font_7x10, White);
  ssd1306_SetCursor(0, 27); ssd1306_WriteString("Hold: Freq / Duty", Font_7x10, White);
  ssd1306_SetCursor(0, 39); ssd1306_WriteString("2-klik: Wyj ON/OFF", Font_7x10, White);
  ssd1306_SetCursor(0, 53); ssd1306_WriteString("-> KLIKNIJ START", Font_7x10, White);
  ssd1306_UpdateScreen();

  Set_LED(0, 0, 0);
  while(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_SET) { }

  while(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_RESET) { HAL_Delay(10); }
  HAL_Delay(50);

  // --- inicjalizacja ---
  AD9833_Write(0x2100);
  MCP4921_Write(4095);
  last_action_time = HAL_GetTick();

  ssd1306_Fill(Black);
  ssd1306_SetCursor(18, 5);
  ssd1306_WriteString("Czestotliwosc:", Font_7x10, White);
  ssd1306_UpdateScreen();
  current_frequency = 0xFFFFFFFF;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
      {
  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */
  // ==========================================
  // 1. ZAAWANSOWANA OBSŁUGA PRZYCISKU
  // ==========================================
  if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_RESET) {
      if (button_state == 1) {
          button_state = 0;
          button_press_start = HAL_GetTick();
          last_action_time = HAL_GetTick();
      } else if (button_state == 0) {
          if (HAL_GetTick() - button_press_start > 400) {
              current_mode = !current_mode;
              current_frequency = 0xFFFFFFFF;
              button_state = 2;
          }
      }
  } else {
      if (button_state == 0) {
          button_state = 1;
          uint32_t now = HAL_GetTick();
          last_action_time = now;

          if (now - last_click_time < 300) {
              output_enabled = !output_enabled;
              if (output_enabled) {
                  AD9833_SetFrequency(target_frequency);
              } else {
                  AD9833_Write(0x2100);
              }
              current_frequency = 0xFFFFFFFF;
              current_duty = -1.0f;
              click_count = 0;
          } else {
              if (current_mode == 0) {
                  current_multiplier_state++;
                  if (current_multiplier_state > 6) current_multiplier_state = 0;
                  uint32_t multipliers[7] = {1, 10, 100, 1000, 10000, 100000, 1000000};
                  step_value = multipliers[current_multiplier_state];
              } else {
                  current_duty_step++;
                  if (current_duty_step > 2) current_duty_step = 0;
              }
              current_frequency = 0xFFFFFFFF;
              last_click_time = now;
          }
      } else if (button_state == 2) {
          button_state = 1;
      }
  }

  // ==========================================
  // 2. ODCZYT ENKODERA
  // ==========================================
  int16_t delta = (int16_t)(TIM1->CNT - last_count);
  if (delta >= 2 || delta <= -2) {
      int16_t steps = delta / 2;
      last_action_time = HAL_GetTick();

      if (current_mode == 0) {
          int32_t temp_freq = (int32_t)target_frequency + (steps * step_value);
          if (temp_freq < 1) temp_freq = 1;
          if (temp_freq > 10000000) temp_freq = 10000000;
          target_frequency = (uint32_t)temp_freq;
      } else {
          float d_step = 0.1f;
          if (current_duty_step == 1) d_step = 1.0f;
          if (current_duty_step == 2) d_step = 10.0f;

          target_duty = target_duty + ((float)steps * d_step);
          if (target_duty < 0.1f) target_duty = 0.1f;
          if (target_duty > 99.9f) target_duty = 99.9f;
      }
      last_count += steps * 2;
  }

  // ==========================================
  // 3. AKTUALIZACJA SPRZĘTU I EKRANU
  // ==========================================
  uint8_t is_idle = (HAL_GetTick() - last_action_time > 3000) ? 1 : 0;
  uint8_t force_redraw = 0;

  static uint8_t was_idle = 0;
  if (is_idle && !was_idle) {
      force_redraw = 1;
      was_idle = 1;
  } else if (!is_idle && was_idle) {
      force_redraw = 1;
      was_idle = 0;
  }

  if (target_frequency != current_frequency || target_duty != current_duty || force_redraw) {

      // --- AKTUALIZACJA SPRZĘTU (Tylko gdy wartość drgnęła na gałce) ---
      if (target_frequency != current_frequency) {
          if (output_enabled) AD9833_SetFrequency(target_frequency);
          current_frequency = target_frequency;
      }

      if (target_duty != current_duty) {
          Set_Duty_Cycle(target_duty);
          current_duty = target_duty;
      }

      // --- ODRYSOWANIE EKRANU ---
      char lcd_buffer[20];
      ssd1306_Fill(Black);

      ssd1306_SetCursor(0, 0);
      ssd1306_WriteString("Czestotliwosc:", Font_7x10, White);
      sprintf(lcd_buffer, "%8lu Hz", current_frequency);
      ssd1306_SetCursor(0, 11);
      ssd1306_WriteString(lcd_buffer, Font_11x18, White);

      ssd1306_SetCursor(0, 33);
      ssd1306_WriteString("Wypelnienie:", Font_7x10, White);

      int duty_calosc = (int)current_duty;
      int duty_ulamek = (int)((current_duty - duty_calosc) * 10.0f);
      sprintf(lcd_buffer, "%2d.%1d %%", duty_calosc, duty_ulamek);

      ssd1306_SetCursor(20, 44);
      ssd1306_WriteString(lcd_buffer, Font_11x18, White);

      ssd1306_SetCursor(100, 0);
      if (!output_enabled) {
          ssd1306_WriteString("OFF", Font_7x10, White);
      } else {
          ssd1306_WriteString("ON ", Font_7x10, White);
      }

      if (!is_idle) {
          if (current_mode == 0) {
              uint8_t x_cursor = 77 - (current_multiplier_state * 11);
              for(int i = 0; i <= 10; i++) {
                  ssd1306_DrawPixel(x_cursor + i, 30, White);
                  ssd1306_DrawPixel(x_cursor + i, 31, White);
              }
          } else {
              // Znacznie czystsze podejście - pozycje X w małej tablicy!
              const uint8_t cursor_pos[3] = {53, 31, 20};
              uint8_t x_cursor = cursor_pos[current_duty_step];
              for(int i = 0; i <= 10; i++) {
                  ssd1306_DrawPixel(x_cursor + i, 62, White);
                  ssd1306_DrawPixel(x_cursor + i, 63, White);
              }
          }
      }
      ssd1306_UpdateScreen();
  }
  // ==========================================
  // 4. LOGIKA DIODY RGB
  // ==========================================
  if (!output_enabled) {
      Set_LED(1, 0, 0);
  } else if (is_idle) {
      Set_LED(0, (HAL_GetTick() % 1000 < 100) ? 1 : 0, 0);
  } else {
      Set_LED(0, 0, 1);
  }
  }

}
  /* USER CODE END 3 */

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1|RCC_PERIPHCLK_TIM1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  PeriphClkInit.Tim1ClockSelection = RCC_TIM1CLK_HCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x0010020A;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SDATA_GPIO_Port, SDATA_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SCLK_GPIO_Port, SCLK_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, CS_DAC_Pin|DDS_FSYNC_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pins : SDATA_Pin SCLK_Pin */
  GPIO_InitStruct.Pin = SDATA_Pin|SCLK_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : CS_DAC_Pin DDS_FSYNC_Pin */
  GPIO_InitStruct.Pin = CS_DAC_Pin|DDS_FSYNC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PC8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA10 PA11 PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void AD9833_SetFrequency(uint32_t frequency)
{
    uint32_t freq_reg = (uint32_t)(((uint64_t)frequency * 268435456ULL) / 25000000ULL);
    uint16_t LSB = (freq_reg & 0x3FFF) | 0x4000;
    uint16_t MSB = ((freq_reg >> 14) & 0x3FFF) | 0x4000;

    AD9833_Write(0x2000);
    AD9833_Write(LSB);
    AD9833_Write(MSB);
}
void AD9833_Write(uint16_t data)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
    for (int i = 0; i < 16; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, (data & 0x8000) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
        data <<= 1;
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    }
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);
}
void MCP4921_Write(uint16_t dac_value)
{
    uint16_t data_to_send = 0x3000 | (dac_value & 0x0FFF);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);

    for (int i = 0; i < 16; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, (data_to_send & 0x8000) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
        data_to_send <<= 1;
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    }
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
}
void Set_Duty_Cycle(float percent)
{
    if (output_enabled == 0) {
        MCP4921_Write(4095);
        return;
    }

    if (percent < 0.1f) percent = 0.1f;
    if (percent > 99.9f) percent = 99.9f;

    // KROK 1: Lokalizacja na OSI CZĘSTOTLIWOŚCI

    int f_idx = 0;
    float f_ratio = 0.0f;

    if (current_frequency <= freq_points[0]) {
        f_idx = 0;
        f_ratio = 0.0f;
    } else if (current_frequency >= freq_points[5]) {
        f_idx = 4;
        f_ratio = 1.0f;
    } else {

    	for (int i = 0; i < 5; i++) {
    	    if (current_frequency < freq_points[i+1]) {
    	        f_idx = i;
    	        f_ratio = (float)(current_frequency - freq_points[i]) / (freq_points[i+1] - freq_points[i]);
    	        break;
    	    }
    	}
    }

    // KROK 2: Lokalizacja na OSI WYPEŁNIENIA

    float d_float = percent / 5.0f;
    int d_idx = (int)d_float;
    if (d_idx > 19) d_idx = 19;

    float d_ratio = d_float - (float)d_idx;

    // KROK 3: Interpolacja Dwuliniowa

    float v00 = (float)dac_lut[d_idx][f_idx];
    float v01 = (float)dac_lut[d_idx][f_idx + 1];
    float v10 = (float)dac_lut[d_idx + 1][f_idx];
    float v11 = (float)dac_lut[d_idx + 1][f_idx+1];


    float val_gora = v00 + f_ratio * (v01 - v00);
    float val_dol  = v10 + f_ratio * (v11 - v10);

    int32_t dac_val = (int32_t)(val_gora + d_ratio * (val_dol - val_gora));

    if (dac_val > 4095) dac_val = 4095;
    if (dac_val < 0) dac_val = 0;

    MCP4921_Write((uint16_t)dac_val);
}
void Set_LED(uint8_t r, uint8_t g, uint8_t b) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, r ? GPIO_PIN_SET : GPIO_PIN_RESET); // R
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, g ? GPIO_PIN_SET : GPIO_PIN_RESET); // G
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, b ? GPIO_PIN_SET : GPIO_PIN_RESET); // B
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
#ifdef USE_FULL_ASSERT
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
