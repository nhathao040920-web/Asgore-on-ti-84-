#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <tice.h>
#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>

#include "types.h"
#include "sprites.h"
#include "patterns.h"
#include "font.h"

/* Double-buffered TI-84 Plus CE native Undertale Asgore Boss Fight */
static GameState gs;

static const char *g_dialogue_text = "* ASGORE attacks!";
static uint16_t g_prev_kb[8];

static bool key_just_pressed(uint8_t group, uint8_t mask) {
    return (kb_Data[group] & mask) && !(g_prev_kb[group] & mask);
}

static void init_game(bool skip_intro) {
    memset(&gs, 0, sizeof(gs));
    gs.player_hp = 20;
    gs.player_max_hp = 20;
    gs.boss_hp = 2400;
    gs.boss_max_hp = 2400;
    gs.boss_display_hp = 2400;
    gs.box_x = gs.tbox_x = 18;
    gs.box_y = gs.tbox_y = 114;
    gs.box_w = gs.tbox_w = 284;
    gs.box_h = gs.tbox_h = 66;

    /* Default tuning: 75% speed, godmode off */
    gs.speed_pct = 75;
    gs.godmode = false;
    gs.item_page = 0;

    /* Inventory: 1 Butterscotch Pie + 6 Face Steaks */
    gs.inv_count = 7;
    gs.inv[0] = (Item){ "B.Scotch Pie", 99, false };
    gs.inv[1] = (Item){ "Face Steak",   60, false };
    gs.inv[2] = (Item){ "Face Steak",   60, false };
    gs.inv[3] = (Item){ "Face Steak",   60, false };
    gs.inv[4] = (Item){ "Face Steak",   60, false };
    gs.inv[5] = (Item){ "Face Steak",   60, false };
    gs.inv[6] = (Item){ "Face Steak",   60, false };

    if (skip_intro) {
        gs.mercy_broken = true;
        gs.phase = PHASE_MENU;
    } else {
        gs.mercy_broken = false;
        gs.phase = PHASE_INTRO_TEXT;
    }
}

static void cycle_game_speed(void) {
    static const uint8_t presets[4] = { 50, 65, 75, 100 };
    uint8_t next = 0;
    for (uint8_t i = 0; i < 4; i++) {
        if (gs.speed_pct == presets[i]) {
            next = (uint8_t)((i + 1) & 3);
            break;
        }
    }
    gs.speed_pct = presets[next];
}

static void damage_player(int8_t amount) {
    if (gs.godmode || gs.invuln_timer > 0) return;
    /* Authentic Undertale mercy mechanic: drops to 1 HP before killing */
    if (gs.player_hp > 1 && gs.player_hp - amount <= 0) {
        gs.player_hp = 1;
    } else {
        gs.player_hp = (gs.player_hp > amount) ? (gs.player_hp - amount) : 0;
    }
    gs.invuln_timer = 44;
    gs.shake_timer = 10;
    if (gs.player_hp <= 0) {
        gs.phase = PHASE_GAME_OVER;
        gs.phase_timer = 0;
    }
}

static void render_arena(void) {
    gfx_FillScreen(COL_VOID_BLACK);
    gfx_SetColor(COL_ARENA_TOP);  gfx_FillRectangle_NoClip(0, 44, SCREEN_W, 24);
    gfx_SetColor(COL_ARENA_MID1); gfx_FillRectangle_NoClip(0, 68, SCREEN_W, 24);
    gfx_SetColor(COL_ARENA_MID2); gfx_FillRectangle_NoClip(0, 92, SCREEN_W, 28);
    gfx_SetColor(COL_ARENA_MID3); gfx_FillRectangle_NoClip(0, 120, SCREEN_W, 30);
    gfx_SetColor(COL_ARENA_MID4); gfx_FillRectangle_NoClip(0, 150, SCREEN_W, 34);
    gfx_SetColor(COL_VOID_BLACK); gfx_FillRectangle_NoClip(0, 184, SCREEN_W, 56);
}

