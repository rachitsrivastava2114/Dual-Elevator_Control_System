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
//#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "trcRecorder.h"
#include "task.h"
#include "queue.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
    ELEV_A_CABIN_G,
    ELEV_A_CABIN_F1,
    ELEV_A_CABIN_F2,
    ELEV_A_CABIN_F3,

    ELEV_B_CABIN_G,
    ELEV_B_CABIN_F1,
    ELEV_B_CABIN_F2,
    ELEV_B_CABIN_F3,

    HALL_G_UP,
    HALL_F1_UP,
    HALL_F1_DOWN,
    HALL_F2_UP,
    HALL_F2_DOWN,
    HALL_F3_DOWN

} ButtonID_t;


typedef struct
{
    ButtonID_t buttonID;

} ButtonEvent_t;

typedef enum
{
    DIR_IDLE,
    DIR_UP,
    DIR_DOWN
} Direction_t;


typedef struct
{
    uint8_t currentFloor;
    Direction_t direction;

    uint8_t cabinRequests;
    uint8_t hallUpRequests;
    uint8_t hallDownRequests;

} ElevatorStatus_t;

typedef struct
{
    uint8_t floor;
    Direction_t direction;
    uint8_t isHallCall;

} ElevatorRequest_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Elevator A floor LEDs */
#define ELEV_A_FLOOR_PORT GPIOC
#define ELEV_A_FLOOR_G    GPIO_PIN_0
#define ELEV_A_FLOOR_1    GPIO_PIN_1
#define ELEV_A_FLOOR_2    GPIO_PIN_2
#define ELEV_A_FLOOR_3    GPIO_PIN_3

/* Elevator B floor LEDs */
#define ELEV_B_FLOOR_PORT GPIOB
#define ELEV_B_FLOOR_G    GPIO_PIN_0
#define ELEV_B_FLOOR_1    GPIO_PIN_1
#define ELEV_B_FLOOR_2    GPIO_PIN_2
#define ELEV_B_FLOOR_3    GPIO_PIN_4

volatile uint32_t inputEventCount[14] = {0};
volatile uint32_t inputEventTotal = 0;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* Definitions for defaultTask */
//osThreadId_t defaultTaskHandle;
//const osThreadAttr_t defaultTask_attributes = {
//  .name = "defaultTask",
//  .stack_size = 128 * 4,
//  .priority = (osPriority_t) osPriorityNormal,
//};
/* USER CODE BEGIN PV */
TraceStringHandle_t statusChannel;
TraceStringHandle_t inputChannel;


QueueHandle_t inputQueue;
QueueHandle_t elevatorAQueue;
QueueHandle_t elevatorBQueue;
volatile UBaseType_t inputTaskStackRemaining = 0;
volatile UBaseType_t dispatcherTaskStackRemaining = 0;
volatile UBaseType_t elevatorATaskStackRemaining = 0;
volatile UBaseType_t elevatorBTaskStackRemaining = 0;
volatile UBaseType_t inputQueueCount = 0;
ElevatorStatus_t elevatorAStatus =
{
    .currentFloor = 0,
    .direction = DIR_IDLE,
    .cabinRequests = 0,
    .hallUpRequests = 0,
    .hallDownRequests = 0
};
ElevatorStatus_t elevatorBStatus =
{
    .currentFloor = 0,
    .direction = DIR_IDLE,
    .cabinRequests = 0,
    .hallUpRequests = 0,
    .hallDownRequests = 0
};

typedef enum
{
    ELEVATOR_A,
    ELEVATOR_B
} ElevatorID_t;


volatile uint32_t dispatcherEventCount = 0;
volatile uint32_t elevatorARequestCount = 0;
volatile uint32_t elevatorBRequestCount = 0;

uint16_t elevatorAFloorPins[4] =
{
    ELEV_A_FLOOR_G,
    ELEV_A_FLOOR_1,
    ELEV_A_FLOOR_2,
    ELEV_A_FLOOR_3
};

