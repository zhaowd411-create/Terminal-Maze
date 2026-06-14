// ==========================================
// 文件名: cross_os.h
// 描述: Windows 与 Linux/Docker 终极跨平台翻译器 (附带网络连发模拟)
// ==========================================
#ifndef CROSS_OS_H
#define CROSS_OS_H

#include <stdbool.h>

#ifdef _WIN32
    // ===================================================
    // 当在你的本地 Windows 电脑上编译时，走这里：
    // ===================================================
    #include <windows.h>
    #include <conio.h>
    
    // 强制终端为 UTF-8 防乱码
    static inline void init_os() { system("chcp 65001 > nul"); }
    
    // 读取物理主板键盘状态
    static inline bool is_key_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

#else
    // ===================================================
    // 当在云端 Docker (Linux 服务器) 编译时，走这里：
    // ===================================================
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>
    #include <stdio.h>
    
    // 伪造 Windows 的键位码常量
    #define VK_UP      1001
    #define VK_DOWN    1002
    #define VK_LEFT    1003
    #define VK_RIGHT   1004
    #define VK_SPACE   ' '
    #define VK_RETURN  '\n'
    #define VK_BACK    127
    #define VK_DELETE  126
    #define VK_CONTROL 3

    static struct termios oldt, newt;
    static int key_ttl[2000] = {0}; // 网络按键存活时间池

    // 将 Linux 终端修改为无回显、非阻塞的黑客模式
    static inline void init_os() {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        fcntl(STDIN_FILENO, F_SETFL, fcntl(STDIN_FILENO, F_GETFL, 0) | O_NONBLOCK);
    }

    // 疯狂榨干网络传过来的字符流，模拟长按效果
    static inline void pump_linux_keys() {
        for(int i=0; i<2000; i++) {
            if(key_ttl[i] > 0) key_ttl[i] -= 10;
        }
        int ch;
        while ((ch = getchar()) != EOF) {
            if (ch == '\033') { // 捕获方向键乱码
                if (getchar() == '[') {
                    switch(getchar()) {
                        case 'A': key_ttl[VK_UP] = 150; break;
                        case 'B': key_ttl[VK_DOWN] = 150; break;
                        case 'C': key_timers[VK_RIGHT] = 150; break; // 修正笔误
                        case 'D': key_ttl[VK_LEFT] = 150; break;
                        case '3': if(getchar()=='~') key_ttl[VK_DELETE] = 150; break;
                    }
                }
            } else {
                if (ch >= 'a' && ch <= 'z') ch -= 32; // 统一转大写
                if (ch == 8 || ch == 127) key_ttl[VK_BACK] = 150;
                if (ch == 13 || ch == 10) key_ttl[VK_RETURN] = 150;
                key_ttl[ch] = 150; 
            }
        }
    }

    // 暴露给游戏引擎的虚拟键盘接口
    static inline bool is_key_down(int vk) {
        if (vk >= 'a' && vk <= 'z') vk -= 32; 
        return key_ttl[vk] > 0;
    }

    // 替换掉 Windows 的 Sleep，让它在休眠时偷偷收集网络按键
    static inline void linux_sleep(int ms) {
        pump_linux_keys();
        usleep(ms * 1000);
    }
    #define Sleep linux_sleep
    
    // 屏蔽无用函数，兼容 _kbhit 逻辑
    static inline int _kbhit() { pump_linux_keys(); return 0; }
    static inline int _getch() { return 0; }

#endif // 结束系统判断

#endif // CROSS_OS_H