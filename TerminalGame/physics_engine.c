// =========================================================================
// 文件名: physics_engine.c
// 描述: 8-Bit 独立全息层 (加入了玩家召唤物 A)
// =========================================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "physics_engine.h"
#include "cross_os.h"

#define T_EMPTY 0
#define T_WALL  (1 << 0)  
#define T_TOFU  (1 << 1)  
#define T_EXIT  (1 << 2)  
#define T_CORE  (1 << 3)  
#define T_STAR  (1 << 4)  
#define M_RLO   (1 << 5)  
#define M_ICE   (1 << 6)  
#define M_MUD   (1 << 7)  
#define M_SWAP  (1 << 8)  
#define ENTITY_MASK 0x001F 
#define MAGIC_MASK  0xFFE0 

static uint16_t* bit_map = NULL;     
static uint8_t*  overlay_map = NULL; 

static int map_w = 0, map_h = 0, global_id = 1;          

static uint16_t str_to_bit(const char* text) {
    if (strcmp(text, "█") == 0) return T_WALL;
    if (strcmp(text, "#") == 0) return T_TOFU;
    if (strcmp(text, "E") == 0) return T_EXIT;
    if (strcmp(text, "O") == 0) return T_CORE;
    if (strcmp(text, "*") == 0) return T_STAR;
    return T_EMPTY;
}

static uint16_t magic_to_bit(const char* magic) {
    if (strcmp(magic, "\xE2\x80\xAE") == 0) return M_RLO;
    if (strcmp(magic, "\xE2\x80\x8D") == 0) return M_ICE;
    if (strcmp(magic, "\xE2\x80\x8B") == 0) return M_MUD;
    if (strcmp(magic, "\xE2\x80\x8C") == 0) return M_SWAP;
    return T_EMPTY;
}

void setup_map(int width, int height) {
    map_w = width; map_h = height;
    bit_map = (uint16_t*)calloc(width * height, sizeof(uint16_t));
    overlay_map = (uint8_t*)calloc(width * height, sizeof(uint8_t));
}

Collider create_collide(int x1, int y1, int x2, int y2, const char* text, bool collide_box, BubbleProp bubble) {
    Collider c = { global_id++, x1, y1, x2, y2, "", collide_box, bubble, true };
    uint16_t entity_bit = str_to_bit(text);
    for (int y = y1; y <= y2; y++) {
        for (int x = x1; x <= x2; x++) {
            if (x >= 0 && x < map_w && y >= 0 && y < map_h) {
                bit_map[y * map_w + x] = (bit_map[y * map_w + x] & MAGIC_MASK) | entity_bit;
            }
        }
    }
    return c;
}

void delete_collide(Collider* target) {}
void engine_set_text(int x, int y, const char* text) {
    if (x >= 0 && x < map_w && y >= 0 && y < map_h) bit_map[y * map_w + x] = (bit_map[y * map_w + x] & MAGIC_MASK) | str_to_bit(text);
}
void add_special_collide(int x, int y, SpecialPlace place, const char* special_magic) {
    if (x >= 0 && x < map_w && y >= 0 && y < map_h) bit_map[y * map_w + x] |= magic_to_bit(special_magic);
}
bool has_special(int x, int y, const char* magic) {
    if (x < 0 || x >= map_w || y < 0 || y >= map_h) return false;
    return (bit_map[y * map_w + x] & magic_to_bit(magic)) != 0;
}
void clear_special(int x, int y) {
    if (x >= 0 && x < map_w && y >= 0 && y < map_h) bit_map[y * map_w + x] &= ENTITY_MASK; 
}

void engine_set_overlay(int x, int y, const char* text) {
    if (x >= 0 && x < map_w && y >= 0 && y < map_h) {
        int idx = y * map_w + x;
        if (strcmp(text, "\xE2\x97\x8F") == 0) overlay_map[idx] = 1; 
        else if (strcmp(text, "*") == 0) overlay_map[idx] = 2;       
        else if (strcmp(text, "V") == 0) overlay_map[idx] = 3;       
        else if (strcmp(text, "@") == 0) overlay_map[idx] = 4;
        else if (strcmp(text, "A") == 0) overlay_map[idx] = 5; // 【新增】: 玩家召唤物 A！
        else overlay_map[idx] = 0;
    }
}

void engine_clear_overlay(int x, int y) {
    if (x >= 0 && x < map_w && y >= 0 && y < map_h) overlay_map[y * map_w + x] = 0;
}

HitResult is_collide(int cursor_x, int cursor_y, const char* symbol) {
    HitResult res; res.is_hit = 0; res.dir = DIR_UP; 
    if (cursor_x < 0 || cursor_x >= map_w || cursor_y < 0 || cursor_y >= map_h) { res.is_hit = 1; return res; }
    uint16_t target_bit = str_to_bit(symbol);
    if (target_bit == 0) return res; 
    if (bit_map[cursor_y * map_w + cursor_x] & target_bit) res.is_hit = 1;
    return res;
}

HitResult is_collide_with_list(int cursor_x, int cursor_y, Collider* list, int list_count) {
    HitResult res; res.is_hit = 0; res.dir = DIR_UP; return res; 
}

void render(int cursor_x, int cursor_y, const char* hud) {
    printf("\033[?25l"); 
    int offset_y = (hud != NULL) ? 2 : 1; 
    if (hud != NULL) printf("\033[1;1H%s\033[K", hud);
    
    for (int y = 0; y < map_h; y++) {
        printf("\033[%d;1H", y + offset_y);
        for (int x = 0; x < map_w; x++) {
            int i = y * map_w + x;
            uint16_t bits = bit_map[i];
            uint8_t over = overlay_map[i];

            if (bits & M_RLO)  printf("\xE2\x80\xAE");
            if (bits & M_ICE)  printf("\xE2\x80\x8D");
            if (bits & M_MUD)  printf("\xE2\x80\x8B");
            if (bits & M_SWAP) printf("\xE2\x80\x8C");

            // 全黑白显示
            if (over == 1) printf("\xE2\x97\x8F");
            else if (over == 2) printf("*");
            else if (over == 3) printf("V");      
            else if (over == 4) printf("@");      
            else if (over == 5) printf("A");      
            else if (bits & T_WALL) printf("█");
            else if (bits & T_TOFU) printf("#");
            else if (bits & T_EXIT) printf("E");
            else if (bits & T_CORE) printf("O");
            else if (bits & T_STAR) printf("*");
            else printf(" ");
        }
        printf("\xE2\x80\xAC\033[K"); 
    }
    printf("\033[%d;%dH\033[?25h", cursor_y + offset_y, cursor_x + 1);
    fflush(stdout); 
}