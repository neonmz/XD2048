/* SPDX-License-Identifier: MIT */
/*
 * 2048.c -- game main logic
 * Author: neonmz
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#ifndef _WIN32
// for UNIX
#include <termios.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#else
// for Windows
#define bzero(mem, size) memset(mem, 0, size)
#endif
#include "shared.h"

#ifdef DEBUG
#define debug_puts(x) puts(x)
#else
#define debug_puts(x) ((void)(x),0)
#endif

// 历史遗留的定义（当前版本未使用）
#define K_N 0
#define K_W 1
#define K_S 2
#define K_D 4

// 全局棋盘，bss 0
block2048_t b[4][4] /* = 
{
    {2048,  1024,  512,   256},
    {16,  32, 64, 128},
    { 8, 4,  2,   2},
    { 0,  4, 16,   0}
}*/ ; // 测试用 GAME OVER 数据
char is_new[4][4];

// MARK: 输入
#ifdef _WIN32
// external
#else

char sgetchar() // 获取输入
{
    char buf[16];
    int ret;
    for (;;)
    {
        ret = read(STDIN_FILENO, buf, sizeof(buf)); // 从标准输入中读取当前输入的字符，阻塞
        if (ret <= 0) exit(0); // 读取失败直接退出
        debug_puts(__func__);
        // printf("\n\n\n%d:%i%i%i\n", ret, buf[0], buf[1], buf[2]);
        if (ret < 3) return *buf & ~0x20; // 将小写转换为大写（因为其他字符并不处理，所以不受影响）
        if (buf[0] == 0x1B && buf[1] == 0x5B) // 方向键转义序列 ^[[
        {
            switch (buf[2])
            {
            case 'A': // UP
                return 'W';
            case 'B': // DOWN
                return 'S';
            case 'D': // LEFT
                return'A';
            case 'C': // RIGHT
                return 'D';
            }
        }
    }
}


// MARK: 终端
static struct termios g_saved_tty;
static int g_tty_saved = 0;

void restore_terminal(void) {
    if (g_tty_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_saved_tty); // 恢复终端
    }
}

void set_noncanonical(void) {
    struct termios tty;
    if (tcgetattr(STDIN_FILENO, &tty) < 0) return; // 判断是否为终端

    g_saved_tty = tty;          // 保存原设置
    g_tty_saved = 1;
    atexit(restore_terminal);   // 注册退出时恢复

    tty.c_lflag &= ~ICANON; // 非规范模式
    tty.c_lflag &= ~ECHO; // 禁用ECHO
    tty.c_cc[VMIN]  = 1; // 禁用缓冲
    tty.c_cc[VTIME] = 0; // 禁用超时
    tcsetattr(STDIN_FILENO, TCSANOW, &tty); // apply!
}

// MARK: 信号
__attribute__((__noreturn__))
void * sig_thr(void * arg) // 信号处理线程（一次性，退出）
{
    int sig;
    sigset_t set;
    sigfillset(&set);
    int err;
    if ((err = sigwait(&set, &sig)))
        fprintf(stderr, "sigwait failed: %s\n", strerror(err));
    else
        printf("\ngot %d, exiting...\n", sig);
    
    restore_terminal();
    exit(0);
    
}

#endif

// MARK: 随机块生成算法
block2048_t gen_block_num() // 生成随机数
{
    const block2048_t bs[] = { 2,2,2,2,2,2,2,2,2,4 }; // 打表方便修改概率
    return bs[rand() % (sizeof(bs) / sizeof(block2048_t))];
}

block2048_t * get_empty() // 获取空格子（理论上可能会返回NULL，但是调用环境保证不会）
{
    block2048_t * pb[16];
    block2048_t ** ppb = pb;
    for (size_t i = 0; i < 4; i++)
        for (size_t j = 0; j < 4; j++)
            if (!b[i][j]) *(ppb++) = &b[i][j];
    if (ppb == pb) return NULL;
    return pb[rand() % ((ppb - pb))];
}
#ifdef _WIN32
// external
#else
void dump() // 输出当前棋盘（TUI）
{
    fputs("\033[4A\r\033[J", stdout); // 移动光标
    for (size_t i = 0; i < 4; i++)
    {
        for (size_t j = 0; j < 4; j++)
            printf("%8u ", b[i][j]);
        putchar('\n');
    }
}
#endif

