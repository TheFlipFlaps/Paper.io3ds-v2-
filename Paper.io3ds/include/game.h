#ifndef GAME_H
#define GAME_H

#include <3ds.h>
#include <citro2d.h>
#include <stdbool.h>
#include <stdint.h>

#define TOP_SCREEN_WIDTH  400
#define TOP_SCREEN_HEIGHT 240
#define BOT_SCREEN_WIDTH  320
#define BOT_SCREEN_HEIGHT 240

// Arena grid dimensions (each cell is 8x8 pixels -> 1280x960 arena)
#define GRID_W 160
#define GRID_H 120
#define CELL_SIZE 8.0f

#define MAX_ENTITIES 8

// Grid cell values:
// 0 = empty
// 1..MAX_ENTITIES = owned territory of entity (id + 1)
// -(1..MAX_ENTITIES) = active trail of entity (id + 1)

typedef struct {
    int id;
    char name[16];
    bool alive;
    bool is_player;
    float x;          // World pixel position
    float y;
    float angle;      // Movement angle in radians
    float speed;
    int score_cells;
    int kills;
    int respawn_timer;
    int ai_timer;
    float ai_target_angle;
    u32 color_territory;
    u32 color_trail;
    u32 color_body;
} Entity;

typedef struct {
    int8_t grid[GRID_H][GRID_W];
    uint8_t visited[GRID_H][GRID_W];
    Entity entities[MAX_ENTITIES];
    int high_score_cells;
    bool paused;
} GameState;

void game_init(GameState* state);
void game_spawn_entity(GameState* state, int id);
void game_update(GameState* state, u32 kDown, u32 kHeld, circlePosition cpad, touchPosition touch, bool touching);
void game_render_top(const GameState* state, C3D_RenderTarget* top);
void game_render_bottom(const GameState* state);

#endif // GAME_H
