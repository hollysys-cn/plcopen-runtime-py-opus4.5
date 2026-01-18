/**
 * @file test_pt1.c
 * @brief PT1功能块单元测试
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pt1.h"

#define TEST_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            printf("FAILED: %s\n", message); \
            return 1; \
        } else { \
            printf("PASSED: %s\n", message); \
        } \
    } while(0)

#define EPSILON 1e-6

/**
 * @brief 测试PT1初始化
 */
static int test_pt1_init(void) {
    printf("\n--- Test: PT1 Initialization ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    TEST_ASSERT(pt1->header.type == FB_TYPE_PT1, "PT1 type");
    TEST_ASSERT(pt1->header.status == FB_STATUS_OK, "PT1 status OK");
    TEST_ASSERT(fabs(pt1->gain - 1.0) < EPSILON, "Default gain = 1.0");
    TEST_ASSERT(fabs(pt1->time_constant - 1.0) < EPSILON, "Default time_constant = 1.0");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试阶跃响应
 */
static int test_pt1_step_response(void) {
    printf("\n--- Test: Step Response ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 1.0;
    pt1->time_constant = 1.0;
    pt1->input = 1.0;  /* 阶跃输入 */
    
    /* 执行多个周期 */
    double dt = 0.01;
    double final_value = pt1->gain * pt1->input;
    
    for (int i = 0; i < 500; i++) {
        pt1_execute(pt1, dt);
    }
    
    /* 经过5个时间常数后，应该接近稳态值（约99.3%） */
    double expected = final_value * (1.0 - exp(-5.0));
    TEST_ASSERT(fabs(pt1->output - expected) < 0.01, "Steady state reached (~99.3%)");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试增益
 */
static int test_pt1_gain(void) {
    printf("\n--- Test: Gain ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 2.5;
    pt1->time_constant = 0.1;
    pt1->input = 10.0;
    
    /* 执行足够多周期达到稳态 */
    for (int i = 0; i < 100; i++) {
        pt1_execute(pt1, 0.01);
    }
    
    /* 稳态输出 = K * input = 2.5 * 10 = 25 */
    TEST_ASSERT(fabs(pt1->output - 25.0) < 0.1, "Steady state = 25.0");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试时间常数
 */
static int test_pt1_time_constant(void) {
    printf("\n--- Test: Time Constant ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 1.0;
    pt1->time_constant = 1.0;
    pt1->input = 0.0;  /* 初始输入为0 */
    
    /* 首次执行初始化状态 */
    pt1_execute(pt1, 0.01);
    
    /* 现在施加阶跃输入 */
    pt1->input = 1.0;
    
    /* 在1个时间常数后，输出应该约为63.2%的稳态值 */
    double dt = 0.01;
    int steps = (int)(pt1->time_constant / dt);
    
    for (int i = 0; i < steps; i++) {
        pt1_execute(pt1, dt);
    }
    
    /* 期望值 = 1 - e^(-1) ≈ 0.632 */
    double expected = 1.0 - exp(-1.0);
    /* 使用较宽的容差，因为离散化有误差 */
    TEST_ASSERT(fabs(pt1->output - expected) < 0.1, "Output at T ≈ 63.2%");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试零时间常数
 */
static int test_pt1_zero_time_constant(void) {
    printf("\n--- Test: Zero Time Constant ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 2.0;
    pt1->time_constant = 0.0;  /* 无滤波 */
    pt1->input = 10.0;
    
    pt1_execute(pt1, 0.01);
    
    /* 零时间常数时，输出直接等于 K * input */
    TEST_ASSERT(fabs(pt1->output - 20.0) < EPSILON, "Direct output = 20.0");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试重置功能
 */
static int test_pt1_reset(void) {
    printf("\n--- Test: PT1 Reset ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 1.0;
    pt1->time_constant = 1.0;
    pt1->input = 100.0;
    
    /* 执行几个周期 */
    for (int i = 0; i < 50; i++) {
        pt1_execute(pt1, 0.1);
    }
    
    TEST_ASSERT(fabs(pt1->output) > EPSILON, "Output non-zero before reset");
    
    /* 重置 */
    pt1_reset(pt1);
    
    TEST_ASSERT(fabs(pt1->output) < EPSILON, "Output reset to 0");
    TEST_ASSERT(pt1->first_run == TRUE, "First run flag set");
    
    free(pt1);
    return 0;
}

/**
 * @brief 测试禁用状态
 */
static int test_pt1_disabled(void) {
    printf("\n--- Test: PT1 Disabled ---\n");
    
    PT1_State* pt1 = pt1_create("test_pt1");
    TEST_ASSERT(pt1 != NULL, "PT1 creation");
    
    pt1->gain = 1.0;
    pt1->time_constant = 1.0;
    pt1->input = 100.0;
    
    /* 执行一个周期获得初始输出 */
    pt1_execute(pt1, 0.1);
    double initial_output = pt1->output;
    
    /* 禁用 */
    pt1->enable = FALSE;
    pt1->input = 0.0;  /* 输入变化 */
    
    pt1_execute(pt1, 0.1);
    
    /* 禁用时输出应该保持不变 */
    TEST_ASSERT(fabs(pt1->output - initial_output) < EPSILON, "Output unchanged when disabled");
    
    free(pt1);
    return 0;
}

/*******************************************************************************
 * 主函数
 ******************************************************************************/

int main(void) {
    int failed = 0;
    
    printf("=== PT1 Function Block Tests ===\n");
    
    failed += test_pt1_init();
    failed += test_pt1_step_response();
    failed += test_pt1_gain();
    failed += test_pt1_time_constant();
    failed += test_pt1_zero_time_constant();
    failed += test_pt1_reset();
    failed += test_pt1_disabled();
    
    printf("\n=================================\n");
    if (failed == 0) {
        printf("All tests PASSED!\n");
        return 0;
    } else {
        printf("%d test(s) FAILED!\n", failed);
        return 1;
    }
}
