// ==========================================
// 文件名: level5.c
// 描述: 1-5 终极防守战 (80x30 史诗大地图、精准填坑AI、速度平衡)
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
static int sign(int val) { return (val > 0) ? 1 : ((val < 0) ? -1 : 0); }
static int max_val(int a, int b) { return (a > b) ? a : b; }

#define TRAP_MUD "\xE2\x80\x8B"

#define MAP_W 80
#define MAP_H 30

// ================== 子弹系统 ==================
#define MAX_BULLETS 200
typedef struct { int x, y, dx, dy; int owner; bool active; bool is_new; } Bullet;
static Bullet bullets[MAX_BULLETS];

static void fire_bullet(int x, int y, int dx, int dy, int owner) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].x = x; bullets[i].y = y; bullets[i].dx = dx; bullets[i].dy = dy;
            bullets[i].owner = owner; bullets[i].active = true; bullets[i].is_new = true; break;
        }
    }
}

// ================== 玩家召唤物 A ==================
#define MAX_A 12
typedef struct { 
    int x, y, anchor_x, anchor_y; 
    int shoot_cd, move_cd, mud_cd; 
    int siege_radius, siege_timer;  
    bool active, neutralized; 
} MinionA;
static MinionA allies[MAX_A];

// ================== 敌方怪物 V ==================
#define MAX_V 40 // 地图变大了，容纳 40 只大军！
typedef struct { 
    int x, y, atk_cd, stun_timer, move_timer; 
    bool is_hunter; 
    bool active; 
} MonsterV;
static MonsterV enemies[MAX_V];

static int wall_hp[85][35];

static void build_level_5() {
    setup_map(MAP_W, MAP_H); 
    BubbleProp no = {0};
    create_collide(0, 0, MAP_W-1, MAP_H-1, " ", false, no);

    wall(0, 0, MAP_W-1, 0); 
    wall(0, MAP_H-1, MAP_W-1, MAP_H-1); 
    wall(0, 1, 0, MAP_H-2); 
    wall(MAP_W-1, 1, MAP_W-1, MAP_H-2);
    for(int y=0; y<35; y++) for(int x=0; x<85; x++) wall_hp[x][y] = 0;
}

static bool is_solid(int x, int y) { return is_collide(x, y, "█").is_hit || is_collide(x, y, "#").is_hit; }

