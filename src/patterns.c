#include "patterns.h"
#include <stdlib.h>

/* Precomputed Q8.8 sine lookup table (256 steps = 360 deg) */
static const int16_t SIN_LUT[256] = {
       0,   6,  13,  19,  25,  31,  38,  44,  50,  56,  62,  68,  74,  80,  86,  92,
      98, 104, 109, 115, 121, 126, 132, 137, 142, 147, 152, 157, 162, 167, 172, 177,
     181, 185, 190, 194, 198, 202, 206, 209, 213, 216, 220, 223, 226, 229, 231, 234,
     237, 239, 241, 243, 245, 247, 248, 250, 251, 252, 253, 254, 255, 255, 256, 256,
     256, 256, 256, 255, 255, 254, 253, 252, 251, 250, 248, 247, 245, 243, 241, 239,
     237, 234, 231, 229, 226, 223, 220, 216, 213, 209, 206, 202, 198, 194, 190, 185,
     181, 177, 172, 167, 162, 157, 152, 147, 142, 137, 132, 126, 121, 115, 109, 104,
      98,  92,  86,  80,  74,  68,  62,  56,  50,  44,  38,  31,  25,  19,  13,   6,
       0,  -6, -13, -19, -25, -31, -38, -44, -50, -56, -62, -68, -74, -80, -86, -92,
     -98,-104,-109,-115,-121,-126,-132,-137,-142,-147,-152,-157,-162,-167,-172,-177,
    -181,-185,-190,-194,-198,-202,-206,-209,-213,-216,-220,-223,-226,-229,-231,-234,
    -237,-239,-241,-243,-245,-247,-248,-250,-251,-252,-253,-254,-255,-255,-256,-256,
    -256,-256,-256,-255,-255,-254,-253,-252,-251,-250,-248,-247,-245,-243,-241,-239,
    -237,-234,-231,-229,-226,-223,-220,-216,-213,-209,-206,-202,-198,-194,-190,-185,
    -181,-177,-172,-167,-162,-157,-152,-147,-142,-137,-132,-126,-121,-115,-109,-104,
     -98, -92, -86, -80, -74, -68, -62, -56, -50, -44, -38, -31, -25, -19, -13,  -6
};

int16_t ce_sin256(uint8_t angle) { return SIN_LUT[angle]; }
int16_t ce_cos256(uint8_t angle) { return SIN_LUT[(uint8_t)(angle + 64)]; }

static void spawn_fire(GameState *gs, int16_t x, int16_t y, fx16_t vx, fx16_t vy) {
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        if (!gs->bullets[i].active) {
            gs->bullets[i].active = true;
            gs->bullets[i].kind = BULLET_FIRE;
            gs->bullets[i].x = FX(x);
            gs->bullets[i].y = FX(y);
            gs->bullets[i].vx = vx;
            gs->bullets[i].vy = vy;
            gs->bullets[i].age = 0;
            return;
        }
    }
}

static void spawn_ring_wave(GameState *gs) {
    uint8_t gap = (uint8_t)(rand() & 255);
    for (uint8_t i = 0; i < 18; i++) {
        uint8_t a = (uint8_t)((i * 256) / 18);
        int8_t diff = (int8_t)(a - gap);
        if (diff < 0) diff = -diff;
        if (diff < 15) continue; /* Rotating opening gap */

        for (uint8_t b = 0; b < MAX_BULLETS; b++) {
            if (!gs->bullets[b].active) {
                gs->bullets[b].active = true;
                gs->bullets[b].kind = BULLET_RING;
                gs->bullets[b].angle = a;
                gs->bullets[b].radius = FX(100);
                gs->bullets[b].x = FX(160) + (ce_cos256(a) * 100);
                gs->bullets[b].y = FX(145) + (ce_sin256(a) * 100);
                gs->bullets[b].age = 0;
                break;
            }
        }
    }
}

void pat_init_attack(GameState *gs, uint8_t index) {
    gs->attack_idx = index % 7;
    gs->attack_timer = 0;
    gs->attack_duration = 270;
    gs->tbox_x = 104;
    gs->tbox_y = 108;
    gs->tbox_w = 112;
    gs->tbox_h = 74;
    gs->soul_x = FX(160);
    gs->soul_y = FX(148);
    gs->ring_spawned = false;
    gs->wall_side = (uint8_t)(rand() & 1);
    gs->wall_state = 0;
    gs->wall_timer = 0;
    gs->trident_flash = 0;
    gs->trident_active = 0;

    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        gs->bullets[i].active = false;
    }

    if (gs->attack_idx == 3) {
        /* Trident Orange (move) / Cyan (stay still) sequence */
        gs->trident_len = gs->turn > 3 ? 3 : 2;
        for (uint8_t i = 0; i < gs->trident_len; i++) {
            gs->trident_seq[i] = (uint8_t)((rand() & 1) ? 2 : 1);
        }
        gs->trident_stage = 0;
        gs->trident_step = 0;
        gs->trident_timer = 0;
        gs->trident_hit = false;
    }
}