// MARK: 游戏主逻辑
// 用于判断是否可以合并的辅助宏
#define can_merge(i1,j1,i2,j2) (!is_new[i1][j1] && !is_new[i2][j2] && b[i1][j1] == b[i2][j2])
int is_move_up()
{
    debug_puts(__func__);
    // 逐行检测是否可以移动/合并
    for (size_t i = 1; i < 4; i++)
        for (size_t j = 0; j < 4; j++)
            if (b[i][j] && (b[i - 1][j] == 0 || can_merge(i,j,i-1,j)))
                return 1;
    return 0;
}
int is_move_down()
{
    debug_puts(__func__);
    for (int i = 2; i > -1; i--)
        for (size_t j = 0; j < 4; j++)
            if (b[i][j] && (b[i + 1][j] == 0 || can_merge(i,j,i+1,j)))
                return 1;
    return 0;
}
int is_move_left()
{
    debug_puts(__func__);
    for (size_t j = 1; j < 4; j++)
        for (size_t i = 0; i < 4; i++)
            if (b[i][j] && (b[i][j - 1] == 0 || can_merge(i,j,i,j-1)))
                return 1;
    return 0;
}
int is_move_right()
{
    debug_puts(__func__);
    for (int j = 2; j > -1; j--)
        for (size_t i = 0; i < 4; i++)
            if (b[i][j] && (b[i][j + 1] == 0 || can_merge(i,j,i,j+1)))
                return 1;
    return 0;
        
}
/*
* b[4][4]: 全局棋盘
* is_new[4][4]: 标记一个格子是否为合并导致在本轮新出现的，如果是，则跳过，防止重复合并
*/
void move_up()
{
    debug_puts(__func__);
    /*
    * is_updated: 标志是否本轮是否更新过棋盘，如果没有，证明移动完成了
    * need_gen: 标志是否本次函数调用是否更新过棋盘，如果有，则生成新格子
    */
    int is_updated, need_gen = 0;
    do
    {
        is_updated  = 0;
        for (size_t i = 1; i < 4; i++)
        {
            for (size_t j = 0; j < 4; j++)
            {
                if (!b[i][j]) continue; // 跳过空格
                
                if (b[i - 1][j] == 0) // 可移动到相邻的空格
                {
                    b[i - 1][j] = b[i][j]; // 移动数值
                    b[i][j] = 0; // 

                    is_new[i - 1][j] = is_new[i][j]; // 移动标志
                    is_new[i][j] = 0; // 
                    is_updated = 1; // 标记更新
                    need_gen = 1; //
                }
                else if (can_merge(i,j,i-1,j)) // 可合并
                {
                    b[i - 1][j] *= 2; // 合并
                    b[i][j] = 0; // 旧格归零

                    is_new[i - 1][j] = 1; // 标记为合并格
                    is_new[i][j] = 0; // 空格清空（理论上肯定为0，可跳过）
                    is_updated = 1;
                    need_gen = 1;
                }
            }
        }
    } while (is_updated); // 持续移动，直至全部格子无法移动
    if (need_gen) {
        *get_empty() = gen_block_num();
        dump();
        bzero(is_new, sizeof(is_new)); // 清空标志位（bsd风格）
    }
    
}
void move_down()
{
    debug_puts(__func__);
    int is_updated, need_gen = 0;
    do
    {
        is_updated  = 0;
        for (int i = 2; i > -1; i--)
        {
            for (size_t j = 0; j < 4; j++)
            {
                if (!b[i][j]) continue;
                if (b[i + 1][j] == 0)
                {
                    b[i + 1][j] = b[i][j];
                    b[i][j] = 0;

                    is_new[i + 1][j] = is_new[i][j];
                    is_new[i][j] = 0;
                    is_updated = 1;
                    need_gen = 1;
                }
                else if (can_merge(i,j,i+1,j))
                {
                    b[i + 1][j] *= 2;
                    b[i][j] = 0;

                    is_new[i + 1][j] = 1;
                    is_new[i][j] = 0;
                    is_updated = 1;
                    need_gen = 1;
                }
            }
        }
    } while (is_updated);
    if (need_gen) {
        *get_empty() = gen_block_num();
        dump();
        bzero(is_new, sizeof(is_new));
    }
}
void move_left()
{
    debug_puts(__func__);
    int is_updated, need_gen = 0;
    do
    {
        is_updated  = 0;
        for (size_t j = 1; j < 4; j++)
        {
            for (size_t i = 0; i < 4; i++)
            {
                if (!b[i][j]) continue;
                if (b[i][j - 1] == 0)
                {
                    b[i][j - 1] = b[i][j];
                    b[i][j] = 0;

                    is_new[i][j - 1] = is_new[i][j];
                    is_new[i][j] = 0;
                    is_updated = 1;
                    need_gen = 1;
                }
                else if (can_merge(i,j,i,j-1))
                {
                    b[i][j - 1] *= 2;
                    b[i][j] = 0;

                    is_new[i][j - 1] = 1;
                    is_new[i][j] = 0;
                    is_updated = 1;
                    need_gen = 1;
                }
            }
            
        }
    } while (is_updated);
    if (need_gen) {
        *get_empty() = gen_block_num();
        dump();
        bzero(is_new, sizeof(is_new));
    }
    
}
void move_right()
{
    debug_puts(__func__);
    int is_updated, need_gen = 0;
    do
    {
        is_updated  = 0;
        for (int j = 2; j > -1; j--)
        {
            for (size_t i = 0; i < 4; i++)
            {
                if (!b[i][j]) continue;
                if (b[i][j + 1] == 0)
                {
                    b[i][j + 1] = b[i][j];
                    b[i][j] = 0;

                    is_new[i][j + 1] = is_new[i][j];
                    is_new[i][j] = 0;

                    is_updated = 1;
                    need_gen = 1;
                }
                else if (can_merge(i,j,i,j+1))
                {
                    b[i][j + 1] *= 2;
                    b[i][j] = 0;

                    is_new[i][j + 1] = 1;
                    is_new[i][j] = 0;

                    is_updated = 1;
                    need_gen = 1;
                }
            }
            
        }
    } while (is_updated);
    if (need_gen) {
        *get_empty() = gen_block_num();
        dump();
        bzero(is_new, sizeof(is_new));
    }
}
#undef can_merge

