#ifndef ASGORE_APPVAR_LOADER_H
#define ASGORE_APPVAR_LOADER_H

#include <stdint.h>
#include <stdbool.h>
#include <graphx.h>

typedef struct {
    bool loaded;
    uint8_t palette_count;
    uint8_t sprite_count;
    const uint16_t *palette;
    const gfx_sprite_t *sprites[16];
} AsgDatPack;

/* Open archived ASGDAT.8xv AppVar directly in flash/RAM via fileioc.h */
bool asgdat_load(AsgDatPack *out);
void asgdat_close(void);

#endif /* ASGORE_APPVAR_LOADER_H */
