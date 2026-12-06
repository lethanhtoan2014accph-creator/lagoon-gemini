// Microsoft Surface Lagoon for Nintendo DS (BlocksDS / libnds)
#include <nds.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define W 256
#define H 192
#define MAX_FISH 24
#define HIST 28
#define NRIP 16
#define NBUB 24
#define NROCK 8
#define NLILY 5

#define C(r, g, b) (RGB15(r, g, b) | BIT(15))

typedef struct {
    int x, y, vx, vy;
    int wx, wy;
    int spd;
    int scare, fx, fy;
    int size;
    u16 c1, c2;
    int hx[HIST], hy[HIST], hi;
} Fish;

typedef struct { int x, y, r, on; } Ripple;
typedef struct { int x, y, r, maxr, phase, on; } Bubble;
typedef struct { int x, y, r, notch, flower; } Lily;

static u16 bg[W * H];
static u16 buf[W * H];
static u16 topBase[W * H];
static u16 topBuf[W * H];

static Fish fish[MAX_FISH];
static Ripple rip[NRIP];
static Bubble bub[NBUB];
static Lily lilies[NLILY];

// Settings state (English)
static int cfgTheme = 0;      // 0: Lagoon, 1: Emerald, 2: Sunset, 3: Midnight
static int cfgFishCount = 14; // 4..24
static int cfgSpeedIdx = 1;   // 0: Slow, 1: Normal, 2: Fast, 3: Turbo
static int cfgShyRadius = 90; // 45..150
static int cfgGatherIdx = 2;  // 0: 0.3s, 1: 0.5s, 2: 0.8s, 3: 1.2s, 4: 2.0s
static int showSettings = 0;
static int selRow = 0;

static const int SPEED_VALS[4]       = { 110, 175, 245, 320 };
static const char* SPEED_NAMES[4]    = { "SLOW", "NORMAL", "FAST", "TURBO" };
static const int GATHER_FRAMES[5]    = { 18, 30, 48, 72, 120 };
static const char* GATHER_NAMES[5]   = { "0.3S", "0.5S", "0.8S", "1.2S", "2.0S" };
static const char* THEME_NAMES[4]    = { "LAGOON", "EMERALD", "SUNSET", "MIDNIGHT" };

static const u16 pal[6][2] = {
    { C(31, 15, 2),  C(31, 30, 28) },
    { C(29, 5, 3),   C(31, 30, 28) },
    { C(31, 24, 4),  C(31, 22, 3)  },
    { C(31, 13, 2),  C(31, 13, 2)  },
    { C(31, 30, 28), C(31, 12, 2)  },
    { C(27, 3, 6),   C(31, 24, 4)  },
};

