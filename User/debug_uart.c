/**
  ******************************************************************************
  * @file           : debug_uart.c
  * @brief          : 蓝牙串口调试命令行 (USART3)
  *                   命令: KP?  KP=15  KD=0.5  STATUS  STOP  HELP
  ******************************************************************************
  */

#include "debug_uart.h"
#include "pd_control.h"
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t debug_rx_data = 0;

static char    line_buf[DEBUG_LINE_BUF_SIZE];
static uint8_t line_idx = 0;

static void debug_puts(const char *s)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)s, strlen(s), 100);
}

static void debug_printf(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (len > 0) {
        HAL_UART_Transmit(&huart3, (uint8_t *)buf, len, 100);
    }
}

static void cmd_help(void)
{
    debug_puts(
        "=== Debug Commands ===\r\n"
        "KP?       read KP\r\n"
        "KD?       read KD\r\n"
        "MAX?      read MAX_OUT\r\n"
        "STEPS?    read STEPS_PER_CM\r\n"
        "KP=15     set KP\r\n"
        "KD=0.5    set KD\r\n"
        "MAX=25    set MAX_OUT\r\n"
        "STEPS=60  set STEPS_PER_CM\r\n"
        "STATUS    print current state\r\n"
        "STOP      emergency stop\r\n"
        "HELP      this menu\r\n"
    );
}

static void cmd_status(void)
{
    debug_printf(
        "ball=%.2f cm  target=%.2f cm  KP=%.2f  KD=%.2f  MAX=%.1f  STEPS=%.0f\r\n",
        pd_control_get_ball_cm(),
        pd_control_get_target_cm(),
        pd_control_get_kp(),
        pd_control_get_kd(),
        pd_control_get_max_out(),
        pd_control_get_steps_per_cm()
    );
}

static void cmd_get(const char *name)
{
    if (strcmp(name, "KP") == 0) {
        debug_printf("KP=%.2f\r\n", pd_control_get_kp());
    } else if (strcmp(name, "KD") == 0) {
        debug_printf("KD=%.2f\r\n", pd_control_get_kd());
    } else if (strcmp(name, "MAX") == 0) {
        debug_printf("MAX=%.1f\r\n", pd_control_get_max_out());
    } else if (strcmp(name, "STEPS") == 0) {
        debug_printf("STEPS=%.0f\r\n", pd_control_get_steps_per_cm());
    } else {
        debug_printf("unknown: %s?\r\n", name);
    }
}

static void cmd_set(const char *name, float val)
{
    if (strcmp(name, "KP") == 0) {
        pd_control_set_kp(val);
        debug_printf("KP=%.2f (set)\r\n", val);
    } else if (strcmp(name, "KD") == 0) {
        pd_control_set_kd(val);
        debug_printf("KD=%.2f (set)\r\n", val);
    } else if (strcmp(name, "MAX") == 0) {
        pd_control_set_max_out(val);
        debug_printf("MAX=%.1f (set)\r\n", val);
    } else if (strcmp(name, "STEPS") == 0) {
        pd_control_set_steps_per_cm(val);
        debug_printf("STEPS=%.0f (set)\r\n", val);
    } else {
        debug_printf("unknown: %s\r\n", name);
    }
}

static void parse_line(const char *line)
{
    if (strcmp(line, "HELP") == 0 || strcmp(line, "?") == 0) {
        cmd_help();
    } else if (strcmp(line, "STATUS") == 0) {
        cmd_status();
    } else if (strcmp(line, "STOP") == 0) {
        pd_control_stop();
        debug_puts("STOP\r\n");
    } else {
        /* 检查 ? 读参数 */
        char *q = strchr(line, '?');
        if (q && q > line) {
            char name[16];
            int len = (int)(q - line);
            if (len < (int)sizeof(name)) {
                memcpy(name, line, len);
                name[len] = '\0';
                cmd_get(name);
            }
            return;
        }
        /* 检查 = 写参数 */
        char *eq = strchr(line, '=');
        if (eq && eq > line) {
            char name[16];
            int len = (int)(eq - line);
            if (len < (int)sizeof(name)) {
                memcpy(name, line, len);
                name[len] = '\0';
                float val = strtof(eq + 1, NULL);
                cmd_set(name, val);
            }
            return;
        }
        debug_printf("unknown: %s (try HELP)\r\n", line);
    }
}

void debug_uart_process_byte(uint8_t byte)
{
    if (byte == '\r') return;

    if (byte == '\n') {
        if (line_idx > 0 && line_idx < DEBUG_LINE_BUF_SIZE) {
            line_buf[line_idx] = '\0';
            parse_line(line_buf);
        }
        line_idx = 0;
        return;
    }

    if (line_idx < DEBUG_LINE_BUF_SIZE - 1) {
        line_buf[line_idx++] = (char)byte;
    } else {
        line_idx = 0;
    }
}

void debug_uart_init(void)
{
    line_idx = 0;

    /* 开启 USART3 接收中断 */
    HAL_UART_Receive_IT(&huart3, &debug_rx_data, 1);

    debug_puts("\r\n=== Bluetooth Debug Ready ===\r\n");
    debug_puts("Type HELP for commands\r\n");
}

/**
  * @brief  VOFA+ FireWater 协议发送
  *         格式: c1,c2,c3,c4\n  (4通道浮点数，逗号分隔)
  *         ch1=target_cm  ch2=ball_cm  ch3=output_cm/s  ch4=speed_steps/s
  *         手动格式化浮点，避免依赖 newlib-nano 的 %f (默认禁用)
  */
void vofa_send(float c1, float c2, float c3, float c4)
{
    /* 将浮点 ×100 取整，手动插小数点，避免 %f */
    int32_t v1 = (int32_t)(c1 * 100.0f + (c1 >= 0 ? 0.5f : -0.5f));
    int32_t v2 = (int32_t)(c2 * 100.0f + (c2 >= 0 ? 0.5f : -0.5f));
    int32_t v3 = (int32_t)(c3 * 100.0f + (c3 >= 0 ? 0.5f : -0.5f));
    int32_t v4 = (int32_t)(c4 + (c4 >= 0 ? 0.5f : -0.5f));

    char buf[64];
    int len = snprintf(buf, sizeof(buf),
        "%d.%02d,%d.%02d,%d.%02d,%d\n",
        (int)(v1 / 100), (int)((v1 < 0 ? -v1 : v1) % 100),
        (int)(v2 / 100), (int)((v2 < 0 ? -v2 : v2) % 100),
        (int)(v3 / 100), (int)((v3 < 0 ? -v3 : v3) % 100),
        (int)v4);
    if (len > 0 && len < (int)sizeof(buf)) {
        HAL_UART_Transmit(&huart3, (uint8_t *)buf, len, 10);
    }
}