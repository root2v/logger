#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>
#include <stdarg.h>

// 日志等级
typedef enum
{
    MSG_EMERG = 0, // 系统不可用
    MSG_ALERT,     // 需要立即采取措施
    MSG_CRIT,      // 严重情况
    MSG_ERR,       // 错误
    MSG_WARNING,   // 警告
    MSG_NOTICE,    // 注意
    MSG_INFO,      // 信息
    MSG_DEBUG,     // 调试
    MSG_LEVEL_MAX, // 最大等级，用于边界检查
} LOGGER_LEVEL_E;

int logger_init(const char *log_dir,
                size_t single_file_max,
                size_t total_size_max,
                LOGGER_LEVEL_E level); // 初始化日志系统

void logger_close(void); // 关闭日志系统，关闭当前日志文件

void logger_log(LOGGER_LEVEL_E level,
                const char *module,
                const char *fmt, ...); // 记录一条日志

void logger_install_crash_handler(void); // 安装程序崩溃时的信号处理函数

/* 方便使用的宏 */
#define LOG_INFO(mod, fmt, ...) logger_log(MSG_INFO, mod, fmt, ##__VA_ARGS__)
#define LOG_ERR(mod, fmt, ...) logger_log(MSG_ERR, mod, fmt, ##__VA_ARGS__)
#define LOG_DBG(mod, fmt, ...) logger_log(MSG_DEBUG, mod, fmt, ##__VA_ARGS__)

#endif
