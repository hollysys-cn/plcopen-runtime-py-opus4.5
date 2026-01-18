/**
 * @file pid.h
 * @brief PID控制器功能块
 * 
 * 实现了离散PID控制器，具有抗积分饱和和输出限幅功能。
 */

#ifndef PID_H
#define PID_H

#include "function_block.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * PID控制器状态结构
 ******************************************************************************/

typedef struct PID_State {
    /* 功能块头（必须是第一个成员） */
    FunctionBlockHeader header;
    
    /* 参数 */
    LREAL Kp;               /* 比例增益 */
    LREAL Ki;               /* 积分增益 */
    LREAL Kd;               /* 微分增益 */
    LREAL setpoint;         /* 设定值 */
    LREAL out_min;          /* 输出下限 */
    LREAL out_max;          /* 输出上限 */
    LREAL deadband;         /* 死区 */
    LREAL d_filter_coeff;   /* 微分滤波系数 (0-1, 0=无滤波) */
    
    /* 输入 */
    LREAL pv;               /* 过程变量（测量值） */
    BOOL enable;            /* 使能 */
    BOOL manual_mode;       /* 手动模式 */
    LREAL manual_output;    /* 手动模式下的输出值 */
    
    /* 输出 */
    LREAL output;           /* 控制输出 */
    LREAL error;            /* 当前误差 */
    BOOL saturated;         /* 输出是否饱和 */
    
    /* 内部状态 */
    LREAL integral;         /* 积分累积 */
    LREAL prev_error;       /* 上一次误差 */
    LREAL prev_pv;          /* 上一次过程变量 */
    LREAL derivative;       /* 滤波后的微分 */
    BOOL first_run;         /* 首次运行标志 */
} PID_State;

/*******************************************************************************
 * PID功能块接口
 ******************************************************************************/

/**
 * @brief 获取PID虚表
 */
const FunctionBlockVTable* pid_get_vtable(void);

/**
 * @brief 创建PID功能块
 * @param name 实例名称
 * @return PID状态指针，失败返回NULL
 */
PID_State* pid_create(const char* name);

/**
 * @brief 初始化PID功能块
 * @param state PID状态指针
 * @return PLCOPEN_OK 成功
 */
int pid_init(void* state);

/**
 * @brief 执行PID计算
 * @param state PID状态指针
 * @param dt 时间步长（秒）
 * @return PLCOPEN_OK 成功
 */
int pid_execute(void* state, LREAL dt);

/**
 * @brief 重置PID状态
 * @param state PID状态指针
 * @return PLCOPEN_OK 成功
 */
int pid_reset(void* state);

/**
 * @brief 销毁PID功能块
 * @param state PID状态指针
 */
void pid_destroy(void* state);

/**
 * @brief 获取PID状态大小
 */
size_t pid_get_state_size(void);

/*******************************************************************************
 * PID便捷函数
 ******************************************************************************/

/**
 * @brief 设置PID参数
 */
void pid_set_gains(PID_State* state, LREAL Kp, LREAL Ki, LREAL Kd);

/**
 * @brief 设置输出限制
 */
void pid_set_limits(PID_State* state, LREAL out_min, LREAL out_max);

/**
 * @brief 设置设定值
 */
void pid_set_setpoint(PID_State* state, LREAL setpoint);

/**
 * @brief 设置过程变量并执行计算
 */
LREAL pid_update(PID_State* state, LREAL pv, LREAL dt);

#ifdef __cplusplus
}
#endif

#endif /* PID_H */