static const u8 FONT5X7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // ' ' (0)
    {0x7E,0x11,0x11,0x11,0x7E}, // A (1)
    {0x7F,0x49,0x49,0x49,0x36}, // B (2)
    {0x3E,0x41,0x41,0x41,0x22}, // C (3)
    {0x7F,0x41,0x41,0x22,0x1C}, // D (4)
    {0x7F,0x49,0x49,0x49,0x41}, // E (5)
    {0x7F,0x09,0x09,0x09,0x01}, // F (6)
    {0x3E,0x41,0x49,0x49,0x7A}, // G (7)
    {0x7F,0x08,0x08,0x08,0x7F}, // H (8)
    {0x00,0x41,0x7F,0x41,0x00}, // I (9)
    {0x20,0x40,0x41,0x3F,0x01}, // J (10)
    {0x7F,0x08,0x14,0x22,0x41}, // K (11)
    {0x7F,0x40,0x40,0x40,0x40}, // L (12)
    {0x7F,0x02,0x0C,0x02,0x7F}, // M (13)
    {0x7F,0x04,0x08,0x10,0x7F}, // N (14)
    {0x3E,0x41,0x41,0x41,0x3E}, // O (15)
    {0x7F,0x09,0x09,0x09,0x06}, // P (16)
    {0x3E,0x41,0x51,0x21,0x5E}, // Q (17)
    {0x7F,0x09,0x19,0x29,0x46}, // R (18)
    {0x46,0x49,0x49,0x49,0x31}, // S (19)
    {0x01,0x01,0x7F,0x01,0x01}, // T (20)
    {0x3F,0x40,0x40,0x40,0x3F}, // U (21)
    {0x1F,0x20,0x40,0x20,0x1F}, // V (22)
    {0x3F,0x40,0x38,0x40,0x3F}, // W (23)
    {0x63,0x14,0x08,0x14,0x63}, // X (24)
    {0x07,0x08,0x70,0x08,0x07}, // Y (25)
    {0x61,0x51,0x49,0x45,0x43}, // Z (26)
    {0x3E,0x51,0x49,0x45,0x3E}, // 0 (27)
    {0x00,0x42,0x7F,0x40,0x00}, // 1 (28)
    {0x42,0x61,0x51,0x49,0x46}, // 2 (29)
    {0x21,0x41,0x45,0x4B,0x31}, // 3 (30)
    {0x18,0x14,0x12,0x7F,0x10}, // 4 (31)
    {0x27,0x45,0x45,0x45,0x39}, // 5 (32)
    {0x3C,0x4A,0x49,0x49,0x30}, // 6 (33)
    {0x01,0x71,0x09,0x05,0x03}, // 7 (34)
    {0x36,0x49,0x49,0x49,0x36}, // 8 (35)
    {0x06,0x49,0x49,0x29,0x1E}, // 9 (36)
    {0x00,0x36,0x36,0x00,0x00}, // : (37)
    {0x00,0x60,0x60,0x00,0x00}, // . (38)
    {0x08,0x08,0x08,0x08,0x08}, // - (39)
    {0x08,0x08,0x3E,0x08,0x08}, // + (40)
    {0x08,0x1C,0x2A,0x08,0x08}, // < (41)
    {0x08,0x08,0x2A,0x1C,0x08}, // > (42)
};

static int glyph_idx(char ch) {
    if (ch >= 'A' && ch <= 'Z') return 1 + (ch - 'A');
    if (ch >= 'a' && ch <= 'z') return 1 + (ch - 'a');
    if (ch >= '0' && ch <= '9') return 27 + (ch - '0');
    if (ch == ':') return 37;
    if (ch == '.') return 38;
    if (ch == '-') return 39;
    if (ch == '+') return 40;
    if (ch == '<') return 41;
    if (ch == '>') return 42;
    return 0;
}

static void draw_char(u16 *p, int x, int y, char ch, u16 col, int scale) {
    int idx = glyph_idx(ch);
    for (int c = 0; c < 5; c++) {
        u8 bits = FONT5X7[idx][c];
        for (int r = 0; r < 7; r++) {
            if (bits & (1 << r)) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int px = x + c * scale + sx;
                        int py = y + r * scale + sy;
                        if ((unsigned)px < W && (unsigned)py < H) {
                            p[py * W + px] = col;
                        }
                    }
                }
            }
        }
    }
}

static void draw_text(u16 *p, int x, int y, const char *s, u16 col, int scale) {
    int cx = x;
    while (*s) {
        draw_char(p, cx, y, *s, col, scale);
        cx += 6 * scale;
        s++;
    }
}

static int text_width(const char *s, int scale) {
    return (int)strlen(s) * 6 * scale;
}

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void shade(u16 *p, int x, int y, int a) {
    if ((unsigned)x >= W || (unsigned)y >= H) return;
    u16 c = p[y * W + x];
    int r = clampi((c & 31) + a, 0, 31);
    int g = clampi(((c >> 5) & 31) + a, 0, 31);
    int b = clampi(((c >> 10) & 31) + a, 0, 31);
    p[y * W + x] = C(r, g, b);
}

static void fill_rect(u16 *p, int x0, int y0, int w, int h, u16 c) {
    for (int y = y0; y < y0 + h; y++) {
        if ((unsigned)y >= H) continue;
        for (int x = x0; x < x0 + w; x++) {
            if ((unsigned)x < W) p[y * W + x] = c;
        }
    }
}

static void darken_rect(u16 *p, int x0, int y0, int w, int h, int amount) {
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            shade(p, x, y, -amount);
        }
    }
}

