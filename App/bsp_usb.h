#ifndef __BSP_USB_H
#define __BSP_USB_H

#include <stdint.h>
#include <stdbool.h>

/* * 模块简介：极简版 USB CDC (虚拟串口) 收发模块 
 */

// 1. 发送函数：用法和 printf 一模一样
void BSP_USB_Printf(const char *format, ...);

// 2. 接收数据钩子：这个供底层 usbd_cdc_if.c 自动调用
void BSP_USB_Receive_Callback(uint8_t *Buf, uint32_t Len);

// 3. 读取命令函数：供 main 函数轮询调用
bool BSP_USB_Get_Message(char *out_str);

#endif /* __BSP_USB_H */
