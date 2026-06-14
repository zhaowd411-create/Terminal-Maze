// ==========================================
// 文件名: level3.c
// 描述: 34x22 战术弹幕房 (50发弹药上限)
// ==========================================
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "cross_os.h"
#include "physics_engine.h"
#include "levels.h"

static bool is_key_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static void wall(int x1, int y1, int x2, int y2) { BubbleProp no = {0}; create_collide(x1, y1, x2, y2, "█", true, no); }

// 【核心修改】：内存池压缩，全场最多存在 50 发子弹
#define MAX_BULLETS 50
typedef struct { int x, y, dx, dy; bool is_boss; bool active; } Bullet;
static Bullet bullets[MAX_BULLETS];

static void fire_bullet(int x, int y, int dx, int dy, bool is_boss) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].x = x; bullets[i].y = y; 
            bullets[i].dx = dx; bullets[i].dy = dy;
            bullets[i].is_boss = is_boss; bullets[i].active = true; break;
        }
    }
}

static void clear_all_bullets() {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].active) { engine_clear_overlay(bullets[i].x, bullets[i].y); bullets[i].active = false; }
    }
}

typedef struct { int x, y, hp, align_timer, diag_timer; bool alive; } BossCore;
static BossCore cores[8];

static void build_level_3() {
    setup_map(34, 22); BubbleProp no = {0};
    create_collide(0, 0, 33, 21, " ", false, no);
    wall(0, 0, 33, 0); wall(0, 21, 33, 21); wall(0, 1, 0, 20); wall(33, 1, 33, 20); 

    for (int x = 1; x <= 32; x++) create_collide(x, 1, x, 1, "#", true, no);
    create_collide(16, 0, 16, 0, "E", false, no);

    int cx[8] = {2, 16, 31, 2, 31, 2, 16, 31};
    int cy[8] = {2, 2, 2, 11, 11, 20, 20, 20};
    for(int i=0; i<8; i++) {
        cores[i].x = cx[i]; cores[i].y = cy[i];
        cores[i].hp = 3; cores[i].align_timer = 0; cores[i].diag_timer = 0; cores[i].alive = true;
    }
}

