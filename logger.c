#include "logger.h"
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdlib.h>

static FILE *g_fp = NULL;      // 当前日志文件指针
static char g_log_dir[256];    // 日志文件夹路径
static size_t g_single_max;    // 单文件最大大小
static size_t g_total_max;     // 总文件最大大小
static LOGGER_LEVEL_E g_level; // 日志等级阈值

static const char *level_str[] = {
    "EMERG", "ALERT", "CRIT", "ERROR",
    "WARN", "NOTICE", "INFO", "DEBUG"}; // 日志等级字符串

/*
 * @brief : 获取当前时间字符串
 * @param : buf       存放时间字符串的缓冲区
 * @param : len       缓冲区长度
 * @param : for_file  是否用于文件名（是：格式YYYYMMDD-HHMMSS；否：格式YYYY-MM-DD HH:MM:SS）
 * @return: 无
 * @note  : 无
 */
static void get_time(char *buf, size_t len, int for_file)
{
    time_t t = time(NULL); // 获取当前时间
    struct tm tm;          // 定义时间结构体
    localtime_r(&t, &tm);  // 转换为本地时间，localtime_r是线程安全版本

    if (for_file)
        strftime(buf, len, "%Y%m%d-%H%M%S", &tm); // 格式化时间字符串用于文件名
    else
        strftime(buf, len, "%Y-%m-%d %H:%M:%S", &tm); // 格式化时间字符串用于日志内容
}

/*
 * @brief : 关闭当前日志文件 → 按当前时间创建并打开一个新的日志文件
 * @param : 无
 * @return: 无
 * @note  : 无
 */
static void open_new_log(void)
{
    if (g_fp)
        fclose(g_fp); // 如果当前日志文件已打开，先关闭它

    char timebuf[32]; // 时间字符串缓冲区
    char path[512];   // 日志文件路径缓冲区

    get_time(timebuf, sizeof(timebuf), 1);                             // 获取当前时间字符串用于文件名
    snprintf(path, sizeof(path), "%s/log-%s.txt", g_log_dir, timebuf); // 构建日志文件路径，snprintf防止缓冲区溢出

    g_fp = fopen(path, "a"); // 打开新的日志文件，追加模式
}

/*
 * @brief : 计算日志文件夹下所有日志文件的总大小
 * @param : 无
 * @return: 总大小（字节）
 * @note  : 无
 */
static size_t get_total_size(void)
{
    DIR *dir = opendir(g_log_dir); // 打开日志文件夹
    if (!dir)
        return 0;

    struct dirent *ent; // 目录项指针
    struct stat st;     // 文件状态结构体
    char path[512];     // 文件路径缓冲区
    size_t total = 0;   // 总大小初始化为0

    while ((ent = readdir(dir))) // 遍历目录项
    {
        if (strncmp(ent->d_name, "log-", 4) == 0) // 只考虑日志文件
        {
            snprintf(path, sizeof(path), "%s/%s", g_log_dir, ent->d_name); // 构建完整路径
            if (stat(path, &st) == 0)                                      // 获取文件状态
                total += st.st_size;                                       // 累加文件大小
        }
    }
    closedir(dir); // 关闭目录
    return total;  // 返回总大小
}

/*
 * @brief : 删除目录下最旧的日志文件
 * @param : 无
 * @return: 无
 * @note  : 无
 */
static void remove_oldest_log(void)
{
    DIR *dir = opendir(g_log_dir); // 打开日志文件夹
    struct dirent *ent;            // 目录项指针
    char oldest[256] = {0};        // 最旧日志文件名

    while ((ent = readdir(dir))) // 遍历目录项
    {
        if (strncmp(ent->d_name, "log-", 4) == 0) // 只考虑日志文件
        {
            if (oldest[0] == 0 || strcmp(ent->d_name, oldest) < 0) // 比较文件名确定最旧文件
                strncpy(oldest, ent->d_name, sizeof(oldest));      // 更新最旧文件名
        }
    }
    closedir(dir); // 关闭目录

    if (oldest[0]) // 如果找到了最旧的日志文件
    {
        char path[512];                                           // 构建文件路径
        snprintf(path, sizeof(path), "%s/%s", g_log_dir, oldest); // 构建完整路径
        unlink(path);                                             // 删除最旧的日志文件
    }
}

