/**
 * @file function_block.c
 * @brief 功能块基础实现
 */

#include "function_block.h"
#include <string.h>

/* 目前基础功能块实现为内联函数，此文件保留用于未来扩展 */

/**
 * @brief 验证功能块有效性
 */
int fb_validate(FunctionBlock fb) {
    if (fb == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    if (header->vtable == NULL) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    
    return PLCOPEN_OK;
}

/**
 * @brief 获取功能块名称
 */
const char* fb_get_name(FunctionBlock fb) {
    if (fb == NULL) {
        return NULL;
    }
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    return header->name;
}

/**
 * @brief 获取功能块执行周期计数
 */
UDINT fb_get_cycle_count(FunctionBlock fb) {
    if (fb == NULL) {
        return 0;
    }
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    return header->cycle_count;
}
