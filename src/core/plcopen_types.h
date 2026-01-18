/**
 * @file plcopen_types.h
 * @brief PLCOpen Runtime Types - C11 基础类型定义
 */

#ifndef PLCOPEN_TYPES_H
#define PLCOPEN_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * PLCOpen 基础数据类型（符合IEC 61131-3）
 ******************************************************************************/

/* 布尔类型 */
typedef bool BOOL;
#define TRUE  true
#define FALSE false

/* 整数类型 */
typedef int8_t   SINT;    /* -128 to 127 */
typedef int16_t  INT;     /* -32768 to 32767 */
typedef int32_t  DINT;    /* -2147483648 to 2147483647 */
typedef int64_t  LINT;    /* -2^63 to 2^63-1 */

typedef uint8_t  USINT;   /* 0 to 255 */
typedef uint16_t UINT;    /* 0 to 65535 */
typedef uint32_t UDINT;   /* 0 to 4294967295 */
typedef uint64_t ULINT;   /* 0 to 2^64-1 */

/* 浮点类型 */
typedef float  REAL;      /* 32位浮点 */
typedef double LREAL;     /* 64位浮点 */

/* 时间类型 (毫秒) */
typedef int64_t TIME;

/* 字节类型 */
typedef uint8_t  BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef uint64_t LWORD;

/*******************************************************************************
 * 功能块状态
 ******************************************************************************/

typedef enum {
    FB_STATUS_OK = 0,           /* 正常 */
    FB_STATUS_ERROR,            /* 一般错误 */
    FB_STATUS_NOT_INITIALIZED,  /* 未初始化 */
    FB_STATUS_INVALID_PARAM,    /* 参数无效 */
    FB_STATUS_BUSY,             /* 忙碌中 */
    FB_STATUS_DONE,             /* 执行完成 */
    FB_STATUS_TIMEOUT,          /* 超时 */
} FB_STATUS;

/*******************************************************************************
 * 错误码
 ******************************************************************************/

typedef enum {
    PLCOPEN_OK = 0,
    PLCOPEN_ERROR_NULL_POINTER,
    PLCOPEN_ERROR_INVALID_PARAMETER,
    PLCOPEN_ERROR_OUT_OF_MEMORY,
    PLCOPEN_ERROR_NOT_FOUND,
    PLCOPEN_ERROR_ALREADY_EXISTS,
    PLCOPEN_ERROR_NOT_INITIALIZED,
    PLCOPEN_ERROR_OVERFLOW,
    PLCOPEN_ERROR_UNDERFLOW,
} PLCOPEN_ERROR;

/*******************************************************************************
 * 辅助宏
 ******************************************************************************/

/* 限幅宏 */
#define CLAMP(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))

/* 绝对值宏 */
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* 符号函数 */
#define SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))

/* 比较浮点数是否接近 */
#define REAL_EQUAL(a, b, eps) (ABS((a) - (b)) < (eps))

/* 默认浮点精度 */
#define REAL_EPSILON 1e-6

#ifdef __cplusplus
}
#endif

#endif /* PLCOPEN_TYPES_H */
