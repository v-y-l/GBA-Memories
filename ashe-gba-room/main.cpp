#include <stdint.h>

// -----------------------------------------------------------------------------
// Minimal Game Boy Advance room demo.
// No libtonc/libgba runtime calls: this talks directly to GBA hardware registers.
// Build with devkitARM using the included Makefile.
// -----------------------------------------------------------------------------

using u16 = uint16_t;
using u32 = uint32_t;

// GBA hardware registers / memory.
#define REG_DISPCNT (*(volatile u16*)0x04000000)
#define REG_VCOUNT  (*(volatile u16*)0x04000006)
#define REG_KEYINPUT (*(volatile u16*)0x04000130)

static volatile u16* const VRAM      = (volatile u16*)0x06000000;
static volatile u16* const OBJ_PAL   = (volatile u16*)0x05000200;
static volatile u16* const OAM       = (volatile u16*)0x07000000;

// Mode 3 framebuffer overlaps the first part of OBJ VRAM.
// Tile 512 starts at 0x06014000, safely beyond the 240x160 Mode 3 framebuffer.
static volatile u16* const ASHE_TILES = (volatile u16*)0x06014000;
static constexpr int ASHE_BASE_TILE = 512;

// Display control bits.
static constexpr u16 DCNT_MODE3  = 3;
static constexpr u16 DCNT_BG2    = 1 << 10;
static constexpr u16 DCNT_OBJ    = 1 << 12;
static constexpr u16 DCNT_OBJ_1D = 1 << 6;

// Buttons are active-low in REG_KEYINPUT.
static constexpr u16 KEY_RIGHT = 1 << 4;
static constexpr u16 KEY_LEFT  = 1 << 5;
static constexpr u16 KEY_UP    = 1 << 6;
static constexpr u16 KEY_DOWN  = 1 << 7;

static constexpr int SCREEN_W = 240;
static constexpr int SCREEN_H = 160;

static constexpr int ROOM_LEFT   = 12;
static constexpr int ROOM_RIGHT  = 228;
static constexpr int ROOM_TOP    = 10;
static constexpr int ROOM_BOTTOM = 150;
static constexpr int WALL = 10;

static constexpr int PLAYER_W = 16;
static constexpr int PLAYER_H = 32;
static constexpr int HITBOX_LEFT   = 3;
static constexpr int HITBOX_RIGHT  = 13;
static constexpr int HITBOX_TOP    = 8;
static constexpr int HITBOX_BOTTOM = 30;
static constexpr int PLAYER_SPEED = 1;

static constexpr u16 RGB15(int r, int g, int b) {
    return (u16)(r | (g << 5) | (b << 10));
}

struct Player {
    int x;
    int y;
};

static Player ashe{112, 74};

static inline void wait_vblank() {
    // Wait until we're outside VBlank, then wait for the next VBlank.
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
}

static inline u16 keys_held() {
    return (u16)(~REG_KEYINPUT) & 0x03FF;
}

static inline void put_pixel(int x, int y, u16 color) {
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) {
        VRAM[y * SCREEN_W + x] = color;
    }
}

static void fill_rect(int left, int top, int right, int bottom, u16 color) {
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > SCREEN_W) right = SCREEN_W;
    if (bottom > SCREEN_H) bottom = SCREEN_H;

    for (int y = top; y < bottom; ++y) {
        volatile u16* row = VRAM + y * SCREEN_W;
        for (int x = left; x < right; ++x) {
            row[x] = color;
        }
    }
}

