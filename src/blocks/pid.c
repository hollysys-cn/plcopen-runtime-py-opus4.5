/**
 * @file pid.c
 * @brief PID控制器功能块实现
 */

#include "pid.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/*******************************************************************************
 * 静态虚表
 ******************************************************************************/

static const FunctionBlockVTable pid_vtable = {
    .init = pid_init,
    .execute = pid_execute,
    .reset = pid_reset,
    .destroy = pid_destroy,
    .get_state_size = pid_get_state_size,
};

const FunctionBlockVTable* pid_get_vtable(void) {
    return &pid_vtable;
}

/*******************************************************************************
 * PID功能块实现
 ******************************************************************************/

PID_State* pid_create(const char* name) {
    PID_State* state = (PID_State*)malloc(sizeof(PID_State));
    if (state == NULL) {
        return NULL;
    }
    
    memset(state, 0, sizeof(PID_State));
    fb_header_init(&state->header, FB_TYPE_PID, name, &pid_vtable);
    pid_init(state);
    
    return state;
}

int pid_init(void* state) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PID_State* pid = (PID_State*)state;
    
    /* 默认参数 */
    pid->Kp = 1.0;
    pid->Ki = 0.0;
    pid->Kd = 0.0;
    pid->setpoint = 0.0;
    pid->out_min = -1000.0;
    pid->out_max = 1000.0;
    pid->deadband = 0.0;
    pid->d_filter_coeff = 0.1;  /* 微分滤波系数 */
    
    /* 输入 */
    pid->pv = 0.0;
    pid->enable = TRUE;
    pid->manual_mode = FALSE;
    pid->manual_output = 0.0;
    
    /* 输出 */
    pid->output = 0.0;
    pid->error = 0.0;
    pid->saturated = FALSE;
    
    /* 内部状态 */
    pid->integral = 0.0;
    pid->prev_error = 0.0;
    pid->prev_pv = 0.0;
    pid->derivative = 0.0;
    pid->first_run = TRUE;
    
    pid->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

int pid_execute(void* state, LREAL dt) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PID_State* pid = (PID_State*)state;
    
    /* 检查时间步长有效性 */
    if (dt <= 0.0) {
        pid->header.status = FB_STATUS_ERROR;
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    /* 手动模式 */
    if (pid->manual_mode) {
        pid->output = CLAMP(pid->manual_output, pid->out_min, pid->out_max);
        pid->integral = 0.0;  /* 清除积分 */
        pid->header.status = FB_STATUS_OK;
        return PLCOPEN_OK;
    }
    
    /* 禁用时保持输出 */
    if (!pid->enable) {
        pid->header.status = FB_STATUS_OK;
        return PLCOPEN_OK;
    }
    
    /* 计算误差 */
    pid->error = pid->setpoint - pid->pv;
    
    /* 死区处理 */
    LREAL effective_error = pid->error;
    if (fabs(pid->error) < pid->deadband) {
        effective_error = 0.0;
    }
    
    /* 首次运行初始化 */
    if (pid->first_run) {
        pid->prev_error = effective_error;
        pid->prev_pv = pid->pv;
        pid->first_run = FALSE;
    }
    
    /* 比例项 */
    LREAL p_term = pid->Kp * effective_error;
    
    /* 积分项（带抗饱和） */
    LREAL i_term = 0.0;
    if (pid->Ki != 0.0) {
        /* 只有在输出未饱和时才累积积分 */
        if (!pid->saturated || 
            (pid->saturated && (effective_error * pid->integral < 0.0))) {
            pid->integral += effective_error * dt;
        }
        i_term = pid->Ki * pid->integral;
    }
    
    /* 微分项（基于PV变化，避免设定值突变引起的冲击） */
    LREAL d_term = 0.0;
    if (pid->Kd != 0.0) {
        LREAL raw_derivative = -(pid->pv - pid->prev_pv) / dt;
        
        /* 低通滤波 */
        pid->derivative = pid->derivative * (1.0 - pid->d_filter_coeff) + 
                          raw_derivative * pid->d_filter_coeff;
        
        d_term = pid->Kd * pid->derivative;
    }
    
    /* 计算总输出 */
    LREAL raw_output = p_term + i_term + d_term;
    
    /* 输出限幅 */
    pid->output = CLAMP(raw_output, pid->out_min, pid->out_max);
    
    /* 检测饱和状态 */
    pid->saturated = (raw_output < pid->out_min || raw_output > pid->out_max);
    
    /* 保存状态 */
    pid->prev_error = effective_error;
    pid->prev_pv = pid->pv;
    
    pid->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

int pid_reset(void* state) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PID_State* pid = (PID_State*)state;
    
    pid->integral = 0.0;
    pid->prev_error = 0.0;
    pid->prev_pv = pid->pv;
    pid->derivative = 0.0;
    pid->output = 0.0;
    pid->error = 0.0;
    pid->saturated = FALSE;
    pid->first_run = TRUE;
    
    pid->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

void pid_destroy(void* state) {
    /* PID不需要额外的资源释放 */
    (void)state;
}

size_t pid_get_state_size(void) {
    return sizeof(PID_State);
}

/*******************************************************************************
 * PID便捷函数
 ******************************************************************************/

void pid_set_gains(PID_State* state, LREAL Kp, LREAL Ki, LREAL Kd) {
    if (state == NULL) return;
    state->Kp = Kp;
    state->Ki = Ki;
    state->Kd = Kd;
}

void pid_set_limits(PID_State* state, LREAL out_min, LREAL out_max) {
    if (state == NULL) return;
    state->out_min = out_min;
    state->out_max = out_max;
}

void pid_set_setpoint(PID_State* state, LREAL setpoint) {
    if (state == NULL) return;
    state->setpoint = setpoint;
}

LREAL pid_update(PID_State* state, LREAL pv, LREAL dt) {
    if (state == NULL) return 0.0;
    state->pv = pv;
    pid_execute(state, dt);
    return state->output;
}
