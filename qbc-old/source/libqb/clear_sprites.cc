/**
 * clear_sprites.cc - Clear sprite buffers
 */

#include "libqb.h"
#include <cstdlib>

/* Clear sprite buffers */
void QB_ClearSprites() {
    for (int i = 0; i < g_rt.max_sprites; i++) {
        if (g_rt.sprites[i].in_use) {
            // std::string handles its own memory
            g_rt.sprites[i].name.clear();
            if (g_rt.sprites[i].data)
                free(g_rt.sprites[i].data);
            g_rt.sprites[i].in_use = false;
        }
    }
    g_rt.num_sprites = 0;
}