bool run_level_5(int* global_stars) {

RESTART_LEVEL:
    printf("\033[2J\033[H"); fflush(stdout);
    build_level_5();

    int hero_x = 40, hero_y = 15; // 玩家生在广阔的中心！
    int hero_hp = 10; 
    int last_dx = 1, last_dy = 0; 
    
    int tick_timer = 0, a_tick = 0;
    int player_move_tick = 0, player_shoot_tick = 500;
    
    int prep_timer = 60000; 
    int a_summon_cd = 0, a_count = 0;
    int v_spawned = 0, v_killed = 0, v_spawn_cd = 0;
    
    bool is_prep_phase = true;
    bool need_render = true; char hud_text[128];

    for (int i=0; i<MAX_BULLETS; i++) bullets[i].active = false;
    for (int i=0; i<MAX_A; i++) allies[i].active = false;
    for (int i=0; i<MAX_V; i++) enemies[i].active = false;

    while (1) {
        if (need_render) {
            if (is_prep_phase) sprintf(hud_text, " [PREP: %02ds (G: Skip)] HP:%d | 'E' Spawn A (%d/12)", prep_timer/1000, hero_hp, a_count);
            else sprintf(hud_text, " [SIEGE] V Killed: %d/40 | HP:%d | 'E' Spawn A (%d/12)", v_killed, hero_hp, a_count);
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
        bool spawn_a    = is_key_down('E');
        bool skip_prep  = is_key_down('G');

        if (dx != 0 || dy != 0) { last_dx = dx; last_dy = dy; }
        if (skip_prep && is_prep_phase) prep_timer = 0;

        // ================= 玩家操作 (极速 60ms) =================
        if (player_move_tick >= 60) {
            if (dx != 0 || dy != 0) {
                int tx = hero_x + dx, ty = hero_y + dy;
                if (!is_solid(tx, ty)) { hero_x = tx; hero_y = ty; need_render = true; }
            }

            int face_x = hero_x + last_dx, face_y = hero_y + last_dy;
            if (place_wall && !is_solid(face_x, face_y)) {
                engine_set_text(face_x, face_y, "#"); wall_hp[face_x][face_y] = 2000; need_render = true;
            }
            if (mine_wall && is_collide(face_x, face_y, "#").is_hit) {
                engine_set_text(face_x, face_y, " "); wall_hp[face_x][face_y] = 0; need_render = true;
            }
            
            if (spawn_a && a_summon_cd <= 0 && a_count < MAX_A) {
                if (!is_solid(face_x, face_y)) {
                    for (int i=0; i<MAX_A; i++) {
                        if (!allies[i].active) {
                            allies[i].x = face_x; allies[i].y = face_y; 
                            allies[i].anchor_x = face_x; allies[i].anchor_y = face_y; 
                            allies[i].shoot_cd = 0; allies[i].move_cd = 0; allies[i].mud_cd = 0; 
                            allies[i].siege_radius = 6; // 大地图，初始 13x13 大圈！
                            allies[i].siege_timer = 0; allies[i].neutralized = false;
                            allies[i].active = true; a_count++; a_summon_cd = 3000; need_render = true; break;
                        }
                    }
                }
            }
            player_move_tick = 0; 
        }

        if (shoot_gun && player_shoot_tick >= 500) {
            fire_bullet(hero_x, hero_y, last_dx, last_dy, 0); 
            player_shoot_tick = 0; need_render = true; 
        }

        // ================= 友军 A (200ms) =================
        if (a_tick >= 200) {
            for (int i=0; i<MAX_A; i++) {
                if (!allies[i].active) continue;
                engine_clear_overlay(allies[i].x, allies[i].y);
                
                int r = allies[i].siege_radius;
                int ax = allies[i].anchor_x, ay = allies[i].anchor_y;
                int wall_count = 0, expected = 0;
                
                for (int wy = ay - r; wy <= ay + r; wy++) {
                    for (int wx = ax - r; wx <= ax + r; wx++) {
                        if (max_val(abs(wx - ax), abs(wy - ay)) == r) {
                            if (wx > 0 && wx < MAP_W-1 && wy > 0 && wy < MAP_H-1) {
                                expected++;
                                if (is_solid(wx, wy)) wall_count++;
                            }
                        }
                    }
                }

                if (wall_count >= expected - 1 && expected > 0 && !allies[i].neutralized) {
                    if (r <= 2) allies[i].neutralized = true; 
                    else {
                        allies[i].siege_timer += 200;
                        if (allies[i].siege_timer >= 1500) { // 收缩略慢，展示压迫感
                            allies[i].siege_radius--; allies[i].siege_timer = 0; 
                        }
                    }
                } else allies[i].siege_timer = 0; 

                int best_v = -1, min_dist = 999;
                for (int j=0; j<MAX_V; j++) {
                    if (enemies[j].active) {
                        int dist = max_val(abs(enemies[j].x - allies[i].x), abs(enemies[j].y - allies[i].y));
                        if (dist < min_dist) { min_dist = dist; best_v = j; }
                    }
                }

                if (best_v != -1 && !is_prep_phase && !allies[i].neutralized) {
                    if (min_dist <= 5 && allies[i].move_cd <= 0) {
                        int fdx = sign(allies[i].x - enemies[best_v].x), fdy = sign(allies[i].y - enemies[best_v].y);
                        if (fdx != 0 && !is_solid(allies[i].x + fdx, allies[i].y)) allies[i].x += fdx;
                        else if (fdy != 0 && !is_solid(allies[i].x, allies[i].y + fdy)) allies[i].y += fdy;
                        allies[i].move_cd = 800; // 跑得慢一点，V 才能追上
                    }
                    if (min_dist <= 2 && allies[i].mud_cd <= 0) {
                        add_special_collide(allies[i].x, allies[i].y, PLACE_BEFORE, TRAP_MUD);
                        allies[i].mud_cd = 4000; 
                    }
                    if (allies[i].shoot_cd <= 0) {
                        int adx = sign(enemies[best_v].x - allies[i].x), ady = sign(enemies[best_v].y - allies[i].y);
                        if (adx != 0 || ady != 0) { fire_bullet(allies[i].x, allies[i].y, adx, ady, 1); allies[i].shoot_cd = 1000; }
                    }
                }
                if (allies[i].shoot_cd > 0) allies[i].shoot_cd -= 200;
                if (allies[i].move_cd > 0) allies[i].move_cd -= 200;
                if (allies[i].mud_cd > 0) allies[i].mud_cd -= 200;

                engine_set_overlay(allies[i].x, allies[i].y, "A");
            }
            a_tick = 0; need_render = true;
        }

        // ================= 神级 V 战术 AI (独立速率结算) =================
        // 核心修改：移除 v_tick >= 200 的硬锁，把时间结算交给每只 V 自己！
        if (v_spawned < 40 && v_spawn_cd >= 1000 && !is_prep_phase) {
            for (int i=0; i<MAX_V; i++) {
                if (!enemies[i].active) {
                    int edge = rand() % 4; 
                    if (edge == 0) { enemies[i].x = (rand()%(MAP_W-2))+1; enemies[i].y = 1; }
                    else if (edge == 1) { enemies[i].x = (rand()%(MAP_W-2))+1; enemies[i].y = MAP_H-2; }
                    else if (edge == 2) { enemies[i].x = 1; enemies[i].y = (rand()%(MAP_H-2))+1; }
                    else { enemies[i].x = MAP_W-2; enemies[i].y = (rand()%(MAP_H-2))+1; }
                    
                    enemies[i].stun_timer = 0; enemies[i].active = true;
                    enemies[i].is_hunter = (i % 6 == 0); // 猎犬
                    v_spawned++; v_spawn_cd = 0; break;
                }
            }
        }

        for (int i=0; i<MAX_V; i++) {
            if (!enemies[i].active) continue;
            
            // 【速度调控】：猎犬 250ms 一步，工兵 350ms 一步
            int move_speed = enemies[i].is_hunter ? 250 : 350;
            if (enemies[i].move_timer < move_speed) continue; 
            enemies[i].move_timer = 0; // 重置该怪物的专属时钟

            engine_clear_overlay(enemies[i].x, enemies[i].y);

            if (enemies[i].stun_timer > 0) {
                enemies[i].stun_timer -= move_speed; 
                engine_set_overlay(enemies[i].x, enemies[i].y, "V"); 
                continue; 
            }
            if (enemies[i].atk_cd > 0) enemies[i].atk_cd -= move_speed;

            if (abs(enemies[i].x - hero_x) <= 1 && abs(enemies[i].y - hero_y) <= 1 && enemies[i].atk_cd <= 0) {
                hero_hp -= 1; enemies[i].atk_cd = 1000; need_render = true;
                if (hero_hp <= 0) {
                    printf("\033[10;10H\033[7m[ THE FIREWALL HAS FALLEN - PRESS ANY KEY ]\033[0m"); fflush(stdout);
                    while(_kbhit()) _getch(); while(!_kbhit()) Sleep(10); _getch(); goto RESTART_LEVEL; 
                }
            }

            int target_x = hero_x, target_y = hero_y;
            bool targeting_a = false;
            int min_dist = 999;
            int target_a_idx = -1;

            if (!enemies[i].is_hunter) {
                for(int a=0; a<MAX_A; a++) {
                    if (allies[a].active && !allies[a].neutralized) {
                        int dist = max_val(abs(enemies[i].x - allies[a].anchor_x), abs(enemies[i].y - allies[a].anchor_y));
                        if (dist < min_dist) { min_dist = dist; target_x = allies[a].anchor_x; target_y = allies[a].anchor_y; targeting_a = true; target_a_idx = a; }
                    }
                }
            }

            int mdx = sign(target_x - enemies[i].x), mdy = sign(target_y - enemies[i].y);
            
            if (targeting_a) {
                int R = allies[target_a_idx].siege_radius;
                int ax = target_x, ay = target_y;
                
                // 【神级 AI 修复】：精准找缺口，绝不在已封好的墙外发呆！
                int best_spot_x = -1, best_spot_y = -1;
                int min_spot_dist = 9999;
                
                // 扫描光环上的所有点
                for(int s_dy = -R; s_dy <= R; s_dy++) {
                    for(int s_dx = -R; s_dx <= R; s_dx++) {
                        if(abs(s_dx) == R || abs(s_dy) == R) {
                            int sx = ax + s_dx, sy = ay + s_dy;
                            if(sx > 0 && sx < MAP_W-1 && sy > 0 && sy < MAP_H-1) {
                                // 如果这块地是空的，说明是个缺口！V 把它设为终极目标！
                                if(!is_solid(sx, sy)) {
                                    int d = abs(enemies[i].x - sx) + abs(enemies[i].y - sy);
                                    if(d < min_spot_dist || (d == min_spot_dist && rand()%2==0)) { 
                                        min_spot_dist = d; best_spot_x = sx; best_spot_y = sy; 
                                    }
                                }
                            }
                        }
                    }
                }

                if (best_spot_x != -1) {
                    if (min_spot_dist == 0) {
                        // 如果 V 刚好站在这块缺口上，先往旁边挪一步，再把墙砌上！(防止闷死自己)
                        int step_x = (rand()%3)-1, step_y = (rand()%3)-1;
                        if (!is_solid(enemies[i].x + step_x, enemies[i].y + step_y)) {
                            enemies[i].x += step_x; enemies[i].y += step_y;
                        }
                    } else if (min_spot_dist <= 1) { // 如果就在缺口旁边一格，直接砌墙！
                        engine_set_text(best_spot_x, best_spot_y, "#");
                        wall_hp[best_spot_x][best_spot_y] = 2000;
                    } else {
                        // 还没到缺口，朝缺口进军！
                        int sx_dir = sign(best_spot_x - enemies[i].x);
                        int sy_dir = sign(best_spot_y - enemies[i].y);
                        int nx = enemies[i].x, ny = enemies[i].y;
                        if ((enemies[i].x + enemies[i].y + tick_timer) % 2 == 0 && sx_dir != 0) nx += sx_dir;
                        else if (sy_dir != 0) ny += sy_dir;
                        
                        // 路上遇到废墙直接光速强拆！
                        if (is_collide(nx, ny, "#").is_hit) wall_hp[nx][ny] -= 500; 
                        else if (!is_solid(nx, ny)) { enemies[i].x = nx; enemies[i].y = ny; }
                    }
                } else {
                    // 没有缺口了？说明该半径圈已经闭合，在原圈游走等待半径收缩！
                    int lat_dx = (mdx == 0) ? 1 : 0;
                    int lat_dy = (mdy == 0) ? 1 : 0;
                    if (!is_solid(enemies[i].x + lat_dx, enemies[i].y + lat_dy)) { enemies[i].x += lat_dx; enemies[i].y += lat_dy; }
                    else if (!is_solid(enemies[i].x - lat_dx, enemies[i].y - lat_dy)) { enemies[i].x -= lat_dx; enemies[i].y -= lat_dy; }
                }
            } 
            else {
                // 猎犬追玩家
                int nx = enemies[i].x, ny = enemies[i].y;
                if ((enemies[i].x + enemies[i].y + tick_timer) % 2 == 0 && mdx != 0) nx += mdx;
                else if (mdy != 0) ny += mdy;
                if (is_collide(nx, ny, "#").is_hit) wall_hp[nx][ny] -= 100; 
                else if (!is_solid(nx, ny)) { enemies[i].x = nx; enemies[i].y = ny; }
            }

            if (has_special(enemies[i].x, enemies[i].y, TRAP_MUD)) {
                enemies[i].stun_timer = 1500; clear_special(enemies[i].x, enemies[i].y); 
            }
            engine_set_overlay(enemies[i].x, enemies[i].y, "V");
            need_render = true;
        }

        // ================= 子弹物理与墙壁结算 =================
        if (tick_timer >= 100) { 
            for (int x=1; x<MAP_W-1; x++) {
                for (int y=1; y<MAP_H-1; y++) {
                    if (is_collide(x, y, "#").is_hit && wall_hp[x][y] <= 0) {
                        engine_set_text(x, y, " "); need_render = true;
                    }
                }
            }

            for (int i=0; i<MAX_V; i++) {
                if (!enemies[i].active || enemies[i].atk_cd > 0) continue;
                for (int a=0; a<MAX_A; a++) {
                    if (allies[a].active && abs(enemies[i].x - allies[a].x) <= 1 && abs(enemies[i].y - allies[a].y) <= 1) {
                        allies[a].active = false; a_count--; engine_clear_overlay(allies[a].x, allies[a].y);
                        int ex[5] = {0, 1, -1, 0, 0}; int ey[5] = {0, 0, 0, 1, -1};
                        for(int k=0; k<5; k++) {
                            int nx = allies[a].x + ex[k], ny = allies[a].y + ey[k];
                            if (nx == hero_x && ny == hero_y) { hero_hp -= 1; need_render = true; } 
                            for(int vj=0; vj<MAX_V; vj++) {
                                if (enemies[vj].active && enemies[vj].x == nx && enemies[vj].y == ny) {
                                    enemies[vj].active = false; v_killed++; engine_clear_overlay(nx, ny);
                                }
                            }
                        }
                        need_render = true; break;
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) if (bullets[i].active) engine_clear_overlay(bullets[i].x, bullets[i].y);

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets[i].active) continue;
                if (!bullets[i].is_new) { bullets[i].x += bullets[i].dx; bullets[i].y += bullets[i].dy; }
                bullets[i].is_new = false; 
                
                if (is_collide(bullets[i].x, bullets[i].y, "█").is_hit) bullets[i].active = false; 
                else if (is_collide(bullets[i].x, bullets[i].y, "#").is_hit) {
                    if (bullets[i].owner == 0) wall_hp[bullets[i].x][bullets[i].y] -= 500; 
                    bullets[i].active = false;
                }
                else if (bullets[i].owner != 0) { 
                    for(int k=0; k<MAX_V; k++) {
                        if (enemies[k].active && bullets[i].x == enemies[k].x && bullets[i].y == enemies[k].y) {
                            enemies[k].active = false; bullets[i].active = false; engine_clear_overlay(enemies[k].x, enemies[k].y); 
                            v_killed++; break;
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) if (bullets[i].active) engine_set_overlay(bullets[i].x, bullets[i].y, "\xE2\x97\x8F");
            
            if (v_killed >= 40) return true;

            tick_timer = 0; need_render = true; 
        }

        Sleep(10); tick_timer += 10; a_tick += 10; player_move_tick += 10;
        // 每只 V 都有独立的计时器！
        for(int i=0; i<MAX_V; i++) if(enemies[i].active) enemies[i].move_timer += 10;
        
        if (a_summon_cd > 0) a_summon_cd -= 10;
        if (!is_prep_phase) v_spawn_cd += 10;
        if (player_shoot_tick < 500) player_shoot_tick += 10;

        if (is_prep_phase) {
            prep_timer -= 10;
            if (prep_timer <= 0) { is_prep_phase = false; need_render = true; } 
        }
    }
}