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
        "--- Position Loop ---\r\n"
        "KPP?        read KPP\r\n"
        "KIP?        read KIP\r\n"
        "KDP?        read KDP\r\n"
        "MAXP?       read MAX_POS\r\n"
        "KPP=0.5     set KPP\r\n"
        "KIP=0.02    set KIP\r\n"
        "KDP=0.1     set KDP\r\n"
        "MAXP=5      set MAX_POS\r\n"
        "--- Velocity Loop ---\r\n"
        "KPV?        read KPV\r\n"
        "KIV?        read KIV\r\n"
        "KDV?        read KDV\r\n"
        "MAXV?       read MAX_VEL\r\n"
        "KPV=1       set KPV\r\n"
        "KIV=0.05    set KIV\r\n"
        "KDV=0       set KDV\r\n"
        "MAXV=20     set MAX_VEL\r\n"
        "--- Common ---\r\n"
        "STEPS?      read STEPS_PER_CM\r\n"
        "STEPS=20    set STEPS_PER_CM\r\n"
        "STATUS      print current state\r\n"
        "STOP        emergency stop\r\n"
        "HELP        this menu\r\n"
    );
}

static void cmd_status(void)
{
    debug_printf("ball=%.2f cm  target=%.2f cm\r\n",
        pd_control_get_ball_cm(),
        pd_control_get_target_cm());
    debug_printf("POS: KPP=%.2f KIP=%.2f KDP=%.2f MAXP=%.1f\r\n",
        pd_control_get_kpp(),
        pd_control_get_kip(),
        pd_control_get_kdp(),
        pd_control_get_max_pos());
    debug_printf("VEL: KPV=%.2f KIV=%.2f KDV=%.2f MAXV=%.1f\r\n",
        pd_control_get_kpv(),
        pd_control_get_kiv(),
        pd_control_get_kdv(),
        pd_control_get_max_vel());
    debug_printf("STEPS=%.0f\r\n", pd_control_get_steps_per_cm());
}

static void cmd_get(const char *name)
{
    /* Position loop */
    if (strcmp(name, "KPP") == 0) {
        debug_printf("KPP=%.2f\r\n", pd_control_get_kpp());
    } else if (strcmp(name, "KIP") == 0) {
        debug_printf("KIP=%.2f\r\n", pd_control_get_kip());
    } else if (strcmp(name, "KDP") == 0) {
        debug_printf("KDP=%.2f\r\n", pd_control_get_kdp());
    } else if (strcmp(name, "MAXP") == 0) {
        debug_printf("MAXP=%.1f\r\n", pd_control_get_max_pos());
    /* Velocity loop */
    } else if (strcmp(name, "KPV") == 0) {
        debug_printf("KPV=%.2f\r\n", pd_control_get_kpv());
    } else if (strcmp(name, "KIV") == 0) {
        debug_printf("KIV=%.2f\r\n", pd_control_get_kiv());
    } else if (strcmp(name, "KDV") == 0) {
        debug_printf("KDV=%.2f\r\n", pd_control_get_kdv());
    } else if (strcmp(name, "MAXV") == 0) {
        debug_printf("MAXV=%.1f\r\n", pd_control_get_max_vel());
    /* Common */
    } else if (strcmp(name, "STEPS") == 0) {
        debug_printf("STEPS=%.0f\r\n", pd_control_get_steps_per_cm());
    } else {
        debug_printf("unknown: %s?\r\n", name);
    }
}

static void cmd_set(const char *name, float val)
{
    /* Position loop */
    if (strcmp(name, "KPP") == 0) {
        pd_control_set_kpp(val);
        debug_printf("KPP=%.2f (set)\r\n", val);
    } else if (strcmp(name, "KIP") == 0) {
        pd_control_set_kip(val);
        debug_printf("KIP=%.2f (set)\r\n", val);
    } else if (strcmp(name, "KDP") == 0) {
        pd_control_set_kdp(val);
        debug_printf("KDP=%.2f (set)\r\n", val);
    } else if (strcmp(name, "MAXP") == 0) {
        pd_control_set_max_pos(val);
        debug_printf("MAXP=%.1f (set)\r\n", val);
    /* Velocity loop */
    } else if (strcmp(name, "KPV") == 0) {
        pd_control_set_kpv(val);
        debug_printf("KPV=%.2f (set)\r\n", val);
    } else if (strcmp(name, "KIV") == 0) {
        pd_control_set_kiv(val);
        debug_printf("KIV=%.2f (set)\r\n", val);
    } else if (strcmp(name, "KDV") == 0) {
        pd_control_set_kdv(val);
        debug_printf("KDV=%.2f (set)\r\n", val);
    } else if (strcmp(name, "MAXV") == 0) {
        pd_control_set_max_vel(val);
        debug_printf("MAXV=%.1f (set)\r\n", val);
    /* Common */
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
  *         ch1=target_pos(cm)  ch2=ball_pos(cm)
  *         ch3=target_vel(cm/s)  ch4=actual_vel(cm/s)
  *         手动格式化浮点，避免依赖 newlib-nano 的 %f (默认禁用)
  */
void vofa_send(float c1, float c2, float c3, float c4)
{
    /* 将浮点 ×100 取整，手动插小数点，避免 %f */
    int32_t v1 = (int32_t)(c1 * 100.0f + (c1 >= 0 ? 0.5f : -0.5f));
    int32_t v2 = (int32_t)(c2 * 100.0f + (c2 >= 0 ? 0.5f : -0.5f));
    int32_t v3 = (int32_t)(c3 * 100.0f + (c3 >= 0 ? 0.5f : -0.5f));
    int32_t v4 = (int32_t)(c4 * 100.0f + (c4 >= 0 ? 0.5f : -0.5f));

    char buf[64];
    int len = snprintf(buf, sizeof(buf),
        "%d.%02d,%d.%02d,%d.%02d,%d.%02d\n",
        (int)(v1 / 100), (int)((v1 < 0 ? -v1 : v1) % 100),
        (int)(v2 / 100), (int)((v2 < 0 ? -v2 : v2) % 100),
        (int)(v3 / 100), (int)((v3 < 0 ? -v3 : v3) % 100),
        (int)(v4 / 100), (int)((v4 < 0 ? -v4 : v4) % 100));
    if (len > 0 && len < (int)sizeof(buf)) {
        HAL_UART_Transmit(&huart3, (uint8_t *)buf, len, 10);
    }
}