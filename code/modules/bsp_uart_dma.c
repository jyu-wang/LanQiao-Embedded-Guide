#include "bsp_uart_dma.h"
#include <string.h>
#include <stdlib.h>

static uint8_t  s_rx_dma[UART_RX_BUF_SIZE];
static uint16_t s_last_len = 0;
static uint32_t s_stable_tick = 0;

void UART_DMA_Start(void)
{
    memset(s_rx_dma, 0, sizeof(s_rx_dma));
    s_last_len = 0;
    s_stable_tick = HAL_GetTick();
    HAL_UART_Receive_DMA(&huart1, s_rx_dma, UART_RX_BUF_SIZE);
}

void UART_DMA_Restart(void)
{
    HAL_UART_AbortReceive(&huart1);
    memset(s_rx_dma, 0, sizeof(s_rx_dma));
    s_last_len = 0;
    s_stable_tick = HAL_GetTick();
    HAL_UART_Receive_DMA(&huart1, s_rx_dma, UART_RX_BUF_SIZE);
}

void UART_Trim(char *s)
{
    size_t len = strlen(s);
    while ((len > 0) &&
           (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' '))
    {
        s[len - 1] = '\0';
        len--;
    }
}

uint8_t UART_DMA_PollFrame(char *out_cmd, size_t max_len)
{
    uint16_t rem = __HAL_DMA_GET_COUNTER(huart1.hdmarx);
    uint16_t len = (rem <= UART_RX_BUF_SIZE) ? (uint16_t)(UART_RX_BUF_SIZE - rem) : 0;

    if (len != s_last_len)
    {
        s_last_len = len;
        s_stable_tick = HAL_GetTick();
        return 0;
    }

    if ((len > 0) && ((HAL_GetTick() - s_stable_tick) >= 20))
    {
        size_t copy_len = (len < (max_len - 1)) ? (size_t)len : (max_len - 1);
        memcpy(out_cmd, s_rx_dma, copy_len);
        out_cmd[copy_len] = '\0';
        UART_Trim(out_cmd);
        UART_DMA_Restart();
        return (out_cmd[0] != '\0') ? 1 : 0;
    }

    return 0;
}

uint8_t UART_Parse_IntList(const char *cmd, int *out_nums, uint8_t *out_cnt, uint8_t max_cnt)
{
    const char *p = cmd;
    char *end = NULL;
    uint8_t cnt = 0;

    while (*p != '\0')
    {
        if ((*p >= '0' && *p <= '9') || (*p == '-'))
        {
            long val = strtol(p, &end, 10);
            if (end == p) return 0;
            if (cnt >= max_cnt) return 0;
            out_nums[cnt++] = (int)val;
            p = end;
        }
        else
        {
            p++;
        }
    }

    *out_cnt = cnt;
    return (cnt > 0) ? 1 : 0;
}
