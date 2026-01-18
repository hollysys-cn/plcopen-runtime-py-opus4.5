/**
 * @file script_loader.c
 * @brief Python脚本加载和管理器实现
 */

#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include "script_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define PATH_SEPARATOR "\\"
#else
#include <dirent.h>
#include <unistd.h>
#define PATH_SEPARATOR "/"
#endif

/*******************************************************************************
 * 全局加载器
 ******************************************************************************/

static ScriptLoader g_loader = {0};

ScriptLoader* script_loader_get_global(void) {
    return &g_loader;
}

/*******************************************************************************
 * 辅助函数
 ******************************************************************************/

/**
 * @brief 从文件名解析优先级
 * 文件名格式: [优先级]_[名称].py, 如 01_main.py
 */
static INT parse_priority(const char* filename) {
    INT priority = 100;  /* 默认优先级 */
    
    if (filename == NULL) return priority;
    
    /* 尝试解析前缀数字 */
    char* endptr;
    long val = strtol(filename, &endptr, 10);
    if (endptr != filename && *endptr == '_') {
        priority = (INT)val;
    }
    
    return priority;
}

/**
 * @brief 从路径提取文件名（不含扩展名）
 */
static void extract_script_name(const char* path, char* name, size_t name_size) {
    if (path == NULL || name == NULL || name_size == 0) return;
    
    /* 找到最后的路径分隔符 */
    const char* filename = strrchr(path, '/');
    if (filename == NULL) {
        filename = strrchr(path, '\\');
    }
    filename = filename ? filename + 1 : path;
    
    /* 复制文件名 */
    strncpy(name, filename, name_size - 1);
    name[name_size - 1] = '\0';
    
    /* 移除 .py 扩展名 */
    char* dot = strrchr(name, '.');
    if (dot && strcmp(dot, ".py") == 0) {
        *dot = '\0';
    }
}

/**
 * @brief 获取文件修改时间
 */
static TIME get_file_mtime(const char* path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        return (TIME)st.st_mtime * 1000;  /* 转换为毫秒 */
    }
    return 0;
}

/**
 * @brief 检查文件是否存在
 */
static BOOL file_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0);
}

/*******************************************************************************
 * 脚本加载器实现
 ******************************************************************************/

int script_loader_init(ScriptLoader* loader, const char* scripts_dir) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (scripts_dir == NULL) {
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    memset(loader, 0, sizeof(ScriptLoader));
    strncpy(loader->scripts_dir, scripts_dir, MAX_SCRIPT_PATH - 1);
    
    /* 初始化Python解释器 */
    if (!Py_IsInitialized()) {
        /* 设置Python路径包含脚本目录 */
        Py_Initialize();
        
        /* 添加脚本目录到sys.path */
        PyObject* sys_path = PySys_GetObject("path");
        if (sys_path != NULL) {
            PyObject* scripts_path = PyUnicode_DecodeFSDefault(scripts_dir);
            if (scripts_path != NULL) {
                PyList_Append(sys_path, scripts_path);
                Py_DECREF(scripts_path);
            }
        }
        
        loader->python_initialized = TRUE;
    }
    
    loader->initialized = TRUE;
    
    return PLCOPEN_OK;
}

void script_loader_destroy(ScriptLoader* loader) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    /* 卸载所有脚本 */
    for (UINT i = 0; i < loader->script_count; i++) {
        if (loader->scripts[i].py_module != NULL) {
            Py_XDECREF((PyObject*)loader->scripts[i].py_module);
            loader->scripts[i].py_module = NULL;
        }
        if (loader->scripts[i].py_execute_func != NULL) {
            Py_XDECREF((PyObject*)loader->scripts[i].py_execute_func);
            loader->scripts[i].py_execute_func = NULL;
        }
    }
    
    /* 清理Python */
    if (loader->python_initialized) {
        Py_Finalize();
        loader->python_initialized = FALSE;
    }
    
    loader->script_count = 0;
    loader->initialized = FALSE;
}

int script_loader_scan(ScriptLoader* loader) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (!loader->initialized) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    
#ifdef _WIN32
    /* Windows目录扫描 */
    WIN32_FIND_DATAA find_data;
    char search_path[MAX_SCRIPT_PATH];
    snprintf(search_path, sizeof(search_path), "%s\\*.py", loader->scripts_dir);
    
    HANDLE find_handle = FindFirstFileA(search_path, &find_data);
    if (find_handle == INVALID_HANDLE_VALUE) {
        return PLCOPEN_OK;  /* 目录可能为空 */
    }
    
    loader->script_count = 0;
    
    do {
        if (loader->script_count >= MAX_SCRIPTS) break;
        if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (find_data.cFileName[0] == '_') continue;  /* 跳过以_开头的文件 */
        
        ScriptInfo* info = &loader->scripts[loader->script_count];
        memset(info, 0, sizeof(ScriptInfo));
        
        /* 构建完整路径 */
        snprintf(info->path, MAX_SCRIPT_PATH, "%s\\%s", 
                 loader->scripts_dir, find_data.cFileName);
        
        /* 提取脚本名称 */
        extract_script_name(find_data.cFileName, info->name, MAX_SCRIPT_NAME);
        
        /* 解析优先级 */
        info->priority = parse_priority(find_data.cFileName);
        
        /* 获取修改时间 */
        info->last_modified = get_file_mtime(info->path);
        
        info->status = SCRIPT_STATUS_UNKNOWN;
        info->enabled = TRUE;
        
        loader->script_count++;
        
    } while (FindNextFileA(find_handle, &find_data));
    
    FindClose(find_handle);
    