bool run_level_3(int* global_stars) {
    srand((unsigned)time(NULL));

RESTART_LEVEL:
    printf("\033[2J"); fflush(stdout);
    build_level_3();
    
    BubbleProp no = {0}; create_collide(16, 11, 16, 11, "#", true, no);

    int hero_x = 16, hero_y = 18; int last_dx = 0, last_dy = -1; 
    int targets = 8; bool locked = true; char hud_text[128];
    int tick_timer = 0, boss_aim_timer = 0, player_move_timer = 0, player_shoot_timer = 1000; 
    bool need_render = true; int event_state = 0; 

    for (int i=0; i<MAX_BULLETS; i++) bullets[i].active = false;

    while (1) {
        if (need_render) {
            if (!locked) sprintf(hud_text, " 1-3 核心瓦解 (门禁已解除，前往 E 撤离！)            *: %d", *global_stars);
            else if (event_state == 0) sprintf(hud_text, " [系统] 摧毁场地中央的指令块(#)以启动防卫阵列        *: %d", *global_stars);
            else {
                if (player_shoot_timer >= 1000) sprintf(hud_text, " 1-3 最终防卫阵列 (武器: 就绪)         剩余机体: %d", targets);
                else sprintf(hud_text, " 1-3 最终防卫阵列 (武器: 冷却中...)    剩余机体: %d", targets);
            }
            render(hero_x, hero_y, hud_text); need_render = false; 
        }

        while (_kbhit()) { _getch(); }
        if (is_key_down('C') && is_key_down(VK_CONTROL)) return false; 
        
        int dx = 0, dy = 0;
        if (is_key_down('W') || is_key_down(VK_UP)) dy = -1;
        if (is_key_down('S') || is_key_down(VK_DOWN)) dy = 1;
        if (is_key_down('A') || is_key_down(VK_LEFT)) dx = -1;
        if (is_key_down('D') || is_key_down(VK_RIGHT)) dx = 1;
        
        // 【键位确定】：Space 射击
        bool trying_to_shoot = is_key_down(VK_SPACE);

        if (is_key_down(VK_BACK) && is_collide(hero_x - 1, hero_y, "#").is_hit) { engine_set_text(hero_x - 1, hero_y, " "); need_render = true; }
        if (is_key_down(VK_DELETE) && is_collide(hero_x + 1, hero_y, "#").is_hit) { engine_set_text(hero_x + 1, hero_y, " "); need_render = true; }

        if (event_state == 0 && !is_collide(16, 11, "#").is_hit) {
            event_state = 1; need_render = true; printf("\033[2J"); 
            for(int i=0; i<8; i++) create_collide(cores[i].x, cores[i].y, cores[i].x, cores[i].y, "O", true, no);
        }

        if (player_move_timer >= 60) {
            if (dx != 0 || dy != 0) {
                last_dx = dx; last_dy = dy;
                int tx = hero_x + dx, ty = hero_y + dy;
                bool stepped = false;
                for(int i=0; i<MAX_BULLETS; i++) if (bullets[i].active && bullets[i].is_boss && bullets[i].x == tx && bullets[i].y == ty) { stepped = true; break; }

                if (stepped) { clear_all_bullets(); goto RESTART_LEVEL; } 
                else {
                    if (is_collide(tx, ty, "E").is_hit && !locked) return true; 
                    if (!is_collide(tx, ty, "█").is_hit && !is_collide(tx, ty, "O").is_hit && !is_collide(tx, ty, "#").is_hit) { hero_x = tx; hero_y = ty; need_render = true; }
                }
            }
            player_move_timer = 0; 
        }

        if (trying_to_shoot && player_shoot_timer >= 1000) {
            fire_bullet(hero_x, hero_y, last_dx, last_dy, false);
            player_shoot_timer = 0; need_render = true; 
        }

        if (event_state == 1 && locked) {
            if (boss_aim_timer >= 1000) {
                for (int i = 0; i < 8; i++) {
                    if (cores[i].alive && (rand() % 100 < 35)) {
                        int aim_dx = 0, aim_dy = 0;
                        if (hero_x > cores[i].x) aim_dx = 1; else if (hero_x < cores[i].x) aim_dx = -1;
                        if (hero_y > cores[i].y) aim_dy = 1; else if (hero_y < cores[i].y) aim_dy = -1;
                        if (aim_dx != 0 || aim_dy != 0) fire_bullet(cores[i].x, cores[i].y, aim_dx, aim_dy, true);
                    }
                }
                boss_aim_timer = 0;
            }

            for (int i = 0; i < 8; i++) {
                if (!cores[i].alive) continue;
                int cdx = 0, cdy = 0;
                if (hero_x == cores[i].x) cdy = (hero_y > cores[i].y) ? 1 : -1;
                else if (hero_y == cores[i].y) cdx = (hero_x > cores[i].x) ? 1 : -1;

                if (cdx != 0 || cdy != 0) {
                    cores[i].align_timer += 20;
                    if (cores[i].align_timer >= 3000) { cores[i].align_timer = 2500; fire_bullet(cores[i].x, cores[i].y, cdx, cdy, true); }
                } else cores[i].align_timer = 0; 

                if (abs(hero_x - cores[i].x) == abs(hero_y - cores[i].y) && hero_x != cores[i].x) {
                    cores[i].diag_timer += 20;
                    if (cores[i].diag_timer >= 3000) { cores[i].diag_timer = 0; 
                        int ddx = (hero_x > cores[i].x) ? 1 : -1; int ddy = (hero_y > cores[i].y) ? 1 : -1;
                        fire_bullet(cores[i].x, cores[i].y, ddx, ddy, true);
                    }
                } else cores[i].diag_timer = 0;
            }
        }

        if (tick_timer >= 250) { 
            for (int i = 0; i < MAX_BULLETS; i++) if (bullets[i].active) engine_clear_overlay(bullets[i].x, bullets[i].y);
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets[i].active) continue;
                bullets[i].x += bullets[i].dx; bullets[i].y += bullets[i].dy;
                
                if (is_collide(bullets[i].x, bullets[i].y, "█").is_hit || is_collide(bullets[i].x, bullets[i].y, "#").is_hit) bullets[i].active = false; 
                else if (is_collide(bullets[i].x, bullets[i].y, "O").is_hit && !bullets[i].is_boss) {
                    bullets[i].active = false; 
                    for (int k = 0; k < 8; k++) {
                        if (cores[k].alive && cores[k].x == bullets[i].x && cores[k].y == bullets[i].y) {
                            cores[k].hp--; 
                            if (cores[k].hp <= 0) {
                                cores[k].alive = false; engine_set_text(cores[k].x, cores[k].y, " "); targets--; 
                                if (targets <= 0 && locked) {
                                    locked = false; clear_all_bullets();
                                    for(int tx=1; tx<=32; tx++) {
                                        engine_set_text(tx, 1, " "); (*global_stars)++; 
                                        sprintf(hud_text, " 1-3 核心瓦解 (门禁已解除，前往 E 撤离！)            *: %d", *global_stars);
                                        render(hero_x, hero_y, hud_text); Sleep(30); 
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets[i].active || bullets[i].is_boss) continue; 
                for (int j = 0; j < MAX_BULLETS; j++) {
                    if (!bullets[j].active || !bullets[j].is_boss) continue; 
                    bool same = (bullets[i].x == bullets[j].x && bullets[i].y == bullets[j].y);
                    bool swap = (bullets[i].x == bullets[j].x - bullets[j].dx && bullets[i].y == bullets[j].y - bullets[j].dy &&
                                 bullets[i].x - bullets[i].dx == bullets[j].x && bullets[i].y - bullets[i].dy == bullets[j].y);
                    if (same || swap) { bullets[i].active = false; bullets[j].active = false; }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active && bullets[i].is_boss && bullets[i].x == hero_x && bullets[i].y == hero_y) {
                    clear_all_bullets(); goto RESTART_LEVEL; 
                }
            }
            for (int i = 0; i < MAX_BULLETS; i++) if (bullets[i].active) engine_set_overlay(bullets[i].x, bullets[i].y, bullets[i].is_boss ? "*" : "\xE2\x97\x8F");
            
            tick_timer = 0; need_render = true; 
        }

        Sleep(20); tick_timer += 20; if (event_state == 1) boss_aim_timer += 20; player_move_timer += 20;
        if (player_shoot_timer < 1000) { player_shoot_timer += 20; if (player_shoot_timer >= 1000) need_render = true; }
    }
}