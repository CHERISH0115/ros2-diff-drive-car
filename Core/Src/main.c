#include "main.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"
#include "odometry.h"
#include "microros_transport.h"
#include "robot_params.h"
#include "gps.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <math.h>

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;

static pid_t pid_left, pid_right;
static odom_state_t odom;

typedef struct {
    float linear_x;
    float angular_z;
    uint32_t stamp_ms;
} cmd_vel_t;

static cmd_vel_t g_cmd_vel;
static odom_state_t g_odom;
static SemaphoreHandle_t cmd_vel_mutex;
static SemaphoreHandle_t odom_mutex;

/* micro-ROS needs access to these */
SemaphoreHandle_t *get_cmd_vel_mutex(void) { return &cmd_vel_mutex; }
SemaphoreHandle_t *get_odom_mutex(void) { return &odom_mutex; }
cmd_vel_t *get_cmd_vel(void) { return &g_cmd_vel; }
odom_state_t *get_odom_state(void) { return &g_odom; }

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);

/* Forward declarations for tasks */
void control_task(void *arg);
void status_task(void *arg);
void gps_task(void *arg);
extern void microros_task(void *arg);

static uint8_t uart2_rx_byte;
static uint8_t uart3_rx_byte;

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_TIM2_Init();
    MX_TIM1_Init();
    MX_TIM4_Init();
    MX_TIM3_Init();
    MX_USART2_UART_Init();
    MX_USART3_UART_Init();

    motor_init();
    encoder_init();
    odom_init(&odom);
    odom_init(&g_odom);
    gps_init();
    transport_init();

    pid_init(&pid_left, PID_KP, PID_KI, PID_KD, PID_OUTPUT_MAX, PID_INTEGRAL_MAX);
    pid_init(&pid_right, PID_KP, PID_KI, PID_KD, PID_OUTPUT_MAX, PID_INTEGRAL_MAX);

    cmd_vel_mutex = xSemaphoreCreateMutex();
    odom_mutex = xSemaphoreCreateMutex();

    /* Start UART RX interrupts */
    HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1);
    HAL_UART_Receive_IT(&huart3, &uart3_rx_byte, 1);

    xTaskCreate(control_task, "control", 512, NULL, 4, NULL);
    xTaskCreate(status_task, "status", 256, NULL, 1, NULL);
    xTaskCreate(gps_task, "gps", 512, NULL, 3, NULL);
    xTaskCreate(microros_task, "microros", 4096, NULL, 5, NULL);

    vTaskStartScheduler();

    while (1) {}
}

void control_task(void *arg)
{
    (void)arg;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(1000 / CONTROL_FREQ_HZ);

    while (1) {
        vTaskDelayUntil(&last_wake, period);

        int32_t left_delta = encoder_read_delta(MOTOR_LEFT);
        int32_t right_delta = encoder_read_delta(MOTOR_RIGHT);

        float left_dist = (float)left_delta * METERS_PER_TICK;
        float right_dist = (float)right_delta * METERS_PER_TICK;
        float left_vel = left_dist / CONTROL_PERIOD_S;
        float right_vel = right_dist / CONTROL_PERIOD_S;

        odom_update(&odom, left_dist, right_dist, CONTROL_PERIOD_S);

        float target_linear, target_angular;
        if (xSemaphoreTake(cmd_vel_mutex, 0) == pdTRUE) {
            target_linear = g_cmd_vel.linear_x;
            target_angular = g_cmd_vel.angular_z;
            xSemaphoreGive(cmd_vel_mutex);
        } else {
            target_linear = 0.0f;
            target_angular = 0.0f;
        }

        float left_target = target_linear - target_angular * WHEEL_BASE / 2.0f;
        float right_target = target_linear + target_angular * WHEEL_BASE / 2.0f;

        float left_out = pid_compute(&pid_left, left_target, left_vel, CONTROL_PERIOD_S);
        float right_out = pid_compute(&pid_right, right_target, right_vel, CONTROL_PERIOD_S);

        motor_set_speed(MOTOR_LEFT, (int16_t)left_out);
        motor_set_speed(MOTOR_RIGHT, (int16_t)right_out);

        if (xSemaphoreTake(odom_mutex, 0) == pdTRUE) {
            g_odom = odom;
            xSemaphoreGive(odom_mutex);
        }
    }
}

