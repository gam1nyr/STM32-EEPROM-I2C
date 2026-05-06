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
#include "string.h"   // данная библиотека используется для определения длины строки и очистки буфера
#include "EEPROM.h"   // библиотека для взаимодействия с памятью EEPROM
#include "stdio.h"    // данная библиотека используется для парсинга входной строки и преобразования чисел в строку
#include "stdbool.h"  // библиотека для булевых операций 
/* USER CODE END Includes */

/* USER CODE BEGIN PD */
#define MAX_BUFFER_SIZE 128     // максимальный буфер uart
#define EEPROM_PAGE_MAX   511   // максимальное число страниц в EEPROM
#define EEPROM_OFFSET_MAX 63    // максимальное количество байт в странице
#define EEPROM_VALUE_MAX  255   // максимальное число которое можно записать в 1 байт
#define ANSI_COLOR_RED     "\033[31m"  // ansi кодировка красного цвета
#define ANSI_COLOR_GREEN   "\033[32m"  // ansi кодировка зеленого цвета
#define ANSI_COLOR_RESET   "\033[0m"   // ansi кодировка дефолтного цвета
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
char txBuffer[MAX_BUFFER_SIZE]; // буфер где хранится входная строка с uart
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// функция для отправки строки по uart--------------------------------------------------------
void UART_SendString(char *str) {
	// передаем строку через UART1, длина строки вычисляется через strlen, ждем завершения передачи
  HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
}

// функция для чтения строки по uart----------------------------------------------------------
void UART_ReadString(char *buffer, uint16_t maxSize) {
  uint16_t i = 0;  // счетчик символов в буфере
  char c;          // переменная для хранения текущего принятого символа
  // читаем посимвольно, пока не достигнем макс. размера или не получим конец строки
  while (i < maxSize - 1) {
    // пытаемся принять 1 байт с таймаутом HAL_MAX_DELAY
    HAL_StatusTypeDef status = HAL_UART_Receive(&huart1, (uint8_t*)&c, 1, HAL_MAX_DELAY);
    if (status != HAL_OK) {  // если ошибка приема - завершаем строку и выходим
      buffer[i] = '\0';
      return;  
    }
    if (c == '\r' || c == '\n') {  // если получен символ конца строки - выходим из цикла
      break;
    }
    buffer[i++] = c;  // сохраняем символ в буфер и увеличиваем счетчик
  }
  buffer[i] = '\0';  // добавляем нуль-терминатор в конец строки
}

// функция для отправки сообщения об ошибке красного цвета-------------------------------------------------------
void PrintError(const char* message) {
  UART_SendString(ANSI_COLOR_RED);           // включаем красный цвет
  UART_SendString((char*)message);           // отправляем текст ошибки
  UART_SendString(ANSI_COLOR_RESET "\r\n");  // сбрасываем цвет и добавляем перенос строки
}

