#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static const char* BOT_NAMES[MAX_ENTITIES] = {
    "YOU", "RED_FOX", "MINTY", "COBALT",
    "SUNNY", "VIOLET", "CORAL", "TEAL_BOT"
};

static void setup_colors(Entity* e, int id) {
    switch (id) {
        case 0: // Player (Cyan/Blue)
            e->color_territory = C2D_Color32(0x1E, 0x88, 0xE5, 0xFF);
            e->color_trail     = C2D_Color32(0x64, 0xB5, 0xF6, 0xCC);
            e->color_body      = C2D_Color32(0x0D, 0x47, 0xA1, 0xFF);
            break;
        case 1: // Red
            e->color_territory = C2D_Color32(0xE5, 0x39, 0x35, 0xFF);
            e->color_trail     = C2D_Color32(0xEF, 0x9A, 0x9A, 0xCC);
            e->color_body      = C2D_Color32(0xB7, 0x1C, 0x1C, 0xFF);
            break;
        case 2: // Green
            e->color_territory = C2D_Color32(0x43, 0xA0, 0x47, 0xFF);
            e->color_trail     = C2D_Color32(0xA5, 0xD6, 0xA7, 0xCC);
            e->color_body      = C2D_Color32(0x1B, 0x5E, 0x20, 0xFF);
            break;
        case 3: // Orange
            e->color_territory = C2D_Color32(0xFB, 0x8C, 0x00, 0xFF);
            e->color_trail     = C2D_Color32(0xFF, 0xCC, 0x80, 0xCC);
            e->color_body      = C2D_Color32(0xE6, 0x51, 0x00, 0xFF);
            break;
        case 4: // Purple
            e->color_territory = C2D_Color32(0x8E, 0x24, 0xAA, 0xFF);
            e->color_trail     = C2D_Color32(0xCE, 0x93, 0xD8, 0xCC);
            e->color_body      = C2D_Color32(0x4A, 0x14, 0x8C, 0xFF);
            break;
        case 5: // Yellow/Gold
            e->color_territory = C2D_Color32(0xFD, 0xD8, 0x35, 0xFF);
            e->color_trail     = C2D_Color32(0xFF, 0xF5, 0x9D, 0xCC);
            e->color_body      = C2D_Color32(0xF5, 0x7F, 0x17, 0xFF);
            break;
        case 6: // Pink
            e->color_territory = C2D_Color32(0xD8, 0x1B, 0x60, 0xFF);
            e->color_trail     = C2D_Color32(0xF4, 0x8F, 0xB1, 0xCC);
            e->color_body      = C2D_Color32(0x88, 0x0E, 0x4F, 0xFF);
            break;
        default: // Teal
            e->color_territory = C2D_Color32(0x00, 0x89, 0x7B, 0xFF);
            e->color_trail     = C2D_Color32(0x80, 0xCB, 0xC4, 0xCC);
            e->color_body      = C2D_Color32(0x00, 0x4D, 0x40, 0xFF);
            break;
    }
}

static void recount_scores(GameState* state) {
    for (int i = 0; i < MAX_ENTITIES; i++) {
        state->entities[i].score_cells = 0;
    }
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            int8_t v = state->grid[y][x];
            if (v > 0 && v <= MAX_ENTITIES) {
                state->entities[v - 1].score_cells++;
            }
        }
    }
    if (state->entities[0].score_cells > state->high_score_cells) {
        state->high_score_cells = state->entities[0].score_cells;
    }
}

static void clear_entity_cells(GameState* state, int id) {
    int8_t terr_val = (int8_t)(id + 1);
    int8_t trail_val = (int8_t)(-(id + 1));
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (state->grid[y][x] == terr_val || state->grid[y][x] == trail_val) {
                state->grid[y][x] = 0;
            }
        }
    }
}

