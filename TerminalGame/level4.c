// ==========================================
// 文件名: level4.c
// 描述: 1-4 终极沙盒博弈 (修复子弹重叠Bug，纯正1滴血，严格0.5s冷却)
// ==========================================
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "cross_os.h"
#include "physics_engine.h"
#include "levels.h"

static bool is_key_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static void wall(int x1, int y1, int x2, int y2) { BubbleProp no = {0}; create_collide(x1, y1, x2, y2, "█", true, no); }

// 【极限改动】：全场只允许存在 10 发子弹，逼迫玩家战术射击！
#define MAX_BULLETS 10
typedef struct { int x, y, dx, dy; bool is_boss; bool active; bool is_new; } Bullet;
static Bullet bullets[MAX_BULLETS];

static void fire_bullet(int x, int y, int dx, int dy, bool is_boss) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].x = x; bullets[i].y = y; bullets[i].dx = dx; bullets[i].dy = dy;
            bullets[i].is_boss = is_boss; bullets[i].active = true; bullets[i].is_new = true; break;
        }
    }
}

typedef struct { int x, y, dig_timer; bool active; } Minion;
static Minion minions[3]; 

static void spawn_minion(int x, int y) {
    for (int i=0; i<3; i++) {
        if (!minions[i].active) {
            minions[i].x = x; minions[i].y = y;
            minions[i].dig_timer = 0; minions[i].active = true; break;
        }
    }
}

static void build_level_4() {
    setup_map(34, 34); 
    BubbleProp no = {0};
    create_collide(0, 0, 33, 33, " ", false, no);
    wall(0, 0, 33, 0); wall(0, 33, 33, 33); wall(0, 1, 0, 32); wall(33, 1, 33, 32);
}

static bool check_los(int x1, int y1, int x2, int y2) {
    int dx = (x2 > x1) ? 1 : ((x2 < x1) ? -1 : 0);
    int dy = (y2 > y1) ? 1 : ((y2 < y1) ? -1 : 0);
    if (abs(x2 - x1) != abs(y2 - y1) && x1 != x2 && y1 != y2) return false; 
    int cx = x1 + dx, cy = y1 + dy;
    while (cx != x2 || cy != y2) {
        if (is_collide(cx, cy, "█").is_hit || is_collide(cx, cy, "#").is_hit) return false;
        cx += dx; cy += dy;
    }
    return true; 
}

static int sign(int val) { return (val > 0) ? 1 : ((val < 0) ? -1 : 0); }

