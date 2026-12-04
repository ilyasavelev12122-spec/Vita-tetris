#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <psp2/rtc.h>
#include <vita2d.h>
#include <stdlib.h>
#include <time.h>

#define COLS 10
#define ROWS 20
#define CELL_SIZE 24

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

int main() {
    vita2d_init();
    vita2d_pgf *font = vita2d_load_default_pgf();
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

        vita2d_start_drawing();
        vita2d_clear_screen();
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLS; x++) {
                int px = 40 + x * CELL_SIZE;
                int py = 40 + y * CELL_SIZE;
                if (field[y][x]) vita2d_draw_rectangle(px, py, CELL_SIZE-1, CELL_SIZE-1, RGBA8(200, 200, 50, 255));
                else vita2d_draw_rectangle(px, py, CELL_SIZE-1, CELL_SIZE-1, RGBA8(40, 40, 50, 255));
            }
        }
        if (!gameOver) {
            for (int i = 0; i < 4; i++) {
                int cx = curX + SHAPES[curId][curRot][i][0];
                int cy = curY + SHAPES[curId][curRot][i][1];
                if (cy >= 0) vita2d_draw_rectangle(40 + cx*CELL_SIZE, 40 + cy*CELL_SIZE, CELL_SIZE-1, CELL_SIZE-1, RGBA8(0, 255, 255, 255));
            }
        }
        vita2d_pgf_draw_text(font, 350, 100, RGBA8(255,255,255,255), 1.0f, "TETRIS");
        vita2d_pgf_draw_textf(font, 350, 150, RGBA8(255,255,255,255), 1.0f, "SCORE: %d", score);
        if (gameOver) vita2d_pgf_draw_text(font, 350, 200, RGBA8(255,0,0,255), 1.0f, "GAME OVER");
        vita2d_end_drawing();
        vita2d_swap_buffers();
        sceKernelDelayThread(16000);
    }
    return 0;
}