static void render_hud(void) {
    char hp_buf[16];
    font_draw_text("FAS  LV 1", 18, 192, COL_PURE_WHITE, 1);
    font_draw_text("HP", 112, 192, COL_PURE_WHITE, 1);

    gfx_SetColor(COL_HP_RED);
    gfx_FillRectangle_NoClip(132, 191, 46, 9);
    gfx_SetColor(COL_MENU_YELLOW);
    gfx_FillRectangle_NoClip(132, 191, (gs.player_hp * 46) / gs.player_max_hp, 9);

    snprintf(hp_buf, sizeof(hp_buf), "%02d / %d", gs.player_hp, gs.player_max_hp);
    font_draw_text(hp_buf, 188, 192, COL_PURE_WHITE, 1);
    if (gs.godmode) {
        font_draw_text("GOD", 268, 192, COL_MENU_YELLOW, 1);
    }

    static const char *labels[4] = { "FIGHT", "ACT", "ITEM", "MERCY" };
    static const int16_t xs[4] = { 16, 92, 168, 244 };

    for (uint8_t i = 0; i < 4; i++) {
        if (i == 3 && gs.mercy_broken) {
            gfx_SetColor(COL_GRAY_MID);
            gfx_Rectangle_NoClip(xs[i], 210, 24, 18);
            gfx_Rectangle_NoClip(xs[i] + 36, 212, 24, 18);
            font_draw_text("ME", xs[i] + 6, 216, COL_GRAY_MID, 1);
            font_draw_text("CY", xs[i] + 42, 218, COL_GRAY_MID, 1);
            continue;
        }
        bool sel = (gs.phase == PHASE_MENU && gs.menu_idx == i);
        uint8_t col = sel ? COL_MENU_YELLOW : COL_MENU_AMBER;
        gfx_SetColor(col);
        gfx_Rectangle_NoClip(xs[i], 208, 60, 24);
        gfx_Rectangle_NoClip(xs[i] + 1, 209, 58, 22);
        if (sel) {
            gfx_TransparentSprite(spr_soul, xs[i] + 6, 216);
            font_draw_text(labels[i], xs[i] + 18, 217, col, 1);
        } else {
            font_draw_centered(labels[i], xs[i] + 30, 217, col, 1);
        }
    }
}

