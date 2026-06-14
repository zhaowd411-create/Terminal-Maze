// ==========================================
// 文件名: main.c
// 描述: 中央大脑 (完美兼容 Windows 本地与 Linux 网页云端)
// ==========================================
#include <stdio.h>
#include <stdlib.h>
#include "cross_os.h"        // 【核心】：包含我们写的跨平台系统翻译器
#include "physics_engine.h"
#include "levels.h"

// 跨平台等待按键逻辑 (替代了旧版不兼容的 _getch)
void wait_for_start() {
    while (1) {
        // 如果是在本地 Windows 运行
        #ifdef _WIN32
            if (_kbhit()) { _getch(); break; }
        // 如果是在网页/云端 Linux 运行
        #else
            pump_linux_keys();
            if (is_key_down(VK_SPACE) || is_key_down(VK_RETURN) || 
                is_key_down('W') || is_key_down('A') || is_key_down('S') || is_key_down('D')) {
                break;
            }
        #endif
        Sleep(50); // 防卡死休眠
    }
}

void show_title_screen() {
    printf("\033[2J\033[H\n\n\n");
    printf("     =========================================\n");
    printf("        欢迎来到 HACKER TERMINAL MAZE \n");
    printf("     =========================================\n\n");
    printf("       [基础控制]: W A S D 移动 | SPACE / ENTER 交互 \n");
    printf("       [终极警告]: 遇到零宽字符终端逻辑可能崩坏 \n\n");
    printf("             请按 [空格] 或 [回车] 开始游戏...\n");
    wait_for_start();
}

void show_victory_screen(int stars) {
    printf("\033[0 q\033[2J\033[H\n\n\n"); 
    printf("     =========================================\n");
    printf("      Congratulations! You finish the game!!! \n");
    printf("        Final Stars Collected: %d \n", stars);
    printf("     =========================================\n\n\n");
}

int main() {
    // 【系统接管】：这一句代码，自动适配 Windows 防止乱码，并在 Linux 下开启无回显模式！
    init_os();  
    
    // 强制终端释放出极其复古的实心闪烁方块光标！
    printf("\033[?25h\033[1 q"); 

    int stars = 0; 
    
    show_title_screen();

    // ========================================================
    // 关卡统领调度区
    // (如果你想单独测试某一关，比如直接测第五关，就把前四个加 // 注释掉)
    // ========================================================
    
    if (!run_level_1(&stars)) goto ABORT;
    if (!run_level_2(&stars)) goto ABORT;
    if (!run_level_3(&stars)) goto ABORT;
    if (!run_level_4(&stars)) goto ABORT;
    if (!run_level_5(&stars)) goto ABORT;

    // 所有关卡全部打通，走向大结局
    show_victory_screen(stars);
    return 0;

ABORT:
    // 如果玩家中途按了 Ctrl+C 强退
    printf("\033[0 q\033[2J\033[H");
    printf("Game Aborted. Goodbye.\n");
    return 0;
}