static void fill_circle(u16 *p, int cx, int cy, int r, u16 c) {
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r) {
                int x = cx + dx, y = cy + dy;
                if ((unsigned)x < W && (unsigned)y < H) p[y * W + x] = c;
            }
}

static void shadow_circle(u16 *p, int cx, int cy, int r, int a) {
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r) shade(p, cx + dx, cy + dy, -a);
}

static void ring(u16 *p, int cx, int cy, int r, int a) {
    int x = r, y = 0, d = 1 - r;
    while (x >= y) {
        shade(p, cx + x, cy + y, a); shade(p, cx - x, cy + y, a);
        shade(p, cx + x, cy - y, a); shade(p, cx - x, cy - y, a);
        shade(p, cx + y, cy + x, a); shade(p, cx - y, cy + x, a);
        shade(p, cx + y, cy - x, a); shade(p, cx - y, cy - x, a);
        y++;
        if (d <= 0) d += 2 * y + 1;
        else { x--; d += 2 * (y - x) + 1; }
    }
}

static void build_top_base(void) {
    for (int y = 0; y < H; y++) {
        int r = 2 + (y * 2) / H;
        int g = 8 + (y * 9) / H;
        int b = 15 + (y * 12) / H;
        u16 col = C(r, g, b);
        for (int x = 0; x < W; x++) topBase[y * W + x] = col;
    }

    fill_rect(topBase, 10, 10, W - 20, 1, C(12, 24, 31));
    fill_rect(topBase, 10, H - 11, W - 20, 1, C(12, 24, 31));

    const char *line1 = "MICROSOFT";
    int x1 = (W - text_width(line1, 1)) / 2;
    draw_text(topBase, x1 + 1, 26, line1, C(1, 3, 6), 1);
    draw_text(topBase, x1, 25, line1, C(18, 26, 31), 1);

    const char *line2 = "SURFACE LAGOON";
    int x2 = (W - text_width(line2, 2)) / 2;
    draw_text(topBase, x2 + 1, 41, line2, C(1, 4, 8), 2);
    draw_text(topBase, x2, 40, line2, C(31, 31, 31), 2);

    // Windows 7 4-pane logo right beneath "SURFACE LAGOON"
    int cx = W / 2;
    int topY = 72;
    int pw = 24;
    int ph = 20;
    int gap = 4;

    fill_circle(topBase, cx, topY + 22, 34, C(4, 13, 21));

    for (int dy = 0; dy < ph; dy++) {
        for (int dx = 0; dx < pw; dx++) {
            int wave = (sinLerp((dx * 500) & 32767) * 2) / 4096;
            int px = cx - gap / 2 - pw + dx - (dy / 6);
            int py = topY + dy - wave;
            int shadeVal = 24 + (pw - dx) / 4;
            if ((unsigned)px < W && (unsigned)py < H)
                topBase[py * W + px] = C(clampi(shadeVal, 0, 31), clampi(6 + dy / 4, 0, 31), 2);
        }
    }

    for (int dy = 0; dy < ph; dy++) {
        for (int dx = 0; dx < pw; dx++) {
            int wave = (sinLerp(((dx + pw) * 500) & 32767) * 2) / 4096;
            int px = cx + gap / 2 + dx - (dy / 6);
            int py = topY + 2 + dy - wave;
            if ((unsigned)px < W && (unsigned)py < H)
                topBase[py * W + px] = C(clampi(10 + dx / 5, 0, 31), clampi(24 + (ph - dy) / 4, 0, 31), 3);
        }
    }

    for (int dy = 0; dy < ph; dy++) {
        for (int dx = 0; dx < pw; dx++) {
            int wave = (sinLerp((dx * 500) & 32767) * 2) / 4096;
            int px = cx - gap / 2 - pw + dx - ((dy + ph) / 6);
            int py = topY + ph + gap + dy - wave;
            if ((unsigned)px < W && (unsigned)py < H)
                topBase[py * W + px] = C(3, clampi(16 + (ph - dy) / 3, 0, 31), clampi(27 + dx / 6, 0, 31));
        }
    }

    for (int dy = 0; dy < ph; dy++) {
        for (int dx = 0; dx < pw; dx++) {
            int wave = (sinLerp(((dx + pw) * 500) & 32767) * 2) / 4096;
            int px = cx + gap / 2 + dx - ((dy + ph) / 6);
            int py = topY + ph + gap + 2 + dy - wave;
            if ((unsigned)px < W && (unsigned)py < H)
                topBase[py * W + px] = C(31, clampi(21 + (ph - dy) / 3, 0, 31), 2);
        }
    }

    const char *sub = "WINDOWS 7 TOUCH PACK";
    int x3 = (W - text_width(sub, 1)) / 2;
    draw_text(topBase, x3, 134, sub, C(16, 25, 31), 1);

    const char *hint = "TAP: SCARE  HOLD: GATHER  SET: MENU";
    int x4 = (W - text_width(hint, 1)) / 2;
    draw_text(topBase, x4, 165, hint, C(10, 18, 24), 1);
}

