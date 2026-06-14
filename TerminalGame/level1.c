// ==========================================
// 文件名: level1.c
// 描述: 纯阻塞事件驱动第一关
// ==========================================
#include <stdio.h>
#include <stdlib.h>
#include <time.h>     
#include "cross_os.h"
#include "physics_engine.h"
#include "levels.h"

// 纯阻塞按键读取 (CPU 0%)
int get_hacker_key() { 
    int key = _getch();
    if (key == 0 || key == 224) { 
        key = _getch();
        if (key == 72) return 'w'; 
        if (key == 80) return 's'; 
        if (key == 75) return 'a'; 
        if (key == 77) return 'd'; 
        if (key == 83) return 127; // 映射 Delete 键
    }
    return key;
}

static void wall(int x1, int y, int x2) {
    BubbleProp no_magic = {0};
    create_collide(x1, y, x2, y, "█", true, no_magic);
}

static void build_level_1() {
    setup_map(33, 17);
    BubbleProp no_magic = {0};
    create_collide(0, 0, 32, 16, " ", false, no_magic);
    wall(0, 0, 32); wall(0, 1, 0); wall(4, 1, 4); wall(6, 1, 6); wall(8, 1, 8); wall(10, 1, 10); wall(12, 1, 12); wall(14, 1, 14); wall(16, 1, 16); wall(18, 1, 18); wall(20, 1, 20); wall(24, 1, 24); wall(30, 1, 30); wall(32, 1, 32);
    wall(0, 2, 2); wall(4, 2, 4); wall(6, 2, 6); wall(8, 2, 8); wall(10, 2, 10); wall(12, 2, 12); wall(14, 2, 14); wall(16, 2, 16); wall(18, 2, 18); wall(20, 2, 20); wall(22, 2, 22); wall(24, 2, 24); wall(26, 2, 30); wall(32, 2, 32);
    wall(0, 3, 0); wall(2, 3, 2); wall(4, 3, 4); wall(14, 3, 14); wall(16, 3, 16); wall(22, 3, 22); wall(24, 3, 24); wall(26, 3, 26); wall(32, 3, 32);
    wall(0, 4, 0); wall(2, 4, 2); wall(4, 4, 4); wall(6, 4, 6); wall(8, 4, 12); wall(14, 4, 14); wall(16, 4, 16); wall(18, 4, 24); wall(26, 4, 28); wall(30, 4, 32);
    wall(0, 5, 0); wall(6, 5, 6); wall(8, 5, 8); wall(20, 5, 20); wall(32, 5, 32);
    wall(0, 6, 0); wall(2, 6, 4); wall(6, 6, 10); wall(12, 6, 14); wall(16, 6, 16); wall(18, 6, 18); wall(20, 6, 20); wall(22, 6, 24); wall(26, 6, 28); wall(30, 6, 32);
    wall(0, 7, 0); wall(2, 7, 2); wall(6, 7, 6); wall(14, 7, 14); wall(16, 7, 16); wall(18, 7, 18); wall(22, 7, 22); wall(24, 7, 24); wall(26, 7, 26); wall(32, 7, 32);
    wall(0, 8, 0); wall(2, 8, 16); wall(18, 8, 18); wall(20, 8, 22); wall(24, 8, 24); wall(26, 8, 32);
    wall(0, 9, 0); wall(4, 9, 4); wall(10, 9, 10); wall(12, 9, 12); wall(18, 9, 18); wall(24, 9, 24); wall(28, 9, 28); wall(30, 9, 30); wall(32, 9, 32);
    wall(0, 10, 0); wall(2, 10, 6); wall(8, 10, 10); wall(12, 10, 14); wall(16, 10, 18); wall(20, 10, 24); wall(26, 10, 28); wall(30, 10, 30); wall(32, 10, 32);
    wall(0, 11, 0); wall(2, 11, 2); wall(18, 11, 18); wall(24, 11, 24); wall(32, 11, 32);
    wall(0, 12, 0); wall(2, 12, 10); wall(12, 12, 12); wall(14, 12, 16); wall(18, 12, 20); wall(22, 12, 22); wall(24, 12, 26); wall(28, 12, 28); wall(30, 12, 30); wall(32, 12, 32);
    wall(0, 13, 0); wall(2, 13, 2); wall(12, 13, 12); wall(14, 13, 14); wall(16, 13, 16); wall(20, 13, 20); wall(22, 13, 22); wall(24, 13, 24); wall(26, 13, 26); wall(28, 13, 28); wall(30, 13, 30); wall(32, 13, 32);
    wall(0, 14, 0); wall(2, 14, 2); wall(4, 14, 4); wall(6, 14, 6); wall(8, 14, 10); wall(12, 14, 12); wall(14, 14, 14); wall(16, 14, 16); wall(18, 14, 24); wall(26, 14, 28); wall(30, 14, 30); wall(32, 14, 32);
    wall(0, 15, 0); wall(2, 15, 2); wall(4, 15, 4); wall(6, 15, 6); wall(8, 15, 8); wall(12, 15, 12); wall(14, 15, 14); wall(28, 15, 28); wall(30, 15, 30); wall(32, 15, 32);
    wall(0, 16, 32);

    create_collide(0, 15, 0, 15, " ", false, no_magic); 
    create_collide(32, 11, 32, 11, "E", false, no_magic); 

    srand((unsigned)time(NULL)); 
    int spawned = 0;
    while (spawned < 10) {
        int rx = rand() % 33; int ry = rand() % 17;
        if ((rx == 0 && ry == 15) || (rx == 32 && ry == 11)) continue;
        if (!is_collide(rx, ry, "█").is_hit && !is_collide(rx, ry, "*").is_hit) {
            create_collide(rx, ry, rx, ry, "*", false, no_magic);
            spawned++;
        }
    }
}

bool run_level_1(int* global_stars) {
    printf("\033[2J"); fflush(stdout);
    build_level_1();
    int hero_x = 0, hero_y = 15;
    char hud_text[128];

    // 纯阻塞循环，完全不吃 CPU
    while (1) {
        sprintf(hud_text, " 1-1 maybe it is just a normal maze with stars...      *: %d", *global_stars);
        render(hero_x, hero_y, hud_text);

        // 死等玩家按键！
        int key = get_hacker_key(); 
        if (key == 3) return false; 
        
        int dx = 0, dy = 0;
        if (key == 'w' || key == 'W') dy = -1;
        else if (key == 's' || key == 'S') dy = 1;
        else if (key == 'a' || key == 'A') dx = -1;
        else if (key == 'd' || key == 'D') dx = 1;
        
        if (dx == 0 && dy == 0) continue; // 如果按了废键，直接重置不运算！

        int target_x = hero_x + dx;
        int target_y = hero_y + dy;

        if (is_collide(target_x, target_y, "E").is_hit || (target_x == 32 && target_y == 11)) return true; 
        if (is_collide(target_x, target_y, "*").is_hit) { (*global_stars)++; engine_set_text(target_x, target_y, " "); }
        if (!is_collide(target_x, target_y, "█").is_hit) { hero_x = target_x; hero_y = target_y; }
    }
}