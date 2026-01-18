/**
 * @file main.c
 * @brief PLCOpen运行时主入口
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "plcopen_types.h"
#include "function_block.h"
#include "block_registry.h"
#include "pid.h"
#include "pt1.h"

#ifdef WITH_PYTHON
#include "script_loader.h"
#endif

#ifdef _WIN32
#include <windows.h>
#define SLEEP_MS(ms) Sleep(ms)
#else
#include <unistd.h>
#define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

/*******************************************************************************
 * 全局变量
 ******************************************************************************/

static volatile BOOL g_running = TRUE;
static LREAL g_cycle_time = 0.01;  /* 10ms 周期 */

/*******************************************************************************
 * 信号处理
 ******************************************************************************/

static void signal_handler(int sig) {
    (void)sig;
    printf("\nShutdown signal received...\n");
    g_running = FALSE;
}

/*******************************************************************************
 * 演示函数
 ******************************************************************************/

/**
 * @brief 运行C功能块演示
 */
static void demo_c_blocks(void) {
    printf("\n=== C Function Blocks Demo ===\n\n");
    
    /* 初始化注册表 */
    registry_init(NULL);
    registry_register_builtin_types(NULL);
    
    /* 创建PID控制器 */
    PID_State* pid = (PID_State*)registry_create_block(NULL, FB_TYPE_PID, "pid1");
    if (pid == NULL) {
        printf("Failed to create PID block\n");
        return;
    }
    
    /* 配置PID */
    pid->Kp = 2.0;
    pid->Ki = 0.5;
    pid->Kd = 0.1;
    pid->setpoint = 100.0;
    pid->out_min = 0.0;
    pid->out_max = 100.0;
    
    /* 创建PT1滤波器 */
    PT1_State* pt1 = (PT1_State*)registry_create_block(NULL, FB_TYPE_PT1, "filter1");
    if (pt1 == NULL) {
        printf("Failed to create PT1 block\n");
        registry_destroy(NULL);
        return;
    }
    
    /* 配置PT1 */
    pt1->gain = 1.0;
    pt1->time_constant = 0.5;
    
    /* 模拟控制过程 */
    LREAL pv = 0.0;       /* 过程变量 */
    LREAL noise = 0.0;    /* 噪声 */
    LREAL dt = 0.1;       /* 仿真步长 */
    
    printf("Time\tSetpoint\tPV\tFiltered\tOutput\n");
    printf("----\t--------\t--\t--------\t------\n");
    
    for (int i = 0; i < 50; i++) {
        /* 添加简单噪声 */
        noise = ((LREAL)(rand() % 100) / 100.0 - 0.5) * 2.0;
        
        /* 更新PID */
        pid->pv = pv + noise;
        pid_execute(pid, dt);
        
        /* 滤波输出 */
        pt1->input = pid->output;
        pt1_execute(pt1, dt);
        
        /* 简单的一阶系统响应 */
        pv += (pt1->output - pv) * 0.1;
        
        if (i % 5 == 0) {
            printf("%.1f\t%.1f\t\t%.2f\t%.2f\t\t%.2f\n",
                   i * dt, pid->setpoint, pv, pt1->output, pid->output);
        }
    }
    
    printf("\nPID Block executed %u cycles\n", fb_get_cycle_count(pid));
    printf("PT1 Block executed %u cycles\n", fb_get_cycle_count(pt1));
    
    /* 清理 */
    registry_destroy(NULL);
    
    printf("\n=== Demo Complete ===\n");
}

#ifdef WITH_PYTHON
/**
 * @brief 运行Python脚本演示
 */
static void demo_python_scripts(const char* scripts_dir) {
    printf("\n=== Python Scripts Demo ===\n\n");
    
    /* 初始化脚本加载器 */
    if (script_loader_init(NULL, scripts_dir) != PLCOPEN_OK) {
        printf("Failed to initialize script loader\n");
        return;
    }
    
    /* 扫描脚本目录 */
    script_loader_scan(NULL);
    printf("Found %u scripts\n", script_loader_get_count(NULL));
    
    /* 加载所有脚本 */
    script_loader_load_all(NULL);
    
    /* 执行脚本 */
    LREAL dt = 0.01;
    int loop_count = 0;
    
    while (g_running && loop_count < 100) {
        /* 检查脚本变更（热加载） */
        if (loop_count % 10 == 0) {
            int changes = script_loader_check_changes(NULL);
            if (changes > 0) {
                printf("Detected %d script changes\n", changes);
            }
        }
        
        /* 执行所有脚本 */
        script_loader_execute_all(NULL, dt);
        
        loop_count++;
        SLEEP_MS((int)(dt * 1000));
    }
    
    /* 清理 */
    script_loader_destroy(NULL);
    
    printf("\n=== Python Demo Complete ===\n");
}
#endif

/*******************************************************************************
 * 主函数
 ******************************************************************************/

static void print_usage(const char* program) {
    printf("PLCOpen Runtime v1.0.0\n\n");
    printf("Usage: %s [options]\n\n", program);
    printf("Options:\n");
    printf("  -d, --demo        Run C function blocks demo\n");
#ifdef WITH_PYTHON
    printf("  -s, --scripts DIR Run with Python scripts from DIR\n");
#endif
    printf("  -h, --help        Show this help message\n");
}

int main(int argc, char* argv[]) {
    /* 设置信号处理 */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    /* 解析命令行参数 */
    BOOL run_demo = FALSE;
    const char* scripts_dir = NULL;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--demo") == 0) {
            run_demo = TRUE;
        }
#ifdef WITH_PYTHON
        else if ((strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--scripts") == 0) 
                 && i + 1 < argc) {
            scripts_dir = argv[++i];
        }
#endif
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    /* 默认运行demo */
    if (!run_demo && scripts_dir == NULL) {
        run_demo = TRUE;
    }
    
    printf("PLCOpen Runtime Started\n");
    printf("================================\n");
    
    if (run_demo) {
        demo_c_blocks();
    }
    
#ifdef WITH_PYTHON
    if (scripts_dir != NULL) {
        demo_python_scripts(scripts_dir);
    }
#endif
    
    printf("\nPLCOpen Runtime Stopped\n");
    
    return 0;
}