uint16_t elevatorBFloorPins[4] =
{
    ELEV_B_FLOOR_G,
    ELEV_B_FLOOR_1,
    ELEV_B_FLOOR_2,
    ELEV_B_FLOOR_3
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
void StartDefaultTask(void *argument);


/* USER CODE BEGIN PFP */
// THESE WERE FOR TESTING THE HARDWARE IF IT WAS IN WORKING CONDITION
void LedTestTask(void *argument);
void ButtonTestTask(void *argument);
void LEDTestTask(void *argument);
//MAIN TASKS FOR ELEVATOR
void InputTask(void *argument);
//functions for dispatcher task
BaseType_t getRequestFromButton(ButtonID_t buttonID,ElevatorRequest_t *request);
ElevatorID_t selectElevator(ElevatorRequest_t *request);
uint8_t canServeInCurrentDirection(ElevatorStatus_t *status,ElevatorRequest_t *request);
uint8_t countPendingRequests(uint8_t floorRequests);
void DispatcherTask(void *argument);
void registerElevatorRequest(ElevatorStatus_t *status,ElevatorRequest_t *request);
uint8_t isRequestPending(ElevatorStatus_t *status,ElevatorRequest_t *request);
//functions for elevator a  and b task
void clearElevatorRequest(ElevatorStatus_t *status,ElevatorRequest_t *request);
void ElevatorATask(void *argument);
void ElevatorBTask(void *argument);
void updateElevatorLedFloor(uint8_t floor,GPIO_TypeDef *port,uint16_t floorPins[4]);
void moveElevator(ElevatorStatus_t *status,
                  uint8_t targetFloor,
                  GPIO_TypeDef *upPort,
                  uint16_t upPin,
                  GPIO_TypeDef *downPort,
                  uint16_t downPin,
                  GPIO_TypeDef *floorPort,
                  uint16_t floorPins[4]);
void operateElevatorDoor(GPIO_TypeDef *openPort,
                         uint16_t openPin,
                         GPIO_TypeDef *closedPort,
                         uint16_t closedPin);
uint8_t shouldStopAtFloor(ElevatorStatus_t *status);
void clearRequestsAtCurrentFloor(ElevatorStatus_t *status);
BaseType_t getNextTargetFloor(ElevatorStatus_t *status,
                              uint8_t *targetFloor);

void unregisterElevatorRequest(ElevatorStatus_t *status,
                               ElevatorRequest_t *request);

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
  xTraceInitialize();
  xTraceEnable(TRC_START);
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  updateElevatorLedFloor(elevatorAStatus.currentFloor,
                         ELEV_A_FLOOR_PORT,
                         elevatorAFloorPins);

  updateElevatorLedFloor(elevatorBStatus.currentFloor,
                           ELEV_B_FLOOR_PORT,
                           elevatorBFloorPins);

  /* Initialize Elevator A door as CLOSED */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);

  /* Initialize Elevator A door as CLOSED */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);

  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  BaseType_t taskStatus1,taskStatus2,taskStatus3,taskStatus4;

  // Create queue for button events
  inputQueue = xQueueCreate(20, sizeof(ButtonEvent_t));
  elevatorAQueue = xQueueCreate(10, sizeof(ElevatorRequest_t));
  elevatorBQueue = xQueueCreate(10, sizeof(ElevatorRequest_t));

  if (elevatorAQueue == NULL || elevatorBQueue == NULL)
  {
      Error_Handler();
  }

  if (inputQueue == NULL)
  {
      Error_Handler();
  }

  // Create InputTask
  taskStatus1 = xTaskCreate(
      InputTask,
      "Input_Task",
      128,
      NULL,
      tskIDLE_PRIORITY + 3,
      NULL
  );

  // Create DispatcherTask
  taskStatus2 = xTaskCreate(
      DispatcherTask,
      "Dispatcher_Task",
      128,
      NULL,
      tskIDLE_PRIORITY + 2,
      NULL
  );

  /* Create Elevator A Task */
  taskStatus3 = xTaskCreate(
      ElevatorATask,
      "Elevator_A",
      128,
      NULL,
      tskIDLE_PRIORITY + 1,
      NULL
  );

  /* Create Elevator B Task */
  taskStatus4 = xTaskCreate(
      ElevatorBTask,
      "Elevator_B",
      128,
      NULL,
      tskIDLE_PRIORITY + 1,
      NULL
  );

  if (taskStatus1 != pdPASS)
  {
      Error_Handler();
  }

  if (taskStatus2 != pdPASS)
  {
      Error_Handler();
  }

  if (taskStatus3 != pdPASS)
  {
      Error_Handler();
  }

  if (taskStatus4 != pdPASS)
  {
      Error_Handler();
  }

  vTaskStartScheduler();

  Error_Handler();

  /* USER CODE END 2 */

  /* Init scheduler */
