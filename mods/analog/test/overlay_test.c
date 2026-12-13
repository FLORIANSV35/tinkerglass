// SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../view/overlay.c"

static int failed;
#define CHECK(c, what) do { if (!(c)) { printf("FAIL %s (line %d)\n", what, __LINE__); failed = 1; } } while (0)

#define STRIDE 1536
static uint8_t luma[STRIDE * PIC_H], chroma[STRIDE * PIC_H / 2];

static void picture_again(void) {
    memset(luma, 100, sizeof luma);
    memset(chroma, 90, sizeof chroma);
}

/* drawn a few rows at a time, as the picture is */
static void draw(void) {
    for (int r = 0; r < PIC_H; r += 6) overlay_rows(luma, chroma, STRIDE, r, r + 6);
}

/* the changed pixels of a plane, and whether all of them lie in the box */
static long changed(const uint8_t *p, int rows, uint8_t was, int x0, int y0, int x1, int y1, int *inside) {
    long n = 0;
    *inside = 1;
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < STRIDE; x++)
            if (p[y * STRIDE + x] != was) {
                n++;
                if (x < x0 || x >= x1 || y < y0 || y >= y1) *inside = 0;
            }
    return n;
}

static int any(const uint8_t *p, size_t n, uint8_t value) { return memchr(p, value, n) != NULL; }

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    static char cell[OSD_ROWS][OSD_COLS];
    int in;
    char path[300];
    snprintf(path, sizeof path, "%s/osd", argv[2]);
    CHECK(overlay_open("/nowhere", path) == -1, "no font");
    osd_file_t *f = osd_file_map(path);
    CHECK(f != NULL, "the file");
    if (!f) return 1;
    memcpy(cell[3] + 10, "OLD", 3);
    osd_file_write(f, (const char (*)[OSD_COLS])cell);

    CHECK(overlay_open(argv[1], path) == 0, "opened");
    picture_again();
    overlay_update();
    draw();
    CHECK(!changed(luma, PIC_H, 100, 0, 0, 0, 0, &in), "what was there before the picture started is old");

    memset(cell, 0, sizeof cell);
    memcpy(cell[3] + 10, "A g", 3);
    cell[3][20] = '\x01';                               /* not ASCII */
    osd_file_write(f, (const char (*)[OSD_COLS])cell);
    overlay_update();
    draw();
    const int x0 = GRID_X + 10 * OVERLAY_CELL_W, y0 = GRID_Y + 3 * OVERLAY_CELL_H, x1 = x0 + 3 * OVERLAY_CELL_W, y1 = y0 + OVERLAY_CELL_H;
    CHECK(changed(luma, PIC_H, 100, x0, y0, x1, y1, &in) > 200 && in, "the text in its cells, nothing outside");
    CHECK(changed(chroma, PIC_H / 2, 90, x0, y0 / 2, x1, y1 / 2, &in) > 100 && in, "its colour too");
    CHECK(any(luma, sizeof luma, 235) && any(luma, sizeof luma, 16), "white, with a dark edge");
    CHECK(any(chroma, sizeof chroma, 128), "grey");

    memset(cell, 0, sizeof cell);
    memset(cell[0], 'W', OSD_COLS);                     /* the grid's corners */
    memset(cell[OSD_ROWS - 1], 'W', OSD_COLS);
    osd_file_write(f, (const char (*)[OSD_COLS])cell);
    overlay_update();
    picture_again();
    draw();
    CHECK(changed(luma, PIC_H, 100, GRID_X, GRID_Y, PIC_W - GRID_X, PIC_H - GRID_Y, &in) > 1000 && in, "the whole grid stays in the picture");

    f->seq |= 1;                                        /* a writer halfway */
    memset(f->cell, 'X', sizeof f->cell);
    overlay_update();
    CHECK(O.cell[0][0] == 'W', "a text being written is not taken");
    memset(cell, 0, sizeof cell);
    osd_file_write(f, (const char (*)[OSD_COLS])cell);  /* also after a writer that died there */
    overlay_update();
    picture_again();
    draw();
    CHECK(!changed(luma, PIC_H, 100, 0, 0, 0, 0, &in), "cleared");
    return failed;
}