static void render_top(int t) {
    for (int y = 0; y < H; y++) {
        int a = (t * 220 + y * 600) & 32767;
        int dx = (sinLerp(a) * 2) / 8192;
        u16 *dst = topBuf + y * W, *src = topBase + y * W;
        if (dx == 0) {
            memcpy(dst, src, W * 2);
        } else if (dx > 0) {
            memcpy(dst + dx, src, (W - dx) * 2);
            memcpy(dst, src + W - dx, dx * 2);
        } else {
            int m = -dx;
            memcpy(dst, src + m, (W - m) * 2);
            memcpy(dst + W - m, src, m * 2);
        }
    }
}

static void init_lilies(void) {
    static const int pos[NLILY][4] = {
        { 46, 42, 16, 1 },
        { 212, 146, 18, 0 },
        { 148, 34, 13, 1 },
        { 36, 148, 15, 0 },
        { 195, 88, 12, 1 }
    };
    for (int i = 0; i < NLILY; i++) {
        lilies[i].x = pos[i][0];
        lilies[i].y = pos[i][1];
        lilies[i].r = pos[i][2];
        lilies[i].notch = i * 5000;
        lilies[i].flower = pos[i][3];
    }
}

static void make_bg(void) {
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int s = (x * 3 + y * 2) % 40;
            int tri = s < 20 ? s : 40 - s;
            int bright = tri / 8;
            int r = 0, g = 0, b = 0;

            if (cfgTheme == 0) { // Lagoon
                r = 3 + y * 3 / H;
                g = 20 - y * 8 / H + bright;
                b = 28 - y * 7 / H + bright;
            } else if (cfgTheme == 1) { // Emerald
                r = 3 + y * 2 / H;
                g = 23 - y * 8 / H + bright;
                b = 16 - y * 5 / H + bright;
            } else if (cfgTheme == 2) { // Sunset
                r = 25 - y * 9 / H + bright;
                g = 12 - y * 5 / H + bright / 2;
                b = 9 + y * 4 / H;
            } else { // Midnight
                r = 3 + y * 2 / H;
                g = 6 + y * 3 / H + bright / 2;
                b = 14 + y * 6 / H + bright;
            }
            bg[y * W + x] = C(clampi(r, 0, 31), clampi(g, 0, 31), clampi(b, 0, 31));
        }
    }

    static const int rocks[NROCK][3] = {
        { 58, 148, 20 }, { 84, 160, 14 }, { 34, 162, 13 }, { 64, 170, 11 },
        { 204, 52, 19 }, { 226, 68, 13 }, { 184, 68, 12 }, { 210, 34, 11 }
    };
    for (int i = 0; i < NROCK; i++) {
        int x = rocks[i][0], y = rocks[i][1], r = rocks[i][2];
        shadow_circle(bg, x + 4, y + 4, r, 5);
        int br = (cfgTheme == 2) ? 13 : 9;
        int bgc = (cfgTheme == 1) ? 12 : 10;
        int bb = (cfgTheme == 0) ? 14 : 11;
        fill_circle(bg, x, y, r, C(br, bgc, bb));
        for (int k = 1; k <= 3; k++) {
            fill_circle(bg, x - k * r / 8, y - k * r / 8, r - k * r / 4,
                        C(clampi(br + k * 3, 0, 31), clampi(bgc + k * 3, 0, 31), clampi(bb + k * 3, 0, 31)));
        }
    }
}

