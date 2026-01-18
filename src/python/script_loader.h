/**
 * @file script_loader.h
 * @brief Python脚本加载和管理器
 */

#ifndef SCRIPT_LOADER_H
#define SCRIPT_LOADER_H

#include "plcopen_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 常量定义
 ******************************************************************************/

#define MAX_SCRIPTS         32      /* 最大脚本数 */
#define MAX_SCRIPT_PATH     256     /* 最大脚本路径长度 */
#define MAX_SCRIPT_NAME     64      /* 最大脚本名称长度 */

/*******************************************************************************
 * 类型定义
 ******************************************************************************/

/**
 * @brief 脚本状态
 */
typedef enum {
    SCRIPT_STATUS_UNKNOWN = 0,
    SCRIPT_STATUS_LOADED,           /* 已加载 */
    SCRIPT_STATUS_RUNNING,          /* 运行中 */
    SCRIPT_STATUS_STOPPED,          /* 已停止 */
    SCRIPT_STATUS_ERROR,            /* 错误 */
} ScriptStatus;

/**
 * @brief 脚本信息
 */
typedef struct ScriptInfo {
    char name[MAX_SCRIPT_NAME];     /* 脚本名称 */
    char path[MAX_SCRIPT_PATH];     /* 脚本路径 */
    INT priority;                    /* 优先级 (从文件名解析) */
    ScriptStatus status;            /* 状态 */
    TIME last_modified;             /* 最后修改时间 */
    TIME last_executed;             /* 最后执行时间 */
    UDINT execution_count;          /* 执行次数 */
    BOOL enabled;                   /* 是否启用 */
    void* py_module;                /* Python模块对象 */
    void* py_execute_func;          /* execute函数对象 */
} ScriptInfo;

/**
 * @brief 脚本加载器
 */
typedef struct ScriptLoader {
    char scripts_dir[MAX_SCRIPT_PATH];  /* 脚本目录 */
    ScriptInfo scripts[MAX_SCRIPTS];    /* 脚本列表 */
    UINT script_count;                   /* 脚本数量 */
    BOOL initialized;                    /* 是否已初始化 */
    BOOL python_initialized;             /* Python是否已初始化 */
} ScriptLoader;

/*******************************************************************************
 * 全局加载器
 ******************************************************************************/

/**
 * @brief 获取全局脚本加载器
 */
ScriptLoader* script_loader_get_global(void);

/*******************************************************************************
 * 脚本加载器操作
 ******************************************************************************/

/**
 * @brief 初始化脚本加载器
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param scripts_dir 脚本目录路径
 * @return PLCOPEN_OK 成功
 */
int script_loader_init(ScriptLoader* loader, const char* scripts_dir);

/**
 * @brief 销毁脚本加载器
 * @param loader 加载器指针，NULL则使用全局加载器
 */
void script_loader_destroy(ScriptLoader* loader);

/**
 * @brief 扫描脚本目录
 * @param loader 加载器指针，NULL则使用全局加载器
 * @return PLCOPEN_OK 成功
 */
int script_loader_scan(ScriptLoader* loader);

/**
 * @brief 加载所有脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @return PLCOPEN_OK 成功
 */
int script_loader_load_all(ScriptLoader* loader);

/**
 * @brief 加载单个脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param script_name 脚本名称
 * @return PLCOPEN_OK 成功
 */
int script_loader_load(ScriptLoader* loader, const char* script_name);

/**
 * @brief 卸载脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param script_name 脚本名称
 * @return PLCOPEN_OK 成功
 */
int script_loader_unload(ScriptLoader* loader, const char* script_name);

/**
 * @brief 重新加载脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param script_name 脚本名称
 * @return PLCOPEN_OK 成功
 */
int script_loader_reload(ScriptLoader* loader, const char* script_name);

/**
 * @brief 执行所有脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param dt 时间步长
 * @return PLCOPEN_OK 成功
 */
int script_loader_execute_all(ScriptLoader* loader, LREAL dt);

/**
 * @brief 执行单个脚本
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param script_name 脚本名称
 * @param dt 时间步长
 * @return PLCOPEN_OK 成功
 */
int script_loader_execute(ScriptLoader* loader, const char* script_name, LREAL dt);

/**
 * @brief 检查脚本变更（热加载）
 * @param loader 加载器指针，NULL则使用全局加载器
 * @return 变更的脚本数量
 */
int script_loader_check_changes(ScriptLoader* loader);

/**
 * @brief 获取脚本信息
 * @param loader 加载器指针，NULL则使用全局加载器
 * @param script_name 脚本名称
 * @return 脚本信息指针，未找到返回NULL
 */
ScriptInfo* script_loader_get_info(ScriptLoader* loader, const char* script_name);

/**
 * @brief 获取脚本数量
 * @param loader 加载器指针，NULL则使用全局加载器
 * @return 脚本数量
 */
UINT script_loader_get_count(ScriptLoader* loader);

#ifdef __cplusplus
}
#endif

#endif /* SCRIPT_LOADER_H */
