#ifndef __BSP_PWM_IN_H
#define __BSP_PWM_IN_H

#include <stdint.h>
#include <stdbool.h>

/* * 模块简介：基于 TIM2 的 PWM 硬件输入捕获测量模块 
 * (PB3引脚，配置为 TIM2_CH2 的 PWM Input 模式)
 */

// 1. 启动硬件捕获中断
void BSP_PWM_In_Start(void);

// 2. 获取最新测量到的频率和占空比
// freq : 输出的频率 (Hz)
// duty : 输出的占空比 (0.0% - 100.0%)
// 返回值: true代表正常测到波形，false代表超时(可能是0%或100%极值，或者线没接)
bool BSP_PWM_In_Read(uint32_t *freq, float *duty);

#endif /* __BSP_PWM_IN_H */