#else
    /* Unix/Linux目录扫描 */
    DIR* dir = opendir(loader->scripts_dir);
    if (dir == NULL) {
        return PLCOPEN_OK;  /* 目录可能不存在 */
    }
    
    loader->script_count = 0;
    struct dirent* entry;
    
    while ((entry = readdir(dir)) != NULL) {
        if (loader->script_count >= MAX_SCRIPTS) break;
        
        /* 跳过非.py文件 */
        const char* ext = strrchr(entry->d_name, '.');
        if (ext == NULL || strcmp(ext, ".py") != 0) continue;
        
        /* 跳过以_开头的文件 */
        if (entry->d_name[0] == '_') continue;
        
        ScriptInfo* info = &loader->scripts[loader->script_count];
        memset(info, 0, sizeof(ScriptInfo));
        
        /* 构建完整路径 */
        snprintf(info->path, MAX_SCRIPT_PATH, "%s/%s", 
                 loader->scripts_dir, entry->d_name);
        
        /* 提取脚本名称 */
        extract_script_name(entry->d_name, info->name, MAX_SCRIPT_NAME);
        
        /* 解析优先级 */
        info->priority = parse_priority(entry->d_name);
        
        /* 获取修改时间 */
        info->last_modified = get_file_mtime(info->path);
        
        info->status = SCRIPT_STATUS_UNKNOWN;
        info->enabled = TRUE;
        
        loader->script_count++;
    }
    
    closedir(dir);
#endif
    
    /* 按优先级排序（简单冒泡排序） */
    for (UINT i = 0; i < loader->script_count - 1; i++) {
        for (UINT j = 0; j < loader->script_count - 1 - i; j++) {
            if (loader->scripts[j].priority > loader->scripts[j + 1].priority) {
                ScriptInfo temp = loader->scripts[j];
                loader->scripts[j] = loader->scripts[j + 1];
                loader->scripts[j + 1] = temp;
            }
        }
    }
    
    return PLCOPEN_OK;
}

int script_loader_load_all(ScriptLoader* loader) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (!loader->initialized) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    
    int result = PLCOPEN_OK;
    
    for (UINT i = 0; i < loader->script_count; i++) {
        int r = script_loader_load(loader, loader->scripts[i].name);
        if (r != PLCOPEN_OK) {
            result = r;
        }
    }
    
    return result;
}

int script_loader_load(ScriptLoader* loader, const char* script_name) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (!loader->initialized || script_name == NULL) {
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    /* 查找脚本 */
    ScriptInfo* info = script_loader_get_info(loader, script_name);
    if (info == NULL) {
        return PLCOPEN_ERROR_NOT_FOUND;
    }
    
    /* 卸载已加载的模块 */
    if (info->py_module != NULL) {
        Py_XDECREF((PyObject*)info->py_module);
        info->py_module = NULL;
    }
    if (info->py_execute_func != NULL) {
        Py_XDECREF((PyObject*)info->py_execute_func);
        info->py_execute_func = NULL;
    }
    
    /* 导入模块 */
    PyObject* module_name = PyUnicode_DecodeFSDefault(info->name);
    if (module_name == NULL) {
        info->status = SCRIPT_STATUS_ERROR;
        return PLCOPEN_ERROR_OUT_OF_MEMORY;
    }
    
    PyObject* module = PyImport_Import(module_name);
    Py_DECREF(module_name);
    
    if (module == NULL) {
        PyErr_Print();
        info->status = SCRIPT_STATUS_ERROR;
        return PLCOPEN_ERROR_NOT_FOUND;
    }
    
    /* 查找execute函数 */
    PyObject* execute_func = PyObject_GetAttrString(module, "execute");
    if (execute_func == NULL || !PyCallable_Check(execute_func)) {
        PyErr_Clear();
        Py_XDECREF(execute_func);
        /* execute函数可选 */
        execute_func = NULL;
    }
    
    info->py_module = module;
    info->py_execute_func = execute_func;
    info->status = SCRIPT_STATUS_LOADED;
    
    printf("[ScriptLoader] Loaded script: %s\n", info->name);
    
    return PLCOPEN_OK;
}