static void setlen(int *x, int *y, int len) {
    int l = sqrt32((*x) * (*x) + (*y) * (*y));
    if (l == 0) { *x = len; *y = 0; return; }
    *x = (*x) * len / l;
    *y = (*y) * len / l;
}

static void apply_fish_speeds(void) {
    int base = SPEED_VALS[cfgSpeedIdx];
    for (int i = 0; i < MAX_FISH; i++) {
        int adj = base + (4 - fish[i].size) * 22 + ((i * 19) % 35);
        if (adj < 60) adj = 60;
        fish[i].spd = adj;
        setlen(&fish[i].wx, &fish[i].wy, fish[i].spd);
    }
}

static void init_fish(void) {
    static const int sizes[MAX_FISH] = {
        4, 3, 5, 2, 4, 3, 2, 5, 3, 4, 2, 3,
        4, 2, 5, 3, 4, 3, 2, 4, 5, 3, 2, 4
    };
    for (int i = 0; i < MAX_FISH; i++) {
        Fish *f = &fish[i];
        f->x = (24 + rand() % 208) << 8;
        f->y = (24 + rand() % 144) << 8;
        f->size = sizes[i];
        f->spd = SPEED_VALS[cfgSpeedIdx];
        f->wx = (rand() % 513) - 256;
        f->wy = (rand() % 513) - 256;
        setlen(&f->wx, &f->wy, f->spd);
        f->vx = f->wx; f->vy = f->wy;
        f->scare = 0; f->fx = 0; f->fy = 0;
        f->c1 = pal[i % 6][0]; f->c2 = pal[i % 6][1];
        for (int k = 0; k < HIST; k++) { f->hx[k] = f->x >> 8; f->hy[k] = f->y >> 8; }
        f->hi = 0;
    }
    apply_fish_speeds();
}

static void add_ripple(int x, int y) {
    for (int i = 0; i < NRIP; i++) {
        if (!rip[i].on) {
            rip[i].x = x; rip[i].y = y; rip[i].r = 2; rip[i].on = 1;
            return;
        }
    }
}

static void add_bubble(int x, int y) {
    for (int i = 0; i < NBUB; i++) {
        if (!bub[i].on) {
            bub[i].x = x;
            bub[i].y = y;
            bub[i].r = 1;
            bub[i].maxr = 3 + (rand() % 4);
            bub[i].phase = rand() & 32767;
            bub[i].on = 1;
            return;
        }
    }
}

static void scare_fish(int tx, int ty) {
    for (int i = 0; i < cfgFishCount; i++) {
        Fish *f = &fish[i];
        int dx = (f->x >> 8) - tx, dy = (f->y >> 8) - ty;
        int d2 = dx * dx + dy * dy;
        if (d2 < cfgShyRadius * cfgShyRadius) {
            int d = sqrt32(d2);
            if (d < 1) { d = 1; dx = 1; dy = 0; }
            f->fx = dx * 256 / d;
            f->fy = dy * 256 / d;
            f->scare = 18 + (cfgShyRadius - d) / 2;
        }
    }
}

static void rotate_wander(Fish *f) {
    int e = (rand() % 21) - 10;
    int nx = f->wx - ((f->wy * e) >> 8);
    int ny = f->wy + ((f->wx * e) >> 8);
    f->wx = nx; f->wy = ny;
    setlen(&f->wx, &f->wy, f->spd);
}

