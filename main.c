#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <psp2/rtc.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define COLS 10
#define ROWS 20

const int SHAPES[7][4][4][2] = {
    {{{0,1},{1,1},{2,1},{3,1}}, {{2,0},{2,1},{2,2},{2,3}}, {{0,2},{1,2},{2,2},{3,2}}, {{1,0},{1,1},{1,2},{1,3}}},
    {{{1,0},{2,0},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{2,1}}},
    {{{1,0},{0,1},{1,1},{2,1}}, {{1,0},{1,1},{2,1},{1,2}}, {{0,1},{1,1},{2,1},{1,2}}, {{1,0},{0,1},{1,1},{1,2}}},
    {{{1,0},{2,0},{0,1},{1,1}}, {{1,0},{1,1},{2,1},{2,2}}, {{1,0},{2,0},{0,1},{1,1}}, {{1,0},{1,1},{2,1},{2,2}}},
    {{{0,0},{1,0},{1,1},{2,1}}, {{2,0},{1,1},{2,1},{1,2}}, {{0,0},{1,0},{1,1},{2,1}}, {{2,0},{1,1},{2,1},{1,2}}},
    {{{0,0},{0,1},{1,1},{2,1}}, {{1,0},{2,0},{1,1},{1,2}}, {{0,1},{1,1},{2,1},{2,2}}, {{1,0},{1,1},{0,2},{1,2}}},
    {{{2,0},{0,1},{1,1},{2,1}}, {{1,0},{1,1},{1,2},{2,2}}, {{0,1},{1,1},{2,1},{0,2}}, {{0,0},{1,0},{1,1},{1,2}}}
};

int field[ROWS][COLS] = {0};
int curId, curRot, curX, curY, score, gameOver;

int checkCollision(int x, int y, int rot) {
    for (int i = 0; i < 4; i++) {
        int cx = x + SHAPES[curId][rot][i][0];
        int cy = y + SHAPES[curId][rot][i][1];
        if (cx < 0 || cx >= COLS || cy >= ROWS) return 1;
        if (cy >= 0 && field[cy][cx]) return 1;
    }
    return 0;
}

void spawn() {
    curId = rand() % 7; curRot = 0; curX = 3; curY = 0;
    if (checkCollision(curX, curY, curRot)) gameOver = 1;
}

void lockPiece() {
    for (int i = 0; i < 4; i++) {
        int cx = curX + SHAPES[curId][curRot][i][0];
        int cy = curY + SHAPES[curId][curRot][i][1];
        if (cy >= 0) field[cy][cx] = curId + 1;
    }
    for (int y = ROWS - 1; y >= 0; y--) {
        int full = 1;
        for (int x = 0; x < COLS; x++) if (!field[y][x]) full = 0;
        if (full) {
            for (int yy = y; yy > 0; yy--)
                for (int x = 0; x < COLS; x++) field[yy][x] = field[yy-1][x];
            for (int x = 0; x < COLS; x++) field[0][x] = 0;
            score += 100; y++;
        }
    }
    spawn();
}

void print_field() {
    // Очистка консоли и вывод поля
    printf("\e[1;1H\e[2J"); 
    printf("SCORE: %d\n\n", score);
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            int isCur = 0;
            if (!gameOver) {
                for (int i = 0; i < 4; i++) {
                    if (curX + SHAPES[curId][curRot][i][0] == x && curY + SHAPES[curId][curRot][i][1] == y) isCur = 1;
                }
            }
            if (isCur) printf("[]");
            else if (field[y][x]) printf("##");
            else printf(". ");
        }
        printf("\n");
    }
    if (gameOver) printf("\nGAME OVER! Press START to restart.\n");
}

int main() {
    srand(time(NULL)); spawn();
    SceCtrlData pad;
    uint64_t last_drop = sceKernelGetProcessTimeWide();
    uint64_t drop_speed = 500000;

    while (1) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (gameOver) {
            if (pad.buttons & SCE_CTRL_START) {
                for(int y=0; y<ROWS; y++) for(int x=0; x<COLS; x++) field[y][x] = 0;
                score = 0; gameOver = 0; spawn();
            }
        } else {
            if (pad.buttons & SCE_CTRL_LEFT  && !checkCollision(curX-1, curY, curRot)) curX--;
            if (pad.buttons & SCE_CTRL_RIGHT && !checkCollision(curX+1, curY, curRot)) curX++;
            if (pad.buttons & SCE_CTRL_DOWN  && !checkCollision(curX, curY+1, curRot)) curY++;
            if (pad.buttons & SCE_CTRL_CROSS) {
                int nr = (curRot + 1) % 4;
                if (!checkCollision(curX, curY, nr)) curRot = nr;
            }
            if (pad.buttons & SCE_CTRL_UP) {
                while (!checkCollision(curX, curY+1, curRot)) curY++;
                lockPiece();
            }
            if (sceKernelGetProcessTimeWide() - last_drop > drop_speed) {
                last_drop = sceKernelGetProcessTimeWide();
                if (!checkCollision(curX, curY+1, curRot)) curY++;
                else lockPiece();
            }
        }
        
        print_field();
        sceKernelDelayThread(50000); // 20 fps
    }
    return 0;
}
