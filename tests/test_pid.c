/**
 * @file test_pid.c
 * @brief PID功能块单元测试
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pid.h"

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
 * @brief 测试PID初始化
 */
static int test_pid_init(void) {
    printf("\n--- Test: PID Initialization ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    TEST_ASSERT(pid->header.type == FB_TYPE_PID, "PID type");
    TEST_ASSERT(pid->header.status == FB_STATUS_OK, "PID status OK");
    TEST_ASSERT(fabs(pid->Kp - 1.0) < EPSILON, "Default Kp = 1.0");
    TEST_ASSERT(fabs(pid->Ki - 0.0) < EPSILON, "Default Ki = 0.0");
    TEST_ASSERT(fabs(pid->Kd - 0.0) < EPSILON, "Default Kd = 0.0");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试纯比例控制
 */
static int test_pid_proportional(void) {
    printf("\n--- Test: Proportional Control ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 2.0;
    pid->Ki = 0.0;
    pid->Kd = 0.0;
    pid->setpoint = 100.0;
    pid->pv = 50.0;
    
    pid_execute(pid, 0.1);
    
    /* 误差 = 100 - 50 = 50, 输出 = 2.0 * 50 = 100 */
    TEST_ASSERT(fabs(pid->error - 50.0) < EPSILON, "Error = 50.0");
    TEST_ASSERT(fabs(pid->output - 100.0) < EPSILON, "Output = 100.0");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试积分控制
 */
static int test_pid_integral(void) {
    printf("\n--- Test: Integral Control ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 0.0;
    pid->Ki = 1.0;
    pid->Kd = 0.0;
    pid->setpoint = 100.0;
    pid->pv = 50.0;
    
    /* 执行多个周期，积分累积 */
    for (int i = 0; i < 10; i++) {
        pid_execute(pid, 0.1);
    }
    
    /* 积分 = 10 * 50 * 0.1 = 50, 输出 = 1.0 * 50 = 50 */
    TEST_ASSERT(fabs(pid->integral - 50.0) < EPSILON, "Integral = 50.0");
    TEST_ASSERT(fabs(pid->output - 50.0) < EPSILON, "Output = 50.0");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试输出限幅
 */
static int test_pid_limits(void) {
    printf("\n--- Test: Output Limiting ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 10.0;
    pid->Ki = 0.0;
    pid->Kd = 0.0;
    pid->setpoint = 100.0;
    pid->pv = 0.0;
    pid->out_min = 0.0;
    pid->out_max = 50.0;
    
    pid_execute(pid, 0.1);
    
    /* 无限幅输出 = 10 * 100 = 1000，限幅后 = 50 */
    TEST_ASSERT(fabs(pid->output - 50.0) < EPSILON, "Output limited to 50.0");
    TEST_ASSERT(pid->saturated == TRUE, "Saturation flag set");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试抗积分饱和
 */
static int test_pid_antiwindup(void) {
    printf("\n--- Test: Anti-Windup ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 1.0;
    pid->Ki = 10.0;
    pid->Kd = 0.0;
    pid->setpoint = 100.0;
    pid->pv = 0.0;
    pid->out_min = 0.0;
    pid->out_max = 50.0;
    
    /* 执行多个周期，输出应该饱和 */
    for (int i = 0; i < 100; i++) {
        pid_execute(pid, 0.1);
    }
    
    /* 由于抗饱和，积分不应该无限增长 */
    /* 当输出饱和时，积分停止累积 */
    TEST_ASSERT(pid->saturated == TRUE, "Output saturated");
    TEST_ASSERT(fabs(pid->output - 50.0) < EPSILON, "Output at max limit");
    
    /* 现在让误差变为负值，积分应该能够减少 */
    pid->pv = 200.0;  /* 误差变为 -100 */
    for (int i = 0; i < 50; i++) {
        pid_execute(pid, 0.1);
    }
    
    /* 输出应该已经下降 */
    TEST_ASSERT(pid->output < 50.0, "Output decreased after negative error");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试重置功能
 */
static int test_pid_reset(void) {
    printf("\n--- Test: PID Reset ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 1.0;
    pid->Ki = 1.0;
    pid->setpoint = 100.0;
    pid->pv = 50.0;
    
    /* 执行几个周期 */
    for (int i = 0; i < 10; i++) {
        pid_execute(pid, 0.1);
    }
    
    TEST_ASSERT(fabs(pid->integral) > EPSILON, "Integral accumulated");
    
    /* 重置 */
    pid_reset(pid);
    
    TEST_ASSERT(fabs(pid->integral) < EPSILON, "Integral reset to 0");
    TEST_ASSERT(fabs(pid->output) < EPSILON, "Output reset to 0");
    TEST_ASSERT(pid->first_run == TRUE, "First run flag set");
    
    free(pid);
    return 0;
}

/**
 * @brief 测试手动模式
 */
static int test_pid_manual_mode(void) {
    printf("\n--- Test: Manual Mode ---\n");
    
    PID_State* pid = pid_create("test_pid");
    TEST_ASSERT(pid != NULL, "PID creation");
    
    pid->Kp = 10.0;
    pid->setpoint = 100.0;
    pid->pv = 50.0;
    pid->manual_mode = TRUE;
    pid->manual_output = 25.0;
    
    pid_execute(pid, 0.1);
    
    /* 手动模式下输出应该等于手动输出值 */
    TEST_ASSERT(fabs(pid->output - 25.0) < EPSILON, "Manual output = 25.0");
    
    free(pid);
    return 0;
}

/*******************************************************************************
 * 主函数
 ******************************************************************************/

int main(void) {
    int failed = 0;
    
    printf("=== PID Function Block Tests ===\n");
    
    failed += test_pid_init();
    failed += test_pid_proportional();
    failed += test_pid_integral();
    failed += test_pid_limits();
    failed += test_pid_antiwindup();
    failed += test_pid_reset();
    failed += test_pid_manual_mode();
    
    printf("\n=================================\n");
    if (failed == 0) {
        printf("All tests PASSED!\n");
        return 0;
    } else {
        printf("%d test(s) FAILED!\n", failed);
        return 1;
    }
}