bool run_level_4(int* global_stars) {
    srand((unsigned)time(NULL));

RESTART_LEVEL:
    printf("\033[2J\033[H"); fflush(stdout);
    build_level_4();

    int hero_x = 16, hero_y = 28; 
    int boss_x = 16, boss_y = 4;
    
    // 玩家 100 滴血，Boss 10 滴血
    int hero_hp = 100, boss_hp = 10;
    int boss_phase = 1; 
    
    int last_dx = 0, last_dy = -1; 
    
    int tick_timer = 0, boss_tick = 0, v_tick = 0;
    int player_move_tick = 0, player_shoot_tick = 1000;
    int boss_shoot_cd = 0, boss_v_cd = 0;
    
    bool need_render = true; char hud_text[128];

    for (int i=0; i<MAX_BULLETS; i++) bullets[i].active = false;
    for (int i=0; i<3; i++) minions[i].active = false;

    while (1) {
        if (need_render) {
            if (boss_phase == 1) sprintf(hud_text, " [PHASE 1] HP:%d | BOSS:%d | SPACE: Shoot | ENTER: Wall", hero_hp, boss_hp);
            else sprintf(hud_text, " [WARNING] BOSS IS ANGRY! LETHAL PROTOCOL ENGAGED! HP:%d | BOSS:%d", hero_hp, boss_hp);
            engine_set_overlay(boss_x, boss_y, "@"); 
            render(hero_x, hero_y, hud_text); need_render = false; 
        }

        while (_kbhit()) { _getch(); }
        if (is_key_down('C') && is_key_down(VK_CONTROL)) return false; 

        int dx = 0, dy = 0;
        if (is_key_down('W') || is_key_down(VK_UP)) dy = -1;
        if (is_key_down('S') || is_key_down(VK_DOWN)) dy = 1;
        if (is_key_down('A') || is_key_down(VK_LEFT)) dx = -1;
        if (is_key_down('D') || is_key_down(VK_RIGHT)) dx = 1;
        
        bool shoot_gun  = is_key_down(VK_SPACE);  
        bool place_wall = is_key_down(VK_RETURN); 
        bool mine_wall  = is_key_down(VK_BACK) || is_key_down(VK_DELETE); 

        if (dx != 0 || dy != 0) { last_dx = dx; last_dy = dy; }

        // ================= 玩家操作 =================
        if (player_move_tick >= 60) {
            if (dx != 0 || dy != 0) {
                int tx = hero_x + dx, ty = hero_y + dy;
                bool hit_enemy = (tx == boss_x && ty == boss_y);
                for(int i=0; i<3; i++) if (minions[i].active && tx == minions[i].x && ty == minions[i].y) hit_enemy = true;

                if (!hit_enemy && !is_collide(tx, ty, "█").is_hit && !is_collide(tx, ty, "#").is_hit) {
                    hero_x = tx; hero_y = ty; need_render = true;
                }
            }

            int face_x = hero_x + last_dx, face_y = hero_y + last_dy;
            if (place_wall) {
                if (!is_collide(face_x, face_y, "█").is_hit && !is_collide(face_x, face_y, "#").is_hit && !(face_x == boss_x && face_y == boss_y)) {
                    engine_set_text(face_x, face_y, "#"); need_render = true;
                }
            }
            if (mine_wall && is_collide(face_x, face_y, "#").is_hit) {
                engine_set_text(face_x, face_y, " "); need_render = true;
            }
            player_move_tick = 0; 
        }

        if (shoot_gun && player_shoot_tick >= 500) { // 严格 0.5s 冷却
            fire_bullet(hero_x + last_dx, hero_y + last_dy, last_dx, last_dy, false);
            player_shoot_tick = 0; need_render = true; 
        }

        // ================= 神级战术 Boss AI =================
        if (boss_tick >= 100) {
            engine_clear_overlay(boss_x, boss_y); 

            if (boss_phase == 1) {
                // 【阶段一 (HP 10~4)】：纯正傻子流，不放墙，不叫小弟，寻找能打到玩家的格子！
                int aim_dx = sign(hero_x - boss_x), aim_dy = sign(hero_y - boss_y);
                bool aligned = (hero_x == boss_x || hero_y == boss_y || abs(hero_x - boss_x) == abs(hero_y - boss_y));

                if (aligned && check_los(boss_x, boss_y, hero_x, hero_y)) {
                    if (boss_shoot_cd >= 500) { 
                        // 严格 0.5 秒发射一发！
                        fire_bullet(boss_x + aim_dx, boss_y + aim_dy, aim_dx, aim_dy, true); 
                        boss_shoot_cd = 0; 
                    }
                } else {
                    int mx = aim_dx, my = aim_dy;
                    if (mx != 0 && !is_collide(boss_x + mx, boss_y, "█").is_hit && !is_collide(boss_x + mx, boss_y, "#").is_hit) boss_x += mx;
                    else if (my != 0 && !is_collide(boss_x, boss_y + my, "█").is_hit && !is_collide(boss_x, boss_y + my, "#").is_hit) boss_y += my;
                }
            } 
            else {
                // 【阶段二 (HP 3~0)】：暴怒流！预判走位 + 造墙架盾 + 叫小弟拆家！
                int pre_x = hero_x + last_dx * 3, pre_y = hero_y + last_dy * 3;
                if (pre_x < 1) pre_x = 1; if (pre_x > 32) pre_x = 32;
                if (pre_y < 1) pre_y = 1; if (pre_y > 32) pre_y = 32;

                int aim_dx = sign(pre_x - boss_x), aim_dy = sign(pre_y - boss_y);
                bool aligned = (pre_x == boss_x || pre_y == boss_y || abs(pre_x - boss_x) == abs(pre_y - boss_y));

                if (aligned && check_los(boss_x, boss_y, pre_x, pre_y)) {
                    if (boss_shoot_cd >= 500) { 
                        // 1. 打子弹：子弹在身前 2 格生成，直接穿过护盾！
                        fire_bullet(boss_x + aim_dx * 2, boss_y + aim_dy * 2, aim_dx, aim_dy, true); 
                        boss_shoot_cd = 0;
                        
                        // 2. 留护盾：在身前 1 格瞬间造一堵墙！
                        if (!is_collide(boss_x + aim_dx, boss_y + aim_dy, "█").is_hit && !is_collide(boss_x + aim_dx, boss_y + aim_dy, "#").is_hit) {
                            engine_set_text(boss_x + aim_dx, boss_y + aim_dy, "#");
                        }
                        
                        // 3. 躲伤害：打完枪放完盾，立刻横移躲避对波！
                        if (aim_dx == 0) boss_x += (rand()%2 == 0 ? 1 : -1); else boss_y += (rand()%2 == 0 ? 1 : -1);
                    }
                } else {
                    int mx = sign(hero_x - boss_x), my = sign(hero_y - boss_y);
                    if (!is_collide(boss_x + mx, boss_y + my, "█").is_hit && !is_collide(boss_x + mx, boss_y + my, "#").is_hit) {
                        boss_x += mx; boss_y += my;
                    }
                    
                    // 被挡住视野了？直接放出 3 个 V 去拆迁！
                    if (boss_v_cd >= 3000) { 
                        spawn_minion(boss_x + 1, boss_y);
                        spawn_minion(boss_x - 1, boss_y);
                        spawn_minion(boss_x, boss_y + 1); // 瞬间爆 3 个
                        boss_v_cd = 0;
                    }
                }
            }

            if (boss_x < 1) boss_x = 1; if (boss_x > 32) boss_x = 32;
            if (boss_y < 1) boss_y = 1; if (boss_y > 32) boss_y = 32;
            engine_set_overlay(boss_x, boss_y, "@"); boss_tick = 0; need_render = true;
        }

        // ================= V 逻辑 (啃墙专家) =================
        if (v_tick >= 200) {
            for (int i=0; i<3; i++) {
                if (!minions[i].active) continue;
                engine_clear_overlay(minions[i].x, minions[i].y);

                int mdx = sign(hero_x - minions[i].x), mdy = sign(hero_y - minions[i].y);
                int nx = minions[i].x + mdx, ny = minions[i].y + mdy;

                // V 自爆扣 5 滴血！
                if (nx == hero_x && ny == hero_y) {
                    hero_hp -= 1; minions[i].active = false; need_render = true; 
                    if (hero_hp <= 0) {
                        printf("\033[15;10H\033[7m[ YOU DIED - PRESS ANY KEY TO RETRY ]\033[0m"); fflush(stdout);
                        while(_kbhit()) _getch(); while(!_kbhit()) Sleep(10); _getch(); goto RESTART_LEVEL; 
                    } continue;
                }

                if (!is_collide(nx, ny, "█").is_hit && !is_collide(nx, ny, "#").is_hit) {
                    minions[i].x = nx; minions[i].y = ny; minions[i].dig_timer = 0;
                } else if (is_collide(nx, ny, "#").is_hit) {
                    minions[i].dig_timer += 200;
                    if (minions[i].dig_timer >= 3000) { engine_set_text(nx, ny, " "); minions[i].dig_timer = 0; }
                }
                if (minions[i].active) engine_set_overlay(minions[i].x, minions[i].y, "V"); 
            }
            v_tick = 0; need_render = true;
        }

        // ================= 子弹物理 (完美穿模修复) =================
        if (tick_timer >= 100) { 
            for (int i = 0; i < MAX_BULLETS; i++) if (bullets[i].active) engine_clear_overlay(bullets[i].x, bullets[i].y);

            // 1. 弹幕交叉防穿透 (双重判定)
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

            // 2. 子弹行进与实体判定
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets[i].active) continue;
                
                if (!bullets[i].is_new) {
                    bullets[i].x += bullets[i].dx; 
                    bullets[i].y += bullets[i].dy;
                }
                bullets[i].is_new = false; 
                
                if (is_collide(bullets[i].x, bullets[i].y, "█").is_hit || is_collide(bullets[i].x, bullets[i].y, "#").is_hit) {
                    bullets[i].active = false; 
                }
                else if (bullets[i].x == boss_x && bullets[i].y == boss_y && !bullets[i].is_boss) {
                    boss_hp -= 1; bullets[i].active = false;
                    
                    // 【状态跳跃】：当血量到达 3 时，强制进入暴怒状态！
                    if (boss_hp <= 3 && boss_phase == 1) { 
                        boss_phase = 2; need_render = true; 
                    }
                    // 通关！
                    if (boss_hp <= 0) return true; 
                }
                else if (bullets[i].x == hero_x && bullets[i].y == hero_y && bullets[i].is_boss) {
                    // 【终极修复】：真真正正的 1 滴血伤害！绝不重叠！
                    hero_hp -= 1; 
                    bullets[i].active = false; need_render = true; 
                    if (hero_hp <= 0) {
                        printf("\033[15;10H\033[7m[ YOU DIED - PRESS ANY KEY TO RETRY ]\033[0m"); fflush(stdout);
                        while(_kbhit()) _getch(); while(!_kbhit()) Sleep(10); _getch(); goto RESTART_LEVEL; 
                    }
                }
                else if (!bullets[i].is_boss) {
                    for(int k=0; k<3; k++) {
                        if (minions[k].active && bullets[i].x == minions[k].x && bullets[i].y == minions[k].y) {
                            minions[k].active = false; bullets[i].active = false; engine_clear_overlay(minions[k].x, minions[k].y); break;
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) engine_set_overlay(bullets[i].x, bullets[i].y, bullets[i].is_boss ? "*" : "\xE2\x97\x8F");
            }
            
            tick_timer = 0; need_render = true; 
        }

        Sleep(10); tick_timer += 10; boss_tick += 10; v_tick += 10; player_move_tick += 10;
        boss_shoot_cd += 10; boss_v_cd += 10; 
        if (player_shoot_tick < 1000) player_shoot_tick += 10;
    }
}