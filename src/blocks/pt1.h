/**
 * @file pt1.h
 * @brief 一阶惯性（PT1）功能块
 * 
 * 实现了一阶惯性滤波器，传递函数为 G(s) = K / (1 + Ts)
 */

#ifndef PT1_H
#define PT1_H

#include "function_block.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * PT1状态结构
 ******************************************************************************/

typedef struct PT1_State {
    /* 功能块头（必须是第一个成员） */
    FunctionBlockHeader header;
    
    /* 参数 */
    LREAL gain;             /* 增益 K */
    LREAL time_constant;    /* 时间常数 T (秒) */
    
    /* 输入 */
    LREAL input;            /* 输入信号 */
    BOOL enable;            /* 使能 */
    
    /* 输出 */
    LREAL output;           /* 输出信号 */
    
    /* 内部状态 */
    LREAL prev_output;      /* 上一次输出 */
    BOOL first_run;         /* 首次运行标志 */
} PT1_State;

/*******************************************************************************
 * PT1功能块接口
 ******************************************************************************/

/**
 * @brief 获取PT1虚表
 */
const FunctionBlockVTable* pt1_get_vtable(void);

/**
 * @brief 创建PT1功能块
 * @param name 实例名称
 * @return PT1状态指针，失败返回NULL
 */
PT1_State* pt1_create(const char* name);

/**
 * @brief 初始化PT1功能块
 * @param state PT1状态指针
 * @return PLCOPEN_OK 成功
 */
int pt1_init(void* state);

/**
 * @brief 执行PT1计算
 * @param state PT1状态指针
 * @param dt 时间步长（秒）
 * @return PLCOPEN_OK 成功
 */
int pt1_execute(void* state, LREAL dt);

/**
 * @brief 重置PT1状态
 * @param state PT1状态指针
 * @return PLCOPEN_OK 成功
 */
int pt1_reset(void* state);

/**
 * @brief 销毁PT1功能块
 * @param state PT1状态指针
 */
void pt1_destroy(void* state);

/**
 * @brief 获取PT1状态大小
 */
size_t pt1_get_state_size(void);

/*******************************************************************************
 * PT1便捷函数
 ******************************************************************************/

/**
 * @brief 设置PT1参数
 */
void pt1_set_params(PT1_State* state, LREAL gain, LREAL time_constant);

/**
 * @brief 设置输入并执行计算
 */
LREAL pt1_update(PT1_State* state, LREAL input, LREAL dt);

#ifdef __cplusplus
}
#endif

#endif /* PT1_H */
