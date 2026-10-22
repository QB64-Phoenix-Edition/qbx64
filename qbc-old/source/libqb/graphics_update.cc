/**
 * graphics_update.cc - Update the graphics display
 */

#include "libqb.h"

/* External graphics globals */
extern Texture2D g_rt_texture;
extern bool g_texture_initialized;

/* Update the graphics display */
void QB_GraphicsUpdate(void) {
    if (!g_rt.graphics_buffer || !g_texture_initialized) {
        return;
    }

    /* Upload the graphics buffer to the texture */
    UpdateTexture(g_rt_texture, g_rt.graphics_buffer);

    /* Render */
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexture(g_rt_texture, 0, 0, WHITE);
    EndDrawing();
}