static void render_frame(void) {
    render_arena();

    int8_t bob = (int8_t)(ce_sin256((uint8_t)(gs.tick * 4)) / 140);
    if (gs.phase == PHASE_TITLE) {
        gfx_TransparentSprite(spr_asgore_battle, 102, 22 + bob);
        font_draw_centered("ASGORE", 160, 114, COL_PURE_WHITE, 3);
        font_draw_centered("TI-84 PLUS CE NATIVE C", 160, 146, COL_MENU_AMBER, 1);
        font_draw_centered("PRESS 2ND / ENTER TO START", 160, 180, COL_MENU_YELLOW, 1);
        return;
    }

    if (gs.phase == PHASE_GAME_OVER) {
        gfx_FillScreen(COL_VOID_BLACK);
        font_draw_centered("GAME OVER", 160, 62, COL_PURE_WHITE, 3);
        gfx_TransparentSprite(spr_soul_crack_l, 146, 112);
        gfx_TransparentSprite(spr_soul_crack_r, 165, 112);
        font_draw_centered("Stay determined!", 160, 162, COL_MENU_YELLOW, 1);
        font_draw_centered("PRESS 2ND TO RETRY", 160, 198, COL_MENU_AMBER, 1);
        return;
    }

    if (gs.phase == PHASE_DEFEAT_SPEECH || gs.phase == PHASE_FINAL_CHOICE || gs.phase == PHASE_VICTORY) {
        gfx_TransparentSprite(spr_asgore_kneel, 104, 24);
    } else if (gs.phase == PHASE_ENEMY_ATTACK && gs.attack_idx == 3 && gs.trident_stage != 2) {
        gfx_TransparentSprite(spr_asgore_silhouette, 108, 16);
        if (gs.trident_flash != 0) {
            uint8_t c = gs.trident_flash == 2 ? COL_CYAN_ATK : COL_ORANGE_ATK;
            gfx_SetColor(c);
            gfx_Line(152, 39, 168, 39);
            gfx_Line(160, 31, 160, 47);
            gfx_FillCircle_NoClip(160, 39, 3);
        }
    } else if (gs.phase == PHASE_INTRO_TEXT || gs.phase == PHASE_INTRO_SPEECH) {
        gfx_TransparentSprite(spr_asgore_intro, 108, 22 + bob);
    } else {
        gfx_TransparentSprite(spr_asgore_battle, 98, 16 + bob);
    }

    /* Boss HP bar & damage popup */
    if (gs.boss_hp_timer > 0) {
        gfx_SetColor(COL_BOSS_HP_BG);
        gfx_FillRectangle_NoClip(104, 92, 112, 7);
        gfx_SetColor(COL_TARGET_GREEN);
        gfx_FillRectangle_NoClip(104, 92, (gs.boss_display_hp * 112) / gs.boss_max_hp, 7);
    }

    /* Main dialogue / bullet-hell battle box */
    gfx_SetColor(COL_VOID_BLACK);
    gfx_FillRectangle_NoClip(gs.box_x, gs.box_y, gs.box_w, gs.box_h);
    gfx_SetColor(COL_PURE_WHITE);
    gfx_Rectangle_NoClip(gs.box_x, gs.box_y, gs.box_w, gs.box_h);
    gfx_Rectangle_NoClip(gs.box_x + 1, gs.box_y + 1, gs.box_w - 2, gs.box_h - 2);

    if (gs.phase == PHASE_MENU) {
        font_draw_text(g_dialogue_text, gs.box_x + 12, gs.box_y + 16, COL_PURE_WHITE, 1);
    } else if (gs.phase == PHASE_ACT_MENU) {
        char spd_lbl[18], god_lbl[18];
        snprintf(spd_lbl, sizeof(spd_lbl), "Speed:%u%%", gs.speed_pct);
        snprintf(god_lbl, sizeof(god_lbl), "God:%s", gs.godmode ? "ON" : "OFF");
        const char *opts[4] = { "Check", "Talk", spd_lbl, god_lbl };
        for (uint8_t i = 0; i < 4; i++) {
            int16_t ox = gs.box_x + 28 + (i & 1) * 136;
            int16_t oy = gs.box_y + 18 + ((i >> 1) & 1) * 24;
            if (gs.sub_idx == i) gfx_TransparentSprite(spr_soul, ox - 14, oy);
            font_draw_text(opts[i], ox, oy, COL_PURE_WHITE, 1);
        }
    } else if (gs.phase == PHASE_ITEM_MENU) {
        uint8_t start = gs.item_page * 4;
        uint8_t pages = (gs.inv_count + 3) / 4;
        for (uint8_t k = 0; k < 4; k++) {
            uint8_t idx = start + k;
            if (idx >= gs.inv_count) break;
            int16_t ox = gs.box_x + 28 + (k & 1) * 136;
            int16_t oy = gs.box_y + 14 + ((k >> 1) & 1) * 22;
            if (gs.sub_idx == k) gfx_TransparentSprite(spr_soul, ox - 14, oy);
            font_draw_text(gs.inv[idx].name, ox, oy, COL_PURE_WHITE, 1);
        }
        if (pages > 1) {
            char pg[16];
            snprintf(pg, sizeof(pg), "PAGE %u/%u", gs.item_page + 1, pages);
            font_draw_text(pg, gs.box_x + gs.box_w - 64, gs.box_y + gs.box_h - 14, COL_GRAY_MID, 1);
        }
    } else if (gs.phase == PHASE_FIGHT_BAR) {
        int16_t cx = gs.box_x + 14 + ((FX_INT(gs.bar_x) * (gs.box_w - 28)) / 100);
        gfx_SetColor(COL_TARGET_GREEN);
        gfx_FillRectangle_NoClip(gs.box_x + gs.box_w / 2 - 6, gs.box_y + 8, 12, gs.box_h - 16);
        gfx_SetColor(COL_PURE_WHITE);
        gfx_FillRectangle_NoClip(cx - 1, gs.box_y + 5, 3, gs.box_h - 10);
    } else if (gs.phase == PHASE_ENEMY_ATTACK) {
        if (gs.attack_idx == 0 || gs.attack_idx == 6) {
            gfx_TransparentSprite(spr_hand_left, gs.hand_lx, gs.hand_ly);
            gfx_TransparentSprite(spr_hand_right, gs.hand_rx, gs.hand_ry);
        }
        if (gs.attack_idx == 3 && gs.trident_stage == 2) {
            gfx_SetColor(gs.trident_active == 2 ? COL_CYAN_ATK : COL_ORANGE_ATK);
            int16_t sx = gs.box_x + (gs.box_w * gs.trident_timer) / 20;
            gfx_FillRectangle_NoClip(sx - 10, gs.box_y + 2, 20, gs.box_h - 4);
        }
        const gfx_sprite_t *fire_spr = ((gs.tick / 7) & 1) ? spr_fire_1 : spr_fire_0;
        for (uint8_t i = 0; i < MAX_BULLETS; i++) {
            if (gs.bullets[i].active) {
                gfx_TransparentSprite(fire_spr, FX_INT(gs.bullets[i].x) - 4, FX_INT(gs.bullets[i].y) - 4);
            }
        }
        if (gs.invuln_timer == 0 || ((gs.invuln_timer / 3) & 1) == 0) {
            gfx_TransparentSprite(spr_soul, FX_INT(gs.soul_x) - 4, FX_INT(gs.soul_y) - 4);
        }
    }

    render_hud();
}