static void update_fish(int hold, int tx, int ty) {
    int gatherFrames = GATHER_FRAMES[cfgGatherIdx];
    for (int i = 0; i < cfgFishCount; i++) {
        Fish *f = &fish[i];
        int px = f->x >> 8, py = f->y >> 8;
        if (f->scare > 0) {
            int sp = f->spd * 3;
            int dx = (f->fx * sp) >> 8, dy = (f->fy * sp) >> 8;
            f->vx += (dx - f->vx) >> 2;
            f->vy += (dy - f->vy) >> 2;
            if (--f->scare == 0) {
                f->wx = f->vx; f->wy = f->vy;
                setlen(&f->wx, &f->wy, f->spd);
            }
        } else {
            rotate_wander(f);
            int dx = f->wx, dy = f->wy;
            if (hold >= gatherFrames) {
                int ddx = tx - px, ddy = ty - py;
                int d2 = ddx * ddx + ddy * ddy;
                if (d2 < 140 * 140) {
                    int d = sqrt32(d2);
                    if (d < 1) d = 1;
                    int ux = ddx * 256 / d, uy = ddy * 256 / d;
                    if (d > 24) {
                        dx = (ux * f->spd * 3 / 2) >> 8;
                        dy = (uy * f->spd * 3 / 2) >> 8;
                    } else {
                        int s = (i & 1) ? 1 : -1;
                        dx = (s * (-uy) * f->spd / 2 + ux * f->spd / 8) >> 8;
                        dy = (s * ux * f->spd / 2 + uy * f->spd / 8) >> 8;
                    }
                }
            }
            f->vx += (dx - f->vx) >> 4;
            f->vy += (dy - f->vy) >> 4;
        }
        f->x += f->vx;
        f->y += f->vy;
        px = f->x >> 8; py = f->y >> 8;
        if (px < 12) {
            f->x = 12 << 8; f->wx = abs(f->wx); f->fx = abs(f->fx);
            if (f->vx < 0) f->vx = -f->vx;
        } else if (px > W - 12) {
            f->x = (W - 12) << 8; f->wx = -abs(f->wx); f->fx = -abs(f->fx);
            if (f->vx > 0) f->vx = -f->vx;
        }
        if (py < 12) {
            f->y = 12 << 8; f->wy = abs(f->wy); f->fy = abs(f->fy);
            if (f->vy < 0) f->vy = -f->vy;
        } else if (py > H - 12) {
            f->y = (H - 12) << 8; f->wy = -abs(f->wy); f->fy = -abs(f->fy);
            if (f->vy > 0) f->vy = -f->vy;
        }
        px = f->x >> 8; py = f->y >> 8;
        f->hi = (f->hi + 1) % HIST;
        f->hx[f->hi] = px;
        f->hy[f->hi] = py;
    }
}

static void draw_lily_pads(u16 *p, int t) {
    u16 leafMain = (cfgTheme == 2) ? C(11, 17, 6) : C(6, 20, 9);
    u16 leafLight = (cfgTheme == 2) ? C(15, 22, 9) : C(10, 26, 13);

    for (int i = 0; i < NLILY; i++) {
        Lily *L = &lilies[i];
        int swayX = (sinLerp((t * 140 + i * 7000) & 32767) * 2) / 4096;
        int cx = L->x + swayX;
        int cy = L->y;
        int r = L->r;

        shadow_circle(p, cx + 4, cy + 5, r, 4);

        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                int d2 = dx * dx + dy * dy;
                if (d2 <= r * r) {
                    if (dx > 0 && abs(dy) < dx / 3) continue;
                    int x = cx + dx, y = cy + dy;
                    if ((unsigned)x < W && (unsigned)y < H) {
                        p[y * W + x] = (d2 < (r - 3) * (r - 3)) ? leafMain : leafLight;
                    }
                }
            }
        }

        if (L->flower) {
            fill_circle(p, cx - 2, cy, 4, C(31, 15, 21));
            fill_circle(p, cx - 2, cy, 2, C(31, 27, 7));
        }
    }
}

