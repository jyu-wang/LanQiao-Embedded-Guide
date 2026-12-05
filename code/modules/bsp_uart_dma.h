/**
 * @file    bsp_uart_dma.h
 * @brief   USART1 DMA 不定长接收（20ms 长度稳定判帧，不依赖换行符）与常用解析辅助
 */
#ifndef __BSP_UART_DMA_H
#define __BSP_UART_DMA_H

#include "main.h"

#define UART_RX_BUF_SIZE 100U

/**
 * @brief  初始化并启动 USART1 DMA 接收
 */
void UART_DMA_Start(void);

/**
 * @brief  重启 DMA 接收（AbortReceive + memset + Receive_DMA）
 */
void UART_DMA_Restart(void);

/**
 * @brief  在主循环每轮调用；若收到完整一帧，则复制到 out_cmd（自动去末尾空白）并返回 1
 */
uint8_t UART_DMA_PollFrame(char *out_cmd, size_t max_len);

/**
 * @brief  去除字符串末尾的 '\r'、'\n' 和空格
 */
void UART_Trim(char *s);

/**
 * @brief  使用 strtol 提取字符串中的所有有符号整数（如 "(10,20,30,40)"）
 * @return 1=成功提取，0=格式为空或超上限
 */
uint8_t UART_Parse_IntList(const char *cmd, int *out_nums, uint8_t *out_cnt, uint8_t max_cnt);

#endif