void init_env()
{
#ifndef _WIN32
    sigset_t set;
    pthread_t tid;
#endif
    srand(time(NULL));
    init_ui();

#ifdef _WIN32

// nothing

#else
    sigfillset(&set); // 创建满信号集
    pthread_sigmask(SIG_BLOCK, &set, NULL); // 屏蔽所有信号（除了SIGSTOP和SIGKILL）

    pthread_create(&tid, NULL, sig_thr, NULL); // 创建独立信号处理线程
    set_noncanonical(); // 将终端设置为非规范模式

    puts("Hello 2048!\nuse WASD or ↑↓←→ to control\n===================================\n\n\n\n");
#endif

    *get_empty() = gen_block_num(); // 往随机空格子中填入新值
    *get_empty() = gen_block_num();
    dump();
}

void restart() // 重启游戏
{
    bzero(b, sizeof(b));
    *get_empty() = gen_block_num();
    *get_empty() = gen_block_num();
    dump();
}

void game_loop() //游戏事件分发
{
    char c;
    while (is_move_up() || is_move_down() || is_move_left() || is_move_right())
    {
        c = sgetchar();
        switch (c)
        {
        case 'W':
            move_up();
            break;
        case 'S':
            move_down();
            break;
        case 'A':
            move_left();
            break;
        case 'D':
            move_right();
            break;
        case 'R':
#ifdef _WIN32
            try_restart_while_playing();
#else
            printf("Do you really want to restart? ( Click R again )\r");
            fflush(stdout);
            if (sgetchar() == 'R')
                restart();
            else 
            {

                fputs("\033[J", stdout);
                fflush(stdout);
            }
#endif
            
            
        }
    }
}

#ifndef _WIN32
__attribute__((__noreturn__))
#endif
int main(int argc, char ** argv)
{
    init_env();

    for (;;) // 死循环
    {
        game_loop(); // 进入游戏主循环
#ifdef _WIN32
        game_over();
#else
        printf("GAME OVER!\nDo you want to restart? ( Click R )\033[1A\r");
        fflush(stdout);
        if (sgetchar() == 'R') // 如果输入了R，则重新开始
            restart();
        else exit(0);
#endif


    }
}