int main(void) {
    srand(rtc_Time());
    gfx_Begin();
    gfx_SetPalette(asgore_palette, sizeof(asgore_palette), 0);
    gfx_SetTransparentColor(COL_TRANSP_KEY);
    gfx_SetDrawBuffer();

    /* Configure 32768 Hz timer for stable frame pacing */
    timer_Control = TIMER1_DISABLE;
    timer_1_Counter = 0;
    timer_Control = TIMER1_ENABLE | TIMER1_32K | TIMER1_UP;

    init_game(false);

    while (true) {
        kb_Scan();
        if (kb_Data[6] & kb_Clear) break;

        gs.tick++;
        gs.phase_timer++;
        if (gs.invuln_timer > 0) gs.invuln_timer--;
        if (gs.boss_hp_timer > 0) gs.boss_hp_timer--;
        if (gs.boss_display_hp > gs.boss_hp) gs.boss_display_hp -= 12;

        /* Smooth integer lerp of battle box dimensions */
        gs.box_x += (gs.tbox_x - gs.box_x) / 4;
        gs.box_y += (gs.tbox_y - gs.box_y) / 4;
        gs.box_w += (gs.tbox_w - gs.box_w) / 4;
        gs.box_h += (gs.tbox_h - gs.box_h) / 4;

        bool confirm = key_just_pressed(1, kb_2nd) || key_just_pressed(6, kb_Enter);
        bool cancel = key_just_pressed(2, kb_Alpha) || key_just_pressed(1, kb_Mode);
        bool left = key_just_pressed(7, kb_Left);
        bool right = key_just_pressed(7, kb_Right);
        bool up = key_just_pressed(7, kb_Up);
        bool down = key_just_pressed(7, kb_Down);

        switch (gs.phase) {
            case PHASE_TITLE:
                if (confirm) init_game(true);
                break;

            case PHASE_MENU:
                if (left) gs.menu_idx = (gs.menu_idx == 0) ? 2 : gs.menu_idx - 1;
                if (right) gs.menu_idx = (gs.menu_idx + 1) % 3;
                if (confirm) {
                    if (gs.menu_idx == 0) {
                        gs.phase = PHASE_FIGHT_BAR;
                        gs.bar_x = 0;
                    } else if (gs.menu_idx == 1) {
                        gs.sub_idx = 0;
                        gs.phase = PHASE_ACT_MENU;
                    } else if (gs.menu_idx == 2 && gs.inv_count > 0) {
                        gs.item_page = 0;
                        gs.sub_idx = 0;
                        gs.phase = PHASE_ITEM_MENU;
                    }
                }
                break;

            case PHASE_ACT_MENU:
                if (cancel) { gs.phase = PHASE_MENU; break; }
                if (left || right) gs.sub_idx ^= 1;
                if (up || down) gs.sub_idx ^= 2;
                if (confirm) {
                    if (gs.sub_idx == 0) {
                        gs.turn++;
                        pat_init_attack(&gs, (gs.turn - 1) % 7);
                        gs.phase = PHASE_ENEMY_ATTACK;
                    } else if (gs.sub_idx == 1) {
                        gs.talk_count++;
                        if (gs.talk_count == 3) gs.debuffed = true;
                        gs.turn++;
                        pat_init_attack(&gs, (gs.turn - 1) % 7);
                        gs.phase = PHASE_ENEMY_ATTACK;
                    } else if (gs.sub_idx == 2) {
                        /* Free toggle: does not end turn */
                        cycle_game_speed();
                    } else if (gs.sub_idx == 3) {
                        /* Free toggle: does not end turn */
                        gs.godmode = !gs.godmode;
                    }
                }
                break;

            case PHASE_ITEM_MENU: {
                if (cancel) { gs.phase = PHASE_MENU; break; }
                uint8_t pages = (gs.inv_count + 3) / 4;
                if (gs.item_page >= pages && pages > 0) gs.item_page = pages - 1;
                uint8_t page_start = gs.item_page * 4;
                uint8_t page_cnt = (gs.inv_count > page_start)
                    ? (uint8_t)((gs.inv_count - page_start > 4) ? 4 : (gs.inv_count - page_start))
                    : 0;
                if (left && page_cnt > 0) {
                    if ((gs.sub_idx & 1) == 1) gs.sub_idx ^= 1;
                    else if (pages > 1) {
                        gs.item_page = (gs.item_page + pages - 1) % pages;
                        gs.sub_idx = 0;
                    }
                }
                if (right && page_cnt > 0) {
                    if ((gs.sub_idx & 1) == 0 && gs.sub_idx + 1 < page_cnt) gs.sub_idx ^= 1;
                    else if (pages > 1) {
                        gs.item_page = (gs.item_page + 1) % pages;
                        gs.sub_idx = 0;
                    }
                }
                if ((up || down) && (gs.sub_idx ^ 2) < page_cnt) gs.sub_idx ^= 2;
                if (confirm && page_cnt > 0) {
                    uint8_t idx = page_start + gs.sub_idx;
                    int16_t next_hp = gs.player_hp + gs.inv[idx].heal;
                    gs.player_hp = (next_hp > gs.player_max_hp) ? gs.player_max_hp : (int8_t)next_hp;
                    for (uint8_t j = idx; j + 1 < gs.inv_count; j++) {
                        gs.inv[j] = gs.inv[j + 1];
                    }
                    gs.inv_count--;
                    gs.turn++;
                    pat_init_attack(&gs, (gs.turn - 1) % 7);
                    gs.phase = PHASE_ENEMY_ATTACK;
                }
                break;
            }

            case PHASE_FIGHT_BAR:
                gs.bar_x += FX(2);
                if (confirm || gs.bar_x >= FX(100)) {
                    int16_t dist = abs(FX_INT(gs.bar_x) - 50);
                    int16_t dmg = (220 - dist * 2) * (gs.debuffed ? 3 : 2) / 2;
                    gs.boss_hp = (gs.boss_hp > dmg) ? (gs.boss_hp - dmg) : 0;
                    gs.boss_hp_timer = 55;
                    gs.turn++;
                    if (gs.boss_hp <= 0) {
                        gs.phase = PHASE_DEFEAT_SPEECH;
                    } else {
                        pat_init_attack(&gs, (gs.turn - 1) % 7);
                        gs.phase = PHASE_ENEMY_ATTACK;
                    }
                }
                break;

            case PHASE_ENEMY_ATTACK: {
                fx16_t vx = 0, vy = 0;
                if (kb_Data[7] & kb_Left)  vx = FX(-2);
                if (kb_Data[7] & kb_Right) vx = FX(2);
                if (kb_Data[7] & kb_Up)    vy = FX(-2);
                if (kb_Data[7] & kb_Down)  vy = FX(2);
                gs.soul_moving = (vx != 0 || vy != 0);
                gs.soul_x += vx;
                gs.soul_y += vy;

                if (FX_INT(gs.soul_x) < gs.tbox_x + 7) gs.soul_x = FX(gs.tbox_x + 7);
                if (FX_INT(gs.soul_x) > gs.tbox_x + gs.tbox_w - 7) gs.soul_x = FX(gs.tbox_x + gs.tbox_w - 7);
                if (FX_INT(gs.soul_y) < gs.tbox_y + 7) gs.soul_y = FX(gs.tbox_y + 7);
                if (FX_INT(gs.soul_y) > gs.tbox_y + gs.tbox_h - 7) gs.soul_y = FX(gs.tbox_y + gs.tbox_h - 7);

                pat_step_attack(&gs);

                /* Trident Orange/Cyan hit rule */
                if (gs.attack_idx == 3 && gs.trident_stage == 2 && !gs.trident_hit) {
                    if (gs.trident_active == 1 && !gs.soul_moving) {
                        damage_player(gs.debuffed ? 4 : 5);
                        gs.trident_hit = true;
                    } else if (gs.trident_active == 2 && gs.soul_moving) {
                        damage_player(gs.debuffed ? 4 : 5);
                        gs.trident_hit = true;
                    }
                }

                /* Fireball collision */
                int16_t sx = FX_INT(gs.soul_x);
                int16_t sy = FX_INT(gs.soul_y);
                for (uint8_t i = 0; i < MAX_BULLETS; i++) {
                    if (!gs.bullets[i].active) continue;
                    int16_t dx = FX_INT(gs.bullets[i].x) - sx;
                    int16_t dy = FX_INT(gs.bullets[i].y) - sy;
                    if (dx * dx + dy * dy <= 36) {
                        damage_player(gs.debuffed ? 3 : 4);
                    }
                }

                if (gs.attack_timer >= gs.attack_duration) {
                    gs.phase = PHASE_MENU;
                    gs.tbox_x = 18;
                    gs.tbox_y = 114;
                    gs.tbox_w = 284;
                    gs.tbox_h = 66;
                }
                break;
            }

            case PHASE_GAME_OVER:
                if (confirm) init_game(true);
                break;

            default:
                if (confirm) gs.phase = PHASE_MENU;
                break;
        }

        for (uint8_t i = 0; i < 8; i++) {
    g_prev_kb[i] = kb_Data[i];
}
        render_frame();
        gfx_SwapDraw();

        /* Frame pacing scaled by gs.speed_pct (default 75% = slower pace) */
        uint32_t frame_ticks = (gs.speed_pct > 0) ? (546UL * 100UL) / gs.speed_pct : 546UL;
        while (timer_1_Counter < frame_ticks);
        timer_1_Counter = 0;
    }

    gfx_End();
    return 0;
}