/*
 * @brief : 初始化日志系统，设置日志文件夹路径、单文件最大大小、总文件最大大小和日志等级阈值
 * @param : log_dir          日志文件夹路径
 * @param : single_file_max  单文件最大大小（字节）
 * @param : total_size_max   总文件最大大小（字节）
 * @param : level            日志等级阈值
 * @return: 成功返回0，失败返回-1
 * @note  : 无
 */
int logger_init(const char *log_dir,
                size_t single_file_max,
                size_t total_size_max,
                LOGGER_LEVEL_E level)
{
    strncpy(g_log_dir, log_dir, sizeof(g_log_dir)); // 获取日志路径名
    mkdir(log_dir, 0755);                           // 尝试创建日志文件夹（已创建不冲突）权限：u(rwx)g(r-x)o(r-x)

    g_single_max = single_file_max; // 保存单文件最大大小，当当前日志文件写到 ≥ single_file_max时，关闭当前文件并创建一个新的日志文件（日志滚动）
    g_total_max = total_size_max;   // 保存总文件最大大小，当总大小写到 ≥ single_file_max时，删除最旧的日志文件，直到总大小 ≤ g_total_max
    g_level = level;                // 设置日志等级阈值，只允许严重程度 ≥ 当前阈值（等级值 ≤ 当前阈值）的日志写入

    open_new_log(); //
    return g_fp ? 0 : -1;
}

/*
 * @brief : 记录一条日志，根据日志等级决定是否写入，并处理日志滚动和删除最旧日志
 * @param : level   日志等级
 * @param : module  模块名称
 * @param : fmt,... 格式化字符串及其参数
 * @return: 无
 * @note  : 无
 */
void logger_log(LOGGER_LEVEL_E level,
                const char *module,
                const char *fmt, ...)
{
    if (!g_fp || level > g_level)
        return; // 如果日志文件未打开或日志等级低于阈值，直接返回

    char timebuf[32];                      // 时间字符串缓冲区
    get_time(timebuf, sizeof(timebuf), 0); // 获取当前时间字符串用于日志内容

    fprintf(g_fp, "[%s] [%s] [PID:%d] [%s] ",
            timebuf, level_str[level], getpid(), module); // 写入日志头：时间、等级、进程ID、模块名称

    va_list ap;              // 可变参数列表
    va_start(ap, fmt);       // 初始化可变参数列表
    vfprintf(g_fp, fmt, ap); // 写入格式化的日志内容
    va_end(ap);              // 清理可变参数列表

    fprintf(g_fp, "\n"); // 写入换行符
    fflush(g_fp);        // 刷新文件缓冲区，确保日志立即写入文件

    if (ftell(g_fp) >= g_single_max)
        open_new_log(); // 如果当前日志文件大小超过单文件最大限制，创建一个新的日志文件

    while (get_total_size() > g_total_max)
        remove_oldest_log(); // 如果总日志大小超过总文件最大限制，删除最旧的日志文件
}

/*
 * @brief : 程序崩溃时的信号处理函数，记录崩溃日志并关闭日志文件，然后退出程序
 * @param : sig 触发的信号编号
 * @return: 无
 * @note  : 无
 */
static void crash_handler(int sig)
{
    logger_log(MSG_CRIT, "CRASH", "Program crashed, signal=%d", sig); // 记录崩溃日志
    logger_close();                                                   // 关闭日志文件
    _exit(1);                                                         // 立即退出程序，避免调用析构函数引发更多问题
}

/*
 * @brief : 安装程序崩溃时的信号处理函数，捕获Linux的崩溃信号
 * @param : 无
 * @return: 无
 * @note  : 无
 */
void logger_install_crash_handler(void)
{
    signal(SIGSEGV, crash_handler); // 安装SIGSEGV信号处理函数
    signal(SIGABRT, crash_handler); // 安装SIGABRT信号处理函数
    // 可以根据需要添加更多信号
}

/*
 * @brief : 关闭日志系统，关闭当前日志文件
 * @param : 无
 * @return: 无
 * @note  : 无
 */
void logger_close(void)
{
    if (g_fp)
        fclose(g_fp);
}