int script_loader_unload(ScriptLoader* loader, const char* script_name) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    ScriptInfo* info = script_loader_get_info(loader, script_name);
    if (info == NULL) {
        return PLCOPEN_ERROR_NOT_FOUND;
    }
    
    if (info->py_module != NULL) {
        Py_XDECREF((PyObject*)info->py_module);
        info->py_module = NULL;
    }
    if (info->py_execute_func != NULL) {
        Py_XDECREF((PyObject*)info->py_execute_func);
        info->py_execute_func = NULL;
    }
    
    info->status = SCRIPT_STATUS_STOPPED;
    
    printf("[ScriptLoader] Unloaded script: %s\n", info->name);
    
    return PLCOPEN_OK;
}

int script_loader_reload(ScriptLoader* loader, const char* script_name) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    ScriptInfo* info = script_loader_get_info(loader, script_name);
    if (info == NULL) {
        return PLCOPEN_ERROR_NOT_FOUND;
    }
    
    /* 重新加载模块 */
    if (info->py_module != NULL) {
        PyObject* reloaded = PyImport_ReloadModule((PyObject*)info->py_module);
        if (reloaded == NULL) {
            PyErr_Print();
            info->status = SCRIPT_STATUS_ERROR;
            return PLCOPEN_ERROR_INVALID_PARAMETER;
        }
        
        Py_DECREF((PyObject*)info->py_module);
        info->py_module = reloaded;
        
        /* 重新获取execute函数 */
        if (info->py_execute_func != NULL) {
            Py_DECREF((PyObject*)info->py_execute_func);
        }
        
        PyObject* execute_func = PyObject_GetAttrString(reloaded, "execute");
        if (execute_func != NULL && PyCallable_Check(execute_func)) {
            info->py_execute_func = execute_func;
        } else {
            PyErr_Clear();
            Py_XDECREF(execute_func);
            info->py_execute_func = NULL;
        }
        
        info->last_modified = get_file_mtime(info->path);
        info->status = SCRIPT_STATUS_LOADED;
        
        printf("[ScriptLoader] Reloaded script: %s\n", info->name);
    }
    
    return PLCOPEN_OK;
}

int script_loader_execute_all(ScriptLoader* loader, LREAL dt) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (!loader->initialized) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    
    int result = PLCOPEN_OK;
    
    for (UINT i = 0; i < loader->script_count; i++) {
        if (loader->scripts[i].enabled && 
            loader->scripts[i].status == SCRIPT_STATUS_LOADED) {
            int r = script_loader_execute(loader, loader->scripts[i].name, dt);
            if (r != PLCOPEN_OK) {
                result = r;
            }
        }
    }
    
    return result;
}

int script_loader_execute(ScriptLoader* loader, const char* script_name, LREAL dt) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    ScriptInfo* info = script_loader_get_info(loader, script_name);
    if (info == NULL) {
        return PLCOPEN_ERROR_NOT_FOUND;
    }
    
    if (info->py_execute_func == NULL) {
        return PLCOPEN_OK;  /* 没有execute函数，跳过 */
    }
    
    info->status = SCRIPT_STATUS_RUNNING;
    
    /* 调用execute(dt) */
    PyObject* args = Py_BuildValue("(d)", dt);
    if (args == NULL) {
        info->status = SCRIPT_STATUS_ERROR;
        return PLCOPEN_ERROR_OUT_OF_MEMORY;
    }
    
    PyObject* result = PyObject_CallObject((PyObject*)info->py_execute_func, args);
    Py_DECREF(args);
    
    if (result == NULL) {
        PyErr_Print();
        info->status = SCRIPT_STATUS_ERROR;
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    Py_DECREF(result);
    
    info->execution_count++;
    info->status = SCRIPT_STATUS_LOADED;
    
    return PLCOPEN_OK;
}

int script_loader_check_changes(ScriptLoader* loader) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (!loader->initialized) {
        return 0;
    }
    
    int changes = 0;
    
    for (UINT i = 0; i < loader->script_count; i++) {
        ScriptInfo* info = &loader->scripts[i];
        
        /* 检查文件是否存在 */
        if (!file_exists(info->path)) {
            if (info->status != SCRIPT_STATUS_STOPPED) {
                script_loader_unload(loader, info->name);
                changes++;
            }
            continue;
        }
        
        /* 检查修改时间 */
        TIME current_mtime = get_file_mtime(info->path);
        if (current_mtime != info->last_modified) {
            script_loader_reload(loader, info->name);
            changes++;
        }
    }
    
    return changes;
}

ScriptInfo* script_loader_get_info(ScriptLoader* loader, const char* script_name) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    
    if (script_name == NULL) {
        return NULL;
    }
    
    for (UINT i = 0; i < loader->script_count; i++) {
        if (strcmp(loader->scripts[i].name, script_name) == 0) {
            return &loader->scripts[i];
        }
    }
    
    return NULL;
}

UINT script_loader_get_count(ScriptLoader* loader) {
    if (loader == NULL) {
        loader = &g_loader;
    }
    return loader->script_count;
}
