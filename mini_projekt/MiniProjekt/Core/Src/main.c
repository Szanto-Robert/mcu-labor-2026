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
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BTN_PRESSED_LEVEL   GPIO_PIN_RESET
#define BTN_PULL            ((BTN_PRESSED_LEVEL == GPIO_PIN_RESET) ? GPIO_PULLUP : GPIO_PULLDOWN)

#define DEBOUNCE_MS     20
#define DASH_MS         250
#define CLEAR_MS        1500
#define LETTER_GAP_MS   700
#define WORD_GAP_MS     1800
#define SEQ_MAX         6
#define TEXT_MAX        63

#define Btn_Pin        GPIO_PIN_0
#define Btn_GPIO_Port  GPIOA
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
typedef struct { char ch; const char *code; } MorseEntry;

static const MorseEntry morse_table[] = {
  {'A', ".-"},   {'B', "-..."}, {'C', "-.-."}, {'D', "-.."},  {'E', "."},
  {'F', "..-."}, {'G', "--."},  {'H', "...."}, {'I', ".."},   {'J', ".---"},
  {'K', "-.-"},  {'L', ".-.."}, {'M', "--"},   {'N', "-."},   {'O', "---"},
  {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."},  {'S', "..."},  {'T', "-"},
  {'U', "..-"},  {'V', "...-"}, {'W', ".--"},  {'X', "-..-"}, {'Y', "-.--"},
  {'Z', "--.."},
  {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"}, {'4', "....-"},
  {'5', "....."}, {'6', "-...."}, {'7', "--..."}, {'8', "---.."}, {'9', "----."}
};


static uint8_t  btn_pressed = 0;
static uint8_t  raw_prev    = 0;
static uint32_t raw_tick    = 0;
static uint32_t press_tick  = 0;
static uint32_t release_tick = 0;
static uint8_t  hold_cleared = 0;


static char     seq[SEQ_MAX + 1];
static uint8_t  seq_len = 0;
static uint8_t  seq_overflow = 0;
static char     text[TEXT_MAX + 1];
static uint8_t  text_len = 0;
static uint8_t  word_pending = 0;
static uint8_t  need_redraw = 1;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
static void morse_task(void);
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
  /* USER CODE BEGIN 2 */
  /* Gomb: sima bemenet belso felhuzoval (felulirja a CubeMX beallitast) */
  {
	__HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin  = Btn_Pin;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = BTN_PULL;
    HAL_GPIO_Init(Btn_GPIO_Port, &g);
    HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);   /* megszakitas nem kell, a gombot lekerdezzuk */
  }

  ssd1306_init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	    morse_task();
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, Led_Pin|Buzzer_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : Gomb_Pin */
  GPIO_InitStruct.Pin = Gomb_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(Gomb_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Led_Pin Buzzer_Pin */
  GPIO_InitStruct.Pin = Led_Pin|Buzzer_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* ---- szoveg hozzaadasa (tele eseten a legregebbi karakter kiesik) ---- */
static void add_char(char c)
{
  if (text_len >= TEXT_MAX) {
    memmove(text, text + 1, TEXT_MAX - 1);
    text_len = TEXT_MAX - 1;
  }
  text[text_len++] = c;
  text[text_len] = 0;
}

/* ---- a bevitt jelsorozat betuve alakitasa ---- */
static char decode_seq(void)
{
  if (seq_overflow) return '?';
  seq[seq_len] = 0;
  for (unsigned i = 0; i < sizeof(morse_table) / sizeof(morse_table[0]); i++) {
    if (strcmp(seq, morse_table[i].code) == 0) return morse_table[i].ch;
  }
  return '?';
}

static void clear_all(void)
{
  seq_len = 0;
  seq_overflow = 0;
  text_len = 0;
  text[0] = 0;
  word_pending = 0;
  need_redraw = 1;
}

/* ---- kijelzo ---- */
static void draw(void)
{
  char line[22];

  ssd1306_clear();

  /* felso sor: az eppen bevitt jelek, vagy a cim */
  if (seq_len > 0) {
    seq[seq_len] = 0;
    ssd1306_text_center(0, seq, 2);
  } else {
    ssd1306_text_center(0, "MORSE", 2);
  }

  /* a dekodolt szoveg: 3 sor x 21 karakter */
  for (int r = 0; r < 3; r++) {
    int start = r * 21;
    if (start >= text_len) break;
    int n = text_len - start;
    if (n > 21) n = 21;
    memcpy(line, text + start, n);
    line[n] = 0;
    ssd1306_text(0, 22 + r * 10, line, 1);
  }

  ssd1306_text_center(56, "rovid=. hosszu=-", 1);
  ssd1306_update();
}

/* ---- a fo feladat: gomb figyeles, jelek es betuk felismerese ---- */
static void morse_task(void)
{
  uint32_t now = HAL_GetTick();
  uint8_t raw = (HAL_GPIO_ReadPin(Btn_GPIO_Port, Btn_Pin) == BTN_PRESSED_LEVEL);

  /* pergesmentesites: az allapotnak DEBOUNCE_MS ideig stabilnak kell lennie */
  if (raw != raw_prev) { raw_prev = raw; raw_tick = now; }

  if (raw != btn_pressed && (now - raw_tick) >= DEBOUNCE_MS) {
    btn_pressed = raw;

    if (btn_pressed) {                          /* lenyomas */
      press_tick = raw_tick;
      hold_cleared = 0;
      word_pending = 0;
    } else {                                    /* felengedes */
      release_tick = raw_tick;
      if (!hold_cleared) {
        uint32_t dur = raw_tick - press_tick;
        char sym = (dur < DASH_MS) ? '.' : '-';
        if (seq_len < SEQ_MAX) seq[seq_len++] = sym;
        else seq_overflow = 1;
        need_redraw = 1;
      }
    }
  }

  /* hosszu nyomas (tartva) = az egesz torlese */
  if (btn_pressed && !hold_cleared && (now - press_tick) >= CLEAR_MS) {
    hold_cleared = 1;
    clear_all();
  }
  /* LED es buzzer: csak amig a gomb nyomva van (a torles pillanataban elnemulnak) */
   {
     GPIO_PinState on = (btn_pressed && !hold_cleared) ? GPIO_PIN_SET : GPIO_PIN_RESET;
     HAL_GPIO_WritePin(Led_GPIO_Port, Led_Pin, on);
     HAL_GPIO_WritePin(Buzzer_GPIO_Port, Buzzer_Pin, on);
   }

  /* szunetek figyelese */
  if (!btn_pressed) {
    uint32_t idle = now - release_tick;

    if (seq_len > 0 && idle >= LETTER_GAP_MS) {         /* betu kesz */
      add_char(decode_seq());
      seq_len = 0;
      seq_overflow = 0;
      word_pending = 1;
      need_redraw = 1;
    }
    if (seq_len == 0 && word_pending && idle >= WORD_GAP_MS) {   /* szo vege */
      if (text_len > 0 && text[text_len - 1] != ' ') add_char(' ');
      word_pending = 0;
      need_redraw = 1;
    }
  }

  if (need_redraw) {
    need_redraw = 0;
    draw();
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
