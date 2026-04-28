#include "bsp_pwm_in.h"
#include "tim.h" // 包含 htim2
#include "stm32f4xx_hal.h"

// 内部静态变量，保存中断里计算出的最新数据
static uint32_t measured_freq = 0;
static float    measured_duty = 0.0f;
static uint32_t last_capture_tick = 0; // 时间戳，用于判断是否超时(抓不到波形)

/**
 * @brief 启动 PWM 输入捕获
 */
void BSP_PWM_In_Start(void)
{
    // 启动 TIM2 的 Channel 1 (测脉宽) 和 Channel 2 (测周期) 的中断
    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2);
}

/**
 * @brief  定时器输入捕获中断回调函数 (由 HAL 库自动调用)
 * @note   纯硬件触发，当 PB3 收到完整 PWM 周期时自动进入
 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        // PWM Input 模式下，CH2 被配置为复位触发源（抓周期）
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
        {
            // 1. 抓取周期计数值 和 高电平计数值
            uint32_t period_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            uint32_t pulse_val  = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

            // 2. 防止除以 0
            if (period_val != 0)
            {
                // 系统主频 84MHz (且 TIM2 不分频 PSC=0)
                measured_freq = 84000000 / period_val;
                
                // 计算占空比
                measured_duty = ((float)pulse_val / (float)period_val) * 100.0f;
                
                // 3. 更新时间戳 (证明我抓到了活的波形！)
                last_capture_tick = HAL_GetTick();
            }
        }
    }
}

/**
 * @brief  应用层读取测量数据的接口
 * @retval true表示数据新鲜有效，false表示超时失活
 */
bool BSP_PWM_In_Read(uint32_t *freq, float *duty)
{
    // 如果超过 200ms 没有进捕获中断，说明信号消失了，或者变成了 0% / 100% 的直线
    if (HAL_GetTick() - last_capture_tick > 200)
    {
        *freq = 0;
        *duty = 0.0f;
        return false; 
    }

    // 数据正常，赋值给外部
    *freq = measured_freq;
    *duty = measured_duty;
    return true;
}
