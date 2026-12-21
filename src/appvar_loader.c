#include "appvar_loader.h"
#include <fileioc.h>
#include <string.h>

static uint8_t g_handle = 0;

bool asgdat_load(AsgDatPack *out) {
    memset(out, 0, sizeof(*out));
    g_handle = ti_Open("ASGDAT", "r");
    if (!g_handle) return false;

    const uint8_t *base = (const uint8_t *)ti_GetDataPtr(g_handle);
    if (!base) {
        ti_Close(g_handle);
        g_handle = 0;
        return false;
    }

    /* Validate magic header "ASGD" and version 1 */
    if (base[0] != 'A' || base[1] != 'S' || base[2] != 'G' || base[3] != 'D' || base[4] != 1) {
        ti_Close(g_handle);
        g_handle = 0;
        return false;
    }

    out->palette_count = base[5];
    out->sprite_count = base[6];
    out->palette = (const uint16_t *)(base + 8);

    const uint32_t *offsets = (const uint32_t *)(base + 8 + out->palette_count * 2);
    uint8_t count = out->sprite_count < 16 ? out->sprite_count : 16;
    for (uint8_t i = 0; i < count; i++) {
        out->sprites[i] = (const gfx_sprite_t *)(base + offsets[i]);
    }

    out->loaded = true;
    return true;
}

void asgdat_close(void) {
    if (g_handle) {
        ti_Close(g_handle);
        g_handle = 0;
    }
}
