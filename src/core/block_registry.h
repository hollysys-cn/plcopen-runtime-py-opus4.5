/**
 * @file block_registry.h
 * @brief 功能块注册表
 * 
 * 提供功能块类型注册和实例管理功能。
 */

#ifndef BLOCK_REGISTRY_H
#define BLOCK_REGISTRY_H

#include "function_block.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 常量定义
 ******************************************************************************/

#define MAX_BLOCK_TYPES     64      /* 最大注册类型数 */
#define MAX_BLOCK_INSTANCES 256     /* 最大实例数 */
#define MAX_BLOCK_NAME_LEN  64      /* 最大名称长度 */

/*******************************************************************************
 * 类型定义
 ******************************************************************************/

/**
 * @brief 功能块类型描述符
 */
typedef struct BlockTypeDescriptor {
    FB_TYPE type;                       /* 类型ID */
    const char* type_name;              /* 类型名称 */
    const FunctionBlockVTable* vtable;  /* 虚表 */
    size_t state_size;                  /* 状态结构体大小 */
} BlockTypeDescriptor;

/**
 * @brief 功能块实例记录
 */
typedef struct BlockInstance {
    UDINT id;                   /* 实例ID */
    char name[MAX_BLOCK_NAME_LEN];  /* 实例名称 */
    FunctionBlock block;        /* 功能块指针 */
    BOOL in_use;                /* 是否在使用中 */
} BlockInstance;

/**
 * @brief 功能块注册表
 */
typedef struct BlockRegistry {
    BlockTypeDescriptor types[MAX_BLOCK_TYPES];     /* 类型注册表 */
    UINT type_count;                                 /* 已注册类型数 */
    
    BlockInstance instances[MAX_BLOCK_INSTANCES];   /* 实例列表 */
    UINT instance_count;                             /* 活跃实例数 */
    UDINT next_instance_id;                          /* 下一个实例ID */
    
    BOOL initialized;                                /* 是否已初始化 */
} BlockRegistry;

/*******************************************************************************
 * 全局注册表
 ******************************************************************************/

/**
 * @brief 获取全局注册表实例
 */
BlockRegistry* registry_get_global(void);

/*******************************************************************************
 * 注册表操作
 ******************************************************************************/

/**
 * @brief 初始化注册表
 * @param registry 注册表指针，NULL则使用全局注册表
 * @return PLCOPEN_OK 成功
 */
int registry_init(BlockRegistry* registry);

/**
 * @brief 销毁注册表，释放所有资源
 * @param registry 注册表指针，NULL则使用全局注册表
 */
void registry_destroy(BlockRegistry* registry);

/**
 * @brief 注册功能块类型
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param type 类型ID
 * @param type_name 类型名称
 * @param vtable 虚表
 * @param state_size 状态结构体大小
 * @return PLCOPEN_OK 成功
 */
int registry_register_type(BlockRegistry* registry,
                           FB_TYPE type,
                           const char* type_name,
                           const FunctionBlockVTable* vtable,
                           size_t state_size);

/**
 * @brief 查找类型描述符
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param type 类型ID
 * @return 类型描述符指针，未找到返回NULL
 */
const BlockTypeDescriptor* registry_find_type(BlockRegistry* registry, FB_TYPE type);

/**
 * @brief 根据名称查找类型
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param type_name 类型名称
 * @return 类型ID，未找到返回FB_TYPE_UNKNOWN
 */
FB_TYPE registry_find_type_by_name(BlockRegistry* registry, const char* type_name);

/*******************************************************************************
 * 实例管理
 ******************************************************************************/

/**
 * @brief 创建功能块实例
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param type 功能块类型
 * @param name 实例名称
 * @return 功能块实例，失败返回NULL
 */
FunctionBlock registry_create_block(BlockRegistry* registry,
                                    FB_TYPE type,
                                    const char* name);

/**
 * @brief 根据名称查找实例
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param name 实例名称
 * @return 功能块实例，未找到返回NULL
 */
FunctionBlock registry_find_block(BlockRegistry* registry, const char* name);

/**
 * @brief 根据ID查找实例
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param id 实例ID
 * @return 功能块实例，未找到返回NULL
 */
FunctionBlock registry_find_block_by_id(BlockRegistry* registry, UDINT id);

/**
 * @brief 销毁功能块实例
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param name 实例名称
 * @return PLCOPEN_OK 成功
 */
int registry_destroy_block(BlockRegistry* registry, const char* name);

/**
 * @brief 获取所有实例数量
 * @param registry 注册表指针，NULL则使用全局注册表
 * @return 实例数量
 */
UINT registry_get_instance_count(BlockRegistry* registry);

/**
 * @brief 执行所有功能块
 * @param registry 注册表指针，NULL则使用全局注册表
 * @param dt 时间步长（秒）
 * @return PLCOPEN_OK 成功
 */
int registry_execute_all(BlockRegistry* registry, LREAL dt);

/*******************************************************************************
 * 内置类型注册
 ******************************************************************************/

/**
 * @brief 注册所有内置功能块类型
 * @param registry 注册表指针，NULL则使用全局注册表
 * @return PLCOPEN_OK 成功
 */
int registry_register_builtin_types(BlockRegistry* registry);

#ifdef __cplusplus
}
#endif

#endif /* BLOCK_REGISTRY_H */