static void draw_room() {
    const u16 floor_a = RGB15(20, 17, 12);
    const u16 floor_b = RGB15(18, 15, 10);
    const u16 wall    = RGB15(8, 12, 17);
    const u16 trim    = RGB15(20, 24, 27);
    const u16 rug     = RGB15(17, 5, 6);
    const u16 rug_hi  = RGB15(24, 11, 8);
    const u16 window  = RGB15(8, 20, 28);

    // Wooden floor stripes.
    for (int y = 0; y < SCREEN_H; ++y) {
        const u16 c = ((y / 8) & 1) ? floor_a : floor_b;
        volatile u16* row = VRAM + y * SCREEN_W;
        for (int x = 0; x < SCREEN_W; ++x) row[x] = c;
    }

    // Enclosing walls.
    fill_rect(ROOM_LEFT, ROOM_TOP, ROOM_RIGHT, ROOM_TOP + WALL, wall);
    fill_rect(ROOM_LEFT, ROOM_BOTTOM - WALL, ROOM_RIGHT, ROOM_BOTTOM, wall);
    fill_rect(ROOM_LEFT, ROOM_TOP, ROOM_LEFT + WALL, ROOM_BOTTOM, wall);
    fill_rect(ROOM_RIGHT - WALL, ROOM_TOP, ROOM_RIGHT, ROOM_BOTTOM, wall);

    // Bright inside trim makes the room boundary obvious.
    fill_rect(ROOM_LEFT + WALL, ROOM_TOP + WALL, ROOM_RIGHT - WALL, ROOM_TOP + WALL + 2, trim);
    fill_rect(ROOM_LEFT + WALL, ROOM_BOTTOM - WALL - 2, ROOM_RIGHT - WALL, ROOM_BOTTOM - WALL, trim);

    // Rug in the middle.
    fill_rect(72, 52, 168, 126, rug);
    fill_rect(76, 56, 164, 122, rug_hi);
    fill_rect(80, 60, 160, 118, rug);

    // Window / decoration on top wall.
    fill_rect(98, 12, 142, 19, trim);
    fill_rect(101, 12, 139, 18, window);
    fill_rect(119, 12, 121, 18, trim);

    // Small table-like decoration, intentionally non-colliding for this boilerplate.
    fill_rect(34, 33, 62, 47, RGB15(12, 8, 4));
    fill_rect(37, 30, 59, 44, RGB15(18, 11, 5));
}

static inline void ashe_set_pixel(int x, int y, int palette_index) {
    // 16x32, 4bpp, 1D OBJ mapping = 2 tiles per row x 4 tile rows = 8 tiles.
    const int tile_x = x >> 3;
    const int tile_y = y >> 3;
    const int tile = tile_y * 2 + tile_x;
    const int px = x & 7;
    const int py = y & 7;

    // Each 8x8 4bpp tile is 32 bytes = 16 u16 words.
    const int word_index = tile * 16 + py * 2 + (px >> 2);
    const int shift = (px & 3) * 4;

    u16 word = ASHE_TILES[word_index];
    word &= (u16)~(0xF << shift);
    word |= (u16)((palette_index & 0xF) << shift);
    ASHE_TILES[word_index] = word;
}

static void sprite_rect(int left, int top, int right, int bottom, int color) {
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            ashe_set_pixel(x, y, color);
        }
    }
}

