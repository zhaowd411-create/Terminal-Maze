// =========================================================================
// 文件名: physics_engine.h
// 描述: 终极工业级引擎 - 2Bit阵列压缩与位域结构体 (总内存消耗 < 2.5KB)
// =========================================================================

#ifndef PHYSICS_ENGINE_H
#define PHYSICS_ENGINE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { PLACE_BEFORE = 0, PLACE_AFTER = 1 } SpecialPlace;
typedef enum { DIR_UP = 0, DIR_RIGHT = 1, DIR_DOWN = 2, DIR_LEFT = 3 } Direction;

typedef struct { int num, length; bool dir_up, dir_down, is_moving; int move_vector_x, move_vector_y; } BubbleProp;
typedef struct { int id, x1, y1, x2, y2; char text[16]; bool collide_box; BubbleProp bubble; bool is_active; } Collider;

// 【终极黑魔法：C语言位域 (Bit-Fields)】
// 将原本占用 9 Bytes (对齐后可能12 Bytes) 的结构体，强行压缩成 1 Byte (8 bits)！
typedef struct {
    uint8_t is_hit : 1;  // 只占 1 bit (0~1)
    uint8_t dir    : 2;  // 只占 2 bit (0~3，完美容纳 Direction 枚举)
    uint8_t unused : 5;  // 剩余 5 bit 预留给未来拓展
} HitResult;

void setup_map(int width, int height);
Collider create_collide(int x1, int y1, int x2, int y2, const char* text, bool collide_box, BubbleProp bubble);
void delete_collide(Collider* target);
void add_special_collide(int x, int y, SpecialPlace place, const char* special_magic);
void engine_set_text(int x, int y, const char* text); 
bool has_special(int x, int y, const char* magic);
void clear_special(int x, int y);

// 全息投影接口
void engine_set_overlay(int x, int y, const char* text);
void engine_clear_overlay(int x, int y);

HitResult is_collide(int cursor_x, int cursor_y, const char* symbol);
HitResult is_collide_with_list(int cursor_x, int cursor_y, Collider* list, int list_count);
void render(int cursor_x, int cursor_y, const char* hud);

#endif // PHYSICS_ENGINE_H