static void draw_settings_overlay(u16 *p) {
    char line[36];
    fill_rect(p, W - 38, 4, 34, 13, C(3, 10, 16));
    draw_text(p, W - 34, 7, "SET", C(28, 31, 31), 1);

    if (!showSettings) return;

    darken_rect(p, 14, 20, W - 28, 154, 12);
    fill_rect(p, 14, 20, W - 28, 1, C(16, 26, 31));
    fill_rect(p, 14, 173, W - 28, 1, C(16, 26, 31));
    fill_rect(p, 14, 20, 1, 154, C(16, 26, 31));
    fill_rect(p, W - 15, 20, 1, 154, C(16, 26, 31));

    draw_text(p, 24, 26, "SETTINGS - SURFACE LAGOON", C(14, 27, 31), 1);

    const char *labels[5] = {
        "THEME    :",
        "FISH     :",
        "SPEED    :",
        "SHYNESS  :",
        "HOLD TIME:"
    };
    char vals[5][20];
    snprintf(vals[0], sizeof(vals[0]), "%s", THEME_NAMES[cfgTheme]);
    snprintf(vals[1], sizeof(vals[1]), "%d", cfgFishCount);
    snprintf(vals[2], sizeof(vals[2]), "%s", SPEED_NAMES[cfgSpeedIdx]);
    snprintf(vals[3], sizeof(vals[3]), "%dPX", cfgShyRadius);
    snprintf(vals[4], sizeof(vals[4]), "%s", GATHER_NAMES[cfgGatherIdx]);

    for (int i = 0; i < 5; i++) {
        int ry = 44 + i * 21;
        if (selRow == i) {
            fill_rect(p, 20, ry - 2, W - 40, 13, C(5, 16, 24));
        }
        snprintf(line, sizeof(line), "%c %s %s", (selRow == i) ? '>' : ' ', labels[i], vals[i]);
        draw_text(p, 22, ry + 1, line, (selRow == i) ? C(31, 30, 12) : C(28, 30, 31), 1);
    }

    draw_text(p, 22, 156, "TAP ROW TO CYCLE  -  X: CLOSE", C(16, 23, 28), 1);
}

static void adjust_option(int row, int dir) {
    if (row == 0) {
        cfgTheme = (cfgTheme + dir + 4) % 4;
        make_bg();
    } else if (row == 1) {
        cfgFishCount += dir * 2;
        if (cfgFishCount < 4) cfgFishCount = 4;
        if (cfgFishCount > MAX_FISH) cfgFishCount = MAX_FISH;
    } else if (row == 2) {
        cfgSpeedIdx = (cfgSpeedIdx + dir + 4) % 4;
        apply_fish_speeds();
    } else if (row == 3) {
        cfgShyRadius += dir * 15;
        if (cfgShyRadius < 45) cfgShyRadius = 45;
        if (cfgShyRadius > 150) cfgShyRadius = 150;
    } else if (row == 4) {
        cfgGatherIdx = (cfgGatherIdx + dir + 5) % 5;
    }
}

static void render_bottom(int t) {
    for (int y = 0; y < H; y++) {
        int a = (t * 300 + y * 700) & 32767;
        int dx = (sinLerp(a) * 3) / 8192;
        u16 *dst = buf + y * W, *src = bg + y * W;
        if (dx == 0) {
            memcpy(dst, src, W * 2);
        } else if (dx > 0) {
            memcpy(dst + dx, src, (W - dx) * 2);
            memcpy(dst, src + W - dx, dx * 2);
        } else {
            int m = -dx;
            memcpy(dst, src + m, (W - m) * 2);
            memcpy(dst + W - m, src, m * 2);
        }
    }

    static const int segoff[6] = { 0, 5, 10, 15, 20, 26 };
    for (int i = 0; i < cfgFishCount; i++) {
        Fish *f = &fish[i];
        int baseR = f->size;
        for (int k = 0; k < 6; k++) {
            int r = baseR - (k / 2);
            if (r < 1) r = 1;
            int idx = (f->hi - segoff[k] + HIST) % HIST;
            shadow_circle(buf, f->hx[idx] + 3, f->hy[idx] + 4, r, 5);
        }
    }
    for (int i = 0; i < cfgFishCount; i++) {
        Fish *f = &fish[i];
        int baseR = f->size;
        for (int k = 5; k >= 0; k--) {
            int r = baseR - (k / 2);
            if (r < 1) r = 1;
            int idx = (f->hi - segoff[k] + HIST) % HIST;
            fill_circle(buf, f->hx[idx], f->hy[idx], r, (k & 1) ? f->c2 : f->c1);
        }
    }

    for (int i = 0; i < NBUB; i++) {
        Bubble *b = &bub[i];
        if (!b->on) continue;
        if ((t & 7) == 0) b->r++;
        b->y -= 1;
        int bx = b->x + (sinLerp((t * 400 + b->phase) & 32767) * 2) / 4096;
        ring(buf, bx, b->y, b->r, 7);
        if (b->r > 1 && (unsigned)(bx - 1) < W && (unsigned)(b->y - 1) < H) {
            buf[(b->y - 1) * W + (bx - 1)] = C(31, 31, 31);
        }
        if (b->r >= b->maxr || b->y < 8) {
            if (b->r >= b->maxr) add_ripple(bx, b->y);
            b->on = 0;
        }
    }

    draw_lily_pads(buf, t);

    for (int i = 0; i < NRIP; i++) {
        Ripple *r = &rip[i];
        if (!r->on) continue;
        r->r += 1;
        int a = clampi((36 - r->r) / 5 + 1, 1, 8);
        ring(buf, r->x, r->y, r->r, a);
        if (r->r > 4) ring(buf, r->x, r->y, r->r - 4, a / 2);
        if (r->r >= 36) r->on = 0;
    }

    draw_settings_overlay(buf);
}

