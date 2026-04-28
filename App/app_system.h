#ifndef __APP_SYSTEM_H
#define __APP_SYSTEM_H

#include <stdint.h>
#include <stdbool.h>

// 1. 包含底层的 BSP 头文件
#include "bsp_usb.h"
#include "bsp_pwm.h"
#include "bsp_pwm_in.h"
#include "oled.h"

// 2. 运行模式枚举
typedef enum {
    SYS_MODE_IDLE          = 0,  // 空闲模式
    SYS_MODE_AUTO          = 1,  // 半自动遍历模式 (你之前写的)
    SYS_MODE_MANUAL        = 2,  // 手动测量模式
    SYS_MODE_AUTO_LINEAR   = 3   // 🌟新增：全自动边缘逼近测试模式 (对应老师要求)
} SysMode_e;

// 3. 自动遍历的子状态机
typedef enum {
    AUTO_SUB_IDLE       = 0, // 自动模式挂起
    AUTO_SUB_SCAN_F     = 1, // 半自动: 正在扫频
    AUTO_SUB_SCAN_D_MIN = 2, // 半自动: 正在扫占空比下限
    AUTO_SUB_SCAN_D_MAX = 3, // 半自动: 正在扫占空比上限
    
    // 🌟新增：全自动边缘逼近专属子状态
    AUTO_LINEAR_SCAN_F    = 4, // 阶段一: 找理论极限降频
    AUTO_LINEAR_SCAN_DMIN = 5, // 阶段二: 从底端向 50% 找 Dmin
    AUTO_LINEAR_SCAN_DMAX = 6  // 阶段三: 从顶端向 50% 找 Dmax
} AutoSubMode_e;

// 4. 定义【核心大管家】结构体
typedef struct {
    SysMode_e mode;        // 当前运行模式
    uint32_t  freq;        // 目标输出频率 (Hz)
    float     duty;        // 目标输出占空比 (%)
    uint32_t  test_count;  // 手动测试次数

    // 自动化遍历测试专用变量
    AutoSubMode_e auto_sub_mode; // 遍历子状态
    uint32_t      auto_fstep;    // 频率步进量 (Hz)
    float         auto_dstep;    // 占空比步进量/精度容差 (%)
    uint32_t      auto_timer;    // 遍历延时计步器
    
    // 🌟新增：全自动模式用来保存结果的变量
    uint32_t      final_fmax;
    float         final_dmin;
    float         final_dmax;
} SystemCtrl_t;

// 5. 对外暴露全局变量
extern SystemCtrl_t sys_ctrl;
extern uint32_t read_f;
extern float read_d;

// 6. 应用层接口
void App_System_Init(void);
void App_System_Task(void);

#endif /* __APP_SYSTEM_H */
