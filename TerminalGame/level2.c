// ==========================================
// 文件名: level2.c
// 描述: 22x7 死亡跑酷 (1行1弹，黄金节奏版)
// ==========================================
#include <stdio.h>
#include <stdlib.h>
#include "cross_os.h"
#include "physics_engine.h"
#include "levels.h"

static bool is_key_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

static void wall(int x1, int y1, int x2, int y2) { 
    BubbleProp no = {0}; 
    create_collide(x1, y1, x2, y2, "█", true, no); 
}

// ================== 弹跳子弹 ==================
#define MAX_BOUNCERS 5 // 恢复成 5 个，一层一个，拒绝无解死局！
typedef struct { 
    int x, y, dx; 
    int speed; 
    int timer; 
} Bouncer;

static Bouncer bouncers[MAX_BOUNCERS];

static void build_level_2() {
    setup_map(22, 7); // 保持 22 格宽的长走廊
    BubbleProp no = {0};
    create_collide(0, 0, 21, 6, " ", false, no);
    
    // 四周外墙
    wall(0, 0, 21, 0); 
    wall(0, 6, 21, 6); 
    wall(0, 1, 0, 5);  
    wall(21, 1, 21, 5); 
    
    // 右侧的厚隔离墙 (x=19, 20) 留出凹槽
    wall(19, 2, 20, 4); 

    // 设置豆腐块 # 和 出口 E
    create_collide(19, 1, 19, 1, "#", true, no); // 堵右上出生点
    create_collide(19, 5, 19, 5, "#", true, no); // 堵右下出口
    create_collide(20, 5, 20, 5, "E", false, no);
}

bool run_level_2(int* global_stars) {
RESTART_LEVEL:
    printf("\033[2J\033[H"); fflush(stdout);
    build_level_2();

    int hero_x = 20, hero_y = 1; 
    
    // 【精心调配的节奏】：速度越小越快！
    bouncers[0] = (Bouncer){2,  1,  1, 50, 0};  // 1排：中速
    bouncers[1] = (Bouncer){17, 2, -1, 25, 0};  // 2排：【极速疯狗弹】
    bouncers[2] = (Bouncer){8,  3,  1, 80, 0};  // 3排：极慢速 (喘息点)
    bouncers[3] = (Bouncer){14, 4, -1, 40, 0};  // 4排：较快速
    bouncers[4] = (Bouncer){5,  5,  1, 55, 0};  // 5排：中速守门

    bool need_render = true; 
    char hud_text[128];
    int player_move_tick = 0;

    while (1) {
        if (need_render) {
            sprintf(hud_text, " 1-2 反射神经测试 ([BACKSPACE] 左挖 | [DELETE] 右挖)    *: %d", *global_stars);
            render(hero_x, hero_y, hud_text);
            need_render = false; 
        }

        while (_kbhit()) { _getch(); }
        if (is_key_down('C') && is_key_down(VK_CONTROL)) return false; 

        int dx = 0, dy = 0;
        if (is_key_down('W') || is_key_down(VK_UP)) dy = -1;
        if (is_key_down('S') || is_key_down(VK_DOWN)) dy = 1;
        if (is_key_down('A') || is_key_down(VK_LEFT)) dx = -1;
        if (is_key_down('D') || is_key_down(VK_RIGHT)) dx = 1;

        // ================= 第四面墙：教程按键 =================
        if (is_key_down(VK_BACK)) {
            if (is_collide(hero_x - 1, hero_y, "#").is_hit) {
                engine_set_text(hero_x - 1, hero_y, " "); 
                need_render = true;
            }
        }
        if (is_key_down(VK_DELETE)) {
            if (is_collide(hero_x + 1, hero_y, "#").is_hit) {
                engine_set_text(hero_x + 1, hero_y, " "); 
                need_render = true;
            }
        }

        // ================= 玩家移动 =================
        if (player_move_tick >= 60) {
            if (dx != 0 || dy != 0) {
                int tx = hero_x + dx, ty = hero_y + dy;

                bool hit_bouncer = false;
                for (int i=0; i<MAX_BOUNCERS; i++) {
                    if (tx == bouncers[i].x && ty == bouncers[i].y) hit_bouncer = true;
                }

                if (hit_bouncer) {
                    printf("\033[4;5H\033[7m[ YOU DIED - PRESS ANY KEY TO RETRY ]\033[0m"); fflush(stdout);
                    while(_kbhit()) _getch(); while(!_kbhit()) Sleep(10); _getch();
                    goto RESTART_LEVEL;
                } else {
                    if (is_collide(tx, ty, "E").is_hit) return true; 
                    
                    if (!is_collide(tx, ty, "█").is_hit && !is_collide(tx, ty, "#").is_hit) {
                        hero_x = tx; hero_y = ty; 
                        need_render = true;
                    }
                }
            }
            player_move_tick = 0; 
        }

        // ================= 弹跳子弹结算 =================
        for (int i = 0; i < MAX_BOUNCERS; i++) {
            bouncers[i].timer += 10;
            if (bouncers[i].timer >= bouncers[i].speed) {
                
                engine_clear_overlay(bouncers[i].x, bouncers[i].y); 
                
                int nx = bouncers[i].x + bouncers[i].dx;
                
                if (is_collide(nx, bouncers[i].y, "█").is_hit || 
                    is_collide(nx, bouncers[i].y, "#").is_hit ||
                    is_collide(nx, bouncers[i].y, "E").is_hit) {
                    bouncers[i].dx = -bouncers[i].dx; 
                    nx = bouncers[i].x + bouncers[i].dx;
                }

                int old_bx = bouncers[i].x;
                bouncers[i].x = nx;
                bouncers[i].timer = 0;
                
                engine_set_overlay(bouncers[i].x, bouncers[i].y, "*"); 

                // 交叉穿模防逃课
                bool crossed = (hero_x == old_bx && (hero_x + dx == bouncers[i].x));
                
                if ((bouncers[i].x == hero_x && bouncers[i].y == hero_y) || crossed) {
                    printf("\033[4;5H\033[7m[ YOU DIED - PRESS ANY KEY TO RETRY ]\033[0m"); fflush(stdout);
                    while(_kbhit()) _getch(); while(!_kbhit()) Sleep(10); _getch();
                    goto RESTART_LEVEL;
                }
                need_render = true;
            }
        }

        Sleep(10); 
        player_move_tick += 10;
    }
}