int main(void) {
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    int bgTop = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int bgBot = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    srand(time(NULL));
    build_top_base();
    init_lilies();
    make_bg();
    init_fish();

    touchPosition touch;
    int hold = 0, t = 0, tx = W / 2, ty = H / 2;

    while (1) {
        scanKeys();
        int down = keysDown(), held = keysHeld();

        if (down & (KEY_X | KEY_SELECT)) {
            showSettings = !showSettings;
        }

        if (showSettings) {
            if (down & KEY_UP) selRow = (selRow + 4) % 5;
            if (down & KEY_DOWN) selRow = (selRow + 1) % 5;
            if (down & KEY_LEFT) adjust_option(selRow, -1);
            if (down & (KEY_RIGHT | KEY_A)) adjust_option(selRow, 1);
        }

        if (held & KEY_TOUCH) {
            touchRead(&touch);
            tx = touch.px; ty = touch.py;

            if (down & KEY_TOUCH) {
                if (tx >= W - 40 && ty <= 18) {
                    showSettings = !showSettings;
                } else if (showSettings) {
                    if (ty >= 42 && ty <= 148 && tx >= 16 && tx <= W - 16) {
                        int clickedRow = (ty - 42) / 21;
                        if (clickedRow >= 0 && clickedRow < 5) {
                            selRow = clickedRow;
                            adjust_option(selRow, 1);
                        }
                    } else {
                        showSettings = 0;
                    }
                } else {
                    hold = 1;
                    scare_fish(tx, ty);
                    add_ripple(tx, ty);
                    add_bubble(tx, ty + 6);
                }
            } else if (!showSettings) {
                hold++;
                if (hold % 20 == 0) add_ripple(tx, ty);
                if (hold % 28 == 0) add_bubble(tx + (rand() % 11) - 5, ty + 8);
            }
        } else {
            if (hold > 0) {
                for (int i = 0; i < cfgFishCount; i++) {
                    fish[i].wx = fish[i].vx; fish[i].wy = fish[i].vy;
                    setlen(&fish[i].wx, &fish[i].wy, fish[i].spd);
                }
            }
            hold = 0;
        }

        if (t % 35 == 0) {
            add_bubble(16 + rand() % (W - 32), 40 + rand() % (H - 50));
        }
        if (t % 160 == 0) add_ripple(rand() % W, rand() % H);

        update_fish(hold, tx, ty);
        render_top(t);
        render_bottom(t);
        t++;

        swiWaitForVBlank();
        DC_FlushRange(topBuf, W * H * 2);
        DC_FlushRange(buf, W * H * 2);
        dmaCopy(topBuf, bgGetGfxPtr(bgTop), W * H * 2);
        dmaCopy(buf, bgGetGfxPtr(bgBot), W * H * 2);
    }
    return 0;
}