static void kill_entity(GameState* state, int victim_id, int killer_id) {
    Entity* victim = &state->entities[victim_id];
    if (!victim->alive) return;
    victim->alive = false;
    victim->respawn_timer = victim->is_player ? 90 : 120;
    clear_entity_cells(state, victim_id);
    if (killer_id >= 0 && killer_id < MAX_ENTITIES && killer_id != victim_id) {
        state->entities[killer_id].kills++;
    }
    recount_scores(state);
}

// Flood fill from map borders to capture enclosed loops (Paper.io 2 territory mechanic)
static void capture_territory(GameState* state, int id) {
    int8_t terr_val = (int8_t)(id + 1);
    int8_t trail_val = (int8_t)(-(id + 1));
    bool had_trail = false;

    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (state->grid[y][x] == trail_val) {
                state->grid[y][x] = terr_val;
                had_trail = true;
            }
            state->visited[y][x] = 0;
        }
    }

    if (!had_trail) return;

    // BFS queue for exterior cells
    static uint16_t qx[GRID_W * GRID_H];
    static uint16_t qy[GRID_W * GRID_H];
    int head = 0;
    int tail = 0;

    for (int x = 0; x < GRID_W; x++) {
        if (state->grid[0][x] != terr_val && !state->visited[0][x]) {
            state->visited[0][x] = 1;
            qx[tail] = x; qy[tail] = 0; tail++;
        }
        if (state->grid[GRID_H - 1][x] != terr_val && !state->visited[GRID_H - 1][x]) {
            state->visited[GRID_H - 1][x] = 1;
            qx[tail] = x; qy[tail] = GRID_H - 1; tail++;
        }
    }
    for (int y = 0; y < GRID_H; y++) {
        if (state->grid[y][0] != terr_val && !state->visited[y][0]) {
            state->visited[y][0] = 1;
            qx[tail] = 0; qy[tail] = y; tail++;
        }
        if (state->grid[y][GRID_W - 1] != terr_val && !state->visited[y][GRID_W - 1]) {
            state->visited[y][GRID_W - 1] = 1;
            qx[tail] = GRID_W - 1; qy[tail] = y; tail++;
        }
    }

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    while (head < tail) {
        int cx = qx[head];
        int cy = qy[head];
        head++;

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx >= 0 && nx < GRID_W && ny >= 0 && ny < GRID_H) {
                if (!state->visited[ny][nx] && state->grid[ny][nx] != terr_val) {
                    state->visited[ny][nx] = 1;
                    qx[tail] = (uint16_t)nx;
                    qy[tail] = (uint16_t)ny;
                    tail++;
                }
            }
        }
    }

    // Any cell not reachable from outside is enclosed -> claim it
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (!state->visited[y][x] && state->grid[y][x] != terr_val) {
                state->grid[y][x] = terr_val;
            }
        }
    }

    recount_scores(state);
}

void game_spawn_entity(GameState* state, int id) {
    Entity* e = &state->entities[id];
    e->id = id;
    strncpy(e->name, BOT_NAMES[id], sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';
    e->is_player = (id == 0);
    setup_colors(e, id);

    // Find a reasonably open spawn spot
    int gx = 15 + (rand() % (GRID_W - 30));
    int gy = 15 + (rand() % (GRID_H - 30));

    int8_t terr_val = (int8_t)(id + 1);
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            if (dx * dx + dy * dy <= 5) {
                int nx = gx + dx;
                int ny = gy + dy;
                if (nx >= 1 && nx < GRID_W - 1 && ny >= 1 && ny < GRID_H - 1) {
                    state->grid[ny][nx] = terr_val;
                }
            }
        }
    }

    e->x = (gx + 0.5f) * CELL_SIZE;
    e->y = (gy + 0.5f) * CELL_SIZE;
    e->angle = ((float)(rand() % 360)) * (M_PI / 180.0f);
    e->speed = e->is_player ? 2.15f : 1.95f;
    e->alive = true;
    e->respawn_timer = 0;
    e->ai_timer = 20 + (rand() % 40);
    e->ai_target_angle = e->angle;
    recount_scores(state);
}

