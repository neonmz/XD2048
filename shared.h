#ifndef __SHARED_H__
#define __SHARED_H__

#ifdef __cplusplus
#ifndef _EXTERN_C
#define _EXTERN_C extern "C"
#endif
#else
#ifndef _EXTERN_C
#define _EXTERN_C extern
#endif
#endif

_EXTERN_C void restart();

_EXTERN_C char sgetchar();
_EXTERN_C void dump();
_EXTERN_C void init_ui();
_EXTERN_C void game_over();
_EXTERN_C void try_restart_while_playing();

typedef uint32_t block2048_t; // 定义block类型
_EXTERN_C block2048_t b[4][4];
#endif