static void build_ashe_sprite() {
    // Clear 8 tiles = 8 * 16 u16 words.
    for (int i = 0; i < 128; ++i) ASHE_TILES[i] = 0;

    // Original tiny blue-haired archer sprite: recognizable silhouette without
    // requiring any external copyrighted game asset.
    OBJ_PAL[0] = RGB15(0, 0, 0);      // transparent
    OBJ_PAL[1] = RGB15(7, 15, 25);    // blue hair
    OBJ_PAL[2] = RGB15(12, 22, 30);   // hair highlight
    OBJ_PAL[3] = RGB15(31, 23, 18);   // skin
    OBJ_PAL[4] = RGB15(5, 9, 17);     // dark tunic
    OBJ_PAL[5] = RGB15(13, 20, 27);   // blue tunic
    OBJ_PAL[6] = RGB15(22, 14, 6);    // leather
    OBJ_PAL[7] = RGB15(29, 26, 19);   // light cloth
    OBJ_PAL[8] = RGB15(31, 31, 31);   // eye/highlight
    OBJ_PAL[9] = RGB15(11, 7, 3);     // bow

    // Hair mass.
    sprite_rect(4, 2, 12, 5, 1);
    sprite_rect(3, 5, 13, 10, 1);
    sprite_rect(2, 7, 5, 12, 1);
    sprite_rect(11, 7, 14, 12, 1);
    sprite_rect(5, 3, 10, 5, 2);
    ashe_set_pixel(3, 5, 2);
    ashe_set_pixel(11, 5, 2);

    // Face and neck.
    sprite_rect(5, 7, 11, 13, 3);
    sprite_rect(7, 13, 9, 15, 3);
    ashe_set_pixel(6, 9, 8);
    ashe_set_pixel(9, 9, 8);

    // Tunic / torso.
    sprite_rect(4, 15, 12, 24, 5);
    sprite_rect(5, 16, 11, 18, 7);
    sprite_rect(3, 17, 5, 23, 4);
    sprite_rect(11, 17, 13, 23, 4);
    sprite_rect(6, 19, 10, 24, 4);

    // Belt.
    sprite_rect(4, 23, 12, 25, 6);
    ashe_set_pixel(8, 23, 7);

    // Legs and boots.
    sprite_rect(5, 25, 8, 29, 7);
    sprite_rect(9, 25, 12, 29, 7);
    sprite_rect(4, 29, 8, 32, 4);
    sprite_rect(9, 29, 13, 32, 4);

    // Bow on Ashe's right side.
    ashe_set_pixel(14, 14, 9);
    ashe_set_pixel(15, 15, 9);
    ashe_set_pixel(15, 16, 9);
    ashe_set_pixel(15, 17, 9);
    ashe_set_pixel(14, 18, 9);
    ashe_set_pixel(14, 19, 9);
    ashe_set_pixel(13, 20, 9);
    ashe_set_pixel(14, 21, 9);
    ashe_set_pixel(15, 22, 9);
    ashe_set_pixel(15, 23, 9);
    ashe_set_pixel(14, 24, 9);
    ashe_set_pixel(13, 25, 9);

    // Bow string.
    ashe_set_pixel(13, 15, 7);
    ashe_set_pixel(13, 16, 7);
    ashe_set_pixel(13, 17, 7);
    ashe_set_pixel(13, 18, 7);
    ashe_set_pixel(13, 19, 7);
    ashe_set_pixel(13, 21, 7);
    ashe_set_pixel(13, 22, 7);
    ashe_set_pixel(13, 23, 7);
    ashe_set_pixel(13, 24, 7);
}

static void init_oam() {
    // Hide all 128 sprites first by placing them offscreen.
    for (int i = 0; i < 128; ++i) {
        OAM[i * 4 + 0] = 160;
        OAM[i * 4 + 1] = 240;
        OAM[i * 4 + 2] = 0;
        OAM[i * 4 + 3] = 0;
    }
}

static void draw_ashe() {
    // OBJ 0: tall shape, 16x32 size, 4bpp, palette bank 0.
    // attr0 bits 14-15 = 2 => tall.
    // attr1 bits 14-15 = 2 => 16x32 for tall shape.
    OAM[0] = (u16)((ashe.y & 0xFF) | (2 << 14));
    OAM[1] = (u16)((ashe.x & 0x1FF) | (2 << 14));
    OAM[2] = (u16)ASHE_BASE_TILE;
}

static bool can_stand_at(int x, int y) {
    const int left   = x + HITBOX_LEFT;
    const int right  = x + HITBOX_RIGHT;
    const int top    = y + HITBOX_TOP;
    const int bottom = y + HITBOX_BOTTOM;

    const int min_x = ROOM_LEFT + WALL;
    const int max_x = ROOM_RIGHT - WALL;
    const int min_y = ROOM_TOP + WALL;
    const int max_y = ROOM_BOTTOM - WALL;

    return left >= min_x && right <= max_x && top >= min_y && bottom <= max_y;
}

static void update_player() {
    const u16 keys = keys_held();

    int dx = 0;
    int dy = 0;

    if (keys & KEY_LEFT)  dx -= PLAYER_SPEED;
    if (keys & KEY_RIGHT) dx += PLAYER_SPEED;
    if (keys & KEY_UP)    dy -= PLAYER_SPEED;
    if (keys & KEY_DOWN)  dy += PLAYER_SPEED;

    // Resolve axes separately so diagonal movement slides along walls.
    if (can_stand_at(ashe.x + dx, ashe.y)) ashe.x += dx;
    if (can_stand_at(ashe.x, ashe.y + dy)) ashe.y += dy;
}

int main() {
    REG_DISPCNT = DCNT_MODE3 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;

    draw_room();
    build_ashe_sprite();
    init_oam();
    draw_ashe();

    while (true) {
        wait_vblank();
        update_player();
        draw_ashe();
    }
}
