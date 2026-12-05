/**
 * @file    main.h
 * @brief   仅用于本地 arm-none-eabi-gcc 离线静态语法检查的 STM32G4 HAL 最小桩头文件。
 *          在实际 STM32CubeMX + Keil 工程中，请使用 CubeMX 自动生成的真实 Core/Inc/main.h，
 *          不要将 hal_mock/ 目录加入 Keil 工程。
 */
#ifndef __HAL_MOCK_MAIN_H
#define __HAL_MOCK_MAIN_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

typedef enum {
    GPIO_PIN_RESET = 0U,
    GPIO_PIN_SET   = 1U
} GPIO_PinState;

typedef struct {
    volatile uint32_t MODER;
    volatile uint32_t ODR;
    volatile uint32_t IDR;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t ARR;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CNT;
} TIM_TypeDef;

typedef struct {
    volatile uint32_t CR;
    volatile uint32_t DR;
} ADC_TypeDef;

typedef struct {
    volatile uint32_t CR1;
} USART_TypeDef;

typedef struct {
    volatile uint32_t CNDTR;
} DMA_Channel_TypeDef;

typedef struct {
    DMA_Channel_TypeDef *Instance;
} DMA_HandleTypeDef;

typedef enum {
    HAL_TIM_ACTIVE_CHANNEL_1       = 0x01U,
    HAL_TIM_ACTIVE_CHANNEL_2       = 0x02U,
    HAL_TIM_ACTIVE_CHANNEL_3       = 0x04U,
    HAL_TIM_ACTIVE_CHANNEL_4       = 0x08U,
    HAL_TIM_ACTIVE_CHANNEL_CLEARED = 0x00U
} HAL_TIM_ActiveChannel;

typedef struct {
    TIM_TypeDef           *Instance;
    HAL_TIM_ActiveChannel  Channel;
} TIM_HandleTypeDef;

typedef struct {
    ADC_TypeDef *Instance;
} ADC_HandleTypeDef;

typedef struct {
    uint32_t Channel;
    uint32_t Rank;
    uint32_t SamplingTime;
    uint32_t SingleDiff;
    uint32_t OffsetNumber;
    uint32_t Offset;
} ADC_ChannelConfTypeDef;

typedef struct {
    USART_TypeDef     *Instance;
    DMA_HandleTypeDef *hdmarx;
} UART_HandleTypeDef;

typedef struct {
    volatile uint32_t CR;
} RTC_TypeDef;

typedef struct {
    RTC_TypeDef *Instance;
} RTC_HandleTypeDef;

typedef struct {
    uint8_t  Hours;
    uint8_t  Minutes;
    uint8_t  Seconds;
    uint8_t  TimeFormat;
    uint32_t SubSeconds;
    uint32_t SecondFraction;
    uint32_t DayLightSaving;
    uint32_t StoreOperation;
} RTC_TimeTypeDef;

typedef struct {
    uint8_t WeekDay;
    uint8_t Month;
    uint8_t Date;
    uint8_t Year;
} RTC_DateTypeDef;

/* GPIO 端口与引脚宏定义 */
extern GPIO_TypeDef mock_gpioa, mock_gpiob, mock_gpioc, mock_gpiod;
#define GPIOA (&mock_gpioa)
#define GPIOB (&mock_gpiob)
#define GPIOC (&mock_gpioc)
#define GPIOD (&mock_gpiod)

#define GPIO_PIN_0   ((uint16_t)0x0001U)
#define GPIO_PIN_1   ((uint16_t)0x0002U)
#define GPIO_PIN_2   ((uint16_t)0x0004U)
#define GPIO_PIN_4   ((uint16_t)0x0010U)
#define GPIO_PIN_5   ((uint16_t)0x0020U)
#define GPIO_PIN_6   ((uint16_t)0x0040U)
#define GPIO_PIN_7   ((uint16_t)0x0080U)
#define GPIO_PIN_8   ((uint16_t)0x0100U)
#define GPIO_PIN_9   ((uint16_t)0x0200U)
#define GPIO_PIN_10  ((uint16_t)0x0400U)
#define GPIO_PIN_11  ((uint16_t)0x0800U)
#define GPIO_PIN_12  ((uint16_t)0x1000U)
#define GPIO_PIN_13  ((uint16_t)0x2000U)
#define GPIO_PIN_14  ((uint16_t)0x4000U)
#define GPIO_PIN_15  ((uint16_t)0x8000U)
#define GPIO_PIN_All ((uint16_t)0xFFFFU)

/* TIM 实例与通道宏定义 */
extern TIM_TypeDef mock_tim2, mock_tim3, mock_tim16, mock_tim17;
#define TIM2  (&mock_tim2)
#define TIM3  (&mock_tim3)
#define TIM16 (&mock_tim16)
#define TIM17 (&mock_tim17)

