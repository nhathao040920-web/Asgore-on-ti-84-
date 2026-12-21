#ifndef ASGORE_SPRITES_H
#define ASGORE_SPRITES_H

#include <stdint.h>
#include <graphx.h>

#define PALETTE_COUNT 32

extern const uint16_t asgore_palette[PALETTE_COUNT];

extern const gfx_sprite_t *const spr_asgore_intro; /* 104x68 */
extern const gfx_sprite_t *const spr_asgore_battle; /* 136x74 */
extern const gfx_sprite_t *const spr_asgore_silhouette; /* 104x68 */
extern const gfx_sprite_t *const spr_asgore_kneel; /* 112x66 */
extern const gfx_sprite_t *const spr_hand_left; /* 28x24 */
extern const gfx_sprite_t *const spr_hand_right; /* 28x24 */
extern const gfx_sprite_t *const spr_soul; /* 9x9 */
extern const gfx_sprite_t *const spr_soul_crack_l; /* 9x9 */
extern const gfx_sprite_t *const spr_soul_crack_r; /* 9x9 */
extern const gfx_sprite_t *const spr_fire_0; /* 9x9 */
extern const gfx_sprite_t *const spr_fire_1; /* 9x9 */

#endif /* ASGORE_SPRITES_H */
