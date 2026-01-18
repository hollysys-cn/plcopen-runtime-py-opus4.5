/**
 * @file function_block.h
 * @brief 功能块基础接口定义
 * 
 * 定义了功能块的通用接口，所有PLCOpen功能块都应实现这些接口。
 */

#ifndef FUNCTION_BLOCK_H
#define FUNCTION_BLOCK_H

#include "plcopen_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 功能块类型ID
 ******************************************************************************/

typedef enum {
    FB_TYPE_UNKNOWN = 0,
    FB_TYPE_PID,            /* PID控制器 */
    FB_TYPE_PT1,            /* 一阶惯性 */
    FB_TYPE_INTEGRATOR,     /* 积分器 */
    FB_TYPE_DERIVATIVE,     /* 微分器 */
    FB_TYPE_LIMITER,        /* 限幅器 */
    FB_TYPE_RAMP,           /* 斜坡生成器 */
    FB_TYPE_FILTER,         /* 滤波器 */
    /* 可扩展更多类型 */
    FB_TYPE_USER = 1000,    /* 用户自定义类型起始ID */
} FB_TYPE;

/*******************************************************************************
 * 功能块接口
 ******************************************************************************/

/**
 * @brief 功能块虚表（方法表）
 * 
 * 定义了功能块的通用操作接口
 */
typedef struct FunctionBlockVTable {
    /**
     * @brief 初始化功能块
     * @param state 功能块状态指针
     * @return PLCOPEN_OK 成功，其他值表示错误
     */
    int (*init)(void* state);
    
    /**
     * @brief 执行功能块一个周期
     * @param state 功能块状态指针
     * @param dt 时间步长（秒）
     * @return PLCOPEN_OK 成功，其他值表示错误
     */
    int (*execute)(void* state, LREAL dt);
    
    /**
     * @brief 重置功能块状态
     * @param state 功能块状态指针
     * @return PLCOPEN_OK 成功，其他值表示错误
     */
    int (*reset)(void* state);
    
    /**
     * @brief 销毁功能块
     * @param state 功能块状态指针
     */
    void (*destroy)(void* state);
    
    /**
     * @brief 获取状态大小
     * @return 状态结构体的大小
     */
    size_t (*get_state_size)(void);
} FunctionBlockVTable;

/**
 * @brief 功能块头信息
 * 
 * 所有功能块状态结构体的第一个成员必须是此头信息
 */
typedef struct FunctionBlockHeader {
    FB_TYPE type;                       /* 功能块类型 */
    const char* name;                   /* 功能块实例名称 */
    FB_STATUS status;                   /* 当前状态 */
    const FunctionBlockVTable* vtable;  /* 虚表指针 */
    UDINT cycle_count;                  /* 执行周期计数 */
} FunctionBlockHeader;

/**
 * @brief 通用功能块指针类型
 */
typedef void* FunctionBlock;

/*******************************************************************************
 * 通用操作函数
 ******************************************************************************/

/**
 * @brief 初始化功能块头信息
 */
static inline void fb_header_init(FunctionBlockHeader* header, 
                                   FB_TYPE type,
                                   const char* name,
                                   const FunctionBlockVTable* vtable) {
    header->type = type;
    header->name = name;
    header->status = FB_STATUS_NOT_INITIALIZED;
    header->vtable = vtable;
    header->cycle_count = 0;
}

/**
 * @brief 执行功能块
 */
static inline int fb_execute(FunctionBlock fb, LREAL dt) {
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    if (header == NULL || header->vtable == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    if (header->vtable->execute == NULL) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    int result = header->vtable->execute(fb, dt);
    if (result == PLCOPEN_OK) {
        header->cycle_count++;
    }
    return result;
}

/**
 * @brief 重置功能块
 */
static inline int fb_reset(FunctionBlock fb) {
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    if (header == NULL || header->vtable == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    if (header->vtable->reset == NULL) {
        return PLCOPEN_ERROR_NOT_INITIALIZED;
    }
    return header->vtable->reset(fb);
}

/**
 * @brief 获取功能块类型
 */
static inline FB_TYPE fb_get_type(FunctionBlock fb) {
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    return header ? header->type : FB_TYPE_UNKNOWN;
}

/**
 * @brief 获取功能块状态
 */
static inline FB_STATUS fb_get_status(FunctionBlock fb) {
    FunctionBlockHeader* header = (FunctionBlockHeader*)fb;
    return header ? header->status : FB_STATUS_ERROR;
}

/**
 * @brief 获取功能块执行周期计数
 */
UDINT fb_get_cycle_count(FunctionBlock fb);

#ifdef __cplusplus
}
#endif

#endif /* FUNCTION_BLOCK_H */
