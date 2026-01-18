/**
 * @file pt1.c
 * @brief 一阶惯性（PT1）功能块实现
 * 
 * 离散化公式（后向欧拉法）：
 * y[n] = (K * x[n] * dt + T * y[n-1]) / (T + dt)
 */

#include "pt1.h"
#include <stdlib.h>
#include <string.h>

/*******************************************************************************
 * 静态虚表
 ******************************************************************************/

static const FunctionBlockVTable pt1_vtable = {
    .init = pt1_init,
    .execute = pt1_execute,
    .reset = pt1_reset,
    .destroy = pt1_destroy,
    .get_state_size = pt1_get_state_size,
};

const FunctionBlockVTable* pt1_get_vtable(void) {
    return &pt1_vtable;
}

/*******************************************************************************
 * PT1功能块实现
 ******************************************************************************/

PT1_State* pt1_create(const char* name) {
    PT1_State* state = (PT1_State*)malloc(sizeof(PT1_State));
    if (state == NULL) {
        return NULL;
    }
    
    memset(state, 0, sizeof(PT1_State));
    fb_header_init(&state->header, FB_TYPE_PT1, name, &pt1_vtable);
    pt1_init(state);
    
    return state;
}

int pt1_init(void* state) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PT1_State* pt1 = (PT1_State*)state;
    
    /* 默认参数 */
    pt1->gain = 1.0;
    pt1->time_constant = 1.0;
    
    /* 输入 */
    pt1->input = 0.0;
    pt1->enable = TRUE;
    
    /* 输出 */
    pt1->output = 0.0;
    
    /* 内部状态 */
    pt1->prev_output = 0.0;
    pt1->first_run = TRUE;
    
    pt1->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

int pt1_execute(void* state, LREAL dt) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PT1_State* pt1 = (PT1_State*)state;
    
    /* 检查时间步长有效性 */
    if (dt <= 0.0) {
        pt1->header.status = FB_STATUS_ERROR;
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    /* 禁用时保持输出 */
    if (!pt1->enable) {
        pt1->header.status = FB_STATUS_OK;
        return PLCOPEN_OK;
    }
    
    /* 首次运行初始化输出 */
    if (pt1->first_run) {
        pt1->prev_output = pt1->gain * pt1->input;
        pt1->output = pt1->prev_output;
        pt1->first_run = FALSE;
        pt1->header.status = FB_STATUS_OK;
        return PLCOPEN_OK;
    }
    
    /* 检查时间常数有效性 */
    LREAL T = pt1->time_constant;
    if (T <= 0.0) {
        /* 时间常数为0或负数，直接输出 */
        pt1->output = pt1->gain * pt1->input;
    } else {
        /* 后向欧拉离散化 */
        /* G(s) = K / (1 + Ts) */
        /* y[n] = (K * x[n] * dt + T * y[n-1]) / (T + dt) */
        LREAL alpha = dt / (T + dt);
        pt1->output = alpha * pt1->gain * pt1->input + 
                      (1.0 - alpha) * pt1->prev_output;
    }
    
    /* 保存状态 */
    pt1->prev_output = pt1->output;
    
    pt1->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

int pt1_reset(void* state) {
    if (state == NULL) {
        return PLCOPEN_ERROR_NULL_POINTER;
    }
    
    PT1_State* pt1 = (PT1_State*)state;
    
    pt1->output = 0.0;
    pt1->prev_output = 0.0;
    pt1->first_run = TRUE;
    
    pt1->header.status = FB_STATUS_OK;
    
    return PLCOPEN_OK;
}

void pt1_destroy(void* state) {
    /* PT1不需要额外的资源释放 */
    (void)state;
}

size_t pt1_get_state_size(void) {
    return sizeof(PT1_State);
}

/*******************************************************************************
 * PT1便捷函数
 ******************************************************************************/

void pt1_set_params(PT1_State* state, LREAL gain, LREAL time_constant) {
    if (state == NULL) return;
    state->gain = gain;
    state->time_constant = time_constant;
}

LREAL pt1_update(PT1_State* state, LREAL input, LREAL dt) {
    if (state == NULL) return 0.0;
    state->input = input;
    pt1_execute(state, dt);
    return state->output;
}