#define TIM_CHANNEL_1 ((uint32_t)0x00000000U)
#define TIM_CHANNEL_2 ((uint32_t)0x00000004U)
#define TIM_CHANNEL_3 ((uint32_t)0x00000008U)
#define TIM_CHANNEL_4 ((uint32_t)0x0000000CU)
#define TIM_EVENTSOURCE_UPDATE ((uint32_t)0x00000001U)

/* ADC 通道与参数宏定义 */
#define ADC_CHANNEL_5        ((uint32_t)5U)
#define ADC_CHANNEL_11       ((uint32_t)11U)
#define ADC_CHANNEL_13       ((uint32_t)13U)
#define ADC_CHANNEL_15       ((uint32_t)15U)
#define ADC_CHANNEL_17       ((uint32_t)17U)
#define ADC_REGULAR_RANK_1   ((uint32_t)1U)
#define ADC_SAMPLETIME_24CYCLES_5 ((uint32_t)3U)
#define ADC_SINGLE_ENDED     ((uint32_t)0U)
#define ADC_OFFSET_NONE      ((uint32_t)0U)

/* RTC 参数宏定义 */
#define RTC_FORMAT_BIN          ((uint32_t)0x00000000U)
#define RTC_FORMAT_BCD          ((uint32_t)0x00000001U)
#define RTC_DAYLIGHTSAVING_NONE ((uint32_t)0x00000000U)
#define RTC_STOREOPERATION_RESET ((uint32_t)0x00000000U)
#define RTC_WEEKDAY_MONDAY      ((uint8_t)0x01U)

#define HAL_MAX_DELAY 0xFFFFFFFFU

/* CubeMX 生成的常见全局外设句柄 */
extern ADC_HandleTypeDef  hadc1;
extern ADC_HandleTypeDef  hadc2;
extern TIM_HandleTypeDef  htim2;
extern TIM_HandleTypeDef  htim3;
extern UART_HandleTypeDef huart1;
extern RTC_HandleTypeDef  hrtc;

/* HAL 函数最小声明 */
void              HAL_Init(void);
void              SystemClock_Config(void);
void              MX_GPIO_Init(void);
void              MX_DMA_Init(void);
void              MX_ADC1_Init(void);
void              MX_ADC2_Init(void);
void              MX_TIM2_Init(void);
void              MX_TIM3_Init(void);
void              MX_USART1_UART_Init(void);
void              MX_RTC_Init(void);

uint32_t          HAL_GetTick(void);
void              HAL_Delay(uint32_t Delay);

void              HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState);
GPIO_PinState     HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void              HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *hadc, uint32_t Timeout);
uint32_t          HAL_ADC_GetValue(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *hadc, const ADC_ChannelConfTypeDef *pConfig);

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_PWM_Stop(TIM_HandleTypeDef *htim, uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_IC_Start_IT(TIM_HandleTypeDef *htim, uint32_t Channel);
uint32_t          HAL_TIM_ReadCapturedValue(const TIM_HandleTypeDef *htim, uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_GenerateEvent(TIM_HandleTypeDef *htim, uint32_t EventSource);

#define __HAL_TIM_SET_AUTORELOAD(__HANDLE__, __AUTORELOAD__) ((__HANDLE__)->Instance->ARR = (__AUTORELOAD__))
#define __HAL_TIM_SET_COMPARE(__HANDLE__, __CHANNEL__, __COMPARE__) ((void)(__CHANNEL__), (__HANDLE__)->Instance->CCR1 = (__COMPARE__))
#define __HAL_TIM_SET_COUNTER(__HANDLE__, __COUNTER__) ((__HANDLE__)->Instance->CNT = (__COUNTER__))

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_Receive_DMA(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_DMAStop(UART_HandleTypeDef *huart);
#define __HAL_DMA_GET_COUNTER(__HANDLE__) ((uint16_t)((__HANDLE__)->Instance->CNDTR))

HAL_StatusTypeDef HAL_RTC_SetTime(RTC_HandleTypeDef *hrtc, RTC_TimeTypeDef *sTime, uint32_t Format);
HAL_StatusTypeDef HAL_RTC_GetTime(RTC_HandleTypeDef *hrtc, RTC_TimeTypeDef *sTime, uint32_t Format);
HAL_StatusTypeDef HAL_RTC_SetDate(RTC_HandleTypeDef *hrtc, RTC_DateTypeDef *sDate, uint32_t Format);
HAL_StatusTypeDef HAL_RTC_GetDate(RTC_HandleTypeDef *hrtc, RTC_DateTypeDef *sDate, uint32_t Format);

#ifdef __cplusplus
}
#endif

#endif
