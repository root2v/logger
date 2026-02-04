# 0. 基本
这是一个8级日志系统，可简易移植
- Writer：567
- Date：2026/02/03
- Version：v1.2
- Blog：[rootx-space](www.rootx.space)
- Github：[root2v/logger](https://github.com/root2v/logger)

# 1. 框架
## 1.1 日志分级
共包含8个等级
0. EMERG：系统不可用
1. ALERT：需要立即采取措施
2. CRIT：严重情况
3. ERR：错误
4. WARNING：警告
5. NOTICE：注意
6. INFO：信息
7. DEBUG：调试

## 1.2 核心功能
#### 1.2.1 记录日志：
记录格式：时间-消息等级-PID-模块名字-⽇志消息
`[2025-08-25 14:30:00] [INFO] [PID:1234] [SD_CARD] SD card mount success`
可设置触发阈值，严重等级低于触发阈值（等级值>触发阈值）的信息不予记录
#### 1.2.2 存储
1. 单个⽇志的⼤⼩允许配置
   超出单文件大小后新建日志
2. 所有⽇志的总⼤⼩允许配置
   总⼤⼩超出配置项后，⾃动删除最早的⽇志⽂件
#### 1.2.3 触发
1. 主动触发：
   调用`logger_log`函数，主动记录日志
2. 被动触发：
   在`logger_install_crash_handler`函数中注册信号函数
   捕获Linux产生的崩溃信号，触发记录日志，并立即退出（`_exit()`）
   此外也可自定义处理函数，进行除记录外其他处理


# 2. 源码
## 2.1 数据
#### 2.1.1 `g_fp`
- 类型：`FILE *`
- 作用：当前日志文件指针
#### 2.1.2 `g_log_dir`
- 类型：`char [256]`
- 作用：日志文件夹路径
#### 2.1.3 `g_single_max`
- 类型：`size_t`
- 作用：单文件最大大小
#### 2.1.4 `g_single_max`
- 类型：`size_t`
- 作用：总文件最大大小
#### 2.1.5 `g_single_max`
- 类型：`size_t`
- 作用：总文件最大大小
#### 2.1.6 `g_level`
- 类型：`LOGGER_LEVEL_E`
- 作用：日志等级阈值

## 2.2 函数
#### 2.2.1 `logger_init`
- 声明：`int logger_init(const char *log_dir, size_t single_file_max, size_t total_size_max, LOGGER_LEVEL_E level);`
- 作用：初始化日志系统，设置日志文件夹路径、单文件最大大小、总文件最大大小和日志等级阈值
- 输入：
	- **log_dir**：日志文件夹路径
	- **single_file_max**：单文件最大大小（字节）
	- **total_size_max**：总文件最大大小（字节）
	- **level**：日志等级阈值
- 返回：
	- **0**：成功
	- **-1**：失败
- 其他：无

#### 2.2.2 `logger_install_crash_handler`
- 声明：`void logger_install_crash_handler(void);`
- 作用：安装程序崩溃时的信号处理函数，捕获Linux的崩溃信号
- 输入：无
- 返回：无
- 其他：调用`signal`函数连接Linux崩溃信号，可以自行配置回调函数，参考`crash_handler`

#### 2.2.3 `crash_handler`
- 声明：`static void crash_handler(int sig);`
- 作用：程序崩溃时的信号处理函数，记录崩溃日志并关闭日志文件，退出当前程序
- 输入：
	- **sig**：触发的信号编号
- 返回：无
- 其他：退出使用`_exit(1)`，立即退出

#### 2.2.4 `logger_log`
- 声明：`void logger_log(LOGGER_LEVEL_E level, const char *module, const char *fmt, ...);`
- 作用：记录一条日志，根据日志等级决定是否写入，并处理日志滚动和删除最旧日志
- 输入：
	- **level**：日志等级
	- **module** ：模块名称
	- **fmt,...**：格式化字符串及其参数
- 返回：无
- 其他：
	- 如果日志文件未打开或日志等级低于阈值，直接返回
	- 如果当前日志文件大小超过单文件最大限制，创建一个新的日志文件
	- 如果总日志大小超过总文件最大限制，删除最旧的日志文件

#### 2.2.5 `logger_close`
- 声明：`void logger_close(void);`
- 作用：关闭日志系统，关闭当前日志文件
- 输入：无
- 返回：无
- 其他：无

#### 2.2.6 `get_time`
- 声明：`static void get_time(char *buf, size_t len, int for_file);`
- 作用：获取当前时间字符串
- 输入：
	- **buf**：存放时间字符串的缓冲区
	- **len**：缓冲区长度
	- **for_file**：是否用于文件名
		- **1**：是，格式YYYYMMDD-HHMMSS
		- **0**：否，格式YYYY-MM-DD HH:MM:SS）
- 返回：无
- 其他：无

#### 2.2.7 `open_new_log`
- 声明：`static void open_new_log(void);`
- 作用：关闭当前日志文件 → 按当前时间创建并打开一个新的日志文件
- 输入：无
- 返回：无
- 其他：无

#### 2.2.8 `get_total_size`
- 声明：`static size_t get_total_size(void);`
- 作用：计算日志文件夹下所有日志文件的总大小
- 输入：无
- 返回：总大小（字节）
- 其他：无

#### 2.2.9 `remove_oldest_log`
- 声明：`static void remove_oldest_log(void);`
- 作用：删除目录下最旧的日志文件
- 输入：无
- 返回：无
- 其他：无

# 3. 使用案例
## 3.1 测试代码：
```c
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
```

## 3.2 编译运行
```bash
gcc logger.c main.c -o logger_demo
./logger_demo
```

# 4. 测试
## 4.1 Ubuntu
在Ubuntu24.04上进行测试，可以看到编译后生成了可执行文件`logger_demo`
运行`logger_demo`，会在当前目录下生成`logs`文件夹存放日志文件
查看生成的日志文件，前两条是主动触发的
```txt
[2026-02-04 18:06:16] [INFO] [PID:543] [SYSTEM] System start
[2026-02-04 18:06:16] [ERROR] [PID:543] [SD_CARD] Mount failed
```
第3条日志是由于`*p=1`访问空指针导致系统崩溃被动触发的
```
[2026-02-04 18:06:16] [CRIT] [PID:543] [CRASH] Program crashed, signal=11
```
![](https://picture-bed-1328050040.cos.ap-beijing.myqcloud.com/Ubuntu-test.png)
## 4.2 ZYNQ7020
在ZYNQ7020上运行xillinux系统进行测试
![zynq-1.jpg](https://picture-bed-1328050040.cos.ap-beijing.myqcloud.com/zynq-1.jpg)


远程连接，测试结果如图所示（这里的系统时间没有修改，所以显示的是2016年，但是不影响测试），测试结果与Ubuntu测试结果相同
![ZYNQ-test.png](https://picture-bed-1328050040.cos.ap-beijing.myqcloud.com/ZYNQ-test.png)

LCD UI查看文档：
![zynq-2.jpg](https://picture-bed-1328050040.cos.ap-beijing.myqcloud.com/zynq-2.jpg)

# 5. 工程管理
## 5.1 CMake
#### 5.1.1 CMakeLists
```cmake
cmake_minimum_required(VERSION 3.16)

project(logger_demo C)

# 可选：默认用较新的C标准（你的代码用到localtime_r等，C11更稳）
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# 生成库：logger
add_library(logger STATIC
    logger.c
)

target_include_directories(logger
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# Linux/POSIX: 给一些常用的特性宏（可选，但推荐）
if(UNIX AND NOT APPLE)
    target_compile_definitions(logger PRIVATE _POSIX_C_SOURCE=200809L)
endif()

# 编译警告（按需）
if(MSVC)
    target_compile_options(logger PRIVATE /W4)
else()
    target_compile_options(logger PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 生成可执行文件：demo
add_executable(demo
    main.c
)

target_link_libraries(demo PRIVATE logger)
```

#### 5.1.2 运行
```bash
mkdir -p build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Ubuntu运行结果（ZYNQ就不再测试了，结果相同）
![tmpD12B.png](https://picture-bed-1328050040.cos.ap-beijing.myqcloud.com/tmpD12B.png)


## 5.2 Git
[root2v/logger](https://github.com/root2v/logger)