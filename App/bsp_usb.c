#include "bsp_usb.h"
#include "usbd_cdc_if.h" // 引用 CubeMX 生成的 USB 底层库
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

// ==========================================
// 全局变量区（极其简单的标志位与数组）
// ==========================================
uint8_t usb_rx_buffer[64]; // 用来装电脑发来的数据
uint8_t usb_rx_flag = 0;   // 小旗子：1代表收到新数据，0代表没有

/**
 * @brief  简单的格式化打印函数
 */
void BSP_USB_Printf(const char *format, ...)
{
    char tx_buf[128]; 
    va_list args;
    
    // 把变参拼接成字符串
    va_start(args, format);
    vsnprintf(tx_buf, sizeof(tx_buf), format, args);
    va_end(args);
    
    // 直接调用 CubeMX 的底层发送函数
    CDC_Transmit_FS((uint8_t*)tx_buf, strlen(tx_buf));
}

/**
 * @brief  底层中断接收的回调函数 (极其简单粗暴)
 */
void BSP_USB_Receive_Callback(uint8_t *Buf, uint32_t Len)
{
    // 防止数据太长把数组撑爆
    if (Len < 64) 
    {
        // 1. 直接把底层收到的数据原样拷贝过来
        memcpy(usb_rx_buffer, Buf, Len);
        
        // 2. 强行在末尾加个结束符，把它变成合法的 C 语言字符串
        usb_rx_buffer[Len] = '\0'; 
        
        // 3. 举起小旗子，告诉 main 函数有数据了
        usb_rx_flag = 1; 
    }
}

/**
 * @brief  供主程序去“取邮件”的函数
 */
bool BSP_USB_Get_Message(char *out_str)
{
    // 看一眼小旗子举起来没？
    if (usb_rx_flag == 1) 
    {
        // 举起来了，就把数据复制给外部
        strcpy(out_str, (char *)usb_rx_buffer);
        
        // 把旗子放下，等下一波数据
        usb_rx_flag = 0; 
        return true; // 告诉主程序拿到了！
    }
    
    return false; // 没拿到数据
}