//  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
//  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
//  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, ELEV_A_FLOOR_G_LED_Pin|ELEV_A_FLOOR_1_LED_Pin|ELEV_A_FLOOR_2_LED_Pin|ELEV_A_FLOOR_3_LED_Pin
                          |ELEV_A_MOVING_UP_LED_Pin|ELEV_A_MOVING_DOWN_LED_Pin|ELEV_A_DOOR_OPEN_LED_Pin|ELEV_A_DOOR_CLOSED_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, ELEV_B_FLOOR_G_LED_Pin|ELEV_B_FLOOR_1_LED_Pin|ELEV_B_FLOOR_2_LED_Pin|ELEV_B_FLOOR_3_LED_Pin
                          |ELEV_B_MOVING_UP_LED_Pin|ELEV_B_MOVING_DOWN_LED_Pin|ELEV_B_DOOR_OPEN_LED_Pin|ELEV_B_DOOR_CLOSED_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : ELEV_A_FLOOR_G_LED_Pin ELEV_A_FLOOR_1_LED_Pin ELEV_A_FLOOR_2_LED_Pin ELEV_A_FLOOR_3_LED_Pin
                           ELEV_A_MOVING_UP_LED_Pin ELEV_A_MOVING_DOWN_LED_Pin ELEV_A_DOOR_OPEN_LED_Pin ELEV_A_DOOR_CLOSED_LED_Pin */
  GPIO_InitStruct.Pin = ELEV_A_FLOOR_G_LED_Pin|ELEV_A_FLOOR_1_LED_Pin|ELEV_A_FLOOR_2_LED_Pin|ELEV_A_FLOOR_3_LED_Pin
                          |ELEV_A_MOVING_UP_LED_Pin|ELEV_A_MOVING_DOWN_LED_Pin|ELEV_A_DOOR_OPEN_LED_Pin|ELEV_A_DOOR_CLOSED_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : ELEV_A_CABIN_G_BTN_Pin ELEV_A_CABIN_F1_BTN_Pin ELEV_A_CABIN_F2_BTN_Pin ELEV_A_CABIN_F3_BTN_Pin
                           ELEV_B_CABIN_G_BTN_Pin ELEV_B_CABIN_F1_BTN_Pin ELEV_B_CABIN_F2_BTN_Pin ELEV_B_CABIN_F3_BTN_Pin */
  GPIO_InitStruct.Pin = ELEV_A_CABIN_G_BTN_Pin|ELEV_A_CABIN_F1_BTN_Pin|ELEV_A_CABIN_F2_BTN_Pin|ELEV_A_CABIN_F3_BTN_Pin
                          |ELEV_B_CABIN_G_BTN_Pin|ELEV_B_CABIN_F1_BTN_Pin|ELEV_B_CABIN_F2_BTN_Pin|ELEV_B_CABIN_F3_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : ELEV_B_FLOOR_G_LED_Pin ELEV_B_FLOOR_1_LED_Pin ELEV_B_FLOOR_2_LED_Pin ELEV_B_FLOOR_3_LED_Pin
                           ELEV_B_MOVING_UP_LED_Pin ELEV_B_MOVING_DOWN_LED_Pin ELEV_B_DOOR_OPEN_LED_Pin ELEV_B_DOOR_CLOSED_LED_Pin */
  GPIO_InitStruct.Pin = ELEV_B_FLOOR_G_LED_Pin|ELEV_B_FLOOR_1_LED_Pin|ELEV_B_FLOOR_2_LED_Pin|ELEV_B_FLOOR_3_LED_Pin
                          |ELEV_B_MOVING_UP_LED_Pin|ELEV_B_MOVING_DOWN_LED_Pin|ELEV_B_DOOR_OPEN_LED_Pin|ELEV_B_DOOR_CLOSED_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : HALL_G_UP_BTN_Pin HALL_F1_UP_BTN_Pin HALL_F1_DOWN_BTN_Pin HALL_F2_UP_BTN_Pin
                           HALL_F2_DOWN_BTN_Pin */
  GPIO_InitStruct.Pin = HALL_G_UP_BTN_Pin|HALL_F1_UP_BTN_Pin|HALL_F1_DOWN_BTN_Pin|HALL_F2_UP_BTN_Pin
                          |HALL_F2_DOWN_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : HALL_F3_DOWN_BTN_Pin */
  GPIO_InitStruct.Pin = HALL_F3_DOWN_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(HALL_F3_DOWN_BTN_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void InputTask(void *argument)
{
    (void) argument;

    // GPIO ports for all 14 buttons
    GPIO_TypeDef *buttonPorts[14] =
    {
        GPIOA, GPIOA, GPIOA, GPIOA,
        GPIOA, GPIOA, GPIOA, GPIOA,
        GPIOC, GPIOC, GPIOC, GPIOC,
        GPIOC, GPIOB
    };

    // GPIO pins for all 14 buttons
    uint16_t buttonPins[14] =
    {
        GPIO_PIN_0,
        GPIO_PIN_1,
        GPIO_PIN_4,
        GPIO_PIN_6,

        GPIO_PIN_7,
        GPIO_PIN_8,
        GPIO_PIN_9,
        GPIO_PIN_10,

        GPIO_PIN_8,
        GPIO_PIN_9,
        GPIO_PIN_10,
        GPIO_PIN_11,
        GPIO_PIN_12,

        GPIO_PIN_9
    };

    uint8_t rawState[14] = {0};
    uint8_t stableState[14] = {0};

    TickType_t lastChangeTime[14] = {0};

    const TickType_t scanPeriod = pdMS_TO_TICKS(10);
    const TickType_t debounceTime = pdMS_TO_TICKS(50);

    TickType_t lastWakeTime = xTaskGetTickCount();

    // Initialize button states from actual GPIO readings
    for (uint8_t i = 0; i < 14; i++)
    {
        uint8_t reading =
            (HAL_GPIO_ReadPin(buttonPorts[i],
                              buttonPins[i]) == GPIO_PIN_SET);

        rawState[i] = reading;
        stableState[i] = reading;

        lastChangeTime[i] = xTaskGetTickCount();
    }

    for (;;)
    {
        TickType_t currentTime = xTaskGetTickCount();

        for (uint8_t i = 0; i < 14; i++)
        {
            uint8_t reading =
                (HAL_GPIO_ReadPin(buttonPorts[i],
                                  buttonPins[i]) == GPIO_PIN_SET);

            // Detect raw input change
            if (reading != rawState[i])
            {
                rawState[i] = reading;
                lastChangeTime[i] = currentTime;
            }

            // Check whether input remained stable for 30 ms
            if ((currentTime - lastChangeTime[i]) >= debounceTime)
            {
                if (stableState[i] != rawState[i])
                {
                    stableState[i] = rawState[i];

                    // Generate event only on button press
                    if (stableState[i] == 1)
                    {
                        ButtonEvent_t event;

                        event.buttonID = (ButtonID_t)i;

                        inputEventCount[i]++;
                        inputEventTotal++;

                        // Send event to shared InputQueue
                        if (xQueueSend(inputQueue, &event, 0) == pdPASS)
                        {
                            inputQueueCount = uxQueueMessagesWaiting(inputQueue);
                        }
                    }
                }
            }
        }
        // for checking the use of stack size
        inputTaskStackRemaining = uxTaskGetStackHighWaterMark(NULL);

        vTaskDelayUntil(&lastWakeTime, scanPeriod);
    }
}

BaseType_t getRequestFromButton(ButtonID_t buttonID,
                                ElevatorRequest_t *request)
{
    if (request == NULL)
    {
        return pdFAIL;
    }

    switch (buttonID)
    {
        /* Elevator A cabin calls */

        case ELEV_A_CABIN_G:
            request->floor = 0;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_A_CABIN_F1:
            request->floor = 1;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_A_CABIN_F2:
            request->floor = 2;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_A_CABIN_F3:
            request->floor = 3;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;


        /* Elevator B cabin calls */

        case ELEV_B_CABIN_G:
            request->floor = 0;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_B_CABIN_F1:
            request->floor = 1;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_B_CABIN_F2:
            request->floor = 2;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;

        case ELEV_B_CABIN_F3:
            request->floor = 3;
            request->direction = DIR_IDLE;
            request->isHallCall = 0;
            break;


        /* Hall calls */

        case HALL_G_UP:
            request->floor = 0;
            request->direction = DIR_UP;
            request->isHallCall = 1;
            break;

        case HALL_F1_UP:
            request->floor = 1;
            request->direction = DIR_UP;
            request->isHallCall = 1;
            break;

        case HALL_F1_DOWN:
            request->floor = 1;
            request->direction = DIR_DOWN;
            request->isHallCall = 1;
            break;

        case HALL_F2_UP:
            request->floor = 2;
            request->direction = DIR_UP;
            request->isHallCall = 1;
            break;

        case HALL_F2_DOWN:
            request->floor = 2;
            request->direction = DIR_DOWN;
            request->isHallCall = 1;
            break;

        case HALL_F3_DOWN:
            request->floor = 3;
            request->direction = DIR_DOWN;
            request->isHallCall = 1;
            break;

        default:
            return pdFAIL;
    }

    return pdPASS;
}

uint8_t canServeInCurrentDirection(ElevatorStatus_t *status,
                                   ElevatorRequest_t *request)
{
    if (status == NULL || request == NULL)
    {
        return 0;
    }

    /* Elevator is moving UP */
    if (status->direction == DIR_UP)
    {
        if (request->direction == DIR_UP &&
            request->floor > status->currentFloor)
        {
            return 1;
        }
    }

    /* Elevator is moving DOWN */
    else if (status->direction == DIR_DOWN)
    {
        if (request->direction == DIR_DOWN &&
            request->floor < status->currentFloor)
        {
            return 1;
        }
    }

    return 0;
}

uint8_t countPendingRequests(uint8_t floorRequests)
{
    uint8_t count = 0;

    for (uint8_t i = 0; i < 4; i++)
    {
        if (floorRequests & (1U << i))
        {
            count++;
        }
    }

    return count;
}

void registerElevatorRequest(ElevatorStatus_t *status,
                             ElevatorRequest_t *request)
{
    if (status == NULL || request == NULL)
    {
        return;
    }

    if (request->floor > 3)
    {
        return;
    }

    uint8_t requestBit = (1U << request->floor);

    /* Cabin request */
    if (request->isHallCall == 0)
    {
        status->cabinRequests |= requestBit;
    }

    /* UP hall request */
    else if (request->direction == DIR_UP)
    {
        status->hallUpRequests |= requestBit;
    }

    /* DOWN hall request */
    else if (request->direction == DIR_DOWN)
    {
        status->hallDownRequests |= requestBit;
    }
}

ElevatorID_t selectElevator(ElevatorRequest_t *request)
{
    uint8_t A_canServe;
    uint8_t B_canServe;

    uint8_t A_pending;
    uint8_t B_pending;

    /* Check whether each elevator can serve the request
       in its current direction */

    A_canServe = canServeInCurrentDirection(&elevatorAStatus, request);

    B_canServe = canServeInCurrentDirection(&elevatorBStatus, request);


    /* Count pending requests */

    A_pending =
        countPendingRequests(elevatorAStatus.cabinRequests) +
        countPendingRequests(elevatorAStatus.hallUpRequests) +
        countPendingRequests(elevatorAStatus.hallDownRequests);

    B_pending =
        countPendingRequests(elevatorBStatus.cabinRequests) +
        countPendingRequests(elevatorBStatus.hallUpRequests) +
        countPendingRequests(elevatorBStatus.hallDownRequests);


    /* Case 1: Only Elevator A can serve the request */

    if (A_canServe && !B_canServe)
    {
        return ELEVATOR_A;
    }


    /* Case 2: Only Elevator B can serve the request */

    if (B_canServe && !A_canServe)
    {
        return ELEVATOR_B;
    }


    /* Case 3: Both elevators can serve the request */

    if (A_canServe && B_canServe)
    {
        if (A_pending <= B_pending)
        {
            return ELEVATOR_A;
        }
        else
        {
            return ELEVATOR_B;
        }
    }


    /* Case 4: Neither can serve in current direction.
       Prefer an idle elevator. */

    if (elevatorAStatus.direction == DIR_IDLE &&
        elevatorBStatus.direction != DIR_IDLE)
    {
        return ELEVATOR_A;
    }

    if (elevatorBStatus.direction == DIR_IDLE &&
        elevatorAStatus.direction != DIR_IDLE)
    {
        return ELEVATOR_B;
    }


    /* Case 5: Both idle or equally unsuitable */

    if (A_pending <= B_pending)
    {
        return ELEVATOR_A;
    }

    return ELEVATOR_B;
}

uint8_t isRequestPending(ElevatorStatus_t *status,ElevatorRequest_t *request)
{
    if (status == NULL || request == NULL)
    {
        return 0;
    }

    if (request->floor > 3)
    {
        return 0;
    }

    uint8_t requestBit = (1U << request->floor);

    if (request->isHallCall == 0)
    {
        return (status->cabinRequests & requestBit) != 0;
    }

    else if (request->direction == DIR_UP)
    {
        return (status->hallUpRequests & requestBit) != 0;
    }

    else if (request->direction == DIR_DOWN)
    {
        return (status->hallDownRequests & requestBit) != 0;
    }

    return 0;
}

void clearElevatorRequest(ElevatorStatus_t *status,
                          ElevatorRequest_t *request)
{
    if (status == NULL || request == NULL)
    {
        return;
    }

    if (request->floor > 3)
    {
        return;
    }

    uint8_t requestBit = (1U << request->floor);

    /* Clear cabin request */
    if (request->isHallCall == 0)
    {
        status->cabinRequests &= ~requestBit;
    }

    /* Clear UP hall request */
    else if (request->direction == DIR_UP)
    {
        status->hallUpRequests &= ~requestBit;
    }

    /* Clear DOWN hall request */
    else if (request->direction == DIR_DOWN)
    {
        status->hallDownRequests &= ~requestBit;
    }
}

void DispatcherTask(void *argument)
{
    ButtonEvent_t receivedEvent;
    ElevatorRequest_t request;

    for (;;)
    {
        /* Wait for a button event */
        if (xQueueReceive(inputQueue,&receivedEvent,portMAX_DELAY) == pdPASS)
        {
            /* Convert button event into elevator request */
        	dispatcherEventCount++;
            if (getRequestFromButton(receivedEvent.buttonID,
                                     &request) == pdPASS)
            {
            	/* Cabin call assignment */
            	if (request.isHallCall == 0)
            	{
            	    if (receivedEvent.buttonID >= ELEV_A_CABIN_G &&
            	        receivedEvent.buttonID <= ELEV_A_CABIN_F3)
            	    {
            	        if (!isRequestPending(&elevatorAStatus, &request))
            	        {
            	            if (xQueueSend(elevatorAQueue, &request, 0) == pdPASS)
            	            {
            	                elevatorARequestCount++;

            	                registerElevatorRequest(&elevatorAStatus, &request);
            	            }
            	        }
            	    }
            	    else
            	    {
            	        if (!isRequestPending(&elevatorBStatus, &request))
            	        {
            	            if (xQueueSend(elevatorBQueue, &request, 0) == pdPASS)
            	            {
            	                elevatorBRequestCount++;

            	                registerElevatorRequest(&elevatorBStatus, &request);
            	            }
            	        }
            	    }
            	}
                /* Hall call assignment */
                else
                {
                    ElevatorID_t selectedElevator;

                    selectedElevator = selectElevator(&request);

                    if (selectedElevator == ELEVATOR_A)
                    {
                        if (!isRequestPending(&elevatorAStatus, &request))
                        {
                            if (xQueueSend(elevatorAQueue, &request, 0) == pdPASS)
                            {
                                elevatorARequestCount++;

                                registerElevatorRequest(&elevatorAStatus, &request);
                            }
                        }
                    }
                    else
                    {
                        if (!isRequestPending(&elevatorBStatus, &request))
                        {
                            if (xQueueSend(elevatorBQueue, &request, 0) == pdPASS)
                            {
                                elevatorBRequestCount++;

                                registerElevatorRequest(&elevatorBStatus, &request);
                            }
                        }
                    }
                }
            }
        }
        dispatcherTaskStackRemaining = uxTaskGetStackHighWaterMark(NULL);
    }
}

void updateElevatorLedFloor(uint8_t floor,
                            GPIO_TypeDef *port,
                            uint16_t floorPins[4])
{
    /* Turn OFF all floor LEDs */
    HAL_GPIO_WritePin(port,
                      floorPins[0] | floorPins[1] |
                      floorPins[2] | floorPins[3],
                      GPIO_PIN_RESET);

    /* Turn ON the LED for the current floor */
    if (floor < 4)
    {
        HAL_GPIO_WritePin(port, floorPins[floor], GPIO_PIN_SET);
    }
}

void moveElevator(ElevatorStatus_t *status,
                  uint8_t targetFloor,
                  GPIO_TypeDef *upPort,
                  uint16_t upPin,
                  GPIO_TypeDef *downPort,
                  uint16_t downPin,
                  GPIO_TypeDef *floorPort,
                  uint16_t floorPins[4])
{
    if (targetFloor > 3)
        return;

    /* Moving UP */
    if (targetFloor > status->currentFloor)
    {
        status->direction = DIR_UP;

        HAL_GPIO_WritePin(upPort, upPin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(downPort, downPin, GPIO_PIN_RESET);

        while (status->currentFloor < targetFloor)
        {
            vTaskDelay(pdMS_TO_TICKS(2000));

            status->currentFloor++;

            updateElevatorLedFloor(status->currentFloor,
                                   floorPort,
                                   floorPins);

            /* Check whether a request exists at this floor */
            if (shouldStopAtFloor(status))
            {
                break;
            }
        }
    }

    /* Moving DOWN */
    else if (targetFloor < status->currentFloor)
    {
        status->direction = DIR_DOWN;

        HAL_GPIO_WritePin(upPort, upPin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(downPort, downPin, GPIO_PIN_SET);

        while (status->currentFloor > targetFloor)
        {
            vTaskDelay(pdMS_TO_TICKS(2000));

            status->currentFloor--;

            updateElevatorLedFloor(status->currentFloor,
                                   floorPort,
                                   floorPins);

            /* Check whether a request exists at this floor */
            if (shouldStopAtFloor(status))
            {
                break;
            }
        }
    }

    /* Stop movement */
    HAL_GPIO_WritePin(upPort, upPin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(downPort, downPin, GPIO_PIN_RESET);
}

void operateElevatorDoor(GPIO_TypeDef *openPort,
                         uint16_t openPin,
                         GPIO_TypeDef *closedPort,
                         uint16_t closedPin)
{
    /* Phase 1: Door opening */
    HAL_GPIO_WritePin(openPort, openPin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(closedPort, closedPin, GPIO_PIN_RESET);

    vTaskDelay(pdMS_TO_TICKS(2000));

    /* Phase 2: Boarding / waiting */
    HAL_GPIO_WritePin(openPort, openPin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(closedPort, closedPin, GPIO_PIN_RESET);

    vTaskDelay(pdMS_TO_TICKS(4000));

    /* Phase 3: Door closing */
    HAL_GPIO_WritePin(closedPort, closedPin, GPIO_PIN_SET);

    vTaskDelay(pdMS_TO_TICKS(2000));
}

uint8_t shouldStopAtFloor(ElevatorStatus_t *status)
{
    uint8_t currentFloor = status->currentFloor;
    uint8_t floorBit = (1U << currentFloor);

    /* Check cabin request at current floor */
    if (status->cabinRequests & floorBit)
    {
        return 1;
    }

    /* Elevator moving UP: check UP hall request */
    if (status->direction == DIR_UP)
    {
        if (status->hallUpRequests & floorBit)
        {
            return 1;
        }
    }

    /* At the top floor, serve a DOWN hall call */
    if (currentFloor == 3 &&
        (status->hallDownRequests & floorBit))
    {
        return 1;
    }

    /* At the ground floor, serve an UP hall call */
    if (currentFloor == 0 &&
        (status->hallUpRequests & floorBit))
    {
        return 1;
    }

    /* Elevator moving DOWN: check DOWN hall request */
    else if (status->direction == DIR_DOWN)
    {
        if (status->hallDownRequests & floorBit)
        {
            return 1;
        }
    }

    return 0;
}

void clearRequestsAtCurrentFloor(ElevatorStatus_t *status)
{
    uint8_t floorBit = (1U << status->currentFloor);

    /* Clear cabin request at the current floor */
    status->cabinRequests &= ~floorBit;

    /* Clear UP hall request at the current floor */
    status->hallUpRequests &= ~floorBit;

    /* Clear DOWN hall request at the current floor */
    status->hallDownRequests &= ~floorBit;
}

BaseType_t getNextTargetFloor(ElevatorStatus_t *status,
                              uint8_t *targetFloor)
{
    uint8_t cabin;
    uint8_t hallUp;
    uint8_t hallDown;
    uint8_t pending;

    if (status == NULL || targetFloor == NULL)
    {
        return pdFAIL;
    }

    cabin = status->cabinRequests;
    hallUp = status->hallUpRequests;
    hallDown = status->hallDownRequests;

    pending = cabin | hallUp | hallDown;

    if (pending == 0)
    {
        return pdFAIL;
    }

    /* Elevator moving UP */
    if (status->direction == DIR_UP)
    {
        /* First priority: cabin and UP hall calls ahead */
        for (uint8_t floor = status->currentFloor + 1;
             floor < 4;
             floor++)
        {
            if ((cabin | hallUp) & (1U << floor))
            {
                *targetFloor = floor;
                return pdPASS;
            }
        }

        /* Find highest pending request as turnaround point */
        for (int8_t floor = 3;
             floor > status->currentFloor;
             floor--)
        {
            if (pending & (1U << floor))
            {
                *targetFloor = (uint8_t)floor;
                return pdPASS;
            }
        }
    }

    /* Elevator moving DOWN */
    else if (status->direction == DIR_DOWN)
    {
        /* First priority: cabin and DOWN hall calls below */
        for (int8_t floor = status->currentFloor - 1;
             floor >= 0;
             floor--)
        {
            if ((cabin | hallDown) & (1U << floor))
            {
                *targetFloor = (uint8_t)floor;
                return pdPASS;
            }
        }

        /* Find lowest pending request as turnaround point */
        for (uint8_t floor = 0;
             floor < status->currentFloor;
             floor++)
        {
            if (pending & (1U << floor))
            {
                *targetFloor = floor;
                return pdPASS;
            }
        }
    }

    /* Elevator IDLE */
    else
    {
        for (uint8_t floor = 0; floor < 4; floor++)
        {
            if (pending & (1U << floor))
            {
                *targetFloor = floor;
                return pdPASS;
            }
        }
    }

    return pdFAIL;
}

void ElevatorATask(void *argument)
{
    ElevatorRequest_t request;
    uint8_t targetFloor;

    for (;;)
    {
        /* Wait for a new request notification */
        if (xQueueReceive(elevatorAQueue,
                          &request,
                          portMAX_DELAY) == pdPASS)
        {
            /* Process all currently pending requests */
        	while (getNextTargetFloor(&elevatorAStatus, &targetFloor) == pdPASS)
            {
                /* Move towards the next pending floor */
            	moveElevator(&elevatorAStatus,
            				 targetFloor,
            	             GPIOC, GPIO_PIN_4,
            	             GPIOC, GPIO_PIN_5,
            	             ELEV_A_FLOOR_PORT,
            	             elevatorAFloorPins);

                /* Allow elevator to settle */
                vTaskDelay(pdMS_TO_TICKS(2000));

                /* Operate door */
                operateElevatorDoor(GPIOC, GPIO_PIN_6,
                                    GPIOC, GPIO_PIN_7);

                /* Clear requests served at this floor */
                clearRequestsAtCurrentFloor(&elevatorAStatus);
            }

            /* No more pending requests */
            elevatorAStatus.direction = DIR_IDLE;
        }
        elevatorATaskStackRemaining = uxTaskGetStackHighWaterMark(NULL);
    }
}


void ElevatorBTask(void *argument)
{
    ElevatorRequest_t request;
    uint8_t targetFloor;

    for (;;)
    {
        if (xQueueReceive(elevatorBQueue,
                          &request,
                          portMAX_DELAY) == pdPASS)
        {
            /* Process all pending requests */
            while (getNextTargetFloor(&elevatorBStatus,
                                      &targetFloor) == pdPASS)
            {
                /* Move Elevator B */
                moveElevator(&elevatorBStatus,
                             targetFloor,
                             GPIOB, GPIO_PIN_5,
                             GPIOB, GPIO_PIN_6,
                             ELEV_B_FLOOR_PORT,
                             elevatorBFloorPins);

                /* Allow elevator to settle */
                vTaskDelay(pdMS_TO_TICKS(2000));

                /* Operate Elevator B door */
                operateElevatorDoor(GPIOB, GPIO_PIN_7,
                                    GPIOB, GPIO_PIN_8);

                /* Clear requests served at this floor */
                clearRequestsAtCurrentFloor(&elevatorBStatus);
            }

            /* No more pending requests */
            elevatorBStatus.direction = DIR_IDLE;
        }
        elevatorBTaskStackRemaining = uxTaskGetStackHighWaterMark(NULL);
    }
}








//for hardware testing only
void LedTestTask(void *argument)
{
    (void) argument;

    TickType_t lastWakeTime;
    const TickType_t taskPeriod = pdMS_TO_TICKS(500);

    /* Initialize the reference time */
    lastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        HAL_GPIO_TogglePin(
            ELEV_A_FLOOR_G_LED_GPIO_Port,
            ELEV_A_FLOOR_G_LED_Pin
        );

        vTaskDelayUntil(&lastWakeTime, taskPeriod);
    }
}

void ButtonTestTask(void *argument)
{
    (void) argument;

    for (;;)
    {
        uint8_t buttonPressed = 0;

        // Elevator A cabin buttons
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
        {
            buttonPressed = 1;
        }

        // Elevator B cabin buttons
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_7) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_8) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_9) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET)
        {
            buttonPressed = 1;
        }

        // Hall-call buttons
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_9) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_11) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_12) == GPIO_PIN_SET ||
            HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_SET)
        {
            buttonPressed = 1;
        }

        // Control PC0 LED
        if (buttonPressed)
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
        }
        else
        {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void LEDTestTask(void *argument)
{
    (void) argument;

    static const struct
    {
        GPIO_TypeDef *port;
        uint16_t pin;
    } ledList[] =
    {
        // Elevator A LEDs
        {GPIOC, GPIO_PIN_0},
        {GPIOC, GPIO_PIN_1},
        {GPIOC, GPIO_PIN_2},
        {GPIOC, GPIO_PIN_3},
        {GPIOC, GPIO_PIN_4},
        {GPIOC, GPIO_PIN_5},
        {GPIOC, GPIO_PIN_6},
        {GPIOC, GPIO_PIN_7},

        // Elevator B LEDs
        {GPIOB, GPIO_PIN_0},
        {GPIOB, GPIO_PIN_1},
        {GPIOB, GPIO_PIN_2},
        {GPIOB, GPIO_PIN_4},
        {GPIOB, GPIO_PIN_5},
        {GPIOB, GPIO_PIN_6},
        {GPIOB, GPIO_PIN_7},
        {GPIOB, GPIO_PIN_8}
    };

    const uint32_t ledCount =
        sizeof(ledList) / sizeof(ledList[0]);

    // Initially turn OFF all 16 LEDs
    for (uint32_t i = 0; i < ledCount; i++)
    {
        HAL_GPIO_WritePin(
            ledList[i].port,
            ledList[i].pin,
            GPIO_PIN_RESET
        );
    }

    for (;;)
    {
        for (uint32_t i = 0; i < ledCount; i++)
        {
            // Turn ON current LED
            HAL_GPIO_WritePin(
                ledList[i].port,
                ledList[i].pin,
                GPIO_PIN_SET
            );

            vTaskDelay(pdMS_TO_TICKS(500));

            // Turn OFF current LED
            HAL_GPIO_WritePin(
                ledList[i].port,
                ledList[i].pin,
                GPIO_PIN_RESET
            );

            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}
//till here
void vApplicationStackOverflowHook(
    TaskHandle_t xTask,
    char *pcTaskName
)
{
    (void) xTask;
    (void) pcTaskName;

    taskDISABLE_INTERRUPTS();

    for (;;)
    {
    }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();

    for (;;)
    {
    }
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
//void StartDefaultTask(void *argument)
//{
//  /* USER CODE BEGIN 5 */
//  /* Infinite loop */
//  for(;;)
//  {
//    osDelay(1);
//  }
//  /* USER CODE END 5 */
//}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
