/*
 cooperator:Mobell
 mainWork:GraphUI

*/

#include <graphics.h>	//图形化接口
#include <iostream>
#include <stdint.h>
#include <string>
#include "shared.h" 

//定义窗口长和宽
const int WIN_W = 500;
const int WIN_H = 650;

//定义棋盘大小和位置
const int BOARD_W = 410;
const int BOARD_XL = (WIN_W - BOARD_W) / 2;
const int BOARD_XR = BOARD_XL + BOARD_W;
const int BOARD_YT = 160;
const int BOARD_YD = BOARD_YT + BOARD_W;

//棋子大小和间隔
const int CELL_GAP = 10;
const int CELL_W = 90;

//棋子样式
struct TileStyle {
    int bc;//背景颜色
    int fc;//数字颜色
    int font_size;//字号
};
// TCHAR getTCHAR (std::string str){
//     TCHAR buf[64];
//      _stprintf_s(buf, _T("%d"), str);
// }

//文本样式
LOGFONT text = {
    .lfHeight = 46,
    .lfFaceName = _T("黑体")
    
};

//棋子样式
TileStyle getTileStyle(int value) {
    switch (value) {
        case 0:    return {RGB(205, 193, 180), RGB(119, 110, 101), 40};
        case 2:    return {RGB(238, 228, 218), RGB(119, 110, 101), 44};
        case 4:    return {RGB(237, 224, 200), RGB(119, 110, 101), 44};
        case 8:    return {RGB(242, 177, 121), RGB(249, 246, 242), 44};
        case 16:   return {RGB(245, 149,  99), RGB(249, 246, 242), 40};
        case 32:   return {RGB(246, 124,  95), RGB(249, 246, 242), 40};
        case 64:   return {RGB(246,  94,  59), RGB(249, 246, 242), 40};
        case 128:  return {RGB(237, 207, 114), RGB(249, 246, 242), 34};
        case 256:  return {RGB(237, 204,  97), RGB(249, 246, 242), 34};
        case 512:  return {RGB(237, 200,  80), RGB(249, 246, 242), 34};
        case 1024: return {RGB(237, 197,  63), RGB(249, 246, 242), 30};
        case 2048: return {RGB(237, 194,  46), RGB(249, 246, 242), 30};
        default:   return {RGB( 60,  58,  50), RGB(249, 246, 242), 28};
    }
}

static ExMessage msg;




void wordCentral(){

}

//输入
_EXTERN_C char sgetchar() {
    for(;;) {
        getmessage(&msg, EX_KEY | EX_WINDOW);
        if (msg.message != WM_KEYDOWN) continue;
        switch(msg.vkcode) {
            case 'W':
            case VK_UP:
                return 'W';
            case 'A':
            case VK_LEFT:
                return 'A';
            case 'S':
            case VK_DOWN:
                return 'S';
            case 'D':
            case VK_RIGHT:
                return 'D';
            case 'R':
                return 'R';
            case VK_ESCAPE:
                exit(0);
        }
    }
}



_EXTERN_C void dump() {
    cleardevice();


   

    setorigin(BOARD_XL, BOARD_YT);

    setfillcolor(RGB(0Xf8,0Xf3,0Xe2));//背景颜色
    //背景框
    solidroundrect(0, 0, BOARD_W, BOARD_W, 20, 20);
    //棋子
    for(int i = 0 ; i<4 ; i++)
        for (int j = 0 ; j < 4; j++)
        {
            int x = CELL_GAP + j * (CELL_GAP + CELL_W);
            int y = CELL_GAP + i * (CELL_GAP + CELL_W);
            TileStyle st = getTileStyle(b[i][j]);
        
            //数字颜色及样式
            gettextstyle(&text);
            text.lfHeight = st.font_size;
            settextstyle(&text);


            setfillcolor(st.bc);//棋子颜色
            solidroundrect(x, y, x + CELL_W, y + CELL_W, 20, 20);//棋子位置
            //棋子数字
            if(b[i][j] != 0) {
                TCHAR buf[64];
                _stprintf_s(buf, _T("%d"), b[i][j]);
                RECT rect = {x, y, x + CELL_W, y + CELL_W};
                drawtext(buf, &rect, DT_CENTER | DT_SINGLELINE | DT_VCENTER);

            }
        }
    setorigin(0, 0);
    FlushBatchDraw(); 

}

_EXTERN_C void init_ui(){
    initgraph(WIN_W, WIN_H);
    setbkcolor(RGB(250, 248, 239));
    cleardevice();
    setbkmode(TRANSPARENT);
    
    settextstyle(&text);
    settextcolor(0xAA0000);

    // 将窗口居中到主屏幕工作区
    HWND hwnd = GetHWnd();
    RECT workArea, winRect;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);
    GetWindowRect(hwnd, &winRect);
    int w = winRect.right - winRect.left;
    int h = winRect.bottom - winRect.top;
    int x = workArea.left + (workArea.right - workArea.left - w) / 2;
    int y = workArea.top + (workArea.bottom - workArea.top - h) / 2;
    SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

    BeginBatchDraw();//缓冲绘图
    
}

_EXTERN_C void game_over(){
     if (MessageBox(GetHWnd(), _T("Do You Want To Restart?"), _T("GameOver"), MB_YESNO) == IDYES){
        restart();
    }
    else exit(0);
}

_EXTERN_C void try_restart_while_playing(){
    if (MessageBox(GetHWnd(), _T("Do You Want To Restart?"), _T("2048"), MB_YESNO) == IDYES){
        restart();
    }
}