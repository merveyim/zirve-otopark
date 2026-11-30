/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body (Fixed Version)
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "usb_host.h"
#include <stdio.h>
#include <string.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
I2S_HandleTypeDef hi2s3;
SPI_HandleTypeDef hspi1;
TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */
// sensörün değişkenleri
volatile uint32_t sensor_start_time[4] = {0};
volatile float distances[4] = {0};

#define LCD_ADDR (0x27 << 1) //LCD adresi
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2S3_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM4_Init(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */
void LCD_Init(void);
void LCD_String(char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Command(uint8_t cmd);
void LCD_Send_Data(uint8_t data);
void LCD_Send_Cmd(uint8_t cmd);
void LCD_Write_Nibble(uint8_t nibble, uint8_t rs);

void Servo_Control(uint8_t angle);
void Trigger_Sensor(uint8_t sensor_index);
void delay_us(uint16_t us);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void Trigger_Sensor(uint8_t sensor_index)
{
    GPIO_TypeDef* port = GPIOD;
    uint16_t pin = 0;

    switch(sensor_index) {
        case 0: pin = GPIO_PIN_0; break; // TRIG1 (Kapi)
        case 1: pin = GPIO_PIN_1; break; // TRIG2 (P1)
        case 2: pin = GPIO_PIN_2; break; // TRIG3 (P2)
        case 3: pin = GPIO_PIN_3; break; // TRIG4 (P3)
    }

    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    delay_us(10);
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
}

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
  MX_I2S3_Init();
  MX_SPI1_Init();
  MX_USB_HOST_Init();
  MX_TIM1_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start(&htim1); // sayaç
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1); // servo

  // Ekran başlangıcında
  LCD_Init();
  LCD_SetCursor(0, 0);
  LCD_String("ZIRVE OTOPARK");
  LCD_SetCursor(1, 0);
  LCD_String("HOS GELDINIZ");
  HAL_Delay(2000);
  LCD_Command(0x01); // Temizlemek için

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
        Trigger_Sensor(0); // Bariyer
        HAL_Delay(60);

        Trigger_Sensor(1); // Park1
        HAL_Delay(60);

        Trigger_Sensor(2); // Park2
        HAL_Delay(60);

        Trigger_Sensor(3); // Park3
        HAL_Delay(60);


                int dolu_sayisi = 0;
                int bos_sayisi = 0;

                // P1 Kontrol
                char s1;
                if (distances[1] > 0 && distances[1] < 10) { s1 = 'D'; dolu_sayisi++; }
                else { s1 = 'B'; }

                // P2 Kontrol
                char s2;
                if (distances[2] > 0 && distances[2] < 10) { s2 = 'D'; dolu_sayisi++; }
                else { s2 = 'B'; }

                // P3 Kontrol
                char s3;
                if (distances[3] > 0 && distances[3] < 10) { s3 = 'D'; dolu_sayisi++; }
                else { s3 = 'B'; }

                // Toplam 3 park yeri var
                bos_sayisi = 3 - dolu_sayisi;

                // 3. Bariyer ve Ekran Senaryosu
                float kapi_mesafe = distances[0];
                char buffer[17]; // LCD tamponu

                // bariyerde arac varsa
                if (kapi_mesafe > 2 && kapi_mesafe < 15)
                {
                    // Eğer boş yer varsa -> GECIS ONAY
                    if (bos_sayisi > 0)
                    {
                        LCD_SetCursor(0, 0);
                        LCD_String(" GECIS YAPINIZ! ");
                        LCD_SetCursor(1, 0);
                        LCD_String("                "); // Alt satiri temizle
                        Servo_Control(90); // Kapiyi AC
                    }
                    // Eğer yer yoksa -> OTOPARK DOLU
                    else
                    {
                        LCD_SetCursor(0, 0);
                        LCD_String(" OTOPARK DOLU!  ");
                        LCD_SetCursor(1, 0);
                        LCD_String("                "); // Alt satiri temizle
                        Servo_Control(0); // Kapiyi KAPAT (Güvenlik icin acma)
                    }
                }
                // --- SENARYO B: KAPIDA ARAC YOK (GENEL DURUM) ---
                else
                {
                    Servo_Control(0); // Kapiyi KAPAT

                    // Ust Satir: P1:B P2:D P3:B
                    sprintf(buffer, "P1:%c P2:%c P3:%c ", s1, s2, s3);
                    LCD_SetCursor(0, 0);
                    LCD_String(buffer);

                    // Alt Satir: BOS:2 DOLU:1
                    sprintf(buffer, "BOS:%d DOLU:%d    ", bos_sayisi, dolu_sayisi);
                    LCD_SetCursor(1, 0);
                    LCD_String(buffer);
                }

                MX_USB_HOST_Process();
          }
          /* USER CODE END WHILE */
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  HAL_RCC_OscConfig(&RCC_OscInitStruct);
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5);
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  HAL_I2C_Init(&hi2c1);
}

