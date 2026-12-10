#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

static GameState g_state;

int main(int argc, char* argv[]) {
    srand((unsigned int)time(NULL));

    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    // Top screen: GPU-accelerated citro2d arena renderer
    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    // Bottom screen: Text HUD & live leaderboard
    consoleInit(GFX_BOTTOM, NULL);

    game_init(&g_state);

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START) {
            break;
        }

        circlePosition cpad;
        hidCircleRead(&cpad);

        touchPosition touch;
        hidTouchRead(&touch);
        bool touching = (kHeld & KEY_TOUCH) != 0;

        game_update(&g_state, kDown, kHeld, cpad, touch, touching);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        game_render_top(&g_state, top);
        C3D_FrameEnd(0);

        game_render_bottom(&g_state);
    }

    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
