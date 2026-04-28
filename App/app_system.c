#include "app_system.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

// 实例化全局大管家和硬件读取变量
SystemCtrl_t sys_ctrl = {
    .mode = SYS_MODE_IDLE, 
    .freq = 1000, 
    .duty = 50.0f, 
    .test_count = 0,
    .auto_sub_mode = AUTO_SUB_IDLE
};

uint32_t read_f = 0;
float read_d = 0.0f;

void App_System_Init(void)
{
    BSP_USB_Printf("\r\n=================================\r\n");
    BSP_USB_Printf(" 硬件在环(HIL) 自动测试系统就绪\r\n");
    BSP_USB_Printf(" 0. 自动指令: autotest fstart=100000 fstep=1000 prec=1.0\r\n");
    BSP_USB_Printf(" 1. 扫频指令: scan_f f=840000 d=50.0 dstep=1.0 fstep=5000\r\n");
    BSP_USB_Printf(" 2. 扫宽指令: scan_d f=800000 dstep=1.0\r\n");
    BSP_USB_Printf(" 3. 中止指令: exit\r\n");
    BSP_USB_Printf(" 4. 手动指令: selftest f=1000 d=50.0\r\n");
    BSP_USB_Printf("=================================\r\n");
}

/**
 * @brief  解析命令并配置状态机
 */
static void Parse_Command_And_Update(const char *cmd)
{
    char *ptr;

    // ---------------------------------------------------------
    // 0. 紧急中止指令
    if (strstr(cmd, "exit") != NULL) {
        sys_ctrl.mode = SYS_MODE_IDLE;
        BSP_PWM_Set(0, 0); // 关闭物理输出
        BSP_USB_Printf("\r\n[系统] 已强制中断，回到空闲模式。\r\n");
        return;
    }

    // ---------------------------------------------------------
    // 🌟 1. 全自动边缘逼近指令解析 (对应指导书一键测试)
    // 示例: autotest fstart=100000 fstep=1000 prec=1.0
    if ((ptr = strstr(cmd, "autotest")) != NULL) {
        sys_ctrl.mode = SYS_MODE_AUTO_LINEAR;
        sys_ctrl.auto_sub_mode = AUTO_LINEAR_SCAN_F;
        
        // 提取参数
        char *p_fstart = strstr(ptr, "fstart=");
        char *p_fstep  = strstr(ptr, "fstep=");
        char *p_prec   = strstr(ptr, "prec=");
        
        if (p_fstart) sscanf(p_fstart, "fstart=%lu", &sys_ctrl.freq);
        if (p_fstep)  sscanf(p_fstep, "fstep=%lu", &sys_ctrl.auto_fstep);
        if (p_prec)   sscanf(p_prec, "prec=%f", &sys_ctrl.auto_dstep);

        // [要求步骤(1)]: 计算理论最大频率 (主频84M / 精度等分值)
        uint32_t theory_fmax = (uint32_t)(84000000.0f / (100.0f / sys_ctrl.auto_dstep));

        // 设定初次下发配置 (f=fstart, d=50)
        sys_ctrl.duty = 50.0f;
        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
        sys_ctrl.auto_timer = HAL_GetTick();
        
        BSP_USB_Printf("\r\n========== 启动全自动边缘逼近测试 ==========\r\n");
        BSP_USB_Printf(" [理论] 最大频率 Fmax: %lu Hz (按 84MHz 主频计算)\r\n", theory_fmax);
        BSP_USB_Printf(" [防死机] 实际起测频率: %lu Hz, 降频步长: %lu Hz\r\n", sys_ctrl.freq, sys_ctrl.auto_fstep);
        BSP_USB_Printf(" [精度] 占空比步长: %.3f %%\r\n", sys_ctrl.auto_dstep);
        BSP_USB_Printf("--------------------------------------------\r\n");
        BSP_USB_Printf(">>> 阶段1: 寻找极限频率 Fmax (设定 d=50.0) <<<\r\n");
        return;
    }

    // ---------------------------------------------------------
    // 2. 原有的半自动扫频指令解析
    if ((ptr = strstr(cmd, "scan_f")) != NULL) {
        sys_ctrl.mode = SYS_MODE_AUTO;
        sys_ctrl.auto_sub_mode = AUTO_SUB_SCAN_F;
        
        char *p_f = strstr(ptr, "f=");
        char *p_d = strstr(ptr, "d=");
        char *p_dstep = strstr(ptr, "dstep=");
        char *p_fstep = strstr(ptr, "fstep=");
        
        if (p_f) sscanf(p_f, "f=%lu", &sys_ctrl.freq);
        if (p_d) sscanf(p_d, "d=%f", &sys_ctrl.duty);
        if (p_dstep) sscanf(p_dstep, "dstep=%f", &sys_ctrl.auto_dstep);
        if (p_fstep) sscanf(p_fstep, "fstep=%lu", &sys_ctrl.auto_fstep);

        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty); 
        sys_ctrl.auto_timer = HAL_GetTick();       
        
        BSP_USB_Printf("\r\n>>> 开始半自动频率遍历 (向0逼近) <<<\r\n");
        return;
    }

    // ---------------------------------------------------------
    // 3. 原有的半自动扫宽指令解析
    if ((ptr = strstr(cmd, "scan_d")) != NULL) {
        sys_ctrl.mode = SYS_MODE_AUTO;
        sys_ctrl.auto_sub_mode = AUTO_SUB_SCAN_D_MIN; 
        
        char *p_f = strstr(ptr, "f=");
        char *p_dstep = strstr(ptr, "dstep=");
        if (p_f) sscanf(p_f, "f=%lu", &sys_ctrl.freq);
        if (p_dstep) sscanf(p_dstep, "dstep=%f", &sys_ctrl.auto_dstep);

        sys_ctrl.duty = sys_ctrl.auto_dstep; 
        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
        sys_ctrl.auto_timer = HAL_GetTick();
        
        BSP_USB_Printf("\r\n>>> 开始半自动占空比边界遍历 (频率固定 %lu Hz) <<<\r\n", sys_ctrl.freq);
        return;
    }

    // ---------------------------------------------------------
    // 4. 手动模式 (沿用之前的 selftest)
    if ((ptr = strstr(cmd, "selftest")) != NULL) {
        sys_ctrl.mode = SYS_MODE_MANUAL;
        char *p_f = strstr(ptr, "f=");
        char *p_d = strstr(ptr, "d=");
        if (p_f) sscanf(p_f, "f=%lu", &sys_ctrl.freq);
        if (p_d) sscanf(p_d, "d=%f", &sys_ctrl.duty);
        
        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
        BSP_USB_Printf("\r\n[系统] 切入 手动测量模式 (设定 F=%luHz, D=%.2f%%)\r\n", sys_ctrl.freq, sys_ctrl.duty);
        return;
    }
    
    // 如果不在任何模式内收到不认识的，提示一下
    if (sys_ctrl.mode == SYS_MODE_IDLE) {
        BSP_USB_Printf("[提示] 收到未知指令，请发送扫频或自动指令。\r\n");
    }
}