/**
  * @brief I2S3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2S3_Init(void)
{
  hi2s3.Instance = SPI3;
  hi2s3.Init.Mode = I2S_MODE_MASTER_TX;
  hi2s3.Init.Standard = I2S_STANDARD_PHILIPS;
  hi2s3.Init.DataFormat = I2S_DATAFORMAT_16B;
  hi2s3.Init.MCLKOutput = I2S_MCLKOUTPUT_ENABLE;
  hi2s3.Init.AudioFreq = I2S_AUDIOFREQ_96K;
  hi2s3.Init.CPOL = I2S_CPOL_LOW;
  hi2s3.Init.ClockSource = I2S_CLOCK_PLL;
  hi2s3.Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;
  if (HAL_I2S_Init(&hi2s3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 167;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  HAL_TIM_Base_Init(&htim1);
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig);
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig);
}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 83;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 19999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  HAL_TIM_Base_Init(&htim4);
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig);
  HAL_TIM_PWM_Init(&htim4);
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig);
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1);
  HAL_TIM_MspPostInit(&htim4);
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE(); // I2C1
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_I2C1_CLK_ENABLE();  // I2C Clock

  // I2C1 Pinleri (PB6, PB9)
  GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  // Trigger Pinleri (Output): PD0, PD1, PD2, PD3
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  // Echo Pinleri (Interrupt): PE11, PE12, PE13, PE14
  GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  // Interrupt Aktif Et
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    uint32_t current_time = __HAL_TIM_GET_COUNTER(&htim1);
    int sensor_id = -1;

    if (GPIO_Pin == GPIO_PIN_11) sensor_id = 0; // Kapi (ECHO1)
    else if (GPIO_Pin == GPIO_PIN_12) sensor_id = 1; // P1 (ECHO2)
    else if (GPIO_Pin == GPIO_PIN_13) sensor_id = 2; // P2 (ECHO3)
    else if (GPIO_Pin == GPIO_PIN_14) sensor_id = 3; // P3 (ECHO4)

    if (sensor_id != -1)
    {
        // 1. Durum: Sinyal YUKSELDI mi? (Yanki basladi)
        if (HAL_GPIO_ReadPin(GPIOE, GPIO_Pin) == GPIO_PIN_SET)
        {
            sensor_start_time[sensor_id] = current_time;
        }
        // 2. Durum: Sinyal DUSTU mu? (Yanki bitti)
        else
        {
            uint32_t diff;

            // Timer tasmasini (overflow) hesaba kat
            if (current_time >= sensor_start_time[sensor_id])
                diff = current_time - sensor_start_time[sensor_id];
            else
                diff = (0xFFFF - sensor_start_time[sensor_id]) + current_time;

            // Mesafeyi hesapla (us / 58 = cm)
            float dist = (float)diff / 58.0f;

            // Filtreleme: 400cm ustu veya 0 hatalidir
            if (dist < 400 && dist > 0) {
                 distances[sensor_id] = dist;
            }
        }
    }
}

// --- YARDIMCI FONKSIYONLAR ---
void delay_us(uint16_t us) {
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    while (__HAL_TIM_GET_COUNTER(&htim1) < us);
}

void Servo_Control(uint8_t angle) {
    // TIM4 Period 20000 (20ms). Pulse 1000-2000 arasi olmali.
    uint32_t pulse = 1000 + (angle * 11);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, pulse);
}

// LCD Fonksiyonlari (I2C1 Uzerinden)
void LCD_Write_Nibble(uint8_t nibble, uint8_t rs) {
    uint8_t data = nibble << 4;
    data |= rs; data |= 0x08; data |= 0x04;
    HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, &data, 1, 10);
    HAL_Delay(1);
    data &= ~0x04;
    HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, &data, 1, 10);
}
void LCD_Send_Cmd(uint8_t cmd) { LCD_Write_Nibble(cmd >> 4, 0); LCD_Write_Nibble(cmd & 0x0F, 0); }
void LCD_Send_Data(uint8_t data) { LCD_Write_Nibble(data >> 4, 1); LCD_Write_Nibble(data & 0x0F, 1); }
void LCD_Init(void) {
    HAL_Delay(50);
    LCD_Write_Nibble(0x03, 0); HAL_Delay(5);
    LCD_Write_Nibble(0x03, 0); HAL_Delay(1);
    LCD_Write_Nibble(0x03, 0); HAL_Delay(1);
    LCD_Write_Nibble(0x02, 0);
    LCD_Send_Cmd(0x28); LCD_Send_Cmd(0x0C); LCD_Send_Cmd(0x06); LCD_Send_Cmd(0x01);
    HAL_Delay(2);
}
void LCD_String(char *str) { while(*str) LCD_Send_Data(*str++); }
void LCD_SetCursor(uint8_t row, uint8_t col) { LCD_Send_Cmd((row == 0) ? (0x80 + col) : (0xC0 + col)); }
void LCD_Command(uint8_t cmd) { LCD_Send_Cmd(cmd); }

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1) { }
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