void status_task(void *arg)
{
    (void)arg;
    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);

        uint32_t now = HAL_GetTick();
        if (xSemaphoreTake(cmd_vel_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            if (now - g_cmd_vel.stamp_ms > CMD_VEL_TIMEOUT_MS) {
                g_cmd_vel.linear_x = 0.0f;
                g_cmd_vel.angular_z = 0.0f;
                motor_stop();
                pid_reset(&pid_left);
                pid_reset(&pid_right);
            }
            xSemaphoreGive(cmd_vel_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void gps_task(void *arg)
{
    (void)arg;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        transport_rx_callback(uart2_rx_byte);
        HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1);
    } else if (huart->Instance == USART3) {
        gps_parse_byte(uart3_rx_byte);
        HAL_UART_Receive_IT(&huart3, &uart3_rx_byte, 1);
    }
}

/* ==================== Peripheral Init ==================== */

static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;  /* 8MHz * 9 = 72MHz */
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;   /* APB1 = 36MHz */
    clk.APB2CLKDivider = RCC_HCLK_DIV1;   /* APB2 = 72MHz */
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LED PC13 */
    gpio.Pin = LED_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &gpio);
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET); /* LED off (active low) */

    /* Motor direction pins PA0, PA1, PB12, PB13 */
    gpio.Pin = LEFT_DIR1_PIN | LEFT_DIR2_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_GPIO_WritePin(GPIOA, LEFT_DIR1_PIN | LEFT_DIR2_PIN, GPIO_PIN_RESET);

    gpio.Pin = RIGHT_DIR1_PIN | RIGHT_DIR2_PIN;
    HAL_GPIO_Init(GPIOB, &gpio);
    HAL_GPIO_WritePin(GPIOB, RIGHT_DIR1_PIN | RIGHT_DIR2_PIN, GPIO_PIN_RESET);
}

static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 65535;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim2);
}

static void MX_TIM1_Init(void)
{
    __HAL_RCC_TIM1_CLK_ENABLE();

    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 65535;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    TIM_Encoder_InitTypeDef enc = {0};
    enc.EncoderMode = TIM_ENCODERMODE_TI12;
    enc.IC1Polarity = TIM_ICPOLARITY_RISING;
    enc.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC1Prescaler = TIM_ICPSC_DIV1;
    enc.IC1Filter = 6;
    enc.IC2Polarity = TIM_ICPOLARITY_RISING;
    enc.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC2Prescaler = TIM_ICPSC_DIV1;
    enc.IC2Filter = 6;
    HAL_TIM_Encoder_Init(&htim1, &enc);
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

static void MX_TIM4_Init(void)
{
    __HAL_RCC_TIM4_CLK_ENABLE();

    htim4.Instance = TIM4;
    htim4.Init.Prescaler = 0;
    htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim4.Init.Period = 65535;
    htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    TIM_Encoder_InitTypeDef enc = {0};
    enc.EncoderMode = TIM_ENCODERMODE_TI12;
    enc.IC1Polarity = TIM_ICPOLARITY_RISING;
    enc.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC1Prescaler = TIM_ICPSC_DIV1;
    enc.IC1Filter = 6;
    enc.IC2Polarity = TIM_ICPOLARITY_RISING;
    enc.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC2Prescaler = TIM_ICPSC_DIV1;
    enc.IC2Filter = 6;
    HAL_TIM_Encoder_Init(&htim4, &enc);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
}

static void MX_TIM3_Init(void)
{
    __HAL_RCC_TIM3_CLK_ENABLE();

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 71;         /* 72MHz / 72 = 1MHz */
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = MOTOR_PWM_ARR; /* 1MHz / 1000 = 1kHz */
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim3);

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_3);
    HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_4);

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
}

static void MX_USART3_UART_Init(void)
{
    __HAL_RCC_USART3_CLK_ENABLE();

    huart3.Instance = USART3;
    huart3.Init.BaudRate = 9600;
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart3);
}

static void MX_USART2_UART_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        for (volatile int i = 0; i < 200000; i++);
    }
}

void vApplicationMallocFailedHook(void)
{
    Error_Handler();
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    Error_Handler();
}
