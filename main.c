#include "logger.h"

int main(void)
{
    logger_init("./logs",
                1024 * 10, // 单文件 10KB
                1024 * 50, // 总大小 50KB
                MSG_DEBUG);

    logger_install_crash_handler();

    LOG_INFO("SYSTEM", "System start");
    LOG_ERR("SD_CARD", "Mount failed");

    int *p = NULL;
    *p = 1; // 触发崩溃日志

    logger_close();
    return 0;
}
