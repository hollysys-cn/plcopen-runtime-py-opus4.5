/**
 * @file block_registry.c
 * @brief 功能块注册表实现
 */

#include "block_registry.h"
#include "pid.h"
#include "pt1.h"
#include <stdlib.h>
#include <string.h>

/*******************************************************************************
 * 全局注册表
 ******************************************************************************/

static BlockRegistry g_registry = {0};

BlockRegistry* registry_get_global(void) {
    return &g_registry;
}

/*******************************************************************************
 * 注册表操作实现
 ******************************************************************************/

int registry_init(BlockRegistry* registry) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    memset(registry, 0, sizeof(BlockRegistry));
    registry->next_instance_id = 1;
    registry->initialized = TRUE;
    
    return PLCOPEN_OK;
}

void registry_destroy(BlockRegistry* registry) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    /* 销毁所有实例 */
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (registry->instances[i].in_use && registry->instances[i].block != NULL) {
            FunctionBlockHeader* header = (FunctionBlockHeader*)registry->instances[i].block;
            if (header->vtable && header->vtable->destroy) {
                header->vtable->destroy(registry->instances[i].block);
            }
            free(registry->instances[i].block);
            registry->instances[i].block = NULL;
            registry->instances[i].in_use = FALSE;
        }
    }
    
    registry->type_count = 0;
    registry->instance_count = 0;
    registry->initialized = FALSE;
}

int registry_register_type(BlockRegistry* registry,
                           FB_TYPE type,
                           const char* type_name,
                           const FunctionBlockVTable* vtable,
                           size_t state_size) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    if (type_name == NULL || vtable == NULL || state_size == 0) {
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    if (registry->type_count >= MAX_BLOCK_TYPES) {
        return PLCOPEN_ERROR_OVERFLOW;
    }
    
    /* 检查是否已注册 */
    for (UINT i = 0; i < registry->type_count; i++) {
        if (registry->types[i].type == type) {
            return PLCOPEN_ERROR_ALREADY_EXISTS;
        }
    }
    
    /* 注册新类型 */
    BlockTypeDescriptor* desc = &registry->types[registry->type_count];
    desc->type = type;
    desc->type_name = type_name;
    desc->vtable = vtable;
    desc->state_size = state_size;
    
    registry->type_count++;
    
    return PLCOPEN_OK;
}

const BlockTypeDescriptor* registry_find_type(BlockRegistry* registry, FB_TYPE type) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    for (UINT i = 0; i < registry->type_count; i++) {
        if (registry->types[i].type == type) {
            return &registry->types[i];
        }
    }
    
    return NULL;
}

FB_TYPE registry_find_type_by_name(BlockRegistry* registry, const char* type_name) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    if (type_name == NULL) {
        return FB_TYPE_UNKNOWN;
    }
    
    for (UINT i = 0; i < registry->type_count; i++) {
        if (strcmp(registry->types[i].type_name, type_name) == 0) {
            return registry->types[i].type;
        }
    }
    
    return FB_TYPE_UNKNOWN;
}

/*******************************************************************************
 * 实例管理实现
 ******************************************************************************/

FunctionBlock registry_create_block(BlockRegistry* registry,
                                    FB_TYPE type,
                                    const char* name) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    if (name == NULL) {
        return NULL;
    }
    
    /* 查找类型 */
    const BlockTypeDescriptor* desc = registry_find_type(registry, type);
    if (desc == NULL) {
        return NULL;
    }
    
    /* 检查名称是否已存在 */
    if (registry_find_block(registry, name) != NULL) {
        return NULL;
    }
    
    /* 查找空闲槽位 */
    BlockInstance* slot = NULL;
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (!registry->instances[i].in_use) {
            slot = &registry->instances[i];
            break;
        }
    }
    
    if (slot == NULL) {
        return NULL;  /* 没有空闲槽位 */
    }
    
    /* 分配功能块内存 */
    FunctionBlock block = malloc(desc->state_size);
    if (block == NULL) {
        return NULL;
    }
    
    memset(block, 0, desc->state_size);
    
    /* 初始化功能块头 */
    FunctionBlockHeader* header = (FunctionBlockHeader*)block;
    fb_header_init(header, type, name, desc->vtable);
    
    /* 调用初始化函数 */
    if (desc->vtable->init) {
        int result = desc->vtable->init(block);
        if (result != PLCOPEN_OK) {
            free(block);
            return NULL;
        }
    }
    
    header->status = FB_STATUS_OK;
    
    /* 记录实例 */
    slot->id = registry->next_instance_id++;
    strncpy(slot->name, name, MAX_BLOCK_NAME_LEN - 1);
    slot->name[MAX_BLOCK_NAME_LEN - 1] = '\0';
    slot->block = block;
    slot->in_use = TRUE;
    
    registry->instance_count++;
    
    return block;
}

FunctionBlock registry_find_block(BlockRegistry* registry, const char* name) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    if (name == NULL) {
        return NULL;
    }
    
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (registry->instances[i].in_use && 
            strcmp(registry->instances[i].name, name) == 0) {
            return registry->instances[i].block;
        }
    }
    
    return NULL;
}

FunctionBlock registry_find_block_by_id(BlockRegistry* registry, UDINT id) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (registry->instances[i].in_use && registry->instances[i].id == id) {
            return registry->instances[i].block;
        }
    }
    
    return NULL;
}

int registry_destroy_block(BlockRegistry* registry, const char* name) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    if (name == NULL) {
        return PLCOPEN_ERROR_INVALID_PARAMETER;
    }
    
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (registry->instances[i].in_use && 
            strcmp(registry->instances[i].name, name) == 0) {
            
            FunctionBlock block = registry->instances[i].block;
            FunctionBlockHeader* header = (FunctionBlockHeader*)block;
            
            /* 调用销毁函数 */
            if (header->vtable && header->vtable->destroy) {
                header->vtable->destroy(block);
            }
            
            free(block);
            
            registry->instances[i].block = NULL;
            registry->instances[i].in_use = FALSE;
            registry->instance_count--;
            
            return PLCOPEN_OK;
        }
    }
    
    return PLCOPEN_ERROR_NOT_FOUND;
}

UINT registry_get_instance_count(BlockRegistry* registry) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    return registry->instance_count;
}

int registry_execute_all(BlockRegistry* registry, LREAL dt) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    int result = PLCOPEN_OK;
    
    for (UINT i = 0; i < MAX_BLOCK_INSTANCES; i++) {
        if (registry->instances[i].in_use && registry->instances[i].block != NULL) {
            int r = fb_execute(registry->instances[i].block, dt);
            if (r != PLCOPEN_OK) {
                result = r;  /* 记录最后一个错误 */
            }
        }
    }
    
    return result;
}

/*******************************************************************************
 * 内置类型注册
 ******************************************************************************/

int registry_register_builtin_types(BlockRegistry* registry) {
    if (registry == NULL) {
        registry = &g_registry;
    }
    
    int result;
    
    /* 注册PID */
    result = registry_register_type(registry, FB_TYPE_PID, "PID",
                                    pid_get_vtable(), sizeof(PID_State));
    if (result != PLCOPEN_OK && result != PLCOPEN_ERROR_ALREADY_EXISTS) {
        return result;
    }
    
    /* 注册PT1 */
    result = registry_register_type(registry, FB_TYPE_PT1, "PT1",
                                    pt1_get_vtable(), sizeof(PT1_State));
    if (result != PLCOPEN_OK && result != PLCOPEN_ERROR_ALREADY_EXISTS) {
        return result;
    }
    
    return PLCOPEN_OK;
}