void game_init(GameState* state) {
    memset(state, 0, sizeof(GameState));
    for (int i = 0; i < MAX_ENTITIES; i++) {
        game_spawn_entity(state, i);
    }
}

static float normalize_angle(float a) {
    while (a > M_PI) a -= 2.0f * M_PI;
    while (a < -M_PI) a += 2.0f * M_PI;
    return a;
}

static float steer_toward(float current, float target, float max_turn) {
    float diff = normalize_angle(target - current);
    if (diff > max_turn) diff = max_turn;
    if (diff < -max_turn) diff = -max_turn;
    return normalize_angle(current + diff);
}

static void update_ai(GameState* state, Entity* e) {
    float margin = 10.0f * CELL_SIZE;
    float max_x = GRID_W * CELL_SIZE;
    float max_y = GRID_H * CELL_SIZE;

    // Avoid arena borders
    if (e->x < margin) e->ai_target_angle = 0.0f;
    else if (e->x > max_x - margin) e->ai_target_angle = M_PI;
    else if (e->y < margin) e->ai_target_angle = M_PI * 0.5f;
    else if (e->y > max_y - margin) e->ai_target_angle = -M_PI * 0.5f;
    else {
        e->ai_timer--;
        if (e->ai_timer <= 0) {
            e->ai_timer = 18 + (rand() % 35);
            // Slight random loop turn to mimic Paper.io expansion
            float delta = (((float)(rand() % 140)) - 70.0f) * (M_PI / 180.0f);
            e->ai_target_angle = normalize_angle(e->angle + delta);
        }
    }

    e->angle = steer_toward(e->angle, e->ai_target_angle, 0.085f);
}

void game_update(GameState* state, u32 kDown, u32 kHeld, circlePosition cpad, touchPosition touch, bool touching) {
    if (kDown & KEY_SELECT) {
        game_init(state);
        return;
    }

    for (int i = 0; i < MAX_ENTITIES; i++) {
        Entity* e = &state->entities[i];
        if (!e->alive) {
            e->respawn_timer--;
            if (e->respawn_timer <= 0) {
                game_spawn_entity(state, i);
            }
            continue;
        }

        if (e->is_player) {
            // 1. Circle Pad / C-Stick smooth 360 steering
            if (abs(cpad.dx) > 18 || abs(cpad.dy) > 18) {
                float target = atan2f((float)(-cpad.dy), (float)cpad.dx);
                e->angle = steer_toward(e->angle, target, 0.14f);
            }
            // 2. Touch Screen virtual joystick steering
            else if (touching) {
                float dx = (float)touch.px - (BOT_SCREEN_WIDTH * 0.5f);
                float dy = (float)touch.py - (BOT_SCREEN_HEIGHT * 0.5f);
                if (dx * dx + dy * dy > 100.0f) {
                    float target = atan2f(dy, dx);
                    e->angle = steer_toward(e->angle, target, 0.14f);
                }
            }
            // 3. D-Pad or L/R turning fallback
            else {
                float dx = 0.0f, dy = 0.0f;
                if (kHeld & KEY_UP) dy -= 1.0f;
                if (kHeld & KEY_DOWN) dy += 1.0f;
                if (kHeld & KEY_LEFT) dx -= 1.0f;
                if (kHeld & KEY_RIGHT) dx += 1.0f;
                if (dx != 0.0f || dy != 0.0f) {
                    float target = atan2f(dy, dx);
                    e->angle = steer_toward(e->angle, target, 0.14f);
                } else {
                    if (kHeld & KEY_L) e->angle = normalize_angle(e->angle - 0.09f);
                    if (kHeld & KEY_R) e->angle = normalize_angle(e->angle + 0.09f);
                }
            }
        } else {
            update_ai(state, e);
        }

        // Advance position
        e->x += cosf(e->angle) * e->speed;
        e->y += sinf(e->angle) * e->speed;

        // Check wall collision
        if (e->x < CELL_SIZE || e->x >= (GRID_W - 1) * CELL_SIZE ||
            e->y < CELL_SIZE || e->y >= (GRID_H - 1) * CELL_SIZE) {
            kill_entity(state, i, -1);
            continue;
        }

        int gx = (int)(e->x / CELL_SIZE);
        int gy = (int)(e->y / CELL_SIZE);
        int8_t cell = state->grid[gy][gx];
        int8_t my_terr = (int8_t)(i + 1);
        int8_t my_trail = (int8_t)(-(i + 1));

        // Did we hit someone's trail?
        if (cell < 0) {
            int owner_id = (-cell) - 1;
            if (owner_id == i) {
                // Hit own trail -> eliminate self
                kill_entity(state, i, -1);
                continue;
            } else {
                // Cut an enemy's trail -> eliminate enemy!
                kill_entity(state, owner_id, i);
                state->grid[gy][gx] = my_trail;
            }
        }
        // Did we return to our own territory?
        else if (cell == my_terr) {
            capture_territory(state, i);
        }
        // Outside own territory -> lay trail
        else {
            state->grid[gy][gx] = my_trail;
        }
    }
}