// функция для валидации значений страниц и смещения-------------------------------------------------------
bool ErrorPageOffset(int page, int offset) {
  // проверяем, что номер страницы в допустимом диапазоне 0-511
  if (page < 0 || page > EEPROM_PAGE_MAX) {
    PrintError("Номер страницы должен находиться в пределах: 0-511");  // выводим ошибку
    return false;  // возвращаем false - параметр неверный
  }
  // проверяем, что смещение (номер байта) в допустимом диапазоне 0-63
  if (offset < 0 || offset > EEPROM_OFFSET_MAX) {
    PrintError("Номер байта должен находиться в пределах: 0-63");  // выводим ошибку
    return false;  // возвращаем false - параметр неверный
  }
  return true;  // все параметры валидны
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
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
// отправка инструкции для пользователя-------------------------------------------------------
	UART_SendString(
   "\r\n"
   "┌─────────────────────────────────────────┐\r\n"
   "│         ИНСТРУКЦИЯ ПО КОМАНДАМ          │\r\n"
   "├───────────┬─────────────────────────────┤\r\n"
   "│  w p o v  │ запись числа                │\r\n"
   "│  r p o    │ чтение одного байта         │\r\n"
   "│  g p      │ чтение всей страницы        │\r\n"
	 "│  e        │ стирание всей памяти        │\r\n"
   "├───────────┴─────────────────────────────┤\r\n"
   "│  p - страница (0-511)                   │\r\n"
   "│  o - номер байта (0-63)                 │\r\n"
   "│  v - значение (0-255)                   │\r\n"
   "└─────────────────────────────────────────┘\r\n"
   "\r\n"
	);
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {  // бесконечный цикл главной программы
		memset(txBuffer, 0, sizeof(txBuffer));  // очищаем буфер приема, заполняем нулями
    UART_ReadString(txBuffer, MAX_BUFFER_SIZE);  // читаем команду пользователя из UART
    UART_SendString("\r\n");  // добавляем перенос строки для красивого вывода ответа

    // блок записи числа в EEPROM-----------------------------------------------------------------------------------------------------------
    if (txBuffer[0] == 'w' || txBuffer[0] == 'W') {  // проверяем первый символ - команда записи
			int page, offset, value;  // объявляем переменные: страница, смещение, записываемое значение
        // парсим строку: пропускаем первый символ (%*c), читаем три целых числа
				if (sscanf(txBuffer, "%*c %d %d %d", &page, &offset, &value) == 3) {  // если успешно прочитали 3 значения
          uint8_t write_byte = (uint8_t)value;  // преобразуем значение в 8-битный тип для записи
          if(ErrorPageOffset(page, offset)) {   // проверяем валидность страницы и смещения
						if (value >= 0 && value <= EEPROM_VALUE_MAX) {  // проверяем диапазон значения 0-255
							EEPROM_Write(page, offset, &write_byte, 1);  // записываем 1 байт в EEPROM по адресу (страница, смещение)
							UART_SendString(ANSI_COLOR_GREEN "Записано" ANSI_COLOR_RESET "\r\n");  // выводим успешное сообщение зеленым
            } else PrintError("Число должно находиться в пределах: 0-255");  // ошибка: значение вне диапазона
          }   
        } else PrintError("Неправильный формат команды!\r\n");  // ошибка парсинга: не хватает аргументов
    }
//-----------------------------------------------------------------------------------------------------------
    // Чтение 1 байта страницы
    else if (txBuffer[0] == 'r' || txBuffer[0] == 'R') {  // проверяем команду чтения одного байта
      int page, offset;  // переменные для страницы и смещения
      // парсим строку: пропускаем команду, читаем два целых числа
      if (sscanf(txBuffer, "%*c %d %d", &page, &offset) == 2) {  // если прочитали 2 значения
        if(ErrorPageOffset(page, offset)) {  // проверяем валидность адреса
            uint8_t read_byte;  // переменная для принятого байта
            EEPROM_Read(page, offset, &read_byte, 1);  // читаем 1 байт из EEPROM
            char output[16];  // буфер для формирования ответной строки
            snprintf(output, sizeof(output), "%d\r\n", read_byte);  // преобразуем число в строку
            UART_SendString(output);  // отправляем результат пользователю
        } 
      } else PrintError("Неправильный формат команды!");  // ошибка: неверное количество аргументов
    }
//-----------------------------------------------------------------------------------------------------------			
    // Чтение всей страницы
    else if (txBuffer[0] == 'g' || txBuffer[0] == 'G') {  // проверяем команду чтения страницы
      int page;  // переменная для номера страницы
        // парсим строку: пропускаем команду, читаем номер страницы
      if (sscanf(txBuffer, "%*c %d", &page) == 1) {  // если прочитали 1 значение
				if (page >= 0 && page <= EEPROM_PAGE_MAX) {  // проверяем диапазон страницы
					uint8_t read_byte;  // переменная для читаемого байта
          char output[32];  // буфер для форматирования вывода
          // перебираем все смещения в странице (0..63)
          for (int i = 0; i <= EEPROM_OFFSET_MAX; i++) {
						EEPROM_Read(page, i, &read_byte, 1);  // читаем байт по текущему смещению
							// выводим только записанные значения (255 - значение по умолчанию после стирания)
              if (read_byte != 255){
								snprintf(output, sizeof(output), "%d %d\r\n", i, read_byte);  // форматируем: "смещение значение"
                UART_SendString(output);  // отправляем строку в терминал
              }
          }
        } else PrintError("Номер страницы должен находиться в пределах: 0-511");  // ошибка: страница вне диапазона
      } else PrintError("Неправильный формат команды!");  // ошибка парсинга
    }
//-----------------------------------------------------------------------------------------------------------			
    // Стирание всей памяти
    else if (txBuffer[0] == 'e' || txBuffer[0] == 'E'){  // проверяем команду полного стирания
      UART_SendString("Вы уверены, что хотите стереть всю память? (y/n)\n\r");  // запрашиваем подтверждение
      UART_ReadString(txBuffer, MAX_BUFFER_SIZE);  // читаем ответ пользователя
      if (txBuffer[0] == 'y' || txBuffer[0] == 'Y'){  // если подтвердил
				// перебираем все страницы EEPROM (0..510)
        for (uint16_t page = 0; page < EEPROM_PAGE_MAX; page++) {   
					EEPROM_PageErase(page);  // стираем текущую страницу
          // каждые 32 страницы выводим прогресс
          if (page % 32 == 0) {
						char msg[32];  // буфер для сообщения о прогрессе
            snprintf(msg, sizeof(msg), "Стерто: %d/512\r\n", page+32);  // форматируем строку прогресса
            UART_SendString(msg);  // выводим прогресс в терминал
          }
        }
      } else PrintError("\n\rОтменено\r");  // если пользователь отменил операцию
    } else PrintError("Неправильный формат команды!");  // команда не распознана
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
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
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
