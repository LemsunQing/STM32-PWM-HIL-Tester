#include "bsp_pwm.h"
#include "tim.h" // 引入 CubeMX 生成的定时器头文件，里面包含 htim3 的定义

// 如果你的工程里没有 tim.h，请打开这句外部声明：
// extern TIM_HandleTypeDef htim3;

/**
 * @brief  启动 PWM 输出
 * @note   通常在 main 函数初始化阶段调用一次即可
 */
void BSP_PWM_Start(void)
{
    // 启动 TIM3 通道 1 的 PWM 输出 (对应物理引脚 PB4)
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

/**
 * @brief  动态设置 PWM 频率和占空比 (核心算法层)
 */
void BSP_PWM_Set(uint32_t freq, float duty)
{
    // 1. 基础的安全保护
    if (freq == 0) return; // 防止除以0导致死机
    if (duty > 100.0f) duty = 100.0f;
    if (duty < 0.0f)  duty = 0.0f;

    uint32_t timer_clk = 84000000; // STM32F401 核心板的时钟主频 84MHz
    uint32_t psc = 0;
    uint32_t arr = 0;
    uint32_t ccr = 0;

    // 2. 理论计算：假设不分频(PSC=0)，计算需要数多少下 (ARR+1)
    uint32_t arr_plus_1 = timer_clk / freq;

    // 3. 应对低频溢出保护：TIM3 是 16 位定时器，ARR最大只能到 65535
    // 如果算出来的 arr_plus_1 太大，就必须动用 PSC 进行预分频降速
    arr = arr_plus_1;
    while (arr > 65536) 
    {
        psc++;
        arr = timer_clk / (freq * (psc + 1));
    }
    arr = arr - 1; // 寄存器是从 0 开始计数的，所以要减 1

    // 4. 根据实际的 (ARR+1) 总数，按比例算出高电平持续的个数 (CCR)
    ccr = (uint32_t)((arr + 1) * (duty / 100.0f));

    // 5. 暴力且无缝地写入底层硬件寄存器，立即生效
    __HAL_TIM_SET_PRESCALER(&htim3, psc);
    __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
}