void pat_step_attack(GameState *gs) {
    uint16_t t = ++gs->attack_timer;

    switch (gs->attack_idx) {
        case 0: { /* Pattern 1: Sweeping Hands Fire Wave */
            int16_t sw = ce_sin256((uint8_t)(t * 3));
            gs->hand_lx = 82 + (sw * 14) / 256;
            gs->hand_ly = 104 + (ce_cos256((uint8_t)(t * 2)) * 14) / 256;
            gs->hand_rx = 212 - (sw * 14) / 256;
            gs->hand_ry = 104 + (ce_sin256((uint8_t)(t * 2)) * 14) / 256;
            if ((t % 9) == 0 && t < 235) {
                bool from_l = ((t / 9) & 1) == 0;
                uint8_t ang = from_l ? (uint8_t)(16 + (sw * 14) / 256)
                                     : (uint8_t)(112 - (sw * 14) / 256);
                spawn_fire(gs,
                    from_l ? gs->hand_lx + 20 : gs->hand_rx + 4,
                    from_l ? gs->hand_ly + 12 : gs->hand_ry + 12,
                    (ce_cos256(ang) * 420) >> 8,
                    ((ce_sin256(ang) * 420) >> 8) + 90);
            }
            break;
        }

        case 1: { /* Pattern 2: Wavy Fire Columns */
            static const int16_t cols[4] = { 118, 146, 174, 202 };
            if ((t % 14) == 0 && t < 230) {
                uint8_t idx = (uint8_t)((t / 14) & 3);
                int16_t sx = cols[idx] + (ce_sin256((uint8_t)(t * 5)) * 10) / 256;
                spawn_fire(gs, sx, 88, (ce_cos256((uint8_t)(t * 6)) * 140) >> 8, FX(1.55));
            }
            break;
        }

        case 2: { /* Pattern 3: Fire Walls with Red ! Warnings */
            gs->wall_timer++;
            if (gs->wall_state == 0 && gs->wall_timer >= 42) {
                gs->wall_state = 1;
                gs->wall_timer = 0;
                int16_t start_x = gs->wall_side == 0 ? gs->tbox_x + 4 : gs->tbox_x + gs->tbox_w - 4;
                fx16_t vx = gs->wall_side == 0 ? FX(1.85) : FX(-1.85);
                uint8_t gap_row = (uint8_t)(1 + (rand() % 3));
                for (uint8_t r = 0; r < 5; r++) {
                    if (r == gap_row) continue;
                    spawn_fire(gs, start_x, gs->tbox_y + 12 + r * 13, vx, 0);
                }
            } else if (gs->wall_state == 1 && gs->wall_timer >= 46) {
                gs->wall_state = 0;
                gs->wall_timer = 0;
                gs->wall_side ^= 1;
            }
            break;
        }

        case 3: { /* Pattern 4: Orange / Cyan Trident Telegraph Slash */
            gs->trident_timer++;
            if (gs->trident_stage == 0) {
                if (gs->trident_timer == 1) gs->trident_flash = gs->trident_seq[gs->trident_step];
                if (gs->trident_timer == 14) gs->trident_flash = 0;
                if (gs->trident_timer >= 24) {
                    gs->trident_timer = 0;
                    gs->trident_step++;
                    if (gs->trident_step >= gs->trident_len) {
                        gs->trident_stage = 1;
                        gs->trident_step = 0;
                    }
                }
            } else if (gs->trident_stage == 1) {
                if (gs->trident_timer >= 18) {
                    gs->trident_stage = 2;
                    gs->trident_timer = 0;
                    gs->trident_active = gs->trident_seq[gs->trident_step];
                    gs->trident_hit = false;
                    gs->shake_timer = 10;
                }
            } else {
                if (gs->trident_timer >= 20) {
                    gs->trident_active = 0;
                    gs->trident_timer = 0;
                    gs->trident_step++;
                    if (gs->trident_step >= gs->trident_len) {
                        gs->attack_timer = gs->attack_duration;
                    } else {
                        gs->trident_stage = 1;
                    }
                }
            }
            break;
        }

        case 4: { /* Pattern 5: Closing Fire Ring */
            if (!gs->ring_spawned || t == 115 || t == 215) {
                gs->ring_spawned = true;
                spawn_ring_wave(gs);
            }
            break;
        }

        case 5: { /* Pattern 6: Diagonal Cascading Fire Rain */
            if ((t % 7) == 0 && t < 235) {
                bool from_l = ((t / 70) & 1) == 0;
                int16_t x = (from_l ? 75 : 115) + (rand() % 145);
                spawn_fire(gs, x, 84, from_l ? FX(0.85) : FX(-0.85), FX(1.55));
            }
            break;
        }

        case 6: { /* Pattern 7: Cross Wave Barrage */
            gs->hand_lx = 76;
            gs->hand_ly = 120 + (ce_sin256((uint8_t)(t * 4)) * 28) / 256;
            gs->hand_rx = 216;
            gs->hand_ry = 120 + (ce_cos256((uint8_t)(t * 4)) * 28) / 256;
            if ((t % 10) == 0 && t < 235) {
                spawn_fire(gs, gs->hand_lx + 20, gs->hand_ly + 12, FX(1.75), (ce_sin256((uint8_t)(t * 5)) * 160) >> 8);
                spawn_fire(gs, gs->hand_rx + 4, gs->hand_ry + 12, FX(-1.75), (ce_cos256((uint8_t)(t * 5)) * 160) >> 8);
            }
            break;
        }
    }

    /* Update active bullets */
    for (uint8_t i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &gs->bullets[i];
        if (!b->active) continue;
        b->age++;
        if (b->kind == BULLET_FIRE) {
            b->x += b->vx;
            b->y += b->vy;
        } else {
            b->radius -= FX(0.78);
            b->angle += 1;
            b->x = FX(160) + ((ce_cos256(b->angle) * (int32_t)FX_INT(b->radius)));
            b->y = FX(145) + ((ce_sin256(b->angle) * (int32_t)FX_INT(b->radius)));
            if (b->radius < FX(6)) {
                b->active = false;
                continue;
            }
        }
        int16_t ix = FX_INT(b->x);
        int16_t iy = FX_INT(b->y);
        if (ix < -16 || ix > SCREEN_W + 16 || iy < -16 || iy > SCREEN_H + 16) {
            b->active = false;
        }
    }
}