void game_render_top(const GameState* state, C3D_RenderTarget* top) {
    u32 bg_color      = C2D_Color32(0xF4, 0xF6, 0xF9, 0xFF);
    u32 grid_line_clr = C2D_Color32(0xE2, 0xE8, 0xF0, 0xFF);
    u32 border_clr    = C2D_Color32(0x33, 0x41, 0x55, 0xFF);

    C2D_TargetClear(top, bg_color);
    C2D_SceneBegin(top);

    const Entity* player = &state->entities[0];
    float cam_x = player->x - (TOP_SCREEN_WIDTH * 0.5f);
    float cam_y = player->y - (TOP_SCREEN_HEIGHT * 0.5f);

    // Visible cell bounds for fast culling on 3DS GPU
    int start_gx = (int)(cam_x / CELL_SIZE) - 1;
    int end_gx   = (int)((cam_x + TOP_SCREEN_WIDTH) / CELL_SIZE) + 1;
    int start_gy = (int)(cam_y / CELL_SIZE) - 1;
    int end_gy   = (int)((cam_y + TOP_SCREEN_HEIGHT) / CELL_SIZE) + 1;

    if (start_gx < 0) start_gx = 0;
    if (end_gx >= GRID_W) end_gx = GRID_W - 1;
    if (start_gy < 0) start_gy = 0;
    if (end_gy >= GRID_H) end_gy = GRID_H - 1;

    // Subtle background grid lines every 4 cells
    for (int gx = (start_gx / 4) * 4; gx <= end_gx; gx += 4) {
        float sx = gx * CELL_SIZE - cam_x;
        C2D_DrawRectSolid(sx, 0, 0.0f, 1.0f, TOP_SCREEN_HEIGHT, grid_line_clr);
    }
    for (int gy = (start_gy / 4) * 4; gy <= end_gy; gy += 4) {
        float sy = gy * CELL_SIZE - cam_y;
        C2D_DrawRectSolid(0, sy, 0.0f, TOP_SCREEN_WIDTH, 1.0f, grid_line_clr);
    }

    // Draw territory & trails
    for (int gy = start_gy; gy <= end_gy; gy++) {
        float sy = gy * CELL_SIZE - cam_y;
        for (int gx = start_gx; gx <= end_gx; gx++) {
            int8_t v = state->grid[gy][gx];
            if (v == 0) continue;
            float sx = gx * CELL_SIZE - cam_x;
            if (v > 0 && v <= MAX_ENTITIES) {
                C2D_DrawRectSolid(sx, sy, 0.1f, CELL_SIZE + 0.5f, CELL_SIZE + 0.5f,
                                  state->entities[v - 1].color_territory);
            } else if (v < 0 && (-v) <= MAX_ENTITIES) {
                C2D_DrawRectSolid(sx + 1.0f, sy + 1.0f, 0.2f, CELL_SIZE - 2.0f, CELL_SIZE - 2.0f,
                                  state->entities[(-v) - 1].color_trail);
            }
        }
    }

    // Draw arena walls
    float left_wall   = 0.0f - cam_x;
    float right_wall  = GRID_W * CELL_SIZE - cam_x;
    float top_wall    = 0.0f - cam_y;
    float bottom_wall = GRID_H * CELL_SIZE - cam_y;

    if (left_wall > -8.0f)
        C2D_DrawRectSolid(left_wall - 8.0f, top_wall - 8.0f, 0.3f, 8.0f, GRID_H * CELL_SIZE + 16.0f, border_clr);
    if (right_wall < TOP_SCREEN_WIDTH + 8.0f)
        C2D_DrawRectSolid(right_wall, top_wall - 8.0f, 0.3f, 8.0f, GRID_H * CELL_SIZE + 16.0f, border_clr);
    if (top_wall > -8.0f)
        C2D_DrawRectSolid(left_wall, top_wall - 8.0f, 0.3f, GRID_W * CELL_SIZE, 8.0f, border_clr);
    if (bottom_wall < TOP_SCREEN_HEIGHT + 8.0f)
        C2D_DrawRectSolid(left_wall, bottom_wall, 0.3f, GRID_W * CELL_SIZE, 8.0f, border_clr);

    // Draw players / bots
    for (int i = 0; i < MAX_ENTITIES; i++) {
        const Entity* e = &state->entities[i];
        if (!e->alive) continue;
        float sx = e->x - cam_x;
        float sy = e->y - cam_y;
        if (sx < -20.0f || sx > TOP_SCREEN_WIDTH + 20.0f ||
            sy < -20.0f || sy > TOP_SCREEN_HEIGHT + 20.0f) continue;

        C2D_DrawRectSolid(sx - 6.0f, sy - 6.0f, 0.5f, 12.0f, 12.0f, e->color_body);
        C2D_DrawRectSolid(sx - 4.0f, sy - 4.0f, 0.6f, 8.0f, 8.0f, C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
    }
}

void game_render_bottom(const GameState* state) {
    // Bottom screen uses libctru console for crisp minimap + live leaderboard
    printf("\x1b[1;1H=== PAPER.IO 2 3DS ===\x1b[K");

    float total_cells = (float)(GRID_W * GRID_H);
    float player_pct = (state->entities[0].score_cells / total_cells) * 100.0f;
    float best_pct   = (state->high_score_cells / total_cells) * 100.0f;

    printf("\x1b[3;1HMap Control: %5.2f%%  (Best: %5.2f%%)\x1b[K", player_pct, best_pct);
    printf("\x1b[4;1HKills: %d   Status: %s\x1b[K",
           state->entities[0].kills,
           state->entities[0].alive ? "ALIVE" : "RESPAWNING...");

    printf("\x1b[6;1H--- LEADERBOARD ---\x1b[K");
    for (int i = 0; i < MAX_ENTITIES; i++) {
        const Entity* e = &state->entities[i];
        float pct = (e->score_cells / total_cells) * 100.0f;
        printf("\x1b[%d;1H%d. %-9s %5.2f%%  (%d K)\x1b[K",
               7 + i, i + 1, e->name, pct, e->kills);
    }

    printf("\x1b[17;1HControls:\x1b[K");
    printf("\x1b[18;1H- Circle Pad / D-Pad / Touch: Steer\x1b[K");
    printf("\x1b[19;1H- L / R: Turn Left / Right\x1b[K");
    printf("\x1b[20;1H- SELECT: Reset Arena\x1b[K");
    printf("\x1b[21;1H- START: Exit to Homebrew Launcher\x1b[K");
}
