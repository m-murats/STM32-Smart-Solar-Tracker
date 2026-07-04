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
#include <stdio.h>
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
ADC_HandleTypeDef hadc;
DMA_HandleTypeDef hdma_adc;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
// ADC'den okunan 4 farklı LDR değerini tutacağımız dizi
volatile uint16_t ldr_degerleri[5] = {0}; //volatile diyerek işlemciye aniden değiştirilebileceğini bildiriyoruz.

volatile int ust_isik = 0, alt_isik = 0, sol_isik = 0, sag_isik = 0;
volatile int dikey_fark = 0, yatay_fark = 0;

// Motorların anlık PWM konumları
int pan_pwm = 1500;
int tilt_pwm = 1500;

// Histerezis eşiğimiz. Bu değeri ortamın ışığına göre ileride artırıp azaltabilirsin.
#define TOLERANS 150

// Çalışma modunu ve buton titreşimini kontrol edeceğimiz değişkenler
volatile uint8_t calisma_modu = 0;       // Başlangıçta Mod 0 (Normal)
volatile uint32_t son_buton_basilma = 0; // Butona en son ne zaman basıldığını tutar, ani mod değişimi olmasın diye
char uart_mesaji[150];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM2_Init(void);
static void MX_ADC_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
void Gokyuzu_Taramasi(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define FILTER_SIZE 10 // Son 10 ölçümün ortalamasını alacağız

// Sensörlerin geçmiş değerlerini tutacak hafıza tablosu (4 sensör x 10 okuma)
uint16_t sensor_gecmisi[4][FILTER_SIZE] = {0};
uint8_t kayit_sirasi = 0;

// Motorlara göndereceğimiz ASIL pürüzsüz veriler burada duracak
volatile uint16_t filtrelenmis_degerler[4] = {0};

// Filtreleme işlemini yapan fonksiyonumuz
void Filtreleri_Guncelle(void) {
    for(int i = 0; i < 4; i++) {
        // 1. Yeni okunan ham değeri geçmiş tablosuna ekle
        sensor_gecmisi[i][kayit_sirasi] = ldr_degerleri[i];

        // 2. Tablodaki son 10 değeri topla
        uint32_t toplam = 0;
        for(int j = 0; j < FILTER_SIZE; j++) {
            toplam += sensor_gecmisi[i][j];
        }

        // 3. Toplamı 10'a bölerek ortalamayı bul ve pürüzsüz listeye yaz
        filtrelenmis_degerler[i] = toplam / FILTER_SIZE;
    }

    // 4. Sırayı bir ilerlet, 10 olduysa başa dön (Eski verinin üzerine yazmak için)
    kayit_sirasi++;
    if(kayit_sirasi >= FILTER_SIZE) {
        kayit_sirasi = 0;
    }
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
  MX_DMA_Init();
  MX_TIM2_Init();
  MX_ADC_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  // Timer2'nin 1. ve 2. kanallarından PWM sinyali üretmeyi başlatıyoruz.
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

    // Motorları sistem ilk açıldığında güvenli orta noktaya (90 derece) hizalıyoruz.
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1500);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 1500);

    // İlk parametre hangi ADC'yi kullandığımız, ikinci parametre verilerin yazılacağı dizinin adresi, üçüncü parametre ise kaç veri okunacağı (4 sensör).
    HAL_ADC_Start_DMA(&hadc, (uint32_t*)ldr_degerleri, 5);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  Gokyuzu_Taramasi();

  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  // Saniyede defalarca filtreyi güncelleyerek pürüzsüz veriler elde ediyoruz
	  	Filtreleri_Guncelle();

	  	// 0:Sol-Üst, 1:Sağ-Üst, 2:Sol-Alt, 3:Sağ-Alt
	  		ust_isik = (filtrelenmis_degerler[0] + filtrelenmis_degerler[1]) / 2;
	  	    alt_isik = (filtrelenmis_degerler[2] + filtrelenmis_degerler[3]) / 2; // Toplama işlemi olduğu için 2 ve 3'ün sırası burada fark etmez

	  	    // Düzeltme! pinler yanlış bağlandığından böyle yapıldı.
	  	    sol_isik = (filtrelenmis_degerler[0] + filtrelenmis_degerler[3]) / 2;
	  	    sag_isik = (filtrelenmis_degerler[1] + filtrelenmis_degerler[2]) / 2;

	  	    dikey_fark = ust_isik - alt_isik;
	  	    yatay_fark = sol_isik - sag_isik;

	  	  // çalışma modları ayarlanması
	  	      uint8_t hiz = 2;         // Motor dönüş hızı
	  	      uint8_t yatay_aktif = 1; // 1: Eksen açık, 0: Eksen kilitli
	  	      uint8_t dikey_aktif = 1;

	  	      switch (calisma_modu) {
	  	          case 0: // Mod 0 (Normal): Orta hızda her iki yöne takip [cite: 19]
	  	              hiz = 2; yatay_aktif = 1; dikey_aktif = 1; break;
	  	          case 1: // Mod 1 (Agresif Takip): Hızlı ama hedefi kaçırmayacak kadar dengeli
	  	                    hiz = 4; yatay_aktif = 1; dikey_aktif = 1; break;
	  	          case 2: // Mod 2 (Sadece Yatay Takip): Dikey eksen kilitlenir [cite: 21]
	  	              hiz = 2; yatay_aktif = 1; dikey_aktif = 0; break;
	  	          case 3: // Mod 3 (Sadece Dikey Takip): Yatay eksen kilitlenir [cite: 22]
	  	              hiz = 2; yatay_aktif = 0; dikey_aktif = 1; break;
	  	          case 4: // Mod 4 (Eko Takip): Çok yavaş ve kademeli hareket [cite: 23]
	  	              hiz = 1; yatay_aktif = 1; dikey_aktif = 1; break;
	  	      }

	  	      // yatay hareketi
	  	      if (yatay_aktif == 1) {
	  	          if (yatay_fark > TOLERANS) {
	  	              pan_pwm += hiz;
	  	          }
	  	          else if (yatay_fark < -TOLERANS) {
	  	              pan_pwm -= hiz;
	  	          }
	  	      }

	  	      // dikey hareket
	  	      if (dikey_aktif == 1) {
	  	          if (dikey_fark > TOLERANS) {
	  	              tilt_pwm += hiz;
	  	          }
	  	          else if (dikey_fark < -TOLERANS) {
	  	              tilt_pwm -= hiz;
	  	          }
	  	      }

	  	      // yazılımsal sınır kontrolleri - dişli takılma önleyici
	  	    if (pan_pwm > 2000) pan_pwm = 2000;
	  	        if (pan_pwm < 1000) pan_pwm = 1000;

	  	        if (tilt_pwm > 2000) tilt_pwm = 2000;
	  	        if (tilt_pwm < 1000) tilt_pwm = 1000;

	  	      // motorlara yeni konumu gönder
	  	      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pan_pwm);
	  	      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, tilt_pwm);


	  	HAL_Delay(10);

	  		//telemetri gönderme kısmı
	  	    static int uart_sayac = 0;
	  	    uart_sayac++;

	  	  // Her 50 turda bir (500ms) veriyi gönder
	  	      if (uart_sayac >= 50) {

	  	          // Voltajı bulup 1000 ile çarparak doğrudan milivolt (mV) elde ediyoruz
	  	          int panel_mv = (int)((ldr_degerleri[4] * 3.3 / 4095.0) * 2.0 * 1000.0);

	  	          int mesaj_uzunlugu = sprintf(uart_mesaji, "Mod: %d | Pan: %d | Tilt: %d | LDR: %d, %d | Panel: %d mV\r\n",
	  	                                       calisma_modu, pan_pwm, tilt_pwm,
	  	                                       filtrelenmis_degerler[0], filtrelenmis_degerler[1], panel_mv);


	  	          HAL_UART_Transmit(&huart1, (uint8_t*)uart_mesaji, mesaj_uzunlugu, 100);

	  	          uart_sayac = 0;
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI14;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI14State = RCC_HSI14_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.HSI14CalibrationValue = 16;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL12;
  RCC_OscInitStruct.PLL.PREDIV = RCC_PREDIV_DIV1;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC_Init(void)
{

  /* USER CODE BEGIN ADC_Init 0 */

  /* USER CODE END ADC_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC_Init 1 */

  /* USER CODE END ADC_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc.Instance = ADC1;
  hadc.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc.Init.Resolution = ADC_RESOLUTION_12B;
  hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc.Init.ScanConvMode = ADC_SCAN_DIRECTION_FORWARD;
  hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc.Init.LowPowerAutoWait = DISABLE;
  hadc.Init.LowPowerAutoPowerOff = DISABLE;
  hadc.Init.ContinuousConvMode = ENABLE;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.DMAContinuousRequests = ENABLE;
  hadc.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  if (HAL_ADC_Init(&hadc) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel to be converted.
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
  sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel to be converted.
  */
  sConfig.Channel = ADC_CHANNEL_3;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel to be converted.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel to be converted.
  */
  sConfig.Channel = ADC_CHANNEL_5;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel to be converted.
  */
  sConfig.Channel = ADC_CHANNEL_7;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC_Init 2 */

  /* USER CODE END ADC_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 47;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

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
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin : PA6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
// mod butonu basınca çalışır
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_6) // Zil bizim butonumuzdan mı geldi?
    {
        uint32_t su_an = HAL_GetTick();

        // Titreşim engelleme: İki basış arası en az 300ms olmalı
        if (su_an - son_buton_basilma > 300)
        {
            calisma_modu++; // Modu bir artır

            if (calisma_modu > 4) { // 4. modu geçerse başa (Mod 0'a) sar
                calisma_modu = 0;
            }

            son_buton_basilma = su_an; // Saati kaydet
        }
    }
}

void Gokyuzu_Taramasi(void)
{
    uint16_t max_voltaj_adc = 0;
    int en_iyi_pan = 1500;
    int en_iyi_tilt = 1500;

    // başlangıçta motorları güvenli orta noktaya al ve mekaniğin oturması için yarım saniye bekle
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1500);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 1500);
    HAL_Delay(500);

    // yatay eksen taraması
    // Sınırlarımız dahilinde (1000-2000) 20'şer adımlarla yatay ekseni süpürüyoruz
    for (int p = 1000; p <= 2000; p += 20)
    {
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, p);
        HAL_Delay(40); // Motorun fiziksel olarak oraya dönmesi ve ADC'nin taze veri okuması için bekleme süresi

        // Eğer bu açıda güneş panelinden gelen voltaj (ADC değeri) eski rekoru kırdıysa
        if (ldr_degerleri[4] > max_voltaj_adc)
        {
            max_voltaj_adc = ldr_degerleri[4]; // yeni rekoru kaydet
            en_iyi_pan = p;                    // en iyi açıyı hafızaya al
        }
    }
    // yatayda en yüksek verim alınan noktaya geri dön ve konumlan
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, en_iyi_pan);
    HAL_Delay(500);

    // dikey taraması
    max_voltaj_adc = 0; // dikey rekoru için sayacı sıfırla

    for (int t = 1000; t <= 2000; t += 20)
    {
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, t);
        HAL_Delay(40);

        if (ldr_degerleri[4] > max_voltaj_adc)
        {
            max_voltaj_adc = ldr_degerleri[4];
            en_iyi_tilt = t;
        }
    }
    // dikeyde de en iyi noktaya konumlan
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, en_iyi_tilt);
    HAL_Delay(500);

    // bulduğumuz bu koordinatları ana döngüye devrediyoruz
    pan_pwm = en_iyi_pan;
    tilt_pwm = en_iyi_tilt;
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
