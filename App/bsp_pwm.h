#ifndef __BSP_PWM_H
#define __BSP_PWM_H

#include <stdint.h>

/* * 模块简介：极简版 PWM 动态输出控制模块 (基于 TIM3 Channel 1)
 */

// 1. 启动 PWM 硬件输出
void BSP_PWM_Start(void);

// 2. 动态设置 PWM 频率和占空比
// freq : 目标频率 (单位: Hz)
// duty : 目标占空比 (范围: 0.0f - 100.0f)
void BSP_PWM_Set(uint32_t freq, float duty);

#endif /* __BSP_PWM_H */