/**
 * @brief 系统主任务 (放在 main 函数的 while 1 里面疯狂轮询)
 */
void App_System_Task(void)
{
    char rx_cmd[64];
    static uint32_t last_print_time = 0;
    
    // 0. 更新全局测量值
    BSP_PWM_In_Read(&read_f, &read_d);

    // 1. 检查底层 USB 邮箱并解析跳转
    if (BSP_USB_Get_Message(rx_cmd) == true)
    {
        Parse_Command_And_Update(rx_cmd);
    }

    // 2. 核心状态机调度
    switch (sys_ctrl.mode) 
    {
        case SYS_MODE_IDLE:
            // 空闲模式不发波，不打印测试日志
            break;
            
        case SYS_MODE_MANUAL:
            // 手动模式：每秒自动打印一次实测结果
            if (HAL_GetTick() - last_print_time >= 1000) {
                last_print_time = HAL_GetTick();
                if (read_f > 0) {
                    BSP_USB_Printf("[手动测定] F=%lu Hz, D=%.2f %%\r\n", read_f, read_d);
                } else {
                    BSP_USB_Printf("[手动测定] 信号丢失或未测到波形！\r\n");
                }
            }
            break;

        // ==========================================================
        // 🌟 新增模式：全自动边缘向中心逼近法 (完美契合要求文档)
        // ==========================================================
        case SYS_MODE_AUTO_LINEAR:
            if (HAL_GetTick() - sys_ctrl.auto_timer >= 200) 
            {
                sys_ctrl.auto_timer = HAL_GetTick();
                
                // 裁判逻辑：误差对比
                float f_absErr = 0.0f;
                float d_absErr = 0.0f;
                bool is_Fvalid = false;
                bool is_Dvalid = false;
                
                if (read_f > 0) {
                    f_absErr = fabs((float)read_f - (float)sys_ctrl.freq);
                    d_absErr = fabs(read_d - sys_ctrl.duty);
                    if (f_absErr < 1.0f) is_Fvalid = true;
                    if (d_absErr <= sys_ctrl.auto_dstep) is_Dvalid = true;
                }
                bool is_AllValid = (is_Fvalid && is_Dvalid);

                // --- 阶段分流 ---
                if (sys_ctrl.auto_sub_mode == AUTO_LINEAR_SCAN_F) 
                {
                    // [要求步骤(2)]: 观察是否完全正确
                    BSP_USB_Printf("[测 Fmax] 设定:%luHz, D=%.4f%% -> 测量:%luHz, D=%.4f%% [%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, is_AllValid ? "正确" : "错误");
                                   
                    if (is_AllValid) {
                        // "否则继续下一步"：锁定 Fmax，切入下限阶段
                        sys_ctrl.final_fmax = sys_ctrl.freq;
                        sys_ctrl.duty = sys_ctrl.auto_dstep; // [要求步骤(3)]: f=fmax1, d=1 (或0.1/0.01)
                        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                        sys_ctrl.auto_sub_mode = AUTO_LINEAR_SCAN_DMIN;
                        BSP_USB_Printf("\r\n>>> 阶段2: 寻找极限占空比 Dmin (从 %.3f%% 逼近 50%%) <<<\r\n", sys_ctrl.duty);
                    } else {
                        // "如不正确，降低最大频率，返回第(1)步"
                        if (sys_ctrl.freq > sys_ctrl.auto_fstep) {
                            sys_ctrl.freq -= sys_ctrl.auto_fstep;
                            BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                        } else {
                            BSP_USB_Printf(">> [异常] 频率已降至极低仍未测准，系统停止。\r\n");
                            sys_ctrl.mode = SYS_MODE_IDLE;
                        }
                    }
                }
                else if (sys_ctrl.auto_sub_mode == AUTO_LINEAR_SCAN_DMIN) 
                {
                    // [要求步骤(4)上半部]: 观察占空比下限是否完全正确
                    BSP_USB_Printf("[测 Dmin] 设定:%luHz, D=%.4f%% -> 测量:%luHz, D=%.4f%% [%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, is_AllValid ? "正确" : "错误");
                    
                    if (is_AllValid) {
                        // "否则继续下一步"：锁定 Dmin，切入上限阶段
                        sys_ctrl.final_dmin = sys_ctrl.duty;
                        sys_ctrl.duty = 100.0f - sys_ctrl.auto_dstep; // [要求步骤(3)]: f=fmax1, d=99 (或99.9/99.99)
                        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                        sys_ctrl.auto_sub_mode = AUTO_LINEAR_SCAN_DMAX;
                        BSP_USB_Printf("\r\n>>> 阶段3: 寻找极限占空比 Dmax (从 %.3f%% 逼近 50%%) <<<\r\n", sys_ctrl.duty);
                    } else {
                        // "如不正确，往50%方向调整占空比"
                        sys_ctrl.duty += sys_ctrl.auto_dstep;
                        if (sys_ctrl.duty >= 50.0f) {
                            BSP_USB_Printf(">> [异常] 占空比下限逼近至 50%% 仍未测准，系统停止。\r\n");
                            sys_ctrl.mode = SYS_MODE_IDLE;
                        } else {
                            BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                        }
                    }
                }
                else if (sys_ctrl.auto_sub_mode == AUTO_LINEAR_SCAN_DMAX) 
                {
                    // [要求步骤(4)下半部]: 观察占空比上限是否完全正确
                    BSP_USB_Printf("[测 Dmax] 设定:%luHz, D=%.4f%% -> 测量:%luHz, D=%.4f%% [%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, is_AllValid ? "正确" : "错误");
                    
                    if (is_AllValid) {
                        // "否则继续下一步"：锁定 Dmax，完成测试
                        sys_ctrl.final_dmax = sys_ctrl.duty;
                        
                        // [要求步骤(5)]: 输出结果供截图放入报告
                        BSP_USB_Printf("\r\n=============================================\r\n");
                        BSP_USB_Printf(" 🎯 HIL 硬件在环测试最终报告\r\n");
                        BSP_USB_Printf("=============================================\r\n");
                        BSP_USB_Printf(" - 设置测试占空比精度: %.3f %%\r\n", sys_ctrl.auto_dstep);
                        BSP_USB_Printf(" - 实测通过的极限频率: %lu Hz\r\n", sys_ctrl.final_fmax);
                        BSP_USB_Printf(" - 可靠的占空比宽范围: %.4f %% ~ %.4f %%\r\n", sys_ctrl.final_dmin, sys_ctrl.final_dmax);
                        BSP_USB_Printf("=============================================\r\n");
                        
                        sys_ctrl.mode = SYS_MODE_IDLE; // 测试圆满结束
                    } else {
                        // "如不正确，往50%方向调整占空比"
                        sys_ctrl.duty -= sys_ctrl.auto_dstep;
                        if (sys_ctrl.duty <= 50.0f) {
                            BSP_USB_Printf(">> [异常] 占空比上限逼近至 50%% 仍未测准，系统停止。\r\n");
                            sys_ctrl.mode = SYS_MODE_IDLE;
                        } else {
                            BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                        }
                    }
                }
            }
            break;

        // ==========================================================
        // 原有的半自动数据收集模式 (供你跑 Python 收集数据画图使用)
        // ==========================================================
        case SYS_MODE_AUTO:
            if (HAL_GetTick() - sys_ctrl.auto_timer >= 200) 
            {
                sys_ctrl.auto_timer = HAL_GetTick();
                
                float f_absErr = 0.0f;
                float d_absErr = 0.0f;
                bool is_Fvalid = false;
                bool is_Dvalid = false;
                
                if (read_f > 0) {
                    f_absErr = fabs((float)read_f - (float)sys_ctrl.freq);
                    d_absErr = fabs(read_d - sys_ctrl.duty);
                    if (f_absErr < 1.0f) is_Fvalid = true;
                    if (d_absErr <= sys_ctrl.auto_dstep) is_Dvalid = true;
                }

                if (sys_ctrl.auto_sub_mode == AUTO_SUB_SCAN_F) {
                    BSP_USB_Printf("[扫频试探]   设定:F=%luHz, D=%.4f%% -> 捕获:F=%luHz, D=%.4f%% | F差:%.1f[%s] D差:%.4f[%s]|[%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, f_absErr, is_Fvalid ? "Y" : "N", 
                                   d_absErr, is_Dvalid ? "Y" : "N", is_Fvalid && is_Dvalid ? "OK" : "XX");
                    if (sys_ctrl.freq > sys_ctrl.auto_fstep) {
                        sys_ctrl.freq -= sys_ctrl.auto_fstep;
                        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                    } else {
                        sys_ctrl.mode = SYS_MODE_IDLE; 
                    }
                }
                else if (sys_ctrl.auto_sub_mode == AUTO_SUB_SCAN_D_MIN) {
                    BSP_USB_Printf("[扫下限]   设定:F=%luHz, D=%.4f%% -> 捕获:F=%luHz, D=%.4f%% | F差:%.1f[%s] D差:%.4f[%s]|[%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, f_absErr, is_Fvalid ? "Y" : "N", 
                                   d_absErr, is_Dvalid ? "Y" : "N", is_Fvalid && is_Dvalid ? "OK" : "XX");
                    sys_ctrl.duty += sys_ctrl.auto_dstep;
                    if (sys_ctrl.duty >= 50.0f) {
                        BSP_USB_Printf("\r\n=== 下限扫描到达 50%%，开始扫描上限 ===\r\n");
                        sys_ctrl.duty = 50.0f; 
                        sys_ctrl.auto_sub_mode = AUTO_SUB_SCAN_D_MAX; 
                    }
                    BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                }
                else if (sys_ctrl.auto_sub_mode == AUTO_SUB_SCAN_D_MAX) {
                    BSP_USB_Printf("[扫上限]   设定:F=%luHz, D=%.4f%% -> 捕获:F=%luHz, D=%.4f%% | F差:%.1f[%s] D差:%.4f[%s]|[%s]\r\n", 
                                   sys_ctrl.freq, sys_ctrl.duty, read_f, read_d, f_absErr, is_Fvalid ? "Y" : "N", 
                                   d_absErr, is_Dvalid ? "Y" : "N", is_Fvalid && is_Dvalid ? "OK" : "XX");
                    sys_ctrl.duty += sys_ctrl.auto_dstep;
                    if (sys_ctrl.duty > (100.0f - sys_ctrl.auto_dstep + 0.001f)) {
                        BSP_USB_Printf("\r\n=== 占空比扫描全部完成！请人工观察日志寻找边界 ===\r\n");
                        sys_ctrl.mode = SYS_MODE_IDLE;
                    } else {
                        BSP_PWM_Set(sys_ctrl.freq, sys_ctrl.duty);
                    }
                }
            }
            break;
    }
}
