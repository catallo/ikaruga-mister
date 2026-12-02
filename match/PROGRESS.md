# Matching progress

Made by `tools/check.sh` (`tools/matchcheck.py`); what the grades mean is in that file. Do not edit.

Treasure's code: 1,492 routines, 319,576 bytes (Ghidra's count, without constant pools).

| Grade | Routines | Bytes | Of the game's code |
|---|---:|---:|---:|
| match | 391 | 14,386 | 4.50% |
| near | 89 | 7,604 | 2.38% |
| diff | 1817 | 532,826 | 166.73% |
| error | 0 | 0 | 0.00% |

Of the 1906 routines that are near or diff, 1905 were run against the game's own in the interpreter and do the same (`tools/difftest.py`, `match/tests.py`).

| File | Routine | Address | Bytes | Grade | Note |
|---|---|---|---:|---|---|
| absorb.c | `absorb_puff_draw` | 8C0909AC | 304 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| absorb.c | `absorb_puff_update` | 8C090AE8 | 244 | **diff** | 61% alike; run: same on 25 calls |
| absorb.c | `absorb_puff_create` | 8C090BD8 | 340 | **diff** | 31% alike; run: same on 25 calls (calls noted, not run) |
| absorb.c | `absorb_puff_one` | 8C090D34 | 12 | **match** |  |
| aim.c | `aim_is_second_nearer` | 8C0944C8 | 64 | **diff** | 41% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| aim.c | `aim_nearest_ship` | 8C094504 | 32 | **match** |  |
| aim.c | `aim_player_index` | 8C094524 | 48 | **near** | differs in a doubled extu; run: same on 25 calls |
| aim.c | `aim_angle` | 8C094550 | 224 | **diff** | 53% alike; run: same on 25 calls; 2 of 101 instructions never run (8C094562, 8C094564), accepted: a which above 2 (8C094562, 8C094564) is never passed: every caller gives 0 to 2 (the mode's ship is 2), and the game then reads the which itself as the ship's pointer, a bad address |
| aim.c | `aim_turn` | 8C094630 | 68 | **diff** | 68% alike; run: same on 25 calls |
| aim.c | `aim_turn_to` | 8C094674 | 44 | **diff** | 64% alike; run: same on 25 calls |
| aim.c | `aim_lerp` | 8C0946A8 | 108 | **diff** | 70% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| aim.c | `aim_beyond` | 8C094710 | 72 | **diff** | 64% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| aim_drift.c | `aim_drift_step` | 8C0C04A0 | 312 | **diff** | 75% alike; run: same on 25 calls |
| arc_part.c | `arc_place` | 8C0A867C | 132 | **diff** | 62% alike; run: same on 25 calls |
| arc_part.c | `arc_part_step` | 8C0A8700 | 820 | **diff** | 70% alike; run: same on 25 calls |
| arc_part.c | `arc_make` | 8C0A8A20 | 264 | **diff** | 67% alike; run: same on 25 calls |
| arc_part.c | `turned_shot_step` | 8C0A8B1C | 324 | **diff** | 52% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00010 the game leaves 41B9155C (23.1354), ours 41B9155B (23.1354)) |
| area.c | `area_rotate` | 8C08B020 | 124 | **diff** | 77% alike; run: same on 25 calls |
| area.c | `area_add` | 8C08B0A4 | 56 | **diff** | 39% alike; run: same on 25 calls |
| area.c | `area_test` | 8C08B0DC | 252 | **diff** | 35% alike; run: same on 25 calls |
| area.c | `area_probe` | 8C08B1E4 | 92 | **near** | differs in a doubled extu; run: same on 25 calls |
| area.c | `area_clear` | 8C08B23C | 12 | **match** |  |
| area_box.c | `area_box_step` | 8C0AE7AC | 116 | **diff** | 86% alike; run: same on 25 calls |
| area_box.c | `area_box_make` | 8C0AE824 | 220 | **diff** | 90% alike; computed jump: blocks not compared; run: same on 25 calls |
| area_burst.c | `area_burst_step` | 8C0AC750 | 104 | **diff** | 58% alike; run: same on 25 calls |
| arm_shot.c | `arm_shot_update` | 8C09C2A4 | 712 | **diff** | 39% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: at 8CD00028 the game leaves 3FEA4F2A (1.83054), ours 3FEA4F30 (1.83054)) |
| arm_shot.c | `arm_shot_create` | 8C09C55C | 224 | **diff** | 32% alike; run: same on 25 calls |
| attract.c | `credit_frame` | 8C0800D8 | 224 | **diff** | 80% alike; run: same on 25 calls |
| attract.c | `credit_enough` | 8C0801BC | 28 | **diff** | 71% alike; computed jump: blocks not compared; run: same on 25 calls |
| attract.c | `credit_draw` | 8C0801D4 | 400 | **diff** | 73% alike; run: same on 25 calls |
| attract.c | `credit_msg_draw` | 8C080370 | 780 | **diff** | 73% alike; run: same on 25 calls |
| attract.c | `attract_input_q` | 8C080688 | 208 | **near** | differs in a doubled extu; run: same on 25 calls |
| attract.c | `msg_press_start_button` | 8C0DDDB0 | 19 | **match** | data |
| attract.c | `msg_press_start` | 8C0DDDC4 | 12 | **match** | data |
| attract.c | `msg_please_wait` | 8C0DDDD0 | 12 | **match** | data |
| attract.c | `msg_game_over` | 8C0DDDDC | 10 | **match** | data |
| attract.c | `msg_press_start_skip` | 8C0DDDE8 | 20 | **match** | data |
| attract.c | `msg_insert_coin` | 8C0DDDFC | 15 | **match** | data |
| attract.c | `msg_insert_more` | 8C0DDE0C | 20 | **match** | data |
| attract.c | `credit_msg_pos` | 8C0DDE20 | 120 | **match** | data |
| attract.c | `credit_msg_pos2` | 8C0DDE98 | 40 | **match** | data |
| backup.c | `backup_check` | 8C07F7DC | 60 | **near** | differs in a doubled extu and order; run: same on 25 calls |
| backup.c | `backup_default_settings` | 8C07F814 | 68 | **diff** | 68% alike; run: same on 25 calls |
| backup.c | `backup_default_ranks` | 8C07F85C | 660 | **diff** | 11% alike; run: same on 25 calls; 4 of 319 instructions never run (8C07F878, 8C07F87A, 8C07F976, 8C07F978), accepted: the first test of each loop compares its starting value 0 with its count (4, 20): always passes, so its exit cannot be taken |
| backup.c | `backup_default_records` | 8C07FAE0 | 124 | **diff** | 32% alike; run: same on 25 calls |
| backup.c | `backup_default` | 8C07FB6C | 60 | **match** |  |
| backup.c | `backup_stub` | 8C07FBA8 | 4 | **match** |  |
| backup.c | `backup_apply` | 8C07FBAC | 152 | **near** | differs in a doubled extu; run: same on 25 calls |
| backup.c | `backup_add_time` | 8C07FC40 | 88 | **diff** | 77% alike; run: same on 25 calls |
| backup.c | `backup_add_game` | 8C07FC98 | 204 | **diff** | 58% alike; run: same on 25 calls |
| bar.c | `bar_part_update` | 8C0B208C | 340 | **diff** | 40% alike; run: same on 25 calls |
| bar.c | `bar_part_make` | 8C0B21EC | 92 | **diff** | 67% alike; run: same on 25 calls |
| bar.c | `bar_update` | 8C0B224C | 692 | **diff** | 18% alike; run: same on 25 calls |
| bar.c | `bar_make` | 8C0B2558 | 52 | **match** |  |
| bar_quad.c | `bar_quad_set` | 8C08FC3C | 96 | **match** |  |
| bar_quad.c | `stage_bar_draw` | 8C08FC9C | 164 | **near** | differs in constants and a doubled extu and order; run: same on 25 calls (calls noted, not run) |
| beam_fx.c | `beam_draw` | 8C08D22C | 252 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| beam_fx.c | `beam_update` | 8C08D338 | 512 | **diff** | 62% alike; run: same on 25 calls |
| beam_fx.c | `beam_create` | 8C08D53C | 212 | **diff** | 82% alike; run: same on 25 calls (calls noted, not run) |
| beam_fx.c | `spin_draw` | 8C08D610 | 172 | **diff** | 50% alike; run: same on 25 calls (calls noted, not run) |
| beam_gun.c | `beam_gun_draw` | 8C0B0330 | 156 | **diff** | 74% alike; run: same on 25 calls (calls noted, not run) |
| beam_gun.c | `beam_gun_update` | 8C0B03D0 | 348 | **diff** | 74% alike; run: same on 25 calls (calls noted, not run) |
| beam_shot.c | `beam_shot_update` | 8C0A9CD8 | 408 | **diff** | 63% alike; run: same on 25 calls |
| beam_shot.c | `beam_shot_make` | 8C0A9E7C | 188 | **diff** | 37% alike; run: same on 25 calls |
| bg_rows.c | `bg_rows_draw` | 8C0CC8E0 | 204 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| bg_rows.c | `bg_rows_update` | 8C0CC9D4 | 36 | **near** | differs in a doubled extu; run: same on 25 calls |
| bg_rows.c | `bg_rows_make` | 8C0CC9F8 | 24 | **match** |  |
| bg_seq.c | `bg_seq_draw` | 8C09D8C0 | 136 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| bg_seq.c | `bg_seq_update` | 8C09D954 | 464 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run); 89 of 218 instructions never run (8C09D970, 8C09D972, 8C09D9A6, 8C09D9A8 ...), accepted: the switch is on a byte the game zero-extends (extu.b) before a test for a negative value (8C09D96C-8C09D972), so the negative path never holds |
| bg_seq.c | `bg_seq_end` | 8C09DB4C | 28 | **match** |  |
| bg_seq.c | `bg_seq_create` | 8C09DB68 | 124 | **diff** | 50% alike; run: same on 25 calls |
| bg_seq.c | `bg_seq_start` | 8C09DCB4 | 28 | **match** |  |
| big_boss.c | `big_boss_arm_step` | 8C0BD2F4 | 172 | **diff** | 49% alike; run: same on 25 calls |
| big_boss.c | `big_boss_point` | 8C0BD3B8 | 84 | **near** | differs in constants and order; run: same on 25 calls |
| big_boss.c | `big_boss_arm_scale` | 8C0BD40C | 36 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls |
| big_boss.c | `big_boss_arm_scale_0` | 8C0BD430 | 12 | **match** |  |
| big_boss.c | `big_boss_arm_scale_2` | 8C0BD43C | 12 | **match** |  |
| big_boss.c | `big_boss_arm_scale_1` | 8C0BD448 | 12 | **match** |  |
| big_boss.c | `big_boss_point_0` | 8C0BD454 | 12 | **match** |  |
| big_boss.c | `big_boss_point_1` | 8C0BD460 | 12 | **match** |  |
| big_boss.c | `big_boss_point_2` | 8C0BD46C | 12 | **match** |  |
| big_boss.c | `big_boss_point_3` | 8C0BD478 | 12 | **match** |  |
| big_boss.c | `big_boss_point_4` | 8C0BD484 | 12 | **match** |  |
| big_boss.c | `big_boss_point_5` | 8C0BD490 | 12 | **match** |  |
| big_boss.c | `big_boss_draw` | 8C0BD49C | 428 | **diff** | 41% alike; run: same on 25 calls (calls noted, not run) |
| big_boss.c | `big_boss_move` | 8C0BD64C | 656 | **diff** | 32% alike; run: same on 25 calls |
| big_boss.c | `big_boss_update` | 8C0BD900 | 1776 | **diff** | 49% alike; computed jump: blocks not compared; run: same on 25 calls; 119 of 838 instructions never run (8C0BD98C, 8C0BD98E, 8C0BDA2A, 8C0BDA2C ...), accepted: the state byte is zero-extended first: its test below zero (8C0BD98C) never takes the branch |
| big_boss.c | `big_boss_make` | 8C0BE04C | 812 | **diff** | 26% alike; run: same on 25 calls |
| body.c | `lbeam_make` | 8C0939E4 | 424 | **diff** | 15% alike; run: same on 25 calls |
| body.c | `lbeam_make_full` | 8C093B60 | 40 | **near** | differs in order; run: same on 25 calls |
| body.c | `lbeam_make_half` | 8C093B88 | 44 | **match** |  |
| body.c | `part_init` | 8C093BB4 | 116 | **diff** | 66% alike; run: same on 25 calls (calls noted, not run) |
| body.c | `part_make` | 8C093C3C | 32 | **match** |  |
| body.c | `part_setup` | 8C093C5C | 32 | **match** |  |
| body.c | `part_move` | 8C093C7C | 48 | **match** |  |
| bolt.c | `bolt_update` | 8C0910FC | 280 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| bolt.c | `bolt_create` | 8C09120C | 288 | **diff** | 50% alike; run: same on 25 calls |
| bolt.c | `bolt_aim` | 8C091320 | 116 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| bolt.c | `bolt_aim_a` | 8C091394 | 32 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| bolt.c | `bolt_fire` | 8C0913BC | 36 | **diff** | 61% alike; run: same on 25 calls |
| bolt.c | `bolt_aim_b` | 8C0913E4 | 32 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| bolt.c | `bolt_aim_c` | 8C09140C | 32 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| bolt_part.c | `bolt_shot_step` | 8C0D4D9C | 208 | **diff** | 54% alike; run: same on 25 calls |
| bolt_part.c | `bolt_shot_make` | 8C0D4E5C | 80 | **diff** | 60% alike; run: same on 25 calls |
| bolt_part.c | `bolt_sway_step` | 8C0D4EA8 | 400 | **diff** | 60% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| bolt_part.c | `bolt_sway_make` | 8C0D5024 | 80 | **diff** | 55% alike; run: same on 25 calls |
| bolt_part.c | `bolt_rise_step` | 8C0D5070 | 88 | **diff** | 91% alike; run: same on 25 calls |
| bolt_part.c | `bolt_rise_make` | 8C0D50C8 | 80 | **diff** | 55% alike; run: same on 25 calls |
| boot.c | `boot_wait_draw` | 8C080790 | 160 | **diff** | 85% alike; run: same on 25 calls |
| boot.c | `boot_wait_update` | 8C080830 | 80 | **match** |  |
| boot.c | `boot_wait_create` | 8C080880 | 48 | **diff** | 50% alike; run: same on 25 calls |
| boot.c | `boot_title_draw` | 8C0808B4 | 84 | **diff** | 86% alike; run: same on 25 calls |
| boot.c | `mode01_boot` | 8C080904 | 284 | **diff** | 61% alike; run: same on 25 calls; 31 of 105 instructions never run (8C080972, 8C080974, 8C080976, 8C080978 ...), accepted: the Backup-cannot-be-used case shows its message and loops for ever (for (;;)); no run can end there, so its 31 instructions (8C080972 to 8C0809AE) are only read from the listing |
| boot_state.c | `attract_on` | 8C080A20 | 56 | **diff** | 79% alike; run: same on 25 calls |
| boot_state.c | `stage_marks_reset` | 8C080A58 | 36 | **diff** | 33% alike; run: same on 25 calls |
| boot_state.c | `player_join` | 8C080A74 | 124 | **diff** | 71% alike; run: same on 25 calls |
| boot_state.c | `menu_reset` | 8C080AF4 | 16 | **match** |  |
| boot_state.c | `settings_draw` | 8C080B04 | 264 | **diff** | 28% alike; run: same on 25 calls |
| boot_state.c | `title_fade_draw` | 8C080C34 | 196 | **diff** | 48% alike; run: same on 25 calls |
| boot_state.c | `menu_push` | 8C080CF8 | 48 | **diff** | 29% alike; run: same on 25 calls |
| boot_state.c | `menu_pop` | 8C080D20 | 52 | **diff** | 27% alike; run: same on 25 calls |
| boot_state.c | `menu_cursor` | 8C080D48 | 132 | **diff** | 83% alike; run: same on 25 calls |
| boot_state.c | `game_reset` | 8C080DC8 | 124 | **diff** | 55% alike; run: same on 25 calls |
| boot_state.c | `title_start_input` | 8C080E4C | 292 | **diff** | 88% alike; run: same on 25 calls; 5 of 116 instructions never run (8C080EF0, 8C080EF2, 8C080EFA, 8C080EFC ...), accepted: the count is a byte and the switch takes its remainder by 3: 0, 1 or 2, the three cases; the last branch (8C080EF0 to 8C080EF2) is for no remainder, so it cannot run |
| boot_state.c | `player_stats_clear` | 8C080F6C | 112 | **diff** | 54% alike; run: same on 25 calls |
| boot_state.c | `player_init` | 8C080FD8 | 260 | **diff** | 52% alike; run: same on 25 calls |
| boss1.c | `boss1_draw_core` | 8C0998E4 | 172 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_draw` | 8C099994 | 940 | **diff** | 33% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_sweep` | 8C099DC0 | 156 | **match** |  |
| boss1.c | `boss1_point` | 8C099E5C | 196 | **diff** | 55% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_wobble` | 8C099F20 | 140 | **diff** | 53% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_arms` | 8C099FB4 | 212 | **diff** | 30% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_spin_a` | 8C09A074 | 132 | **diff** | 42% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_hurt` | 8C09A0F4 | 204 | **diff** | 58% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_phase` | 8C09A1BC | 2140 | **diff** | 53% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run); 16 of 912 instructions never run (8C09A200, 8C09A202, 8C09A362, 8C09A364 ...), accepted: the switch is on a byte the game extends first, so its test for a negative value (8C09A200) never holds |
| boss1.c | `boss1_fire` | 8C09AA1C | 108 | **near** | differs in a doubled extu; run: same on 25 calls |
| boss1.c | `boss1_spin_b` | 8C09AA88 | 116 | **diff** | 40% alike; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_update` | 8C09AAF4 | 5108 | **diff** | 49% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run); 160 of 2239 instructions never run (8C09AB78, 8C09AB7A, 8C09AB7C, 8C09AC42 ...), accepted: the switch is on a byte the game extends first, so its test for a negative value (8C09AB78) never holds |
| boss1.c | `boss1_end` | 8C09BF44 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| boss1.c | `boss1_node_hit` | 8C09BF58 | 32 | **match** |  |
| boss1.c | `boss1_create` | 8C09BF78 | 620 | **diff** | 33% alike; run: same on 25 calls |
| boss1.c | `boss1_arm_draw` | 8C09C1D4 | 200 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| boss1_node.c | `boss1_node_save_arm` | 8C099750 | 108 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| boss1_node.c | `boss1_node_save_core` | 8C0997BC | 124 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| boss1_node.c | `boss1_node_hide_arm` | 8C099834 | 40 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| boss1_node.c | `boss1_node_hide_core` | 8C099858 | 52 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| boss1_node.c | `boss1_draw_arm` | 8C099888 | 92 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| boss2_arm.c | `boss2_free` | 8C0A4954 | 88 | **near** | differs in constants; run: same on 25 calls |
| boss2_arm.c | `boss2_arm_draw` | 8C0A4F90 | 168 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| boss2_arm.c | `boss2_arm_update` | 8C0A503C | 544 | **diff** | 47% alike; run: same on 25 calls |
| boss2_arm.c | `boss2_arm_create` | 8C0A5248 | 244 | **diff** | 52% alike; run: same on 25 calls |
| boss2_drop.c | `boss2_drop_child` | 8C0AB48C | 260 | **diff** | 61% alike; run: same on 25 calls |
| boss2_drop.c | `boss2_drop_spawn` | 8C0AB584 | 100 | **diff** | 96% alike; run: same on 25 calls |
| boss2_drop.c | `boss2_drop_update` | 8C0AB5E8 | 156 | **diff** | 46% alike; run: same on 25 calls |
| boss2_drop.c | `boss2_drop_make` | 8C0AB69C | 176 | **diff** | 40% alike; run: same on 25 calls |
| boss2_far.c | `boss2_far_draw` | 8C0AB22C | 228 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| boss2_far.c | `boss2_far_update` | 8C0AB310 | 212 | **near** | differs in constants; run: same on 25 calls |
| boss2_far.c | `boss2_far_make` | 8C0AB3E0 | 176 | **diff** | 72% alike; run: same on 25 calls |
| boss2_flare.c | `boss2_flare_draw` | 8C0A5344 | 220 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| boss2_flare.c | `boss2_flare_update` | 8C0A5450 | 136 | **diff** | 50% alike; run: same on 25 calls |
| boss2_flare.c | `boss2_flare_create` | 8C0A54E0 | 104 | **diff** | 50% alike; run: same on 25 calls |
| boss2_flare.c | `boss2_mix` | 8C0A5544 | 32 | **diff** | 44% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| boss2_glide.c | `boss2_glide_draw` | 8C0AA874 | 132 | **diff** | 71% alike; run: same on 25 calls (calls noted, not run) |
| boss2_glide.c | `boss2_glide_update` | 8C0AA8FC | 248 | **diff** | 81% alike; run: same on 25 calls |
| boss2_glide.c | `boss2_glide_make` | 8C0AA9F0 | 220 | **diff** | 57% alike; run: same on 25 calls |
| boss2_hooks.c | `boss2_node5_before` | 8C0A19E0 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_node8_before` | 8C0A1B0C | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_node6_before` | 8C0A1CAC | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_node7_before` | 8C0A1DD4 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_hit_a` | 8C0A1E98 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_hit_b` | 8C0A1EAC | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_hooks.c | `boss2_node1_before` | 8C0A1EC0 | 16 | **match** |  |
| boss2_hooks.c | `boss2_node2_before` | 8C0A1ED0 | 16 | **match** |  |
| boss2_hooks.c | `boss2_node0_before` | 8C0A1EE0 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| boss2_main.c | `boss2_open` | 8C0A2E74 | 712 | **diff** | 23% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| boss2_main.c | `boss2_update` | 8C0A3190 | 5164 | **diff** | 31% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 62 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00198 the game leaves 3D190410 (0.0373574), ours 3D190400 (0.0373573)); 2 of 2641 instructions never run (8C0A347E, 8C0A3480), accepted: the switch's test for a state below 0 (8C0A347E) never holds: the state is a byte the game zero-extends |
| boss2_make.c | `boss2_make` | 8C0A49AC | 1452 | **diff** | 30% alike; run: same on 25 calls |
| boss2_near.c | `boss2_near_draw` | 8C0AAF84 | 172 | **diff** | 71% alike; run: same on 25 calls (calls noted, not run) |
| boss2_near_task.c | `boss2_near_update` | 8C0AB034 | 200 | **diff** | 77% alike; run: same on 25 calls |
| boss2_near_task.c | `boss2_near_make` | 8C0AB0FC | 176 | **diff** | 70% alike; run: same on 25 calls |
| boss2_near_task.c | `boss2_near_fall` | 8C0AB1A8 | 42 | **diff** | 81% alike; run: same on 25 calls |
| boss2_near_task.c | `boss2_near_init` | 8C0AB1D4 | 44 | **diff** | 55% alike; run: same on 25 calls |
| boss2_near_task.c | `boss2_near_spawn` | 8C0AB200 | 48 | **diff** | 71% alike; run: same on 25 calls |
| boss2_part.c | `boss2_part_draw` | 8C0AA360 | 196 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| boss2_part.c | `boss2_part_point` | 8C0AA424 | 104 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| boss2_part.c | `boss2_part_update` | 8C0AA484 | 200 | **diff** | 75% alike; run: same on 25 calls |
| boss2_part.c | `boss2_part_end` | 8C0AA548 | 40 | **match** |  |
| boss2_part.c | `boss2_part_make` | 8C0AA570 | 164 | **diff** | 67% alike; run: same on 25 calls |
| boss2_part.c | `boss2_part_track` | 8C0AA614 | 440 | **diff** | 75% alike; run: same on 25 calls |
| boss2_part_timed.c | `boss2_part_timed_make` | 8C0AA7D4 | 176 | **diff** | 42% alike; run: same on 25 calls |
| boss2_shot.c | `boss2_shot_update` | 8C0A9F44 | 760 | **diff** | 54% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| boss2_shot.c | `boss2_shot_make` | 8C0AA244 | 256 | **diff** | 22% alike; run: same on 25 calls |
| boss2_spray.c | `boss2_spray_child` | 8C0AB744 | 400 | **diff** | 27% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 181 instructions never run (8C0AB780, 8C0AB782), accepted: the state is read as an unsigned byte: its signed test below 0 (8C0AB77C) never fails |
| boss2_spray.c | `boss2_spray_spawn` | 8C0AB8DC | 100 | **diff** | 96% alike; run: same on 25 calls |
| boss2_spray.c | `boss2_spray_update` | 8C0AB940 | 148 | **diff** | 41% alike; run: same on 25 calls |
| boss2_spray.c | `boss2_spray_make` | 8C0AB9E8 | 176 | **diff** | 44% alike; run: same on 25 calls |
| boss2_swing.c | `boss2_swing_update` | 8C0AAACC | 252 | **diff** | 75% alike; run: same on 25 calls |
| boss2_swing.c | `boss2_swing_init` | 8C0AABC4 | 156 | **diff** | 40% alike; run: same on 25 calls |
| boss2_swing.c | `boss2_swing_make` | 8C0AAC5C | 48 | **match** |  |
| boss2_swing_ctl.c | `boss2_swing_ctl_update` | 8C0AAC8C | 448 | **diff** | 62% alike; run: same on 25 calls |
| boss2_swing_ctl.c | `boss2_swing_ctl_make` | 8C0AAE58 | 160 | **diff** | 9% alike; run: same on 25 calls |
| boss_arm.c | `boss_arms_update` | 8C0BD010 | 280 | **diff** | 19% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000E0 the game leaves 41CFF74B (25.9957), ours 41CFF74A (25.9957)) |
| boss_arm.c | `boss_arms_make` | 8C0BD160 | 40 | **match** |  |
| boss_arm.c | `boss_arm_make` | 8C0BD188 | 152 | **diff** | 78% alike; run: same on 25 calls |
| boss_arm.c | `boss_arm_draw` | 8C0BD21C | 220 | **diff** | 71% alike; run: same on 25 calls |
| boss_blast.c | `boss_blast_update` | 8C08E998 | 1172 | **diff** | 67% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run); 8 of 516 instructions never run (8C08E9B6, 8C08E9B8, 8C08EDEE, 8C08EDF0 ...), accepted: the switch's compare against 0 (8C08E9B6): the state byte is read unsigned, so it is never below 0 |
| boss_blast.c | `boss_blast_create` | 8C08EE58 | 80 | **diff** | 82% alike; run: same on 25 calls |
| boss_core.c | `boss_count_update` | 8C0B84DC | 80 | **diff** | 55% alike; run: same on 25 calls |
| boss_core.c | `boss_count_make` | 8C0B852C | 40 | **match** |  |
| boss_core.c | `boss_core_make` | 8C0B91C0 | 420 | **diff** | 37% alike; run: same on 25 calls |
| boss_hit.c | `boss_hit_draw` | 8C0B935C | 88 | **diff** | 45% alike; run: same on 25 calls (calls noted, not run) |
| boss_hit.c | `boss_hit_update` | 8C0B93B8 | 56 | **diff** | 64% alike; run: same on 25 calls |
| boss_hit.c | `boss_hit_make` | 8C0B93EC | 44 | **match** |  |
| boss_move.c | `boss_path_point` | 8C09819C | 152 | **diff** | 58% alike; run: same on 25 calls |
| boss_move.c | `boss_swing_rot` | 8C098234 | 80 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| boss_move.c | `boss_swing_move` | 8C098280 | 156 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| boss_move.c | `boss_pose_init` | 8C098450 | 76 | **diff** | 37% alike; run: same on 25 calls |
| boss_move.c | `boss_pose_timer_update` | 8C09849C | 56 | **diff** | 82% alike; run: same on 25 calls |
| boss_move.c | `boss_pose_timer_make` | 8C0984D4 | 60 | **match** |  |
| boss_piece.c | `boss_piece_draw` | 8C0BE954 | 184 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| boss_piece.c | `boss_piece_update` | 8C0BE9FC | 320 | **diff** | 68% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| boss_piece.c | `boss_piece_make` | 8C0BEB30 | 256 | **diff** | 52% alike; run: same on 25 calls |
| boss_ring.c | `boss_ring_place` | 8C0BE3AC | 112 | **diff** | 54% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00A58 the game leaves 41A3A5EF (20.456), ours 41A3A5EE (20.456)) |
| boss_ring.c | `boss_ring_update` | 8C0BE418 | 324 | **diff** | 62% alike; run: same on 25 calls |
| boss_ring.c | `boss_ring_make` | 8C0BE554 | 236 | **diff** | 49% alike; run: same on 25 calls |
| boss_shot.c | `boss_shot_draw` | 8C0BE620 | 156 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| boss_shot.c | `big_boss_near` | 8C0BE6B4 | 44 | **diff** | 32% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| boss_shot.c | `boss_shot_place` | 8C0BE6D8 | 116 | **diff** | 67% alike; run: same on 25 calls |
| boss_shot.c | `boss_shot_update` | 8C0BE744 | 332 | **diff** | 61% alike; run: same on 25 calls |
| boss_shot.c | `boss_shot_make` | 8C0BE888 | 192 | **diff** | 43% alike; run: same on 25 calls |
| boss_side.c | `boss_side_draw` | 8C0AD398 | 540 | **diff** | 50% alike; run: same on 25 calls |
| boss_side.c | `boss_side_make` | 8C0AD5C4 | 364 | **diff** | 35% alike; run: same on 25 calls |
| boss_side.c | `boss_part_draw` | 8C0AD7E4 | 364 | **diff** | 69% alike; run: same on 25 calls |
| boss_side_hooks.c | `boss_side_before_none` | 8C0AD374 | 4 | **match** |  |
| boss_side_hooks.c | `boss_side_turn_before` | 8C0AD378 | 24 | **diff** | 25% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| boss_side_hooks.c | `boss_side_end` | 8C0AD5AC | 24 | **match** |  |
| boss_side_update.c | `boss_side_update` | 8C0AC834 | 2912 | **diff** | 62% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 73 calls; 2 of 1265 instructions never run (8C0ACAA0, 8C0ACAA2), accepted: the switch's test for a phase below 0 (8C0ACA9C) never holds: the phase is a byte the game zero-extends |
| boss_start.c | `boss_side_start` | 8C0B1D20 | 108 | **diff** | 87% alike; run: same on 25 calls |
| boss_wheel.c | `boss_wheel_draw` | 8C0B9418 | 644 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| boss_wheel.c | `boss_wheel_burst` | 8C0B96C4 | 292 | **diff** | 51% alike; run: same on 25 calls (calls noted, not run) |
| boss_wheel.c | `boss_wheel_steps` | 8C0B9D30 | 740 | **diff** | 19% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 370 instructions never run (8C0B9D52, 8C0B9D54), accepted: the state is an unsigned byte, extended first, so the test for a negative state (8C0B9D52) never holds |
| boss_wheel_aim.c | `boss_wheel_aim` | 8C0B97D0 | 1140 | **diff** | 31% alike; run: same on 25 calls |
| bounce.c | `bounce_part_make` | 8C0A790C | 168 | **diff** | 74% alike; run: same on 25 calls |
| bounce.c | `bounce_task_update` | 8C0A79B8 | 352 | **diff** | 76% alike; run: same on 25 calls; 2 of 162 instructions never run (8C0A7A10, 8C0A7A12), accepted: phase & 3 is 0 to 3, each caught by a compare: the switch falls through only for 4 and more |
| bounce.c | `bounce_task_start` | 8C0A7B18 | 120 | **diff** | 28% alike; run: same on 25 calls |
| bounce.c | `spin_piece_make` | 8C0A7BD0 | 272 | **diff** | 24% alike; run: same on 25 calls |
| bullet.c | `bullet_draw` | 8C08B2BC | 348 | **diff** | 45% alike; run: same on 25 calls (calls noted, not run) |
| bullet.c | `bullet_update` | 8C08B44C | 428 | **diff** | 61% alike; run: same on 25 calls |
| bullet.c | `bullet_create` | 8C08B5FC | 352 | **diff** | 61% alike; run: same on 25 calls |
| bullet.c | `bullet_ring` | 8C08BAF4 | 420 | **diff** | 53% alike; run: same on 25 calls |
| bullet.c | `bullet_ring_a` | 8C08BCAC | 28 | **match** |  |
| bullet.c | `bullet_ring_fade` | 8C08BCC8 | 32 | **diff** | 62% alike; computed jump: blocks not compared; run: same on 25 calls |
| bullet.c | `bullet_burst_a` | 8C08BCE8 | 320 | **diff** | 52% alike; run: same on 25 calls |
| bullet.c | `bullet_burst_b` | 8C08BE38 | 376 | **diff** | 52% alike; run: same on 25 calls |
| burst_ctl.c | `burst_ring_spawn` | 8C0A8D98 | 136 | **diff** | 19% alike; run: same on 25 calls |
| burst_ctl.c | `burst_ctl_update` | 8C0A8E3C | 232 | **diff** | 51% alike; run: same on 25 calls |
| burst_ctl.c | `burst_ctl_make` | 8C0A8F0C | 84 | **diff** | 19% alike; run: same on 25 calls |
| burst_fx.c | `halo_draw` | 8C09179C | 112 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| burst_fx.c | `halo_update` | 8C091814 | 60 | **diff** | 50% alike; run: same on 25 calls |
| burst_fx.c | `halo_create` | 8C091858 | 132 | **diff** | 29% alike; run: same on 25 calls |
| burst_fx.c | `puff_draw` | 8C0918E4 | 108 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| burst_fx.c | `puff_update` | 8C091950 | 36 | **diff** | 50% alike; run: same on 25 calls |
| burst_fx.c | `puff_create` | 8C091978 | 148 | **diff** | 19% alike; run: same on 25 calls |
| burst_piece.c | `burst_piece_update` | 8C0C456C | 2116 | **diff** | 45% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 191 calls |
| burst_wave.c | `shape_matrix_504` | 8C0C525C | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| burst_wave.c | `shape_matrix_544` | 8C0C5270 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| burst_wave.c | `shape_matrix_584` | 8C0C5284 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| burst_wave.c | `shape_matrix_5c4` | 8C0C5298 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| burst_wave.c | `wave_burst_make` | 8C0C5930 | 408 | **diff** | 55% alike; run: same on 25 calls |
| burst_wave.c | `bolt_ring_update` | 8C0C5B60 | 724 | **diff** | 54% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00704 the game leaves C05A0C8C (-3.40702), ours C05A0C8D (-3.40702)) |
| camera.c | `cam_place` | 8C089DFC | 232 | **diff** | 39% alike; run: same on 25 calls (calls noted, not run) |
| camera.c | `cam_draw` | 8C089EEC | 36 | **match** |  |
| camera.c | `cam_view_matrix` | 8C089F10 | 152 | **diff** | 71% alike; run: same on 25 calls (calls noted, not run) |
| camera.c | `cam_update` | 8C089FB4 | 252 | **diff** | 48% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run) |
| camera.c | `cam_set_goal` | 8C08A0A8 | 32 | **diff** | 25% alike; run: same on 25 calls |
| camera.c | `cam_move` | 8C08A0C4 | 36 | **diff** | 61% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| camera.c | `cam_draw_view` | 8C08A0E4 | 64 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| camera.c | `cam_end` | 8C08A12C | 12 | **match** |  |
| camera.c | `stage_cam_create_q` | 8C08A138 | 260 | **diff** | 34% alike; run: same on 25 calls |
| chain.c | `chain_update` | 8C0B583C | 164 | **diff** | 45% alike; run: same on 25 calls |
| chain.c | `chain_make` | 8C0B58DC | 280 | **diff** | 18% alike; run: same on 25 calls |
| collide.c | `hit_list_add` | 8C08A5E4 | 216 | **diff** | 34% alike; run: same on 25 calls (calls noted, not run) |
| collide.c | `hit_clear_flags` | 8C08A6E8 | 52 | **diff** | 42% alike; run: same on 25 calls |
| collide.c | `hit_respond` | 8C08A71C | 308 | **diff** | 48% alike; run: same on 25 calls (calls noted, not run) |
| collide.c | `place_fx_request` | 8C08A84C | 100 | **diff** | 40% alike; run: same on 25 calls |
| collide.c | `hit_pair` | 8C08A8B0 | 52 | **diff** | 58% alike; run: same on 25 calls |
| collide.c | `hit_check` | 8C08A8EC | 512 | **diff** | 68% alike; run: same on 25 calls (calls noted, not run); 4 of 238 instructions never run (8C08A934, 8C08A936, 8C08A956, 8C08A958), accepted: the lists' heads are tested before the loops (8C08A910..A928): the repeat tests at 8C08A934 and 8C08A956 are never taken |
| collide.c | `collide_init` | 8C08AADC | 60 | **diff** | 57% alike; run: same on 25 calls |
| collide.c | `hit_frame` | 8C08AB18 | 168 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| collide.c | `hit_start` | 8C08ABBC | 132 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| collide.c | `hit_nearest` | 8C08AC44 | 296 | **diff** | 22% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| collide.c | `hit_bump` | 8C08ADB0 | 52 | **diff** | 35% alike; run: same on 25 calls |
| collide.c | `hit_drop` | 8C08ADF0 | 52 | **diff** | 35% alike; run: same on 25 calls |
| collide.c | `hit_pos` | 8C08AE30 | 20 | **match** |  |
| collide.c | `hit_sweep` | 8C08AE44 | 68 | **diff** | 18% alike; run: same on 25 calls |
| collide.c | `hit_new` | 8C08AE9C | 60 | **diff** | 3% alike; run: same on 25 calls |
| collide.c | `hits_create` | 8C08AEF4 | 76 | **diff** | 34% alike; run: same on 25 calls (calls noted, not run) |
| collide.c | `hit_live` | 8C08AF48 | 64 | **diff** | 41% alike; run: same on 25 calls |
| collide.c | `hit_used` | 8C08AF8C | 32 | **near** | differs in a doubled extu; run: same on 25 calls |
| collide.c | `box_fit` | 8C08AFA8 | 120 | **diff** | 5% alike; run: same on 25 calls |
| collide.c | `box_init` | 8C08B00C | 20 | **match** |  |
| cont.c | `game_over_draw` | 8C083B30 | 328 | **diff** | 55% alike; run: same on 25 calls |
| cont.c | `game_over_begin` | 8C083C90 | 264 | **diff** | 71% alike; run: same on 25 calls |
| cont.c | `continue_prompt` | 8C083D94 | 520 | **diff** | 56% alike; run: same on 25 calls; 2 of 241 instructions never run (8C083DB4, 8C083DB6), accepted: the player is 0 or 1 (the two pads): the default of the test "player == 1" (8C083DB4), which only a player 2 would take |
| cont.c | `continue_player_draw` | 8C083FA0 | 268 | **diff** | 66% alike; run: same on 25 calls; 2 of 111 instructions never run (8C083FB8, 8C083FBA), accepted: continue_prompt gives 0, 1 or 2 only: the default of the switch on its result (8C083FB8) |
| cont.c | `continue_player_end` | 8C0840B0 | 72 | **diff** | 50% alike; run: same on 25 calls |
| cont.c | `continue_player_create` | 8C0840F4 | 152 | **diff** | 51% alike; run: same on 25 calls |
| credits.c | `credits_draw` | 8C0D190C | 332 | **diff** | 55% alike; run: same on 25 calls (calls noted, not run) |
| credits.c | `credits_update` | 8C0D1AC4 | 404 | **diff** | 48% alike; run: same on 25 calls (calls noted, not run) |
| credits.c | `ending_bank_load` | 8C0D1C74 | 32 | **diff** | 69% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| credits.c | `mode12_handler` | 8C0D1C94 | 288 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| credits.c | `credits_rows` | 8C114DA0 | 740 | **match** | data |
| debris.c | `debris_burst` | 8C09093C | 116 | **diff** | 90% alike; run: same on 25 calls (calls noted, not run) |
| debris.c | `debris_draw` | 8C090D40 | 200 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| debris.c | `debris_update` | 8C090E04 | 240 | **diff** | 62% alike; run: same on 25 calls |
| debris.c | `debris_create` | 8C090EF4 | 208 | **diff** | 61% alike; run: same on 25 calls (calls noted, not run) |
| debris.c | `debris_create_at` | 8C090FCC | 92 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| debris.c | `obj74_draw` | 8C091028 | 216 | **diff** | 58% alike; run: same on 25 calls (calls noted, not run) |
| demo.c | `demo_start` | 8C08674C | 88 | **diff** | 57% alike; run: same on 25 calls (calls noted, not run) |
| demo.c | `demo_input` | 8C0867A4 | 196 | **diff** | 26% alike; run: same on 25 calls |
| disc.c | `disc_read_start` | 8C07E798 | 152 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| disc.c | `disc_read_busy` | 8C07E830 | 40 | **match** |  |
| disc.c | `disc_read_end` | 8C07E858 | 56 | **match** |  |
| disc.c | `disc_read_cancel` | 8C07E890 | 68 | **match** |  |
| disc.c | `disc_read` | 8C07E8D4 | 132 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| disc.c | `disc_dirs_load` | 8C07E958 | 112 | **match** |  |
| disc.c | `disc_dir_set` | 8C07E9C8 | 24 | **match** |  |
| disc.c | `dataset_clear` | 8C07E9E0 | 96 | **match** |  |
| disc.c | `disc_init` | 8C07EA40 | 44 | **match** |  |
| disc.c | `disc_dir_sizes` | 8C0DDC74 | 40 | **match** | data |
| disc.c | `disc_dir_names` | 8C0DDC9C | 40 | **match** | data |
| disc.c | `disc_dir_bufs` | 8C0DDCC4 | 40 | **match** | data |
| drift.c | `drift_draw` | 8C0C3738 | 584 | **diff** | 45% alike; run: same on 25 calls (calls noted, not run) |
| drift.c | `drift_update` | 8C0C398C | 1592 | **diff** | 46% alike; run: same on 306 calls |
| drift.c | `drift_make` | 8C0C3F8C | 208 | **diff** | 57% alike; run: same on 25 calls |
| drift.c | `drift_launch_step` | 8C0C405C | 436 | **diff** | 62% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0001C the game leaves C0D7527B (-6.72882), ours C0D7527C (-6.72882)) |
| drift.c | `drift_launch` | 8C0C4200 | 192 | **diff** | 68% alike; run: same on 25 calls |
| drop_part.c | `drop_step` | 8C0ADCCC | 284 | **diff** | 74% alike; run: same on 25 calls |
| drop_part.c | `drop_make` | 8C0ADDEC | 104 | **match** |  |
| drop_part.c | `drop_fall` | 8C0ADE54 | 28 | **match** |  |
| drop_rain.c | `drop_rain_update` | 8C0ADE70 | 300 | **diff** | 94% alike; run: same on 25 calls |
| drop_rain.c | `drop_rain_make` | 8C0ADF98 | 140 | **diff** | 33% alike; run: same on 25 calls |
| drop_rain.c | `drop_seq_update` | 8C0AE020 | 148 | **diff** | 64% alike; run: same on 25 calls |
| drop_rain.c | `drop_seq_make` | 8C0AE0B4 | 44 | **match** |  |
| dual_place.c | `dual_place_one` | 8C0A5564 | 252 | **diff** | 47% alike; run: same on 25 calls |
| dual_place.c | `dual_place_all` | 8C0A565C | 260 | **diff** | 38% alike; run: same on 25 calls |
| entry.c | `name_back` | 8C084EE4 | 80 | **diff** | 78% alike; run: same on 25 calls |
| entry.c | `name_next` | 8C084F2C | 100 | **diff** | 82% alike; run: same on 25 calls |
| entry.c | `name_finish` | 8C084F8C | 68 | **diff** | 44% alike; run: same on 25 calls |
| explode_fx.c | `explode_at` | 8C09C814 | 132 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| fade_task.c | `fade_task_update` | 8C09DBF8 | 64 | **match** |  |
| fade_task.c | `fade_task_start` | 8C09DC38 | 56 | **match** |  |
| fade_task.c | `fog_task_update` | 8C09DC70 | 48 | **diff** | 58% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| fade_task.c | `fog_task_start` | 8C09DCA0 | 20 | **match** |  |
| fall_part.c | `fall_step` | 8C0AC7BC | 42 | **diff** | 81% alike; run: same on 25 calls |
| fall_part.c | `fall_make` | 8C0AC7E8 | 76 | **match** |  |
| fall_spark.c | `fall_spark_step` | 8C0BFE28 | 116 | **diff** | 84% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| fall_spark.c | `fall_spark_make` | 8C0BFE98 | 84 | **diff** | 43% alike; run: same on 25 calls |
| falling_b.c | `falling_b_step` | 8C0B1D90 | 60 | **near** | differs in a doubled extu; run: same on 25 calls |
| falling_b.c | `falling_b_make` | 8C0B1DCC | 120 | **diff** | 62% alike; run: same on 25 calls |
| fatal.c | `fatal_msg` | 8C080754 | 60 | **match** |  |
| fig8_arm.c | `fig8_arm_draw` | 8C0CC0C0 | 348 | **diff** | 61% alike; run: same on 25 calls (calls noted, not run) |
| fig8_arm.c | `fig8_arm_update` | 8C0CC214 | 384 | **diff** | 55% alike; run: same on 25 calls |
| fig8_arm_make.c | `fig8_arm_make` | 8C0CC384 | 240 | **diff** | 51% alike; run: same on 25 calls |
| fig8_arms.c | `fig8_arms_step` | 8C0CACF4 | 708 | **diff** | 32% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| fig8_boss.c | `fig8_step` | 8C0C66FC | 504 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| fig8_boss.c | `fig8_end` | 8C0C7E90 | 36 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| fig8_burst.c | `fig8_burst_step` | 8C0CA928 | 1016 | **diff** | 45% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 205 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0060C the game leaves C082C8FF (-4.08704), ours C082C900 (-4.08704)); 2 of 438 instructions never run (8C0CA990, 8C0CA992), accepted: the switch's test for a phase below 0 (8C0CA990, 8C0CA992) never holds: the phase is a byte the game zero-extends |
| fig8_core.c | `fig8_core_draw` | 8C0CAFCC | 600 | **diff** | 48% alike; run: same on 25 calls (calls noted, not run) |
| fig8_core.c | `fig8_core_make` | 8C0CBFF0 | 208 | **diff** | 49% alike; run: same on 25 calls |
| fig8_core_update.c | `fig8_core_update` | 8C0CB290 | 3560 | **diff** | 36% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 1129 calls; 2 of 1504 instructions never run (8C0CB2B0, 8C0CB2B2), accepted: the switch's test for a state below 0 (8C0CB2AC) never holds: the state is a byte the game zero-extends |
| fig8_ctl.c | `fig8_draw` | 8C0C533C | 1436 | **diff** | 43% alike; run: same on 132 calls (calls noted, not run); 2 of 684 instructions never run (8C0C5670, 8C0C5672), accepted: the arms loop is entered with its counter 0 and its bound 4: the first test (8C0C5670, a jump past the loop) never holds |
| fig8_ctl.c | `fig8_ring_step` | 8C0C5E2C | 1612 | **diff** | 37% alike; run: same on 225 calls; 2 of 732 instructions never run (8C0C6024, 8C0C6026), accepted: the seeker loop is entered with its counter 0 and its bound 4: the first test (8C0C6024, a jump past the loop) never holds |
| fig8_fan.c | `fig8_fan_draw` | 8C0C9438 | 360 | **diff** | 48% alike; run: same on 25 calls |
| fig8_fan.c | `fig8_fan_update` | 8C0C95EC | 208 | **diff** | 36% alike; run: same on 25 calls |
| fig8_fan.c | `fig8_fan_before` | 8C0C96BC | 64 | **diff** | 75% alike; run: same on 25 calls |
| fig8_fan.c | `fig8_fan_end` | 8C0C9700 | 48 | **match** |  |
| fig8_fan.c | `fig8_fan_make` | 8C0C9730 | 256 | **diff** | 56% alike; run: same on 25 calls |
| fig8_more.c | `fig8_shape_step` | 8C0C6BAC | 1408 | **diff** | 42% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 255 calls |
| fig8_more.c | `fig8_make` | 8C0C7EB4 | 876 | **diff** | 25% alike; run: same on 15 calls |
| fig8_spark.c | `fig8_spark_draw` | 8C0C983C | 324 | **diff** | 69% alike; run: same on 25 calls (calls noted, not run) |
| fig8_spark.c | `fig8_spark_make` | 8C0C9D24 | 384 | **diff** | 56% alike; run: same on 25 calls |
| fig8_spark_step.c | `fig8_spark_update` | 8C0C9980 | 948 | **diff** | 70% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 357 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00B38 the game leaves C1ADB523 (-21.7134), ours C1ADB522 (-21.7134)) |
| fig8_spins.c | `fig8_spins` | 8C0CB238 | 88 | **diff** | 68% alike; run: same on 25 calls |
| fig8_update.c | `fig8_update` | 8C0C7148 | 3320 | **diff** | 48% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 192 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0129C the game leaves C05FF52C (-3.49934), ours C05FF52B (-3.49934)); 4 of 1534 instructions never run (8C0C7242, 8C0C7244, 8C0C76B6, 8C0C76B8), accepted: the switch's test for a phase below 0 (8C0C723E, 8C0C7242) never holds: the phase is a byte the game zero-extends; the side loop's first test (8C0C76B0, i = 0 below 2: its exit 8C0C76B6) never fails |
| flak.c | `flak_draw` | 8C0A693C | 120 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| flak.c | `flak_place` | 8C0A69B8 | 168 | **diff** | 52% alike; run: same on 25 calls |
| flak.c | `flak_update` | 8C0A6A5C | 256 | **diff** | 76% alike; run: same on 25 calls |
| flak.c | `flak_make` | 8C0A6B54 | 140 | **diff** | 50% alike; run: same on 25 calls |
| flare_fx.c | `flare_draw` | 8C08D908 | 1192 | **diff** | 62% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| flare_fx.c | `flare_update` | 8C08DDC0 | 1264 | **diff** | 64% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run); 139 of 579 instructions never run (8C08DDFA, 8C08DDFC, 8C08DE30, 8C08DE32 ...), accepted: the switch tests the byte state for >= 0 (cmp/pz) after > 5: never false |
| flare_fx.c | `flare_create` | 8C08E2E0 | 452 | **diff** | 63% alike; run: same on 25 calls |
| flash.c | `flash_draw` | 8C08B774 | 228 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| flash.c | `flash_update` | 8C08B864 | 296 | **diff** | 67% alike; run: same on 25 calls |
| flash.c | `flash_create` | 8C08B98C | 320 | **diff** | 54% alike; run: same on 25 calls |
| fog.c | `fog_off` | 8C07CCD4 | 68 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| fog.c | `fog_range` | 8C07CD14 | 16 | **match** |  |
| fog.c | `fog_color` | 8C07CD24 | 32 | **diff** | 56% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| fog.c | `fog_eor` | 8C07CD48 | 88 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| fog.c | `fog_fade_set` | 8C07CD9C | 12 | **match** |  |
| fog_lerp.c | `fog_lerp` | 8C086854 | 232 | **diff** | 14% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8C1E7E30 the game leaves 41102A76 (9.01037), ours 41102A77 (9.01037)) |
| fog_lerp.c | `fog_lerp_update` | 8C08693C | 204 | **diff** | 17% alike; run: same on 25 calls (calls noted, not run) |
| fog_lerp.c | `fog_lerp_create` | 8C086A40 | 212 | **diff** | 28% alike; run: same on 25 calls |
| fog_lerp.c | `fog_fade_to` | 8C086AC8 | 112 | **diff** | 20% alike; run: same on 25 calls |
| follow_fx.c | `follow_draw` | 8C08E4A4 | 112 | **diff** | 86% alike; run: same on 25 calls (calls noted, not run) |
| follow_fx.c | `follow_update` | 8C08E514 | 132 | **match** |  |
| follow_fx.c | `follow_create` | 8C08E598 | 308 | **diff** | 71% alike; run: same on 25 calls; 2 of 130 instructions never run (8C08E638, 8C08E63A), accepted: the switch on kind & 3 tests 0, 1, 2 and 3: the branch after the last test (none) cannot be taken |
| follow_fx.c | `follow_tracks` | 8C0E06F8 | 128 | **match** | data |
| fork.c | `fork_split` | 8C0B37FC | 236 | **diff** | 67% alike; run: same on 25 calls |
| fork.c | `fork_make` | 8C0B3904 | 136 | **diff** | 88% alike; run: same on 25 calls |
| fork.c | `fork_ctl_update` | 8C0B398C | 240 | **diff** | 67% alike; run: same on 25 calls |
| fork.c | `fork_ctl_make` | 8C0B3A78 | 216 | **diff** | 25% alike; run: same on 25 calls |
| fork_step.c | `fork_step` | 8C0B36C4 | 324 | **diff** | 88% alike; run: same on 25 calls |
| fx44.c | `fx44_draw_near` | 8C08C228 | 120 | **diff** | 82% alike; run: same on 25 calls (calls noted, not run) |
| fx44.c | `fx44_draw_z` | 8C08C2A0 | 120 | **diff** | 82% alike; run: same on 25 calls (calls noted, not run) |
| fx44.c | `fx44_draw_here` | 8C08C318 | 84 | **match** |  |
| game.c | `game_init` | 8C078CA0 | 416 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| game.c | `game_exit` | 8C078E48 | 20 | **match** |  |
| game.c | `mode_start` | 8C078E5C | 280 | **diff** | 81% alike; run: same on 25 calls |
| game.c | `pause_update` | 8C078F70 | 176 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| game.c | `game_frame` | 8C079014 | 404 | **match** |  |
| game.c | `mode_frame` | 8C0791A8 | 324 | **match** |  |
| gate.c | `gate_a_draw` | 8C0B1EC0 | 156 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| gate.c | `gate_a_update` | 8C0B1F60 | 40 | **match** |  |
| gate.c | `gate_b_draw` | 8C0B1F88 | 148 | **diff** | 50% alike; run: same on 25 calls (calls noted, not run) |
| gate.c | `gate_b_update` | 8C0B2030 | 40 | **match** |  |
| gate.c | `gate_make` | 8C0B2058 | 52 | **match** |  |
| gd_ci.c | `gdCiExecServer` | 8C02149A | 28 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls |
| gd_ci.c | `gdCiEntryErrFunc` | 8C0214B4 | 28 | **diff** | 43% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetFileSizeEx` | 8C0214C8 | 112 | **diff** | 32% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetFileSize` | 8C021518 | 120 | **diff** | 18% alike; run: same on 25 calls |
| gd_ci.c | `gdCiOpen` | 8C021576 | 176 | **diff** | 25% alike; run: same on 25 calls |
| gd_ci.c | `gdCiClose` | 8C021602 | 48 | **diff** | 17% alike; run: same on 25 calls |
| gd_ci.c | `gdCiSeek` | 8C021620 | 72 | **diff** | 31% alike; run: same on 25 calls |
| gd_ci.c | `gdCiTell` | 8C021652 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| gd_ci.c | `gdCiReqRd` | 8C0216AC | 72 | **diff** | 28% alike; run: same on 25 calls |
| gd_ci.c | `gdCiStopTr` | 8C0216E4 | 28 | **diff** | 43% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetStat` | 8C0216FA | 48 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls |
| gd_ci.c | `gdCiGetSctLen` | 8C02172E | 12 | **diff** | 33% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetNumTr` | 8C021734 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| gd_ci.c | `gdCiChangeDir` | 8C021740 | 84 | **diff** | 21% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetNumFiles` | 8C021774 | 60 | **diff** | 20% alike; run: same on 25 calls |
| gd_ci.c | `gdCiIsExistFile` | 8C0217D8 | 120 | **diff** | 17% alike; run: same on 25 calls |
| gd_ci.c | `gdCiLoadDirInfo` | 8C021836 | 236 | **diff** | 22% alike; run: same on 25 calls |
| gd_ci.c | `gdCiGetMaxByteRate` | 8C0218FC | 12 | **near** | differs in layout; run: same on 25 calls |
| gd_fs.c | `gdFsSeek` | 8C022F66 | 74 | **diff** | 32% alike; run: same on 25 calls |
| gd_fs.c | `gdFsGetNumRd` | 8C0234A8 | 24 | **diff** | 42% alike; run: same on 25 calls |
| gd_fs.c | `gdFsGetErrStat` | 8C0235EC | 28 | **diff** | 36% alike; run: same on 25 calls |
| gd_fs.c | `gdFsReMount` | 8C023736 | 32 | **diff** | 6% alike; computed jump: blocks not compared; run: same on 25 calls |
| gd_fs.c | `gdFsFinish` | 8C02374C | 32 | **diff** | 31% alike; run: same on 25 calls |
| glide_fx.c | `glide_draw` | 8C08D06C | 40 | **diff** | 35% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| glide_fx.c | `glide_update` | 8C08D09C | 260 | **diff** | 43% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00024 the game leaves 439FB247 (319.393), ours 439FB248 (319.393)) |
| glide_fx.c | `glide_create` | 8C08D188 | 164 | **diff** | 84% alike; run: same on 25 calls |
| grow_bolt.c | `grow_bolt_make` | 8C0CA104 | 212 | **diff** | 74% alike; run: same on 25 calls |
| grow_bolt_step.c | `grow_bolt_draw` | 8C0C9EAC | 172 | **diff** | 77% alike; run: same on 25 calls (calls noted, not run) |
| grow_bolt_step.c | `grow_bolt_update` | 8C0C9F54 | 432 | **diff** | 75% alike; run: same on 25 calls |
| gun.c | `gun_draw` | 8C0AFFC8 | 156 | **diff** | 74% alike; run: same on 25 calls (calls noted, not run) |
| gun.c | `gun_update` | 8C0B0068 | 576 | **diff** | 68% alike; run: same on 25 calls (calls noted, not run) |
| gun.c | `gun_make` | 8C0B0298 | 156 | **diff** | 82% alike; run: same on 25 calls (calls noted, not run) |
| hold.c | `hold_part_draw` | 8C0CD2CC | 440 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| hold.c | `hold_draw` | 8C0CD488 | 32 | **match** |  |
| hold.c | `hold_part_step` | 8C0CD4A8 | 372 | **diff** | 41% alike; run: same on 25 calls |
| hold.c | `hold_arrived` | 8C0CD628 | 52 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| hold.c | `hold_part_setup` | 8C0CD7DC | 616 | **diff** | 13% alike; run: same on 25 calls |
| hold.c | `hold_setup_tab` | 8C11472C | 24 | **match** | data |
| hold.c | `hold_setup_rot_tab` | 8C114744 | 24 | **match** | data |
| hold_draw.c | `hold_glow` | 8C0CF2C4 | 292 | **diff** | 42% alike; run: same on 25 calls (calls noted, not run) |
| hold_draw.c | `hold_side_draw` | 8C0CF3E4 | 448 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| hold_draw.c | `hold_sides_draw` | 8C0CF5AC | 32 | **match** |  |
| hold_fx.c | `hold_spin_make` | 8C0CF5CC | 204 | **diff** | 32% alike; run: same on 25 calls (calls noted, not run) |
| hold_fx.c | `hold_burst_wave` | 8C0CF6A0 | 232 | **diff** | 22% alike; run: same on 25 calls |
| hold_init.c | `hold_side_init` | 8C0CF0D8 | 356 | **diff** | 8% alike; run: same on 25 calls |
| hold_init.c | `hold2_goal_tab` | 8C114798 | 24 | **match** | data |
| hold_init.c | `hold2_goal_rot_tab` | 8C1147B0 | 24 | **match** | data |
| hold_side.c | `hold_follow` | 8C0CDA34 | 120 | **diff** | 32% alike; run: same on 25 calls |
| hold_side.c | `hold_stow` | 8C0CDAB0 | 296 | **diff** | 6% alike; run: same on 25 calls |
| hold_side.c | `hold_wave_step` | 8C0CDC54 | 304 | **diff** | 34% alike; run: same on 25 calls |
| hold_side.c | `hold_release` | 8C0CDD90 | 268 | **diff** | 14% alike; run: same on 25 calls |
| hold_side.c | `hold_make` | 8C0CE4FC | 320 | **diff** | 59% alike; run: same on 25 calls |
| hold_side.c | `hold_goal_tab` | 8C11475C | 24 | **match** | data |
| hold_side.c | `hold_goal_rot_tab` | 8C114774 | 24 | **match** | data |
| hold_strip.c | `hold_strip_make` | 8C0CEF98 | 316 | **diff** | 57% alike; run: same on 25 calls |
| hold_strip_update.c | `hold_strip_update` | 8C0CE8F0 | 1716 | **diff** | 39% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 597 calls; 2 of 766 instructions never run (8C0CECC4, 8C0CECC6), accepted: the ribbon is made only with a count of 2 or more, so its point count (twice it, or 32) is never 0: the test before the loop (8C0CECC4) never skips it |
| hold_update.c | `hold_update` | 8C0CDE7C | 1640 | **diff** | 47% alike; computed jump: blocks not compared; run: same on 254 calls; 2 of 757 instructions never run (8C0CDE9E, 8C0CDEA0), accepted: the switch's test for a state below 0 (8C0CDE9E) never holds: the state is a byte the game zero-extends |
| homer.c | `homer_create` | 8C0926D4 | 676 | **diff** | 67% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 12 of 318 instructions never run (8C0927C4, 8C0927C6, 8C0927C8, 8C0927CA ...), accepted: the second `flags & 2` test (8C0927C0) repeats the first, which found it clear: 8C0927C4-8C0927DA never run |
| homer_fire.c | `homer_fire` | 8C0CA344 | 40 | **diff** | 70% alike; run: same on 25 calls |
| homer_fx.c | `homer_draw` | 8C092114 | 424 | **diff** | 60% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: call 2 of the routine: the game njSqrt(0x4510b40d), ours njSqrt(0x4510b40c)) |
| homer_fx.c | `homer_update` | 8C0922C4 | 1040 | **diff** | 59% alike; run: same on 25 calls |
| hop_part.c | `hop_place` | 8C0AF124 | 156 | **diff** | 77% alike; run: same on 25 calls |
| hop_part.c | `hop_step` | 8C0AF1C0 | 180 | **diff** | 38% alike; run: same on 25 calls |
| hop_part.c | `hop_make` | 8C0AF274 | 132 | **diff** | 91% alike; run: same on 25 calls |
| hub.c | `hub_make` | 8C0B54B4 | 92 | **diff** | 59% alike; run: same on 25 calls |
| hud.c | `hud_draw` | 8C085B90 | 1260 | **diff** | 48% alike; run: same on 25 calls |
| hud.c | `hud_update` | 8C0860BC | 1036 | **diff** | 48% alike; run: same on 25 calls |
| hud.c | `hud_create` | 8C08654C | 560 | **diff** | 29% alike; run: same on 25 calls |
| ikmath.c | `vec_to_angles` | 8C079584 | 112 | **diff** | 82% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| ikmath.c | `points_to_angles` | 8C0795F4 | 76 | **match** |  |
| ikmath.c | `point_to_field` | 8C079640 | 84 | **match** |  |
| ikmath.c | `calc_point_rot` | 8C079694 | 36 | **match** |  |
| ikmath.c | `translation_rot` | 8C0796B8 | 40 | **match** |  |
| ikmath.c | `polar_point` | 8C0796E0 | 88 | **match** |  |
| ikmath.c | `screen_out` | 8C079738 | 68 | **match** |  |
| ikmath.c | `calc_screen` | 8C07977C | 52 | **match** |  |
| ikmath.c | `translation_screen` | 8C0797B0 | 56 | **match** |  |
| kill_burst.c | `kill_burst` | 8C090394 | 300 | **diff** | 58% alike; run: same on 25 calls |
| lamp.c | `lamp_draw` | 8C0B5CD8 | 184 | **diff** | 41% alike; run: same on 25 calls (calls noted, not run) |
| lamp_update.c | `lamp_update` | 8C0B5DAC | 364 | **diff** | 74% alike; run: same on 25 calls |
| lamp_update.c | `lamp_make` | 8C0B5F10 | 348 | **diff** | 55% alike; run: same on 25 calls; 1 of 154 instructions never run (8C0B5FF8), accepted: the sprite scale is always the address DAT_8c0f377c, never 0 (the scale 0 branch cannot be reached) |
| layers.c | `strips3_draw` | 8C09E050 | 16 | **match** |  |
| layers.c | `strips3_update` | 8C09E060 | 112 | **diff** | 41% alike; run: same on 25 calls (calls noted, not run) |
| layers.c | `strips3_end` | 8C09E0D8 | 36 | **match** |  |
| layers.c | `strips3_start` | 8C09E0FC | 128 | **diff** | 61% alike; run: same on 25 calls |
| layers.c | `strips3_start_thunk` | 8C09E178 | 12 | **match** |  |
| layers.c | `strip_draw` | 8C09E184 | 48 | **diff** | 58% alike; run: same on 25 calls (calls noted, not run) |
| layers.c | `strip_update` | 8C09E1B4 | 56 | **diff** | 39% alike; run: same on 25 calls (calls noted, not run) |
| layers.c | `strip_end` | 8C09E1F8 | 12 | **match** |  |
| layers.c | `strip_start` | 8C09E204 | 72 | **diff** | 61% alike; run: same on 25 calls |
| layers.c | `tiles_draw` | 8C09E250 | 268 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| layers.c | `tiles_update` | 8C09E378 | 40 | **diff** | 85% alike; run: same on 25 calls (calls noted, not run) |
| layers.c | `tiles_start` | 8C09E3A0 | 24 | **match** |  |
| layers.c | `layers_start` | 8C09E7B8 | 28 | **match** |  |
| layers.c | `horizon_draw` | 8C09E7D4 | 344 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| lbeam.c | `lbeam_probe_draw` | 8C092994 | 144 | **diff** | 81% alike; run: same on 25 calls |
| lbeam.c | `lbeam_probe_update` | 8C092A20 | 648 | **diff** | 69% alike; run: same on 25 calls |
| lbeam.c | `lbeam_probe_create` | 8C092C98 | 140 | **match** |  |
| lbeam.c | `lbeam_reach` | 8C092D24 | 320 | **diff** | 61% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 2 of 133 instructions never run (8C092E0C, 8C092E0E), accepted: the step is always positive: 8C092E0C and 8C092E0E (the -step of the absolute value) never run |
| lbeam.c | `lbeam_reach_none` | 8C092E58 | 4 | **match** |  |
| lbeam.c | `lbeam_draw` | 8C092E5C | 1936 | **diff** | 41% alike; run: same on 25 calls |
| lbeam.c | `lbeam_update` | 8C0935E4 | 1012 | **diff** | 49% alike; run: same on 25 calls |
| light.c | `light_view` | 8C07CDA8 | 160 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| light.c | `light_matrices` | 8C07CE50 | 96 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| light.c | `light_frame` | 8C07CEBC | 412 | **diff** | 66% alike; run: same on 25 calls (calls noted, not run) |
| light.c | `light_init` | 8C07D054 | 96 | **match** |  |
| light.c | `light_count_reset` | 8C07D0B4 | 12 | **match** |  |
| light.c | `light_add` | 8C07D0C0 | 232 | **diff** | 66% alike; run: same on 25 calls (calls noted, not run) |
| light.c | `light_point` | 8C07D194 | 216 | **match** |  |
| light.c | `light_point_off` | 8C07D26C | 52 | **match** |  |
| light.c | `light_lerp` | 8C07D2A0 | 376 | **diff** | 20% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8C175444 the game leaves 3F707223 (0.939242), ours 3F707222 (0.939242)) |
| light.c | `light_fade_update` | 8C07D3D8 | 200 | **diff** | 75% alike; run: same on 25 calls |
| light.c | `light_fade_start` | 8C07D4A0 | 192 | **match** |  |
| light.c | `light_fade_to` | 8C07D560 | 184 | **match** |  |
| light.c | `light_axis` | 8C0DDC58 | 12 | **match** | data |
| loader.c | `bank_load_model` | 8C07EA6C | 1102 | **diff** | 59% alike; run: same on 25 calls; 14 of 525 instructions never run (8C07EBD0, 8C07EBD2, 8C07EBEA, 8C07EBEC ...), accepted: the exits of nuReadBinary's tag compare tree for a tag none of its own answers is: it only gives back the tags the switch lists (and NCAM, which the switch has no case for), each matched on its own leaf, so these 7 branches (14 instructions with their delay slots) cannot run |
| loader.c | `bank_load_sprite` | 8C07EF20 | 240 | **diff** | 91% alike; run: same on 25 calls |
| loader.c | `bank_load_step` | 8C07F010 | 672 | **diff** | 72% alike; computed jump: blocks not compared; run: same on 25 calls; 8 of 295 instructions never run (8C07F0A4, 8C07F0A6, 8C07F0E2, 8C07F0E4 ...), accepted: the entry's kind is kind & 0xF, never negative, so the test for a negative kind after the unsigned one (cmp/pz) is always passed |
| loader.c | `bank_load_task` | 8C07F2C4 | 56 | **match** |  |
| loader.c | `bank_load_cancel` | 8C07F2FC | 72 | **near** | differs in a doubled extu; run: same on 25 calls |
| loader.c | `bank_load` | 8C07F340 | 754 | **diff** | 53% alike; run: same on 25 calls |
| loader.c | `bank_load_now` | 8C07F640 | 24 | **match** |  |
| loader.c | `bank_load_now_cb` | 8C07F658 | 24 | **match** |  |
| loader.c | `bank_load_bg` | 8C07F670 | 24 | **match** |  |
| loader.c | `bank_load_ex` | 8C07F688 | 32 | **match** |  |
| loader.c | `bank_state` | 8C07F6A8 | 20 | **match** |  |
| loader.c | `bank_free` | 8C07F6BC | 288 | **match** |  |
| loop_wrap.c | `loop_wrap_step` | 8C0C5058 | 68 | **match** |  |
| main.c | `main` | 8C078374 | 748 | **diff** | 53% alike; run: same on 25 calls |
| main.c | `snd_load_driver` | 8C07867C | 116 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| main.c | `snd_finish` | 8C0786F0 | 80 | **match** |  |
| main.c | `jvs_read` | 8C078740 | 424 | **diff** | 16% alike; run: same on 25 calls |
| main.c | `pad_read` | 8C0788F4 | 208 | **diff** | 55% alike; run: same on 25 calls |
| main.c | `sw_edges_q` | 8C0789C0 | 208 | **diff** | 33% alike; run: same on 25 calls |
| mark.c | `mark_draw` | 8C0CCFE4 | 216 | **diff** | 43% alike; run: same on 25 calls (calls noted, not run) |
| mark.c | `mark_update` | 8C0CD0D4 | 144 | **diff** | 65% alike; run: same on 25 calls |
| mark.c | `mark_make` | 8C0CD168 | 40 | **match** |  |
| mode03.c | `mode03_draw` | 8C0D0504 | 68 | **diff** | 74% alike; run: same on 25 calls |
| mode03.c | `mode03_update` | 8C0D0548 | 176 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| mode03.c | `mode03_handler` | 8C0D0600 | 92 | **diff** | 76% alike; run: same on 25 calls |
| mode04.c | `mode04_handler` | 8C0D3CFC | 516 | **diff** | 34% alike; run: same on 25 calls |
| mode11.c | `stage_fade_out` | 8C0D4120 | 60 | **diff** | 53% alike; run: same on 25 calls (calls noted, not run) |
| mode11.c | `stage_snd_stop` | 8C0D4450 | 48 | **diff** | 71% alike; run: same on 25 calls (calls noted, not run) |
| mode11.c | `mode11_handler` | 8C0D4480 | 164 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| mode11_env.c | `mode11_env` | 8C0D4160 | 268 | **diff** | 16% alike; run: same on 25 calls (calls noted, not run) |
| mode11_events.c | `mode11_events` | 8C0D5114 | 16 | **match** |  |
| mode_end.c | `ending_logo_draw` | 8C0D1760 | 28 | **diff** | 29% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| mode_end.c | `ending_update` | 8C0D1784 | 320 | **diff** | 18% alike; run: same on 25 calls (calls noted, not run) |
| mode_end.c | `ending_end` | 8C0D1A5C | 104 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| mode_end.c | `ending_logo_pos` | 8C115084 | 20 | **match** | data |
| mode_sel.c | `mode_sel_pick` | 8C0D0DD8 | 36 | **diff** | 61% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| mode_sel.c | `mode_sel_cursor` | 8C0D0DFC | 136 | **diff** | 66% alike; run: same on 25 calls (calls noted, not run) |
| mode_sel.c | `mode_sel_bank` | 8C0D1568 | 24 | **diff** | 58% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| mode_sel.c | `mode05_modesel` | 8C0D1580 | 248 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| mode_sel.c | `mode_sel_snd` | 8C114D80 | 6 | **match** | data |
| mode_sel_draw.c | `mode_sel_draw` | 8C0D0914 | 1056 | **diff** | 25% alike; run: same on 109 calls; 6 of 543 instructions never run (8C0D0A2C, 8C0D0A2E, 8C0D0B38, 8C0D0B3A ...), accepted: the option loop runs for 2 options, or 3 when the layout flag is set: its count is never 0 or below (8C0D0A2C), and an option past the second in the two-option layout (8C0D0B38) or past the third (8C0D0BA6) is never drawn |
| mode_sel_draw.c | `mode_sel_pos` | 8C114CA8 | 216 | **match** | data |
| mode_sel_draw.c | `s_2d` | 8C114D88 | 4 | **match** | data |
| mode_sel_update.c | `mode_sel_update` | 8C0D0E88 | 1800 | **diff** | 68% alike; computed jump: blocks not compared; run: same on 1521 calls; 8 of 769 instructions never run (8C0D0EAA, 8C0D0EAC, 8C0D1334, 8C0D1336 ...), accepted: the compare of the state with 0 (8C0D0EA6: the state is an unsigned halfword, already compared above 9) never fails; and after a forward press of the two-option layout the cursor is 1 (it was 0, or already not 0), so the sound 0x104 of a cursor at 0 (8C0D1334 for the first player, 8C0D1428 for the second) never plays |
| model.c | `cnk_strips_open` | 8C07A8B0 | 108 | **diff** | 56% alike; run: same on 25 calls |
| model.c | `cnk_strips_scroll` | 8C07A914 | 100 | **diff** | 56% alike; run: same on 25 calls |
| model.c | `cnk_strips_close` | 8C07A978 | 12 | **match** |  |
| model.c | `draw_fog` | 8C07A984 | 120 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| model.c | `model_begin` | 8C07A9FC | 284 | **diff** | 46% alike; run: same on 25 calls; 4 of 125 instructions never run (8C07AA8C, 8C07AA8E, 8C07AA90, 8C07AA92), accepted: the game compares (flags >> 24) & 3, at most 3, with 0x03000000: never true |
| model.c | `model_draw` | 8C07AB1C | 104 | **diff** | 87% alike; run: same on 25 calls |
| model.c | `model_nodes_count` | 8C07AB84 | 48 | **match** |  |
| model.c | `model_nodes_build` | 8C07ABB4 | 176 | **diff** | 92% alike; run: same on 25 calls |
| model.c | `model_nodes_open` | 8C07AC60 | 124 | **near** | differs in a doubled extu; run: same on 25 calls |
| model.c | `model_nodes_close` | 8C07ACD8 | 12 | **match** |  |
| model.c | `model_nodes_walk` | 8C07ACE4 | 152 | **match** |  |
| model.c | `model_draw_nodes` | 8C07AD7C | 120 | **near** | differs in order; run: same on 25 calls |
| model.c | `model_nodes_walk_motion` | 8C07ADF4 | 124 | **match** |  |
| model.c | `model_draw_nodes_motion` | 8C07AE70 | 168 | **near** | differs in order; run: same on 25 calls |
| model.c | `model_draw_motion` | 8C07AF18 | 152 | **near** | differs in order; run: same on 25 calls |
| model.c | `draw_material_a` | 8C0DD9A0 | 16 | **match** | data |
| model.c | `draw_material_b` | 8C0DD9B0 | 16 | **match** | data |
| model.c | `model_draw_object` | 8C0DDA1C | 16 | **match** | data |
| model.c | `model_draw_model` | 8C0DDA2C | 16 | **match** | data |
| model.c | `model_draw_motion_fn` | 8C0DDA3C | 16 | **match** | data |
| motion.c | `motion_last` | 8C07CC20 | 68 | **match** |  |
| motion.c | `motion_step` | 8C07CC64 | 112 | **match** |  |
| nj_3d_atan.c | `app_atans` | 8C0756E0 | 76 | **diff** | 8% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: returns -0.4715633690357208, ours -0.47156333923339844) |
| nj_3d_atan.c | `in_atans` | 8C076410 | 488 | **diff** | 14% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 4 of 202 instructions never run (8C07650E, 8C076510, 8C076512, 8C076514), accepted: the reduced argument r is below 1, so its quotient by 1/8 is 0 to 7: the test for 8 (8C07650E, 8C076510) and the branch for other quotients (8C076512, 8C076514) are never taken |
| nj_3d_atan.c | `in_atan2s` | 8C0765F4 | 92 | **diff** | 30% alike; run: same on 25 calls |
| nj_3d_atan.c | `atan2f` | 8C077FC0 | 80 | **diff** | 40% alike; run: same on 25 calls; 3 of 29 instructions never run (8C077FEA, 8C077FEC, 8C077FEE), accepted: in_atan2s gives a finite value (pi at most) or a NaN, never an infinity: c_errno 0x44C is never set (8C077FEA to 8C077FEE) |
| nj_3d_collide.c | `njCollisionCheckSS` | 8C055338 | 64 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_3d_fog.c | `njFogEnable` | 8C0575BC | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_fog.c | `njSetFogColor` | 8C0575D8 | 12 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_fog.c | `njSetFogTable` | 8C057632 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_fog.c | `njGenerateFogTable3` | 8C057650 | 364 | **diff** | 19% alike; run: same on 25 calls |
| nj_3d_libm.c | `frexpf` | 8C074DF4 | 116 | **diff** | 22% alike; run: same on 25 calls |
| nj_3d_libm.c | `in_fmods` | 8C07664C | 316 | **diff** | 11% alike; run: same on 25 calls |
| nj_3d_libm.c | `in_ldexps` | 8C076740 | 188 | **diff** | 15% alike; run: same on 25 calls |
| nj_3d_light.c | `njCnkSetEasyMultiLightPoint` | 8C03DA0C | 76 | **diff** | 8% alike; run: same on 25 calls |
| nj_3d_light.c | `njCnkSetEasyMultiLightRange` | 8C03DA3E | 32 | **diff** | 25% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_3d_light.c | `njCnkSetSimpleMultiLightPoint` | 8C043DD4 | 76 | **diff** | 8% alike; run: same on 25 calls |
| nj_3d_light.c | `njCnkSetSimpleMultiLightRange` | 8C043E06 | 32 | **diff** | 25% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_3d_motion.c | `njCnkEasyDrawMotionLink` | 8C0439B8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_motion.c | `njCnkEasyMultiDrawMotionLink` | 8C0439C8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_motion.c | `njCnkSimpleDrawMotionLink` | 8C0439D8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_motion.c | `njCnkSimpleMultiDrawMotionLink` | 8C0439E8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_3d_vec.c | `njCalcPoint` | 8C03C588 | 250 | **diff** | 5% alike; run: same on 25 calls |
| nj_3d_vec.c | `njCalcVector` | 8C03C664 | 236 | **diff** | 4% alike; run: same on 25 calls |
| nj_3d_vec.c | `njGetTranslation` | 8C0577A8 | 60 | **diff** | 7% alike; run: same on 25 calls |
| nj_3d_view.c | `njControl3D` | 8C055B60 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_3d_view.c | `njSetPerspective` | 8C05ACC0 | 104 | **diff** | 13% alike; run: same on 25 calls |
| nj_3d_view.c | `njTan` | 8C05C1A8 | 30 | **diff** | 27% alike; run: same on 25 calls |
| nj_calc_line.c | `njCalcLine2D` | 8C055DEC | 208 | **diff** | 8% alike; run: same on 25 calls |
| nj_calc_line.c | `njCalcPoint3DLine` | 8C055F2C | 224 | **diff** | 7% alike; run: same on 25 calls |
| nj_calc_line.c | `njCalcLine3D` | 8C055FA4 | 228 | **diff** | 9% alike; run: same on 25 calls |
| nj_calc_line.c | `njCalcLine3DClip` | 8C056060 | 76 | **diff** | 11% alike; run: same on 25 calls |
| nj_calc_line.c | `njCalcLine3DNearClip` | 8C056130 | 376 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00014 the game leaves 448C10E3 (1120.53), ours 448C10E4 (1120.53)) |
| nj_camera.c | `njRotateZCameraEx` | 8C03C908 | 284 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CDF0000 the game leaves 41CAC260 (25.3449), ours 41CAC261 (25.3449)) |
| nj_camera.c | `njCameraExLookAt` | 8C03CB76 | 308 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CDF0000 the game leaves C2001C04 (-32.0274), ours C2001C08 (-32.0274)) |
| nj_cnk_clip.c | `njCnkModelClip` | 8C0416CC | 224 | **diff** | 8% alike; run: same on 25 calls |
| nj_cnk_easy_bump.c | `njCnkEasyTextureBump` | 8C03FF74 | 708 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_easy_bump.c | `njCnkEasyTextureBumpClip` | 8C040288 | 1236 | **diff** | 9% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_easy_vnnf.c | `njCnkEasyVertexVNNF` | 8C0415BC | 676 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0008C the game leaves C30EC127 (-142.755), ours C30EC125 (-142.754)) |
| nj_cnk_easyclip.c | `njCnkEasyPolygonClip` | 8C03F728 | 444 | **diff** | 17% alike; run: same on 60 calls |
| nj_cnk_easyclip.c | `njCnkEasyTextureClip` | 8C040A5C | 804 | **diff** | 11% alike; run: same on 60 calls |
| nj_cnk_material.c | `njCnkSetMaterial` | 8C0439F8 | 592 | **diff** | 9% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 56 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00040 the game leaves 3F879F11 (1.05954), ours 3F879F12 (1.05954)) |
| nj_cnk_mplist.c | `njCnkEasyMultiPlist` | 8C041D60 | 956 | **diff** | 10% alike; run: same on 240 calls |
| nj_cnk_mplist.c | `njCnkEasyMultiDrawModel` | 8C042332 | 180 | **diff** | 30% alike; computed jump: blocks not compared; run: same on 60 calls |
| nj_cnk_mpoly.c | `njCnkEasyMultiPolygon` | 8C03DAEC | 576 | **diff** | 7% alike; run: same on 40 calls |
| nj_cnk_mpoly.c | `njCnkEasyMultiPolygonClip` | 8C03DC08 | 1052 | **diff** | 4% alike; run: same on 80 calls |
| nj_cnk_mpoly.c | `njCnkEasyMultiPolygonNearClip` | 8C03DE04 | 1672 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00068 the game leaves 43492EED (201.183), ours 43492EEF (201.183)) |
| nj_cnk_mtex.c | `njCnkEasyMultiTexture` | 8C03E334 | 712 | **diff** | 5% alike; run: same on 40 calls |
| nj_cnk_mtex.c | `njCnkEasyMultiTextureClip` | 8C03E4B4 | 1684 | **diff** | 2% alike; run: same on 80 calls |
| nj_cnk_mtex.c | `njCnkEasyMultiTextureNearClip` | 8C03E734 | 2620 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00068 the game leaves 4200C500 (32.1924), ours 4200C4E0 (32.1923)) |
| nj_cnk_mvertex.c | `njCnkEasyMultiVertexVN` | 8C03ED0C | 888 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00084 the game leaves 449A8164 (1236.04), ours 449A8163 (1236.04)) |
| nj_cnk_mvertex.c | `njCnkEasyMultiVertexVND8` | 8C03EE38 | 1008 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves C22F12AB (-43.7682), ours C22F12A8 (-43.7682)) |
| nj_cnk_mvertex.c | `njCnkEasyMultiVertexVND8DepthQueue` | 8C03EFA4 | 1056 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00044 the game leaves 43A93AF3 (338.461), ours 43A93AF4 (338.461)) |
| nj_cnk_mvertex.c | `njCnkEasyMultiVertexVNDepthQueue` | 8C03F140 | 956 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00048 the game leaves 43DD685F (442.815), ours 43DD685E (442.815)) |
| nj_cnk_mvlist.c | `njCnkEasyMultiVlist` | 8C0421D6 | 428 | **diff** | 16% alike; computed jump: blocks not compared; run: same on 50 calls (calls noted, not run) |
| nj_cnk_mvnnf.c | `njCnkEasyMultiVertexVNNF` | 8C03F29C | 1128 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00078 the game leaves 44370226 (732.034), ours 44370225 (732.034)) |
| nj_cnk_mvnnf.c | `njCnkEasyMultiVertexVNNFDepthQueue` | 8C03F460 | 1172 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00058 the game leaves C3FB9884 (-503.192), ours C3FB9883 (-503.191)) |
| nj_cnk_nearclip.c | `njCnkEasyPolygonNearClip` | 8C03F8EC | 1312 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00044 the game leaves C1CDC810 (-25.7227), ours C1CDC820 (-25.7227)); 38 of 652 instructions never run (8C03FBE6, 8C03FBE8, 8C03FBEA, 8C03FBFE ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_nearclip.c | `njCnkEasyTextureNearClip` | 8C040C80 | 1784 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00084 the game leaves C306DBC0 (-134.858), ours C306DBBC (-134.858)); 38 of 696 instructions never run (8C040FAE, 8C040FB0, 8C040FB2, 8C040FC6 ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_object.c | `njCnkEasyDrawObject` | 8C041D2E | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_object.c | `njCnkEasyMultiDrawObject` | 8C0423E8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_object.c | `njCnkSetRotate` | 8C0551F4 | 140 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_object.c | `njCnkTransformObject` | 8C055214 | 332 | **diff** | 26% alike; run: same on 25 calls |
| nj_cnk_plist.c | `njCnkEasyPlist` | 8C041768 | 1018 | **diff** | 11% alike; run: same on 160 calls |
| nj_cnk_plist.c | `njCnkEasyDrawModel` | 8C041CD2 | 136 | **diff** | 43% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_cnk_plist.c | `nj_cnk_easy_diffuse` | 8C0D8380 | 16 | **match** | data |
| nj_cnk_plist.c | `nj_cnk_easy_specular` | 8C0D8390 | 16 | **match** | data |
| nj_cnk_simple_bump.c | `njCnkSimpleTextureBump` | 8C04DC64 | 1436 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_bump.c | `njCnkSimpleTextureBumpClip` | 8C04E02C | 1500 | **diff** | 9% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls |
| nj_cnk_simple_draw.c | `njCnkSimpleDrawModel` | 8C042CDA | 116 | **diff** | 31% alike; run: same on 25 calls (calls noted, not run) |
| nj_cnk_simple_draw.c | `njCnkSimpleDrawObject` | 8C042D30 | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_simple_draw.c | `njCnkSimpleMultiDrawModel` | 8C0438F2 | 180 | **diff** | 30% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_simple_draw.c | `njCnkSimpleMultiDrawObject` | 8C0439A8 | 16 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_simple_list.c | `njCnkSimplePlist` | 8C042424 | 2182 | **diff** | 8% alike; run: same on 400 calls |
| nj_cnk_simple_list.c | `njCnkSimpleVlist` | 8C042BB6 | 308 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_cnk_simple_mlist.c | `njCnkSimpleMultiPlist` | 8C042D6C | 1396 | **diff** | 9% alike; run: same on 240 calls |
| nj_cnk_simple_mlist.c | `njCnkSimpleMultiVlist` | 8C043792 | 428 | **diff** | 19% alike; computed jump: blocks not compared; run: same on 50 calls (calls noted, not run) |
| nj_cnk_simple_mnclip.c | `njCnkSimpleMultiPolygonNearClip` | 8C045518 | 1208 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000D4 the game leaves 3C687203 (0.0141873), ours 3C687204 (0.0141873)) |
| nj_cnk_simple_mnclip.c | `njCnkSimpleMultiTextureDiffEnvNearClip` | 8C046F24 | 2012 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000E0 the game leaves BBB675B2 (-0.00556823), ours BBB675BF (-0.00556824)) |
| nj_cnk_simple_mnclip.c | `njCnkSimpleMultiTextureDiffNearClip` | 8C0474A8 | 2044 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0012C the game leaves BE4719A4 (-0.194434), ours BE4719A3 (-0.194434)); 114 of 642 instructions never run (8C0477B2, 8C0477B4, 8C0477B6, 8C0477B8 ...), accepted: the flat-model branch (8C0477B2-8C0478A0) runs only with the flat flag set, and those calls leave the game's stack junk in the first two vertices' colour words (left out, see the module) |
| nj_cnk_simple_mnclip.c | `njCnkSimpleMultiTextureEnvNearClip` | 8C048368 | 1904 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00144 the game leaves 4676AF32 (15787.8), ours 4676AF31 (15787.8)) |
| nj_cnk_simple_mnclip.c | `njCnkSimpleMultiTextureNearClip` | 8C048864 | 1940 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000C4 the game leaves 46630770 (14529.9), ours 46630772 (14529.9)); 98 of 611 instructions never run (8C048B46, 8C048B48, 8C048B4A, 8C048B4C ...), accepted: the flat-model branch (8C048B46-8C048C08) runs only with the flat flag set, and those calls leave the game's stack junk in the first two vertices' colour words (left out, see the module) |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygon` | 8C043EB4 | 948 | **diff** | 3% alike; run: same on 40 calls |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonClip` | 8C044090 | 1352 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00278 the game leaves BB96A168 (-0.00459688), ours BB96A170 (-0.00459688)) |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonDiffEnv` | 8C0443E4 | 1284 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00244 the game leaves 3F75E0AB (0.960459), ours 3F75E0AC (0.960459)) |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonDiffEnvClip` | 8C044764 | 1740 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00268 the game leaves 3F7E03D6 (0.992246), ours 3F7E03D7 (0.992246)) |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonEnv` | 8C044BB4 | 1264 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 40 calls |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonEnvNoScroll` | 8C044EDC | 1224 | **diff** | 2% alike; run: same on 40 calls |
| nj_cnk_simple_mpoly.c | `njCnkSimpleMultiPolygonEnvClip` | 8C045114 | 1584 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: returns 0x8cd00640, ours 0x8cd00700) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTexture` | 8C0458BC | 1356 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureClip` | 8C045B20 | 1712 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: returns 0x8cd003a0, ours 0x8cd005a0) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureDiff` | 8C045F4C | 1576 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD002A8 the game leaves 3E1461EB (0.144905), ours 3E1461EA (0.144905)) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureDiffClip` | 8C0462CC | 1872 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00288 the game leaves BDA88B45 (-0.0822969), ours BDA88B46 (-0.0822969)) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureDiffEnv` | 8C046744 | 1332 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD002E8 the game leaves BD010E1D (-0.0315076), ours BD010E20 (-0.0315076)) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureDiffEnvClip` | 8C046AC4 | 1840 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00384 the game leaves BDD19C82 (-0.102349), ours BDD19C80 (-0.102349)) |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureEnv` | 8C0479E8 | 1308 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureEnvNoScroll` | 8C047D18 | 1276 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_mtex.c | `njCnkSimpleMultiTextureEnvClip` | 8C047F54 | 1680 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVN` | 8C048D5C | 1108 | **diff** | 1% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000E4 the game leaves C42805AE (-672.089), ours C42805AF (-672.089)) |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVND8` | 8C048EA4 | 1204 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00104 the game leaves 41098A02 (8.59619), ours 41098A00 (8.59619)) |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVND8DepthQueue` | 8C049030 | 1252 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00084 the game leaves 4397DC29 (303.72), ours 4397DC28 (303.72)) |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVNDepthQueue` | 8C0491F0 | 1156 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00084 the game leaves 4126DD0F (10.429), ours 4126DD10 (10.429)) |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVNNF` | 8C04936C | 1224 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves C7958114 (-76546.2), ours C7958115 (-76546.2)) |
| nj_cnk_simple_mvertex.c | `njCnkSimpleMultiVertexVNNFDepthQueue` | 8C049548 | 1268 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 80 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0007C the game leaves 41FB26C3 (31.3939), ours 41FB26C4 (31.3939)) |
| nj_cnk_simple_nclip.c | `njCnkSimplePolygonD8DbNearClip` | 8C04A1A0 | 1380 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves 441CFCEF (627.952), ours 441CFCF0 (627.952)); 34 of 494 instructions never run (8C04A366, 8C04A368, 8C04A36A, 8C04A37E ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_nclip.c | `njCnkSimplePolygonD8NearClip` | 8C04AE54 | 1500 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00068 the game leaves 449979D4 (1227.81), ours 449979D3 (1227.81)); 34 of 535 instructions never run (8C04B06A, 8C04B06C, 8C04B06E, 8C04B082 ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_nclip.c | `njCnkSimplePolygonDbNearClip` | 8C04B888 | 1264 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves C319DB5B (-153.857), ours C319DB5C (-153.857)) |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureD8DbNearClip` | 8C04F398 | 1632 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00074 the game leaves 3ECDB11B (0.401742), ours 3ECDB11C (0.401742)); 73 of 766 instructions never run (8C04F5C2, 8C04F5C4, 8C04F5C6, 8C04F5DA ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureD8NearClip` | 8C0511CC | 1752 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000A4 the game leaves 420DCC74 (35.4497), ours 420DCC70 (35.4496)); 72 of 802 instructions never run (8C05144E, 8C051450, 8C051452, 8C051466 ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureDbNearClip` | 8C051EC8 | 1588 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000A4 the game leaves 442FB652 (702.849), ours 442FB653 (702.849)) |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureEnvDbNearClip` | 8C053E04 | 1528 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves 43964DAF (300.607), ours 43964DAE (300.607)) |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureEnvNearClip` | 8C0542C8 | 1868 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00068 the game leaves C30E0FB6 (-142.061), ours C30E0FB8 (-142.061)) |
| nj_cnk_simple_nclip.c | `njCnkSimpleTextureNearClip` | 8C054844 | 1904 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves 43A43C6E (328.472), ours 43A43C6F (328.472)) |
| nj_cnk_simple_pd8.c | `njCnkSimplePolygonD8Clip` | 8C049CA8 | 692 | **diff** | 10% alike; run: same on 25 calls |
| nj_cnk_simple_pdb.c | `njCnkSimplePolygonDb` | 8C04B2A8 | 1364 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_simple_pdb.c | `njCnkSimplePolygonDbClip` | 8C04B534 | 1760 | **diff** | 2% alike; run: same on 80 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonD8Env` | 8C04A5A4 | 840 | **diff** | 9% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 40 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonD8EnvClip` | 8C04A7C4 | 900 | **diff** | 10% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonD8EnvDbClip` | 8C04ABF0 | 836 | **diff** | 10% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnv` | 8C04BBE4 | 1104 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 40 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvNoScroll` | 8C04BE48 | 1008 | **diff** | 4% alike; run: same on 40 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvClip` | 8C04C034 | 1164 | **diff** | 8% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvClipNoScroll` | 8C04C340 | 1052 | **diff** | 3% alike; run: same on 60 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvDb` | 8C04C5AC | 1100 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 40 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvDbNoScroll` | 8C04C930 | 1004 | **diff** | 4% alike; run: same on 40 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvDbClip` | 8C04CBF4 | 1148 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 200 calls |
| nj_cnk_simple_penv.c | `njCnkSimplePolygonEnvDbClipNoScroll` | 8C04D294 | 1052 | **diff** | 2% alike; run: same on 60 calls |
| nj_cnk_simple_pnc.c | `njCnkSimplePolygonNearClip` | 8C04D638 | 1660 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00068 the game leaves 43D9D66A (435.675), ours 43D9D66B (435.675)) |
| nj_cnk_simple_poly.c | `njCnkSimplePolygon` | 8C049754 | 768 | **diff** | 7% alike; run: same on 25 calls |
| nj_cnk_simple_poly.c | `njCnkSimplePolygonClip` | 8C049904 | 852 | **diff** | 4% alike; run: same on 25 calls |
| nj_cnk_simple_poly.c | `njCnkSimplePolygonD8` | 8C049B18 | 584 | **diff** | 4% alike; run: same on 25 calls |
| nj_cnk_simple_poly.c | `njCnkSimplePolygonD8Db` | 8C049ED4 | 240 | **diff** | 19% alike; run: same on 25 calls |
| nj_cnk_simple_poly.c | `njCnkSimplePolygonD8DbClip` | 8C049FD0 | 560 | **diff** | 14% alike; run: same on 25 calls |
| nj_cnk_simple_poly.c | `njCnkSimplePolygonD8EnvDb` | 8C04AA80 | 296 | **diff** | 7% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_td8e.c | `njCnkSimpleTextureD8Env` | 8C04F9C8 | 868 | **diff** | 8% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_td8e.c | `njCnkSimpleTextureD8EnvPlain` | 8C04FC04 | 832 | **diff** | 4% alike; run: same on 25 calls |
| nj_cnk_simple_td8e_clip.c | `njCnkSimpleTextureD8EnvClip` | 8C04FDD8 | 976 | **diff** | 10% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_cnk_simple_td8e_clip.c | `njCnkSimpleTextureD8EnvDbClip` | 8C050218 | 872 | **diff** | 12% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_cnk_simple_td8e_db.c | `njCnkSimpleTextureD8EnvDb` | 8C0500A4 | 696 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_td8e_near.c | `njCnkSimpleTextureD8EnvDbNearClip` | 8C05048C | 1336 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000A4 the game leaves 43919E55 (291.237), ours 43919E56 (291.237)); 73 of 795 instructions never run (8C050702, 8C050704, 8C050706, 8C05071A ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_td8e_near.c | `njCnkSimpleTextureD8EnvNearClip` | 8C050B04 | 1464 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 160 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves C34818A5 (-200.096), ours C34818A7 (-200.096)); 73 of 836 instructions never run (8C050DCA, 8C050DCC, 8C050DCE, 8C050DE2 ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments of the colour bytes (adding 2^32 when the float of a byte is negative, subtracting it when the interpolated value is past 2^31): the bytes are extu.b results, 0 to 255, and the interpolated ones lie between two of them, so neither can apply |
| nj_cnk_simple_teenv.c | `njCnkSimpleTextureEnv` | 8C052358 | 1060 | **diff** | 9% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_teenv.c | `njCnkSimpleTextureEnvNoScroll` | 8C0525C4 | 1008 | **diff** | 4% alike; run: same on 25 calls |
| nj_cnk_simple_teenvclip.c | `njCnkSimpleTextureEnvClip` | 8C0527BC | 1176 | **diff** | 6% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_teenvclip.c | `njCnkSimpleTextureEnvClipNoScroll` | 8C052AD8 | 1112 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_teenvdb.c | `njCnkSimpleTextureEnvDb` | 8C052D48 | 1944 | **diff** | 5% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_teenvdb.c | `njCnkSimpleTextureEnvDbNoScroll` | 8C0530DC | 1892 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_simple_teenvdbclip.c | `njCnkSimpleTextureEnvDbClip` | 8C0533A8 | 2476 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_cnk_simple_teenvdbclip.c | `njCnkSimpleTextureEnvDbClipNoScroll` | 8C053A5C | 2412 | **diff** | 1% alike; run: same on 25 calls |
| nj_cnk_simple_tex.c | `njCnkSimpleTexture` | 8C04DA6C | 1056 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_tex.c | `njCnkSimpleTextureD8` | 8C04EB20 | 840 | **diff** | 5% alike; run: same on 25 calls |
| nj_cnk_simple_tex.c | `njCnkSimpleTextureD8Db` | 8C04EFC8 | 292 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_simple_tex.c | `njCnkSimpleTextureDb` | 8C05183C | 1808 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_simple_texclip.c | `njCnkSimpleTextureClip` | 8C04E89C | 1192 | **diff** | 2% alike; run: same on 60 calls |
| nj_cnk_simple_texclip.c | `njCnkSimpleTextureD8Clip` | 8C04ECE0 | 992 | **diff** | 10% alike; run: same on 60 calls |
| nj_cnk_simple_texclip.c | `njCnkSimpleTextureD8DbClip` | 8C04F114 | 812 | **diff** | 10% alike; run: same on 60 calls |
| nj_cnk_simple_texclip.c | `njCnkSimpleTextureDbClip` | 8C051B0C | 2336 | **diff** | 2% alike; run: same on 60 calls |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexV` | 8C054D58 | 316 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexV1` | 8C054DCC | 316 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexVD8` | 8C054E40 | 312 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexVN` | 8C054EB4 | 516 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00088 the game leaves C5673C39 (-3699.76), ours C5673C38 (-3699.76)) |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexVN1` | 8C054F60 | 516 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_simple_vertex.c | `njCnkSimpleVertexVND8` | 8C055010 | 384 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_simple_vnnf.c | `njCnkSimpleVertexVNNF` | 8C0550B0 | 808 | **diff** | 4% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0008C the game leaves C3E7D948 (-463.698), ours C3E7D949 (-463.698)) |
| nj_cnk_start.c | `njStartVertexNonTexOpaqueIntens` | 8C058300 | 80 | **diff** | 5% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexNonTexTransIntens` | 8C05834C | 68 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexTexOpaqueIntens` | 8C058392 | 88 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexTexTransIntens` | 8C058404 | 72 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexTexOpaqueIntensH` | 8C05844E | 112 | **diff** | 4% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexTexTransIntensH` | 8C0584BC | 96 | **diff** | 2% alike; run: same on 25 calls |
| nj_cnk_start.c | `njSetkmCnkTextureNum` | 8C0587F4 | 140 | **diff** | 10% alike; run: same on 25 calls |
| nj_cnk_start.c | `njSetkmCnkBlendMode` | 8C05885C | 80 | **diff** | 5% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexOpaque` | 8C0588E4 | 108 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexTrans` | 8C05892C | 100 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertex` | 8C058972 | 48 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexIntensityOpaque` | 8C05899C | 124 | **diff** | 16% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexIntensityOpaqueSpec` | 8C058A24 | 148 | **diff** | 7% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexIntensityTrans` | 8C058AA4 | 116 | **diff** | 3% alike; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexIntensityTransSpec` | 8C058B02 | 140 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_start.c | `njStartVertexIntensity` | 8C058BA0 | 60 | **diff** | 27% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_cnk_start.c | `nj_start_tab` | 8C0DA4A8 | 512 | **match** | data |
| nj_cnk_strip.c | `njCnkEasyPolygon` | 8C03F650 | 188 | **diff** | 7% alike; run: same on 25 calls |
| nj_cnk_strip.c | `njCnkEasyTexture` | 8C03FE5C | 272 | **diff** | 12% alike; run: same on 25 calls |
| nj_cnk_tex3d.c | `njDrawTexture3DEx` | 8C056D00 | 240 | **diff** | 19% alike; run: same on 25 calls |
| nj_cnk_tex3d.c | `njCalcPointT3DP` | 8C056DE4 | 248 | **diff** | 6% alike; run: same on 25 calls |
| nj_cnk_texclip.c | `njTextureClip3DP` | 8C056E50 | 368 | **diff** | 7% alike; run: same on 60 calls |
| nj_cnk_texclip.c | `njTextureNearClip3DP` | 8C056FF0 | 1176 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00064 the game leaves 43F5D927 (491.697), ours 43F5D926 (491.696)); 43 of 602 instructions never run (8C057230, 8C057232, 8C057234, 8C057248 ...), accepted: the unsigned-integer-to-float and float-to-unsigned adjustments (adding or subtracting 2^32 when the value is negative or past 2^31): the colour bytes are extu.b results, 0 to 255, and the interpolated bytes are between them, so neither adjustment can apply (8C057230.. and 8C057346..) |
| nj_cnk_vertex.c | `njCnkEasyVertexV` | 8C04123C | 324 | **diff** | 5% alike; run: same on 25 calls |
| nj_cnk_vertex.c | `njCnkEasyVertexV1` | 8C0412B8 | 324 | **diff** | 4% alike; run: same on 25 calls |
| nj_cnk_vertex.c | `njCnkEasyVertexVD8` | 8C041334 | 316 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00040 the game leaves C4550313 (-852.048), ours C4550312 (-852.048)) |
| nj_cnk_vertex.c | `njCnkEasyVertexVN` | 8C0413B0 | 612 | **diff** | 2% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00040 the game leaves C2B5D0C9 (-90.9078), ours C2B5D0C8 (-90.9078)) |
| nj_cnk_vertex.c | `njCnkEasyVertexVN1` | 8C041478 | 612 | **diff** | 1% alike; run: same on 25 calls |
| nj_cnk_vertex.c | `njCnkEasyVertexVND8` | 8C041540 | 316 | **diff** | 3% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00094 the game leaves 44444495 (785.072), ours 44444496 (785.072)) |
| nj_cnk_vlist.c | `njSqAddress` | 8C02DCE4 | 116 | **diff** | 7% alike; run: same on 25 calls |
| nj_cnk_vlist.c | `njCnkEasyVlist` | 8C041B7C | 376 | **diff** | 25% alike; run: same on 25 calls (calls noted, not run) |
| nj_draw2d.c | `njDrawPolygon2DExStart` | 8C0563AC | 76 | **diff** | 42% alike; run: same on 25 calls |
| nj_draw2d.c | `njDrawPolygon2DExEnd` | 8C0563DA | 20 | **diff** | 20% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw2d.c | `njDrawPolygon2DExSetData` | 8C056400 | 80 | **diff** | 8% alike; run: same on 25 calls |
| nj_draw2d.c | `njDrawTexture2DExStart` | 8C056C44 | 76 | **diff** | 42% alike; run: same on 25 calls |
| nj_draw2d.c | `njDrawTexture2DExEnd` | 8C056C72 | 20 | **diff** | 20% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw2d.c | `njDrawTexture2DExSetData` | 8C056C98 | 96 | **diff** | 8% alike; run: same on 25 calls |
| nj_draw3d.c | `njDrawPolygon` | 8C056310 | 148 | **diff** | 18% alike; run: same on 25 calls |
| nj_draw3d.c | `njDrawPolygon3DExEnd` | 8C056C34 | 20 | **diff** | 40% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw3d.c | `njDrawTexture3DExStart` | 8C0574C8 | 76 | **diff** | 50% alike; run: same on 25 calls |
| nj_draw3d.c | `njDrawTexture3DExSetData` | 8C057510 | 176 | **diff** | 15% alike; run: same on 25 calls |
| nj_draw3d.c | `njDrawTexture3DExEnd` | 8C0575AC | 20 | **diff** | 40% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw_line.c | `njDrawLine2DExSetStrip` | 8C055EA4 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw_line.c | `njDrawLineExStart` | 8C055EC0 | 92 | **diff** | 17% alike; run: same on 25 calls |
| nj_draw_line.c | `njDrawLineExEnd` | 8C055F02 | 20 | **diff** | 20% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_draw_line.c | `njDrawLine3DExSetStrip` | 8C056264 | 84 | **diff** | 26% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_fade.c | `njFadeEnable` | 8C0575CA | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_fade.c | `njFadeDisable` | 8C0575D0 | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_fade.c | `njExecuteFade` | 8C05760A | 68 | **diff** | 18% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njSetCurrentContext` | 8C055374 | 28 | **diff** | 7% alike; run: same on 25 calls |
| nj_frame.c | `nj_dma_done` | 8C05BDF4 | 28 | **diff** | 43% alike; run: same on 25 calls |
| nj_frame.c | `njStartDraw` | 8C05BE70 | 340 | **diff** | 36% alike; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njRender` | 8C05BFB0 | 232 | **diff** | 9% alike; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njBeginPass` | 8C05C092 | 40 | **diff** | 15% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njEndPass` | 8C05C0FC | 80 | **diff** | 22% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njSetCH0DMAMode` | 8C05C12E | 68 | **diff** | 29% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_frame.c | `njSetPunchThroughMode` | 8C05C166 | 36 | **diff** | 11% alike; run: same on 25 calls |
| nj_light.c | `njCalcScreen` | 8C03C600 | 144 | **diff** | 8% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiLight` | 8C03D954 | 24 | **diff** | 0% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiLightSwitch` | 8C03D976 | 52 | **diff** | 4% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiAmbient` | 8C03D9AE | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiLightColor` | 8C03D9BC | 40 | **diff** | 20% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiLightVectorEx` | 8C03D9D4 | 64 | **diff** | 16% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyMultiLightMatrices` | 8C03DA56 | 100 | **diff** | 26% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyLight` | 8C04173C | 20 | **diff** | 10% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyLightIntensity` | 8C04174A | 20 | **diff** | 20% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetEasyLightColor` | 8C041758 | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleLight` | 8C0423F8 | 20 | **diff** | 10% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleLightIntensity` | 8C042406 | 20 | **diff** | 20% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleLightColor` | 8C042414 | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiLight` | 8C043D1C | 24 | **diff** | 0% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiLightSwitch` | 8C043D3E | 52 | **diff** | 4% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiAmbient` | 8C043D76 | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiLightColor` | 8C043D84 | 40 | **diff** | 20% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiLightVectorEx` | 8C043D9C | 64 | **diff** | 16% alike; run: same on 25 calls |
| nj_light.c | `njCnkSetSimpleMultiLightMatrices` | 8C043E1E | 100 | **diff** | 26% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_light.c | `nj_mlight_preset_a` | 8C0D77A0 | 28 | **match** | data |
| nj_light.c | `nj_mlight_bit_a` | 8C0D77BC | 28 | **match** | data |
| nj_light.c | `nj_mlight_preset_b` | 8C0D77F8 | 28 | **match** | data |
| nj_light.c | `nj_mlight_bit_b` | 8C0D7814 | 28 | **match** | data |
| nj_matrix.c | `njCalcPointEx` | 8C03C5E4 | 100 | **diff** | 4% alike; run: same on 25 calls |
| nj_matrix.c | `njGetMatrix` | 8C05777C | 40 | **near** | differs in order; run: same on 25 calls |
| nj_matrix.c | `njInitMatrix` | 8C0577CC | 112 | **diff** | 54% alike; run: same on 25 calls |
| nj_matrix.c | `njPopMatrixEx` | 8C05A2DC | 76 | **diff** | 39% alike; run: same on 25 calls |
| nj_matrix.c | `njPostMultiMatrix` | 8C05A30C | 598 | **diff** | 13% alike; run: same on 25 calls |
| nj_matrix.c | `njPushMatrixEx` | 8C05A460 | 76 | **diff** | 16% alike; run: same on 25 calls |
| nj_matrix.c | `njQuaternionEx` | 8C05A498 | 936 | **diff** | 1% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CDF000C the game leaves 40FB9538 (7.86197), ours 40FB9535 (7.86196)) |
| nj_matrix.c | `njQuaternionEx2` | 8C05A53C | 888 | **diff** | 0% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CDF0000 the game leaves BFEE0C08 (-1.85974), ours BFEE0BFC (-1.85974)) |
| nj_matrix.c | `njRotateEx` | 8C05A908 | 2368 | **diff** | 4% alike; run: same on 25 calls |
| nj_matrix.c | `njRotateX` | 8C05A9A0 | 680 | **diff** | 2% alike; run: same on 25 calls |
| nj_matrix.c | `njRotateY` | 8C05AA34 | 732 | **diff** | 1% alike; run: same on 25 calls |
| nj_matrix.c | `njRotateZ` | 8C05AAD0 | 732 | **diff** | 1% alike; run: same on 25 calls |
| nj_matrix.c | `njScale` | 8C05AB6C | 412 | **diff** | 2% alike; run: same on 25 calls |
| nj_matrix.c | `njScaleEx` | 8C05AC0C | 282 | **diff** | 2% alike; run: same on 25 calls |
| nj_matrix.c | `njSetMatrix` | 8C05AC4C | 84 | **diff** | 50% alike; run: same on 25 calls |
| nj_matrix.c | `njTranslate` | 8C05D18C | 368 | **diff** | 1% alike; run: same on 25 calls |
| nj_matrix.c | `njTranslateEx` | 8C05D1F4 | 198 | **diff** | 2% alike; run: same on 25 calls |
| nj_matrix.c | `njUnitMatrix` | 8C05D20C | 92 | **diff** | 20% alike; run: same on 25 calls |
| nj_matrix.c | `njUnitRotPortion` | 8C05D278 | 200 | **diff** | 5% alike; run: same on 25 calls |
| nj_misc2.c | `njCnkEasyDrawShapeMotion` | 8C043B88 | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_misc2.c | `njSetConstantAttr` | 8C055B66 | 20 | **diff** | 10% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_misc2.c | `njSetConstantMaterial` | 8C055B70 | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_misc2.c | `FUN_8c058d14` | 8C058D14 | 64 | **diff** | 28% alike; run: same on 25 calls (calls noted, not run) |
| nj_misc2.c | `njInitShape` | 8C05AEB4 | 32 | **diff** | 31% alike; run: same on 25 calls |
| nj_misc2.c | `njSetShapeList` | 8C05AED2 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_misc2.c | `njExitSystem` | 8C05BD42 | 88 | **diff** | 27% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_misc2.c | `njSetCamera` | 8C05D30E | 160 | **diff** | 29% alike; run: same on 25 calls (calls noted, not run) |
| nj_mot_core.c | `njSetNextMotionNodeEx` | 8C058D78 | 36 | **diff** | 6% alike; run: same on 25 calls |
| nj_mot_core.c | `njStartMotionEx` | 8C058D9C | 176 | **diff** | 10% alike; run: same on 25 calls |
| nj_mot_core.c | `njSetCurMotionInfoPtr` | 8C058E22 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_mot_core.c | `njSetCurMotionInfoSlot` | 8C058E28 | 32 | **diff** | 6% alike; run: same on 25 calls |
| nj_mot_core.c | `njMotionSearchKey` | 8C058E3E | 52 | **diff** | 31% alike; run: same on 25 calls |
| nj_mot_core.c | `njGetMotionLinearKeys` | 8C058E70 | 160 | **diff** | 11% alike; run: same on 25 calls |
| nj_mot_core.c | `njMotionSearchKey16` | 8C058F4E | 58 | **diff** | 7% alike; run: same on 25 calls |
| nj_mot_core.c | `njGetMotionLinearKeys16` | 8C058F84 | 132 | **diff** | 14% alike; run: same on 25 calls |
| nj_mot_core.c | `njSetMotionCallback` | 8C059024 | 12 | **diff** | 33% alike; run: same on 25 calls |
| nj_mot_interp.c | `njGetMotionFloat3` | 8C059034 | 68 | **diff** | 18% alike; run: same on 25 calls |
| nj_mot_interp.c | `njGetMotionAngle3` | 8C05916C | 68 | **diff** | 18% alike; run: same on 25 calls |
| nj_mot_interp.c | `njGetMotionSangle3` | 8C0591BA | 68 | **diff** | 18% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_mot_interp.c | `njGetMotionQuaternion` | 8C059208 | 72 | **diff** | 17% alike; run: same on 25 calls |
| nj_mot_interp.c | `njGetMotionEvent` | 8C059256 | 72 | **diff** | 17% alike; run: same on 25 calls |
| nj_mot_interp.c | `njMotionIntLinearF3` | 8C0592F2 | 124 | **diff** | 19% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00030 the game leaves C0D3B127 (-6.61538), ours C0D3B128 (-6.61538)) |
| nj_mot_interp.c | `njMotionIntLinearA1` | 8C0593C6 | 80 | **diff** | 5% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_mot_interp.c | `njMotionIntLinearA3` | 8C059410 | 152 | **diff** | 14% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_mot_interp.c | `njMotionIntLinearSA3` | 8C05949A | 164 | **diff** | 26% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_mot_interp.c | `njMotionIntOverhauserF3` | 8C0595D0 | 452 | **diff** | 13% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00054 the game leaves 41420257 (12.1256), ours 41420256 (12.1256)) |
| nj_mot_link.c | `njDrawMotionLink` | 8C059E84 | 48 | **diff** | 12% alike; run: same on 25 calls (calls noted, not run) |
| nj_mot_link.c | `njPushPopMotionLink` | 8C059EA2 | 260 | **diff** | 20% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_mot_link.c | `njCnkDrawShapeMotion` | 8C05AFE0 | 112 | **diff** | 7% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_mot_link.c | `nj_motion_state` | 8C0DA6D0 | 4 | **match** | data |
| nj_mot_obj.c | `njStartMotionObj` | 8C059ACC | 40 | **diff** | 10% alike; run: same on 25 calls |
| nj_mot_obj.c | `njStartMotionObjEx` | 8C059AE6 | 272 | **diff** | 20% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_mot_obj.c | `njMotionTransformEx` | 8C059BCC | 120 | **diff** | 18% alike; run: same on 25 calls |
| nj_mot_obj.c | `njGetMotionNodeData` | 8C059C2A | 508 | **diff** | 12% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 60 calls |
| nj_mot_obj.c | `njMotionNoFactor` | 8C059E48 | 4 | **match** |  |
| nj_mot_obj.c | `njMotionNoAngle` | 8C059E4C | 4 | **match** |  |
| nj_mot_obj.c | `njChangeMotionObject` | 8C059E50 | 48 | **diff** | 33% alike; run: same on 25 calls |
| nj_mot_obj.c | `njGetMotionEventFlag` | 8C059E74 | 12 | **diff** | 67% alike; run: same on 25 calls |
| nj_palette.c | `njSetPaletteBank` | 8C05A05C | 32 | **diff** | 12% alike; run: same on 25 calls |
| nj_palette.c | `njLoadPaletteData` | 8C05A25E | 92 | **diff** | 22% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_shape.c | `njSetNextShapeNodeEx` | 8C05AE4C | 32 | **diff** | 12% alike; run: same on 25 calls |
| nj_shape.c | `njStartShapeEx` | 8C05AE6C | 52 | **diff** | 8% alike; run: same on 25 calls |
| nj_shape.c | `njSetCurShapeInfoPtr` | 8C05AE9E | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_shape.c | `njSetCurShapeInfoSlot` | 8C05AEA4 | 28 | **diff** | 7% alike; run: same on 25 calls |
| nj_shape.c | `njCalcShapeVlist` | 8C05AED8 | 108 | **diff** | 26% alike; run: same on 25 calls |
| nj_shape.c | `njGetShapeGroupID` | 8C05AF28 | 164 | **diff** | 12% alike; run: same on 25 calls |
| nj_shape.c | `njCnkPushPopShape` | 8C05B034 | 476 | **diff** | 16% alike; run: same on 25 calls |
| nj_shape.c | `njSetShapeVlist` | 8C05B1B8 | 420 | **diff** | 8% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_shape.c | `njSetShapeVlistSub` | 8C05B2EA | 426 | **diff** | 11% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00010 the game leaves 3EA9467B (0.330616), ours 3EA9467A (0.330616)) |
| nj_state.c | `njTextureFilterMode` | 8C0553EE | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_state.c | `njColorBlendingMode` | 8C05545E | 104 | **diff** | 17% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| nj_state.c | `njSetBackColor` | 8C055850 | 204 | **diff** | 23% alike; run: same on 25 calls (calls noted, not run) |
| nj_state.c | `njStartVertexNonTexOpaque` | 8C058124 | 64 | **diff** | 12% alike; run: same on 25 calls |
| nj_state.c | `njStartVertexNonTexTrans` | 8C058156 | 52 | **diff** | 4% alike; run: same on 25 calls |
| nj_state.c | `njStartVertexTexOpaque` | 8C058182 | 72 | **diff** | 6% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_state.c | `njStartVertexTexTrans` | 8C0581BA | 56 | **diff** | 4% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_state.c | `njStartVertexNonTexSpriteOpaque` | 8C058524 | 128 | **diff** | 23% alike; run: same on 25 calls |
| nj_state.c | `njStartVertexNonTexSpriteTrans` | 8C058594 | 128 | **diff** | 2% alike; run: same on 25 calls |
| nj_state.c | `njEndVertex` | 8C05868A | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_state.c | `njSetkmColorMode` | 8C0586D4 | 148 | **diff** | 5% alike; run: same on 25 calls |
| nj_state.c | `nj_blend_tab` | 8C0D7830 | 48 | **match** | data |
| nj_system.c | `nj_video_kind` | 8C02A512 | 28 | **diff** | 36% alike; run: same on 25 calls |
| nj_system.c | `njClipZ` | 8C03D7A0 | 68 | **diff** | 35% alike; run: same on 25 calls |
| nj_system.c | `njInitContext` | 8C055388 | 60 | **diff** | 17% alike; run: same on 25 calls |
| nj_system.c | `njFogMode` | 8C0555DC | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_system.c | `njSetBorderColor` | 8C055A34 | 12 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_system.c | `njInit3D` | 8C055B34 | 84 | **diff** | 2% alike; run: same on 25 calls |
| nj_system.c | `njFogDisable` | 8C0575C2 | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_system.c | `njSetEORCallback` | 8C05B444 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_system.c | `njEORCallback` | 8C05B45C | 24 | **diff** | 42% alike; run: same on 25 calls |
| nj_system.c | `njEOVCallback` | 8C05B472 | 24 | **diff** | 42% alike; run: same on 25 calls |
| nj_system.c | `njHSyncCallback` | 8C05B488 | 24 | **diff** | 42% alike; run: same on 25 calls |
| nj_system.c | `njPalExtCallbackFunc` | 8C05B4CE | 12 | **diff** | 17% alike; run: same on 25 calls |
| nj_system.c | `njInitSystem` | 8C05B50E | 1168 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_system.c | `njInitGlobal` | 8C05B88C | 316 | **diff** | 23% alike; run: same on 25 calls |
| nj_system.c | `njInitGlobal2` | 8C05B9BC | 132 | **diff** | 0% alike; run: same on 25 calls |
| nj_system.c | `njInitVertexBufferEx` | 8C05BA54 | 632 | **diff** | 10% alike; run: same on 25 calls (calls noted, not run) |
| nj_system.c | `njCalcVertexBufferSize` | 8C05BC5E | 144 | **diff** | 11% alike; run: same on 25 calls |
| nj_system.c | `njStopDisplay` | 8C05BD78 | 12 | **diff** | 33% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_system.c | `njSetWaitVsyncCount` | 8C05BD96 | 20 | **diff** | 10% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_system.c | `njCalcTexture` | 8C05D0B0 | 56 | **diff** | 14% alike; run: same on 25 calls |
| nj_tex2.c | `njCalcTextureSize2` | 8C03D378 | 448 | **diff** | 11% alike; run: same on 25 calls |
| nj_tex2.c | `njTextureClampMode` | 8C055428 | 24 | **diff** | 8% alike; run: same on 25 calls |
| nj_tex2.c | `njReLoadTextureLodNumG` | 8C05A898 | 104 | **diff** | 33% alike; run: same on 25 calls |
| nj_tex2.c | `njReleaseTextureManageNum` | 8C05CF8C | 32 | **diff** | 6% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_tex2.c | `njExitTexture` | 8C05D068 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| nj_tex2.c | `njGetCurrentTexList` | 8C05D078 | 12 | **diff** | 33% alike; run: same on 25 calls |
| nj_texfmt.c | `njCheckTextureFormatLow` | 8C03CE30 | 680 | **diff** | 17% alike; run: same on 25 calls |
| nj_texfmt.c | `njLoadPvrHeader` | 8C05C6A8 | 136 | **diff** | 37% alike; run: same on 25 calls |
| nj_texload.c | `njLoadTexturePartManageNum` | 8C05CEF0 | 76 | **diff** | 16% alike; run: same on 25 calls |
| nj_texman.c | `njCheckAttrGlobalIndex` | 8C03CD00 | 300 | **diff** | 23% alike; run: same on 25 calls |
| nj_texman.c | `njGetTextureLevel` | 8C03D0FE | 196 | **diff** | 34% alike; run: same on 25 calls |
| nj_texman.c | `njCreateTextureSurface` | 8C055BE4 | 200 | **diff** | 33% alike; run: same on 25 calls |
| nj_texman.c | `njSetPaletteMode` | 8C05A12C | 72 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `njSetPaletteData` | 8C05A19E | 92 | **diff** | 4% alike; computed jump: blocks not compared; run: same on 25 calls; 4 of 48 instructions never run (8C05A1D6, 8C05A1D8, 8C05A1DA, 8C05A1DC), accepted: the 16-bit loop stores into the PVR's palette RAM (0xA05F9000 and up), which the harness does not model: the first store faults in both runs (compared as the same), so the loop's tail after it (8C05A1D6 to 8C05A1DC) never runs here |
| nj_texman.c | `njReleaseTexture` | 8C05A5DC | 120 | **diff** | 30% alike; run: same on 25 calls |
| nj_texman.c | `njReleaseTextureLN` | 8C05A704 | 88 | **diff** | 25% alike; run: same on 25 calls |
| nj_texman.c | `njSetTextureName` | 8C05AD30 | 8 | **match** |  |
| nj_texman.c | `ConvertUVnum` | 8C05AD38 | 148 | **diff** | 14% alike; run: same on 25 calls |
| nj_texman.c | `njSetTextureParamEx` | 8C05AD8E | 252 | **diff** | 13% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `nj_upper_str` | 8C05C1B8 | 48 | **diff** | 17% alike; run: same on 25 calls |
| nj_texman.c | `njCheckFileName` | 8C05C1E0 | 216 | **diff** | 9% alike; run: same on 25 calls |
| nj_texman.c | `njCheckPaletteType` | 8C05C246 | 144 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `njInitTexManage` | 8C05C2B0 | 52 | **diff** | 12% alike; run: same on 25 calls |
| nj_texman.c | `njInitTexSystem` | 8C05C2DA | 60 | **diff** | 10% alike; run: same on 25 calls |
| nj_texman.c | `njSearchTexManage` | 8C05C30C | 52 | **diff** | 23% alike; run: same on 25 calls |
| nj_texman.c | `njGetTexManageNum` | 8C05C344 | 168 | **diff** | 8% alike; run: same on 25 calls |
| nj_texman.c | `njSearchTexManageBank` | 8C05C3AC | 56 | **diff** | 14% alike; run: same on 25 calls |
| nj_texman.c | `njFreeTexManage` | 8C05C3DE | 68 | **diff** | 6% alike; run: same on 25 calls |
| nj_texman.c | `njConvertSmallVQToMem` | 8C05C46C | 220 | **diff** | 16% alike; run: same on 25 calls |
| nj_texman.c | `njLoadTexturePart` | 8C05C5B2 | 124 | **diff** | 5% alike; run: same on 25 calls |
| nj_texman.c | `njGetTexSurfaceEx` | 8C05C724 | 52 | **diff** | 23% alike; run: same on 25 calls |
| nj_texman.c | `njSearchTextureManageNum` | 8C05CD16 | 280 | **diff** | 16% alike; run: same on 25 calls |
| nj_texman.c | `njSetTextureManageNum` | 8C05CE34 | 164 | **diff** | 10% alike; run: same on 25 calls |
| nj_texman.c | `njLinkTexlist` | 8C05CEC2 | 48 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `njLoadTextureManageNum` | 8C05CF36 | 80 | **diff** | 18% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `njEntryTextureManageNum` | 8C05CFA6 | 132 | **diff** | 20% alike; run: same on 25 calls; 2 of 54 instructions never run (8C05CFD0, 8C05CFD2), accepted: njSearchTextureManageNum returns only -1, 0 or 1 (every return of its code), so the switch's default (8C05CFD0, 8C05CFD2) is never taken |
| nj_texman.c | `njInitTextureEx` | 8C05D050 | 40 | **diff** | 15% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texman.c | `njSetTexture` | 8C05D06E | 16 | **diff** | 25% alike; run: same on 25 calls |
| nj_texman.c | `njSetTextureNum` | 8C05D080 | 48 | **diff** | 12% alike; run: same on 25 calls |
| nj_texman.c | `njInitTextureErrStat` | 8C05D148 | 24 | **diff** | 17% alike; run: same on 25 calls |
| nj_texsize.c | `njTextureSizeAddDummy` | 8C03D18C | 120 | **diff** | 27% alike; run: same on 25 calls |
| nj_texsize.c | `njTextureSize_Normal` | 8C03D5DC | 60 | **diff** | 10% alike; run: same on 25 calls |
| nj_texsize.c | `njTextureSize_VQ` | 8C03D60E | 88 | **diff** | 18% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texsize.c | `njTextureSize_Palettized` | 8C03D65C | 92 | **diff** | 17% alike; run: same on 25 calls |
| nj_texsize.c | `njTextureSize_SVQ` | 8C03D6A6 | 88 | **diff** | 34% alike; computed jump: blocks not compared; run: same on 25 calls |
| nj_texsize.c | `njTextureSize_VQPalette` | 8C03D704 | 168 | **diff** | 25% alike; run: same on 25 calls |
| nla_credit.c | `nla_credit_conf_pack` | 8C0725A0 | 90 | **diff** | 27% alike; run: same on 25 calls |
| nla_credit.c | `nla_credit_conf_unpack` | 8C0725EE | 196 | **diff** | 16% alike; run: same on 25 calls |
| nla_credit.c | `nlaCreditConfForce` | 8C072714 | 236 | **diff** | 11% alike; run: same on 25 calls |
| nla_credit.c | `nlaGetCreditData` | 8C073244 | 160 | **diff** | 6% alike; run: same on 25 calls |
| nla_credit.c | `nlaGetCreditDataP` | 8C0732AA | 160 | **diff** | 11% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_flags.c | `nla_sysflag_check` | 8C072576 | 42 | **diff** | 29% alike; run: same on 25 calls |
| nla_flags.c | `nla_sysflag_unpack` | 8C072692 | 120 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_flags.c | `nla_sysflag_pack` | 8C0726EC | 52 | **diff** | 31% alike; run: same on 25 calls |
| nla_flags.c | `nlaSetSystemFlagForce` | 8C072802 | 76 | **diff** | 8% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_flags.c | `nlaGetSystemFlag` | 8C07284E | 12 | **diff** | 33% alike; run: same on 25 calls |
| nla_flags.c | `nlaCheckReleaseBootROM` | 8C072892 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_word_at_bafc` | 8C072898 | 12 | **diff** | 33% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_init_hooks` | 8C0728DC | 64 | **diff** | 19% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nlaJAMMAResetRequest` | 8C07291A | 132 | **diff** | 11% alike; run: same on 25 calls; 1 of 61 instructions never run (8C072970), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nla_jvs_cmd17` | 8C072994 | 216 | **diff** | 19% alike; run: same on 25 calls; 1 of 71 instructions never run (8C072A24), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nlaJAMMAAcknowledgeRequest` | 8C072A4C | 60 | **diff** | 13% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_reply_data` | 8C072A82 | 24 | **diff** | 25% alike; run: same on 25 calls |
| nla_jvs.c | `nlaJAMMAAcknowledge2` | 8C072A94 | 272 | **diff** | 17% alike; run: same on 25 calls; 1 of 95 instructions never run (8C072AFC), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nlaJAMMAAcknowledge2Double` | 8C072B70 | 268 | **diff** | 23% alike; run: same on 25 calls; 1 of 93 instructions never run (8C072BD4), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nla_jvs_cmd13` | 8C072C2A | 176 | **diff** | 8% alike; run: same on 25 calls; 1 of 52 instructions never run (8C072C8A), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nla_jvs_coin_read` | 8C072CB0 | 216 | **diff** | 24% alike; run: same on 25 calls; 1 of 74 instructions never run (8C072D1C), accepted: the packet's byte count is never negative (it is a fixed size or the command's 7 or 8 bytes plus a length of 0 to 12), so the count's correction for a negative n (add #3) never runs |
| nla_jvs.c | `nla_jvs_payout_inc` | 8C072D5C | 168 | **diff** | 7% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_poll` | 8C072DD2 | 180 | **diff** | 23% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_id_read` | 8C072E80 | 168 | **diff** | 12% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_state_out` | 8C072EF6 | 64 | **diff** | 6% alike; run: same on 25 calls |
| nla_jvs.c | `nla_jvs_state_in` | 8C072F12 | 64 | **diff** | 12% alike; run: same on 25 calls |
| nla_jvs.c | `nla_thunk_8c0710fc` | 8C072F2E | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_set_up_settings` | 8C07309E | 56 | **diff** | 21% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_board_setup` | 8C0730BA | 60 | **diff** | 23% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_tail_8c070fba` | 8C0731FC | 12 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_tail_8c070f54` | 8C073214 | 28 | **diff** | 29% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_tail_8c070b62` | 8C073222 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_tail_8c070c08` | 8C073228 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_jvs.c | `nla_tail_8c070fb6` | 8C07322E | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nla_time.c | `nlaUpdateTotalTime` | 8C0734CE | 56 | **diff** | 4% alike; computed jump: blocks not compared; run: same on 25 calls |
| nlb_credit.c | `nlaGetCreditSound` | 8C073358 | 56 | **diff** | 29% alike; run: same on 25 calls |
| nlb_credit.c | `nlaChangeCreditSequence` | 8C073384 | 36 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nlb_credit.c | `nlaCheckCreditEnough` | 8C073394 | 244 | **diff** | 25% alike; name first: nlb_sb_gdst |
| nlb_credit.c | `nlaGetCoinMeterCount` | 8C0734A4 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nlb_credit.c | `nlaCreditServiceRoutine` | 8C0734AA | 52 | **diff** | 15% alike; run: same on 25 calls |
| nlb_credit.c | `nlaUpdateCreditData` | 8C0734F2 | 28 | **diff** | 21% alike; computed jump: blocks not compared; run: same on 25 calls |
| nlb_vblank.c | `nlaOldJAMMACoinCounter` | 8C0736C0 | 144 | **diff** | 10% alike; run: same on 25 calls |
| nlb_vblank.c | `nlaVblankFunction` | 8C073732 | 336 | **diff** | 20% alike; run: same on 25 calls |
| nlb_vblank.c | `nlaUpdateSystemBackup` | 8C073884 | 136 | **diff** | 13% alike; computed jump: blocks not compared; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMAMakeAcknowledgeIndex` | 8C073924 | 140 | **diff** | 33% alike; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMAKeepCommandHead` | 8C0739E6 | 132 | **diff** | 18% alike; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMAAcknowledgeCheckSub` | 8C073A48 | 276 | **diff** | 24% alike; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMAAcknowledgeCheckSub2` | 8C073B28 | 160 | **diff** | 11% alike; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMACheckCoinCount` | 8C073BC4 | 448 | **diff** | 12% alike; run: same on 25 calls |
| nlc_jamma_ack.c | `nlaJAMMACheckServiceButton` | 8C073D18 | 140 | **diff** | 17% alike; run: same on 25 calls |
| nlc_jamma_init.c | `jammaAccessWait` | 8C073F6A | 24 | **diff** | 25% alike; computed jump: blocks not compared; run: same on 25 calls |
| nlc_jamma_init.c | `nlaCoinGetAll` | 8C073F78 | 268 | **diff** | 13% alike; run: same on 25 calls |
| nlc_jamma_init.c | `nlaJAMMASearchNodes` | 8C074098 | 212 | **diff** | 34% alike; run: same on 25 calls |
| nlc_jamma_init.c | `nlaJAMMAFunctionCheck` | 8C07416C | 1288 | **diff** | 8% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 386 instructions never run (8C074362, 8C074364), accepted: the functions list's loop ends at a zero type (the while), so the switch's case 0x00 (a break) is never reached: its one jump is dead |
| nlc_jamma_init.c | `nlaJAMMAInit` | 8C0744AC | 756 | **diff** | 17% alike; run: same on 25 calls |
| nlc_jamma_none.c | `nlaJAMMANoNodeInfo` | 8C074C94 | 152 | **diff** | 21% alike; run: same on 25 calls |
| nlc_jamma_old.c | `nlaJAMMAOldRead` | 8C074A50 | 636 | **diff** | 9% alike; run: same on 25 calls |
| nlc_jamma_read.c | `nlaJAMMARead` | 8C073D90 | 160 | **diff** | 8% alike; run: same on 25 calls |
| nlc_jamma_read.c | `nlaJAMMAMakeDoubleCommand` | 8C073E04 | 192 | **diff** | 19% alike; run: same on 25 calls |
| nlc_jamma_read.c | `nlaJAMMAReadDouble` | 8C073EBC | 212 | **diff** | 16% alike; run: same on 25 calls |
| node_ends.c | `boss_core_end` | 8C0B91B4 | 12 | **match** |  |
| node_ends.c | `stage4_gun_end` | 8C0BC654 | 12 | **match** |  |
| node_ends.c | `stage4_pod_end` | 8C0BCA68 | 12 | **match** |  |
| node_ends.c | `stage4_arm_end` | 8C0BCEEC | 12 | **match** |  |
| node_ends.c | `big_boss_end` | 8C0BE038 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| node_fx.c | `node_flash` | 8C095E8C | 324 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| node_fx.c | `node_model_draw` | 8C095FDC | 36 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| node_fx.c | `node_fx_draw` | 8C096000 | 144 | **diff** | 68% alike; run: same on 25 calls (calls noted, not run) |
| node_fx.c | `node_fx_update` | 8C096090 | 92 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| node_fx.c | `node_fx_end` | 8C0960EC | 12 | **match** |  |
| node_fx.c | `node_fx_create` | 8C0960F8 | 144 | **diff** | 68% alike; run: same on 25 calls (calls noted, not run) |
| nu_binary.c | `nuOpenBinary` | 8C06FE5C | 128 | **diff** | 33% alike; run: same on 25 calls |
| nu_binary.c | `nuCloseBinary` | 8C06FEC0 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| nu_binary.c | `nuSwapCNK` | 8C06FEC6 | 44 | **diff** | 5% alike; run: same on 25 calls |
| nu_binary.c | `nuReadBinary` | 8C06FEEC | 536 | **diff** | 14% alike; run: same on 25 calls; 2 of 266 instructions never run (8C070092, 8C070094), accepted: a POF0 byte has one of the four values of its top two bits, and all four are tested |
| nu_texbuf.c | `nuInitTextureBuffer` | 8C06EC58 | 40 | **diff** | 30% alike; run: same on 25 calls |
| nu_texbuf.c | `nuGetTextureBuffer` | 8C06EC74 | 24 | **diff** | 42% alike; run: same on 25 calls |
| nu_texbuf.c | `nuLoadPaletteFile` | 8C06EC8C | 72 | **diff** | 33% alike; run: same on 25 calls |
| nu_texfile.c | `nuTexFopen` | 8C07015C | 184 | **diff** | 11% alike; run: same on 25 calls |
| nu_texfile.c | `nuTexFclose` | 8C0701D6 | 20 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls |
| nu_texfile.c | `nuFReadRequestBuffer` | 8C0701DE | 276 | **diff** | 12% alike; run: same on 25 calls |
| nu_texfile.c | `nuFReadRequest` | 8C0702DE | 216 | **diff** | 20% alike; run: same on 25 calls |
| nu_texfile.c | `nuFReadStatus` | 8C0703A8 | 192 | **diff** | 16% alike; run: same on 27 calls |
| nu_texfile.c | `nuFReadCheckBuffer` | 8C070464 | 40 | **diff** | 15% alike; run: same on 25 calls |
| nu_texfile.c | `nuTexFreadReq` | 8C070486 | 484 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 198 instructions never run (8C07060E, 8C070610), accepted: the loop never leaves with the state 3: only the copy that fits sets it, and that returns |
| nu_texfile.c | `nuTexFread` | 8C070672 | 48 | **diff** | 17% alike; run: same on 25 calls |
| nu_texfile.c | `nuTexFseek` | 8C0706A0 | 52 | **diff** | 19% alike; run: same on 25 calls |
| nu_texfile.c | `nuTexFreadAll` | 8C0706CC | 144 | **diff** | 24% alike; run: same on 25 calls |
| nu_texreq.c | `nuLoadTextureReq` | 8C06F5F8 | 92 | **diff** | 15% alike; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqLN` | 8C06F652 | 128 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqStart` | 8C06F6C2 | 172 | **diff** | 22% alike; computed jump: blocks not compared; run: same on 25 calls |
| nu_texreq.c | `nuLoadTextureReqFileOpen` | 8C06F77C | 232 | **diff** | 3% alike; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqFileRead` | 8C06F80E | 232 | **diff** | 21% alike; computed jump: blocks not compared; run: same on 25 calls |
| nu_texreq.c | `nuLoadTextureReqFileReadWait` | 8C06F908 | 296 | **diff** | 15% alike; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqFileHeader` | 8C06FA0C | 188 | **diff** | 12% alike; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqMemoryHeader` | 8C06FA9A | 196 | **diff** | 11% alike; computed jump: blocks not compared; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqGetSurface` | 8C06FB38 | 212 | **diff** | 25% alike; run: same on 60 calls |
| nu_texreq.c | `nuLoadTextureReqLoad` | 8C06FC28 | 252 | **diff** | 7% alike; run: same on 25 calls |
| nu_texreq.c | `nuLoadTextureReqLoadWaitDma` | 8C06FCE2 | 240 | **diff** | 10% alike; computed jump: blocks not compared; run: same on 60 calls |
| nu_texreq.c | `nuGetLoadTextureReqMode` | 8C06FD9E | 12 | **diff** | 17% alike; run: same on 25 calls |
| nu_texreq.c | `nuLoadTextureReqStop` | 8C06FDA4 | 120 | **diff** | 20% alike; run: same on 25 calls |
| nu_texture.c | `nuLoadTextureLN` | 8C06ECD0 | 108 | **diff** | 2% alike; computed jump: blocks not compared; run: same on 60 calls |
| nu_texture.c | `nuLoadFileTexture` | 8C06ED1C | 564 | **diff** | 13% alike; run: same on 60 calls |
| nu_texture.c | `nuLoadMemoryTexture` | 8C06EF36 | 248 | **diff** | 18% alike; run: same on 60 calls |
| nu_texture.c | `nuLoadSurfaceTexture` | 8C06F024 | 160 | **diff** | 12% alike; run: same on 60 calls |
| nu_texture.c | `nuLoadSysAreaTexture` | 8C06F0F4 | 192 | **diff** | 23% alike; run: same on 60 calls |
| nu_texture.c | `nuLoadTexture` | 8C06F196 | 76 | **diff** | 42% alike; run: same on 60 calls |
| nu_texture.c | `nuLoadTextureNum` | 8C06F1D8 | 36 | **diff** | 28% alike; run: same on 25 calls |
| nu_texture.c | `nu_work_set` | 8C06F218 | 20 | **diff** | 10% alike; run: same on 25 calls |
| nu_texture.c | `nu_work_alloc` | 8C06F224 | 16 | **diff** | 12% alike; run: same on 25 calls |
| nu_texture.c | `nu_work_seek` | 8C06F230 | 44 | **diff** | 27% alike; run: same on 25 calls |
| nu_texture.c | `nu_copy2` | 8C06F250 | 12 | **diff** | 17% alike; run: same on 25 calls |
| nu_texture.c | `nu_copy4` | 8C06F25C | 20 | **diff** | 0% alike; run: same on 25 calls |
| nu_texture.c | `nuSetTexListToPvmM` | 8C06F274 | 292 | **diff** | 16% alike; run: same on 25 calls |
| nu_texture.c | `nu_pvm_size` | 8C06F36A | 64 | **diff** | 9% alike; computed jump: blocks not compared; run: same on 25 calls |
| nu_texture.c | `nuSearchPvrChunkM` | 8C06F39A | 224 | **diff** | 12% alike; run: same on 25 calls |
| nu_texture.c | `nuLoadTexturePvmMemory` | 8C06F47E | 424 | **diff** | 21% alike; computed jump: blocks not compared; run: same on 120 calls |
| obj_draw.c | `obj_flags` | 8C090040 | 176 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| obj_draw.c | `obj_model_draw` | 8C0900F4 | 36 | **match** |  |
| obj_draw.c | `obj_model_draw_motion` | 8C090118 | 52 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| obj_draw.c | `obj_model_draw_nodes` | 8C09014C | 44 | **match** |  |
| obj_draw.c | `obj_model_draw_nodes_motion` | 8C090178 | 60 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| object.c | `obj_draw_parts` | 8C089D2C | 208 | **diff** | 86% alike; run: same on 25 calls (calls noted, not run) |
| object.c | `obj_bounds` | 8C08A234 | 340 | **diff** | 54% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 3 of 169 instructions never run (8C08A2BA, 8C08A2BC, 8C08A2BE), accepted: the count (of list entries) as a float is negative only from 2^31 on: no list that size |
| object.c | `obj_init` | 8C08A394 | 88 | **diff** | 82% alike; run: same on 25 calls |
| object.c | `obj_make` | 8C08A3E8 | 60 | **match** |  |
| object.c | `obj_part_places` | 8C08A424 | 132 | **diff** | 52% alike; run: same on 25 calls |
| object.c | `obj_in_view` | 8C08A4B0 | 108 | **diff** | 56% alike; run: same on 25 calls |
| object.c | `obj_places` | 8C08A528 | 176 | **diff** | 27% alike; run: same on 25 calls |
| orbit.c | `orbit_place` | 8C0975D8 | 96 | **match** |  |
| orbit.c | `orbit_update` | 8C097638 | 484 | **diff** | 58% alike; run: same on 25 calls (calls noted, not run) |
| orbit.c | `orbit_make` | 8C09780C | 168 | **diff** | 35% alike; run: same on 25 calls |
| orbit.c | `orbit_arm_update` | 8C0978C4 | 656 | **diff** | 64% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: at 8CD00010 the game leaves 4355A13C (213.63), ours 4355A140 (213.63)) |
| orbit.c | `orbit_arm_make` | 8C097B4C | 220 | **diff** | 61% alike; run: same on 25 calls |
| orbit_ring.c | `orbit_ring_update` | 8C0969BC | 668 | **diff** | 59% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00028 the game leaves 3FE0C97F (1.75615), ours 3FE0C980 (1.75615)); 39 of 292 instructions never run (8C0969CC, 8C0969CE, 8C0969D4, 8C0969D6 ...), accepted: the state is an unsigned byte: the switch tests it for < 0 after > 4: never true |
| orbit_ring.c | `orbit_ring_create` | 8C096C54 | 252 | **diff** | 46% alike; run: same on 25 calls |
| orbit_ring.c | `orbit_ring_spoke_place` | 8C096D48 | 120 | **diff** | 92% alike; run: same on 25 calls |
| orbit_ring.c | `orbit_ring_spoke_update` | 8C096DC0 | 124 | **diff** | 58% alike; run: same on 25 calls |
| orbit_ring.c | `orbit_ring_spoke_make` | 8C096E34 | 132 | **diff** | 73% alike; run: same on 25 calls |
| orbit_wave.c | `orbit_wave_update` | 8C097C2C | 160 | **diff** | 88% alike; run: same on 25 calls |
| orbit_wave.c | `orbit_wave_make` | 8C097CCC | 248 | **diff** | 55% alike; run: same on 25 calls |
| orbit_wave.c | `serpent_seg_draw` | 8C097DD0 | 240 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| orbit_wave.c | `serpent_seg_update` | 8C097EC8 | 188 | **diff** | 66% alike; run: same on 25 calls |
| orbit_wave.c | `serpent_seg_make` | 8C097F84 | 172 | **near** | differs in a doubled extu; run: same on 25 calls |
| orbit_wave.c | `serpent_seg_shot_a` | 8C098030 | 184 | **diff** | 71% alike; run: same on 25 calls |
| orbit_wave.c | `serpent_seg_shot_b` | 8C0980E4 | 176 | **diff** | 80% alike; run: same on 25 calls |
| orbit_wave.c | `serpent_draw` | 8C098318 | 320 | **diff** | 63% alike; run: same on 25 calls (calls noted, not run) |
| padrep.c | `pad_repeat_update` | 8C07FD70 | 164 | **diff** | 77% alike; run: same on 25 calls |
| padrep.c | `pad_repeat_frame` | 8C07FE10 | 24 | **match** |  |
| padrep.c | `pad_repeat_init` | 8C07FE28 | 44 | **match** |  |
| padrep.c | `pad_repeat_bits` | 8C0DDD84 | 44 | **match** | data |
| pair_fx.c | `pair_update` | 8C096188 | 76 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| pair_fx.c | `pair_create` | 8C0961D0 | 132 | **diff** | 50% alike; run: same on 25 calls (calls noted, not run) |
| pair_fx.c | `pair_model_a` | 8C09623C | 48 | **diff** | 46% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| pair_fx.c | `pair_model_b` | 8C09626C | 48 | **diff** | 46% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| pair_fx.c | `pair_draw` | 8C09629C | 444 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| pair_obj.c | `big_update` | 8C0971D4 | 592 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| pair_obj.c | `big_end` | 8C097438 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| pair_obj.c | `big_make` | 8C09744C | 372 | **diff** | 31% alike; run: same on 25 calls |
| part.c | `part_a_draw` | 8C093CAC | 336 | **diff** | 60% alike; run: same on 25 calls |
| part.c | `part_a_update` | 8C093E0C | 192 | **diff** | 79% alike; run: same on 25 calls |
| part.c | `part_a_end` | 8C093EC8 | 12 | **match** |  |
| part.c | `part_a_make` | 8C093ED4 | 172 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| part.c | `part_b_draw` | 8C093F84 | 308 | **diff** | 60% alike; run: same on 25 calls |
| part.c | `part_b_update` | 8C0940C8 | 216 | **diff** | 83% alike; run: same on 25 calls |
| part.c | `part_b_make` | 8C09419C | 128 | **match** |  |
| part.c | `part_c_draw` | 8C09421C | 304 | **diff** | 57% alike; run: same on 25 calls |
| part.c | `part_c_update` | 8C094360 | 184 | **diff** | 84% alike; run: same on 25 calls |
| part.c | `part_c_make` | 8C094414 | 132 | **match** |  |
| part_c_flight.c | `part_c_flight_step` | 8C0A8404 | 268 | **diff** | 51% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| part_launch.c | `part_b_spin_make` | 8C0A81EC | 88 | **match** |  |
| part_launch.c | `ship_burst_update` | 8C0A8244 | 320 | **diff** | 70% alike; run: same on 25 calls |
| part_launch.c | `ship_burst_make` | 8C0A8390 | 120 | **diff** | 78% alike; run: same on 25 calls |
| part_launch.c | `part_c_flight_make` | 8C0A8518 | 96 | **match** |  |
| part_launch.c | `part_b_fall_step` | 8C0A8578 | 176 | **diff** | 56% alike; run: same on 25 calls |
| part_launch.c | `part_b_fall_make` | 8C0A8628 | 84 | **match** |  |
| part_node_hooks.c | `stage4_part_hook_mat_2f4` | 8C0B8244 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `stage4_part_hook_mat_334` | 8C0B8258 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_0f4` | 8C0B8298 | 20 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_134` | 8C0B82A8 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_174` | 8C0B82BC | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_1b4` | 8C0B82D0 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_1f4` | 8C0B82E4 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_234` | 8C0B82F8 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_274` | 8C0B830C | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_mat_2b4` | 8C0B8320 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_translate_y` | 8C0B8334 | 24 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_translate_z` | 8C0B834C | 24 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| part_node_hooks.c | `boss_core_hook_translate_neg_z` | 8C0B8364 | 28 | **diff** | 57% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| path.c | `spline_steps` | 8C0797E8 | 164 | **near** | differs in order; run: same on 25 calls |
| path.c | `spline_slopes` | 8C079888 | 126 | **diff** | 32% alike; run: same on 25 calls |
| path.c | `spline_solve` | 8C079900 | 572 | **diff** | 29% alike; run: same on 25 calls |
| path.c | `path_free` | 8C079B10 | 36 | **match** |  |
| path.c | `path_open` | 8C079B34 | 480 | **diff** | 25% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CA00004 the game leaves 440464EE (529.577), ours 440464ED (529.577)) |
| path.c | `path_eval` | 8C079E80 | 1138 | **diff** | 17% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00358 the game leaves C292DA76 (-73.4267), ours C292DA3A (-73.4262)) |
| pause.c | `pause_init` | 8C08566C | 28 | **diff** | 93% alike; computed jump: blocks not compared; run: same on 25 calls |
| pause.c | `pause_press` | 8C085688 | 96 | **diff** | 33% alike; run: same on 25 calls |
| pause.c | `pause_text` | 8C0856E4 | 80 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| pause.c | `pause_menu` | 8C085734 | 1036 | **diff** | 39% alike; run: same on 25 calls (calls noted, not run); 9 of 414 instructions never run (8C085A32, 8C085A34, 8C085A36, 8C085A88 ...), accepted: the item is a byte of 0 to 2 (as the menu makes it): the (float) of item * 2 + 17 is never negative, so the unsigned fix-up of the conversion (8C085A32) never runs |
| pause.c | `pause_menu_create` | 8C085B58 | 56 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| petal.c | `petal_draw` | 8C0B5514 | 88 | **diff** | 80% alike; run: same on 25 calls (calls noted, not run) |
| petal.c | `petal_move` | 8C0B5570 | 92 | **diff** | 85% alike; run: same on 25 calls |
| petal.c | `petal_update` | 8C0B55CC | 464 | **diff** | 41% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| petal.c | `petal_make` | 8C0B5794 | 208 | **diff** | 43% alike; run: same on 25 calls |
| piece_at.c | `piece_at_make` | 8C0C36E0 | 92 | **diff** | 59% alike; run: same on 25 calls |
| piece_fx.c | `piece_update` | 8C08C36C | 136 | **diff** | 56% alike; run: same on 25 calls |
| piece_fx.c | `piece_create` | 8C08C404 | 216 | **diff** | 33% alike; run: same on 25 calls |
| piece_fx.c | `piece_spawn` | 8C08C4F4 | 80 | **diff** | 88% alike; run: same on 25 calls |
| piece_fx.c | `shot_hit_update` | 8C08C544 | 140 | **diff** | 87% alike; run: same on 25 calls |
| piece_fx.c | `shot_hit_create` | 8C08C5D0 | 208 | **diff** | 35% alike; run: same on 25 calls |
| play_data_draw.c | `play_data_draw` | 8C0D2CD0 | 1376 | **diff** | 41% alike; run: same on 139 calls; 2 of 619 instructions never run (8C0D309C, 8C0D309E), accepted: the chapter loop's first test (8C0D3096, 5 >= 1 on the constant 1) always holds, so its exit (8C0D309C) never runs |
| player.c | `player_model_draw` | 8C086B5C | 300 | **diff** | 69% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_shadow_draw` | 8C086C78 | 200 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_draw_path` | 8C086D40 | 184 | **diff** | 54% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_marker_draw` | 8C086DF8 | 212 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_draw_flat` | 8C086ECC | 148 | **diff** | 81% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_draw_q` | 8C086F60 | 328 | **diff** | 43% alike; run: same on 25 calls (calls noted, not run) |
| player.c | `player_clear_input` | 8C08705C | 52 | **diff** | 19% alike; run: same on 25 calls |
| player.c | `player_input_q` | 8C0870A8 | 596 | **diff** | 48% alike; run: same on 25 calls |
| player.c | `player_effect_create` | 8C0872E8 | 228 | **diff** | 32% alike; run: same on 25 calls |
| player.c | `player_mode_set` | 8C0873C8 | 92 | **diff** | 59% alike; run: same on 25 calls |
| player_fx.c | `hit_spark_draw` | 8C08802C | 148 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| player_fx.c | `hit_spark_update` | 8C0880C0 | 176 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| player_fx.c | `hit_spark_create` | 8C088178 | 180 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| player_fx.c | `ship_burst` | 8C088228 | 112 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| player_fx.c | `player_hit_set` | 8C0884A8 | 24 | **match** |  |
| player_fx.c | `hit_fx_draw` | 8C0884C0 | 96 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| player_fx.c | `hit_fx_update` | 8C088520 | 72 | **diff** | 64% alike; run: same on 25 calls |
| player_fx.c | `hit_fx_create` | 8C088564 | 240 | **diff** | 47% alike; run: same on 25 calls |
| player_fx.c | `sparks_burst_q` | 8C08C168 | 184 | **diff** | 68% alike; run: same on 25 calls |
| player_shot.c | `shot_draw_q` | 8C088664 | 532 | **diff** | 32% alike; run: same on 25 calls (calls noted, not run) |
| player_update.c | `player_fire_q` | 8C08742C | 916 | **diff** | 42% alike; run: same on 25 calls |
| player_update.c | `player_move` | 8C0877B4 | 620 | **diff** | 59% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run) |
| player_update.c | `player_home` | 8C087A00 | 56 | **diff** | 86% alike; run: same on 25 calls |
| player_update.c | `player_update_q` | 8C087A38 | 1268 | **diff** | 59% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run) |
| player_update.c | `player_pair_q` | 8C087F00 | 264 | **diff** | 52% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| player_update.c | `player_pair_create` | 8C088004 | 40 | **diff** | 75% alike; run: same on 25 calls |
| player_update.c | `player_create_q` | 8C088294 | 560 | **diff** | 55% alike; run: same on 25 calls |
| pod_fx.c | `pod_fx_end` | 8C0C4D50 | 28 | **diff** | 93% alike; run: same on 25 calls (calls noted, not run) |
| pod_fx.c | `pod_fx_make` | 8C0C4D6C | 296 | **diff** | 27% alike; run: same on 25 calls |
| polar_vel.c | `part_vel_polar` | 8C0A7D18 | 56 | **match** |  |
| puff.c | `dust_puff_draw` | 8C09DCD0 | 148 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| puff.c | `dust_puff_update` | 8C09DD6C | 56 | **diff** | 71% alike; run: same on 25 calls |
| puff.c | `dust_puff_create` | 8C09DDA8 | 236 | **diff** | 79% alike; run: same on 25 calls |
| puff.c | `puff_seq_update` | 8C09DE9C | 388 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| puff.c | `puff_seq_start` | 8C09E028 | 40 | **match** |  |
| puff_fx.c | `puff_grow_draw` | 8C09CC34 | 112 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| puff_fx.c | `puff_grow_update` | 8C09CCAC | 60 | **diff** | 50% alike; run: same on 25 calls |
| puff_fx.c | `puff_grow_create` | 8C09CCF0 | 132 | **diff** | 30% alike; run: same on 25 calls |
| puff_fx.c | `puff_shrink_draw` | 8C09CD7C | 112 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| puff_fx.c | `puff_shrink_update` | 8C09CDF4 | 36 | **near** | differs in a doubled extu; run: same on 25 calls |
| puff_fx.c | `puff_shrink_create` | 8C09CE18 | 132 | **diff** | 33% alike; run: same on 25 calls |
| pulse_arm.c | `pulse_arm_draw` | 8C0BF070 | 596 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| pulse_arm.c | `pulse_arm_update` | 8C0BF2C0 | 1616 | **diff** | 43% alike; run: same on 306 calls |
| pulse_arm.c | `pulse_arm_make` | 8C0BF8D8 | 208 | **diff** | 47% alike; run: same on 25 calls |
| pulse_arm.c | `pulse_arm_step` | 8C0BF9A8 | 416 | **diff** | 63% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| pulse_arm_spec.c | `pulse_arm_spec_make` | 8C0BFB38 | 164 | **diff** | 33% alike; run: same on 25 calls |
| quad_arm.c | `quad_arm_draw` | 8C0C8270 | 256 | **diff** | 39% alike; run: same on 25 calls (calls noted, not run) |
| quad_arm_make.c | `quad_arm_update` | 8C0C838C | 1196 | **diff** | 62% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 211 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD0002C the game leaves C062C130 (-3.54304), ours C062C138 (-3.54304)) |
| quad_arm_make.c | `quad_arm_node1_matrix` | 8C0C8840 | 12 | **match** |  |
| quad_arm_make.c | `quad_arm_node20_matrix` | 8C0C884C | 12 | **match** |  |
| quad_arm_make.c | `quad_arm_end` | 8C0C8858 | 20 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls |
| quad_arm_make.c | `quad_arm_make` | 8C0C8868 | 164 | **diff** | 43% alike; run: same on 25 calls |
| rail.c | `rail_probe_update` | 8C0AF408 | 92 | **diff** | 41% alike; run: same on 25 calls |
| rail.c | `rail_probe_make` | 8C0AF464 | 40 | **match** |  |
| rail.c | `rail_path_set` | 8C0AF48C | 164 | **diff** | 21% alike; run: same on 25 calls |
| rail.c | `rail_points` | 8C0AF538 | 228 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| rail.c | `rail_advance` | 8C0AF614 | 332 | **diff** | 24% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00144 the game leaves 41003080 (8.01184), ours 4100307C (8.01184)) |
| rail.c | `rail_draw` | 8C0AF768 | 136 | **diff** | 53% alike; run: same on 25 calls (calls noted, not run) |
| rail.c | `rail_zap_update` | 8C0AF7EC | 108 | **diff** | 30% alike; run: same on 25 calls |
| rail.c | `rail_zap_make` | 8C0AF858 | 52 | **match** |  |
| rail.c | `rail_update` | 8C0AF88C | 504 | **diff** | 45% alike; run: same on 25 calls |
| rail.c | `rail_mover_0` | 8C0AFA70 | 184 | **diff** | 72% alike; run: same on 25 calls |
| rail.c | `rail_mover_1` | 8C0AFB24 | 184 | **diff** | 72% alike; run: same on 25 calls |
| rail.c | `rail_mover_2` | 8C0AFBD8 | 308 | **diff** | 68% alike; computed jump: blocks not compared; run: same on 25 calls; 10 of 131 instructions never run (8C0AFBEA, 8C0AFBEC, 8C0AFCB8, 8C0AFCBA ...), accepted: the phase is an unsigned byte (extu.b), so its test for a negative phase (8C0AFBE6) always holds and the out-of-range jump below it (8C0AFBEA) never runs |
| rail.c | `rail_mover_3` | 8C0AFD10 | 260 | **diff** | 72% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| rail.c | `rail_make` | 8C0AFE0C | 452 | **diff** | 47% alike; run: same on 25 calls |
| ramp.c | `ramp_draw` | 8C0B5A90 | 132 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| ramp.c | `ramp_update` | 8C0B5B20 | 40 | **match** |  |
| ramp.c | `ramp_bar_draw` | 8C0B5B48 | 148 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| ramp.c | `ramp_bar_update` | 8C0B5BE8 | 128 | **diff** | 73% alike; run: same on 25 calls |
| ramp.c | `ramp_make` | 8C0B5C70 | 104 | **diff** | 65% alike; run: same on 25 calls |
| rand.c | `rand_seed_set` | 8C079524 | 12 | **match** |  |
| rand.c | `rand16` | 8C079530 | 28 | **match** |  |
| rand.c | `rand_f` | 8C07954C | 56 | **match** |  |
| rank.c | `rank_insert` | 8C084178 | 492 | **diff** | 12% alike; run: same on 25 calls |
| rank.c | `name_fix` | 8C084554 | 452 | **diff** | 3% alike; run: same on 25 calls |
| rank.c | `rank_enter` | 8C0846B0 | 56 | **match** |  |
| rank.c | `name_char` | 8C0846E8 | 120 | **diff** | 80% alike; computed jump: blocks not compared; run: same on 25 calls |
| rank.c | `name_code` | 8C084764 | 68 | **diff** | 53% alike; run: same on 25 calls |
| rank.c | `name_draw_sp` | 8C0847AC | 136 | **diff** | 46% alike; run: same on 25 calls |
| rank.c | `name_draw_bs` | 8C084830 | 136 | **diff** | 46% alike; run: same on 25 calls |
| rank.c | `name_draw_ed` | 8C0848B4 | 144 | **diff** | 43% alike; run: same on 25 calls |
| rank.c | `rank_draw` | 8C08493C | 1324 | **diff** | 20% alike; run: same on 25 calls; 6 of 599 instructions never run (8C08497E, 8C084980, 8C084CFA, 8C084CFC ...), accepted: the player is 0 or 1 (the two pads): the defaults of the tests "player == 0 or 1" (8C08497E, 8C084CFA) and the two branches that only a player 2 would take (the name entry is 0 or 1) |
| rank_board_draw.c | `rank_board_draw` | 8C0D2188 | 2720 | **diff** | 31% alike; run: same on 59 calls; 2 of 1223 instructions never run (8C0D2B12, 8C0D2B14), accepted: the quad is drawn after the branch on the bar's side 0 or 2; any other side but 1 and 3 (8C0D2B12: the update only makes it 0 to 3) would draw four vertices whose places nothing set, stack junk |
| rank_board_update.c | `rank_board_update` | 8C0D3308 | 2580 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 1355 calls; 2 of 1132 instructions never run (8C0D332A, 8C0D332C), accepted: the switch's test of the phase for below 0 (8C0D332A: cmp/pz on the halfword the routine has just zero-extended) never fails |
| rank_logo.c | `rank_logo_draw` | 8C0D1DBC | 144 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| rank_logo.c | `rank_logo_update` | 8C0D1E4C | 112 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| rank_logo.c | `rank_light_init` | 8C0D1EBC | 104 | **diff** | 23% alike; run: same on 25 calls |
| rank_logo.c | `rank_logo_make` | 8C0D1F20 | 64 | **match** |  |
| rank_rows.c | `rank_rows_reset` | 8C0D2048 | 60 | **diff** | 63% alike; run: same on 25 calls |
| rank_rows.c | `rank_rows_near` | 8C0D2088 | 88 | **diff** | 52% alike; run: same on 25 calls |
| rank_rows.c | `rank_rows_slide` | 8C0D20E0 | 160 | **diff** | 44% alike; run: same on 25 calls |
| rank_scene.c | `rank_bank_load` | 8C0D3CDC | 24 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| rank_scene.c | `rank_view_draw` | 8C0D3ED8 | 84 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| rank_scene.c | `rank_view_update` | 8C0D3F30 | 24 | **diff** | 67% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| rank_scene.c | `rank_env_init` | 8C0D3F48 | 240 | **diff** | 18% alike; run: same on 25 calls (calls noted, not run) |
| rank_scene.c | `rank_view_make` | 8C0D4078 | 56 | **match** |  |
| rank_task.c | `name_input` | 8C084FCC | 260 | **diff** | 48% alike; run: same on 25 calls |
| rank_task.c | `rank_task` | 8C0850C4 | 320 | **diff** | 72% alike; computed jump: blocks not compared; run: same on 25 calls |
| rank_task.c | `rank_start` | 8C08559C | 80 | **diff** | 82% alike; run: same on 25 calls |
| rank_task.c | `stage_rank_end` | 8C0855EC | 136 | **near** | differs in a doubled extu; run: same on 25 calls |
| rank_text.c | `rank_text_draw` | 8C0D1F60 | 220 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| rank_timeout.c | `rank_timeout_update` | 8C0D3260 | 112 | **diff** | 39% alike; run: same on 25 calls |
| rank_timeout.c | `rank_timeout_make` | 8C0D32D4 | 56 | **diff** | 82% alike; run: same on 25 calls |
| result.c | `bonus_keep_set` | 8C08EEA8 | 12 | **match** |  |
| result.c | `bonus_reset` | 8C08EEB4 | 12 | **match** |  |
| result.c | `bonus_add` | 8C08EEC0 | 16 | **match** |  |
| result.c | `banner_draw` | 8C08EED0 | 36 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| result.c | `banner_update` | 8C08EEF8 | 52 | **diff** | 58% alike; run: same on 25 calls (calls noted, not run) |
| result.c | `banner_create` | 8C08EF2C | 120 | **match** |  |
| result.c | `result_rank_pick` | 8C08EFA4 | 184 | **diff** | 49% alike; run: same on 25 calls |
| result.c | `result_draw` | 8C08F064 | 80 | **diff** | 32% alike; run: same on 25 calls (calls noted, not run) |
| result.c | `result_step` | 8C08F0C8 | 1236 | **diff** | 61% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 483 instructions never run (8C08F0E6, 8C08F0E8), accepted: the switch's compare against 0 (8C08F0E6): the state byte is read unsigned, never below 0 |
| result.c | `result_update` | 8C08F594 | 160 | **diff** | 89% alike; run: same on 25 calls |
| result.c | `result_create` | 8C08F630 | 344 | **diff** | 74% alike; run: same on 25 calls |
| result.c | `clear_bonus_update` | 8C08F788 | 424 | **diff** | 49% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 22 instructions never run (8C08F7A0, 8C08F7A2), accepted: the switch's compare against 0 (8C08F7A0): the state byte is read unsigned, never below 0 |
| result.c | `clear_bonus_create` | 8C08F928 | 188 | **diff** | 61% alike; run: same on 25 calls |
| result.c | `boss_timer_draw` | 8C08F9E8 | 96 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| result.c | `boss_timer_update` | 8C08FA48 | 356 | **diff** | 66% alike; run: same on 25 calls |
| result.c | `boss_timer_create` | 8C08FBA0 | 156 | **match** |  |
| result.c | `rank_names` | 8C0E0788 | 56 | **match** | data |
| ribbon.c | `ribbon_draw` | 8C0C890C | 456 | **diff** | 43% alike; run: same on 25 calls (calls noted, not run) |
| ribbon.c | `ribbon_update` | 8C0C8AFC | 1448 | **diff** | 58% alike; run: same on 480 calls |
| ribbon.c | `ribbon_make` | 8C0C9074 | 320 | **diff** | 52% alike; run: same on 25 calls |
| ring11_burst.c | `burst_piece_draw` | 8C0C42C4 | 208 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| ring11_burst.c | `burst_timer_update` | 8C0C4394 | 80 | **diff** | 57% alike; run: same on 25 calls |
| ring11_burst.c | `burst_timer_make` | 8C0C43E0 | 92 | **diff** | 17% alike; run: same on 25 calls |
| ring11_burst.c | `ring11_make` | 8C0C4460 | 128 | **diff** | 58% alike; run: same on 25 calls |
| ring11_burst.c | `piece_end_burst` | 8C0C44F0 | 128 | **diff** | 72% alike; run: same on 25 calls |
| ring_bolt.c | `ring_bolt_draw` | 8C0CC480 | 324 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| ring_bolt.c | `ring_bolt_update` | 8C0CC5C4 | 480 | **diff** | 74% alike; run: same on 25 calls |
| ring_bolt.c | `ring_bolt_make` | 8C0CC7A0 | 332 | **diff** | 52% alike; run: same on 25 calls |
| ring_bolts.c | `ring_bolts_update` | 8C0CA678 | 624 | **diff** | 41% alike; run: same on 25 calls |
| ring_fall.c | `ring_place` | 8C0AEC7C | 160 | **near** | differs in order; run: same on 25 calls |
| ring_fall.c | `ring_step` | 8C0AED1C | 156 | **diff** | 55% alike; run: same on 25 calls |
| ring_fall.c | `ring_make` | 8C0AEDC0 | 308 | **diff** | 45% alike; run: same on 25 calls |
| ring_fx.c | `wave_ring_in` | 8C08E6C4 | 168 | **diff** | 21% alike; run: same on 25 calls |
| ring_fx.c | `wave_ring_out` | 8C08E780 | 180 | **diff** | 32% alike; run: same on 25 calls |
| ring_fx.c | `ring_task_draw` | 8C08E840 | 320 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| ring_part.c | `ring_part_burst` | 8C096458 | 1292 | **diff** | 40% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00710 the game leaves C1BF5DEB (-23.9209), ours C1BF5DEC (-23.9209)); 5 of 566 instructions never run (8C096484, 8C096486, 8C096812, 8C096814 ...), accepted: the switch is on a byte the game zero-extends, so its test for a negative state (8C096480-8C096486) never holds; and the unsigned fix-up of the beam's step count (8C096812-8C096816, adds 2^32 when the float is negative) never runs, since a count shifted right by 2 is never negative |
| ring_part.c | `ring_part_init` | 8C096944 | 128 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| ring_part.c | `ring_part_beam` | 8C096EC8 | 660 | **diff** | 55% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: at 8CD00030 the game leaves 44BE22B0 (1521.08), ours 44BE22AF (1521.08)) |
| ring_part.c | `ring_part_start` | 8C097168 | 108 | **diff** | 83% alike; run: same on 25 calls (calls noted, not run) |
| ring_piece.c | `ring_piece_draw` | 8C0C2D30 | 232 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| ring_piece.c | `ring_piece_update` | 8C0C2E14 | 732 | **diff** | 46% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| ring_piece.c | `ring_piece_task_make` | 8C0C3114 | 136 | **diff** | 56% alike; run: same on 25 calls |
| ring_piece.c | `ring_piece_place` | 8C0C31A0 | 68 | **near** | differs in constants; run: same on 25 calls |
| ring_piece.c | `ring_piece_step` | 8C0C31E4 | 504 | **diff** | 60% alike; run: same on 25 calls |
| ring_piece.c | `ring_piece_make` | 8C0C33D0 | 164 | **diff** | 59% alike; run: same on 25 calls |
| ring_piece.c | `ring12_update` | 8C0C3470 | 88 | **diff** | 86% alike; run: same on 25 calls |
| ring_piece.c | `ring12_make` | 8C0C34C8 | 112 | **diff** | 73% alike; run: same on 25 calls |
| ring_piece.c | `ring_piece_shoot` | 8C0C3538 | 428 | **diff** | 47% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| ring_shot.c | `ring_shot_place` | 8C0C4EB4 | 96 | **match** |  |
| ring_shot.c | `ring_shot_step` | 8C0C4F14 | 160 | **diff** | 54% alike; run: same on 25 calls |
| ring_shot.c | `ring_shot_make` | 8C0C4FB0 | 148 | **diff** | 57% alike; run: same on 25 calls |
| ring_wave.c | `ring_wave_a` | 8C0CA42C | 200 | **diff** | 25% alike; run: same on 25 calls |
| ring_wave.c | `ring_wave_b` | 8C0CA4F4 | 184 | **diff** | 34% alike; run: same on 25 calls |
| ring_wave.c | `ring_wave_c` | 8C0CA5B8 | 188 | **diff** | 34% alike; run: same on 25 calls |
| rotor.c | `rotor_draw` | 8C0B4110 | 320 | **diff** | 69% alike; run: same on 25 calls (calls noted, not run) |
| rotor.c | `rotor_settle` | 8C0B4258 | 84 | **diff** | 43% alike; run: same on 25 calls |
| rotor.c | `rotor_make` | 8C0B530C | 48 | **diff** | 71% alike; run: same on 25 calls |
| rotor_blade.c | `rotor_blade_draw` | 8C0B533C | 136 | **diff** | 81% alike; run: same on 25 calls (calls noted, not run) |
| rotor_blade.c | `rotor_blade_update` | 8C0B53C4 | 240 | **diff** | 43% alike; run: same on 25 calls |
| rotor_shot.c | `rotor_shot_draw` | 8C0B3B60 | 156 | **diff** | 69% alike; run: same on 25 calls (calls noted, not run) |
| rotor_shot.c | `rotor_shot_burst` | 8C0B3BFC | 180 | **diff** | 59% alike; run: same on 25 calls |
| rotor_shot.c | `rotor_shot_update` | 8C0B3CB0 | 992 | **diff** | 43% alike; run: same on 23 calls |
| rotor_shot.c | `rotor_shot_make` | 8C0B4088 | 136 | **diff** | 76% alike; run: same on 25 calls |
| rotor_update.c | `rotor_update` | 8C0B42A8 | 4192 | **diff** | 59% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 354 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00B28 the game leaves 407C5D7F (3.94321), ours 407C5D80 (3.94321)); 2 of 1860 instructions never run (8C0B42D0, 8C0B42D2), accepted: the switch's test for a state below 0 (8C0B42D0) never holds: the state is a byte the game zero-extends |
| s1_dusk.c | `dusk_fog` | 8C09E9D8 | 132 | **diff** | 44% alike; run: same on 25 calls |
| s1_dusk.c | `dusk_start` | 8C09EA74 | 28 | **match** |  |
| s1_dusk.c | `dusk_update` | 8C09EA90 | 308 | **diff** | 82% alike; computed jump: blocks not compared; run: same on 25 calls |
| s1_dusk.c | `dusk_create` | 8C09EBC4 | 60 | **match** |  |
| s1_dusk.c | `dusk_banner_init` | 8C09EC00 | 20 | **near** | differs in constants; run: same on 25 calls |
| s1_dusk.c | `dusk_banner_update` | 8C09EC10 | 40 | **diff** | 70% alike; run: same on 25 calls |
| s1_dusk.c | `dusk_banner_create` | 8C09EC38 | 24 | **match** |  |
| s1_dusk.c | `dusk_begin` | 8C09EC50 | 28 | **match** |  |
| s1_intro.c | `intro_banner_draw` | 8C09EC6C | 80 | **diff** | 22% alike; run: same on 25 calls (calls noted, not run) |
| s1_intro.c | `intro_banner_update` | 8C09ECD8 | 112 | **diff** | 41% alike; run: same on 25 calls |
| s1_intro.c | `intro_banner_create` | 8C09ED44 | 100 | **diff** | 78% alike; run: same on 25 calls |
| s1_intro.c | `intro_star_draw` | 8C09EDAC | 100 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| s1_intro.c | `intro_star_update` | 8C09EE18 | 44 | **match** |  |
| s1_intro.c | `intro_star_create` | 8C09EE44 | 128 | **match** |  |
| s1_intro.c | `intro_begin` | 8C09EEC4 | 192 | **near** | differs in a doubled extu; run: same on 25 calls |
| s1_intro.c | `intro_update` | 8C09EF80 | 3616 | **diff** | 49% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| s1_intro_draw.c | `intro_draw` | 8C09FD10 | 416 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| s1_intro_draw.c | `intro_end` | 8C09FED0 | 12 | **match** |  |
| s1_intro_draw.c | `intro_create` | 8C09FEDC | 360 | **diff** | 56% alike; run: same on 25 calls |
| satellite.c | `satellite_place` | 8C0AD754 | 136 | **diff** | 35% alike; run: same on 25 calls |
| satellite_fx.c | `satellite_update` | 8C0AD954 | 668 | **diff** | 64% alike; run: same on 25 calls |
| satellite_fx.c | `satellite_make` | 8C0ADBF8 | 228 | **diff** | 41% alike; run: same on 25 calls |
| sb_teardown.c | `sb_destroy_global_chain` | 8C078010 | 40 | **diff** | 60% alike; run: same on 25 calls |
| sb_teardown.c | `sb_static_initializers` | 8C078040 | 4 | **diff** | 0% alike; run: same on 25 calls; 8 of 21 instructions never run (8C078050, 8C078052, 8C078054, 8C078056 ...), accepted: the table has no routines: the start and the end are the same address (8C117208), so the call in the loop never runs |
| sbinit.c | `sbInitSystem` | 8C078A8C | 244 | **diff** | 55% alike; run: same on 25 calls (calls noted, not run) |
| sbinit.c | `sbExitSystem` | 8C078BA0 | 120 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| sbinit.c | `sb_constructors` | 8C078C20 | 64 | **match** |  |
| sbinit.c | `sb_destructors` | 8C078C60 | 64 | **match** |  |
| scatter.c | `scatter_draw` | 8C0954DC | 124 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| scatter.c | `scatter_update` | 8C09555C | 332 | **diff** | 66% alike; run: same on 25 calls (calls noted, not run) |
| scatter.c | `scatter_create` | 8C0956B4 | 176 | **near** | differs in a doubled extu; run: same on 25 calls |
| scene_env.c | `scene_env_draw` | 8C0D065C | 104 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| scene_env.c | `scene_env_update` | 8C0D06D8 | 56 | **diff** | 54% alike; run: same on 25 calls (calls noted, not run) |
| scene_env.c | `scene_env_init` | 8C0D0718 | 204 | **diff** | 8% alike; run: same on 25 calls (calls noted, not run) |
| scene_env.c | `scene_env_end` | 8C0D0810 | 12 | **match** |  |
| scene_env.c | `scene_env_make` | 8C0D081C | 92 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| score.c | `score_units_add` | 8C085208 | 72 | **diff** | 53% alike; run: same on 25 calls |
| score.c | `score_record_stage` | 8C085250 | 304 | **diff** | 15% alike; run: same on 25 calls |
| score.c | `score_both` | 8C08531C | 168 | **diff** | 12% alike; run: same on 25 calls |
| score.c | `rank_check` | 8C0853E8 | 420 | **diff** | 25% alike; run: same on 25 calls |
| screen.c | `screen_init` | 8C07A2E4 | 220 | **diff** | 63% alike; run: same on 25 calls (calls noted, not run) |
| screen.c | `view_reset` | 8C07A3BC | 64 | **match** |  |
| screen.c | `fade_set` | 8C07A3FC | 40 | **match** |  |
| screen.c | `fade_draw` | 8C07A424 | 80 | **diff** | 68% alike; run: same on 25 calls (calls noted, not run) |
| screen.c | `color_split` | 8C07A474 | 160 | **diff** | 12% alike; run: same on 25 calls |
| screen.c | `color_lerp` | 8C07A504 | 276 | **diff** | 44% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00020 the game leaves DF6569A0 (-1.65309e+19), ours FF64E9A0 (-3.04277e+38)) |
| screen.c | `fade_update` | 8C07A610 | 280 | **diff** | 31% alike; run: same on 25 calls |
| screen.c | `fade_start` | 8C07A788 | 152 | **diff** | 76% alike; run: same on 25 calls |
| screen.c | `fade_stop` | 8C07A81C | 52 | **near** | differs in a doubled extu; run: same on 25 calls |
| screen.c | `fade_reset` | 8C07A84C | 20 | **match** |  |
| screen.c | `tex_reload_flush` | 8C07A860 | 84 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| screen.c | `pal_names` | 8C0DD9CC | 16 | **match** | data |
| screen.c | `fade_quad` | 8C0DD9DC | 64 | **match** | data |
| script.c | `chain_popup_draw` | 8C082690 | 848 | **diff** | 54% alike; run: same on 25 calls (calls noted, not run) |
| script.c | `chain_popup_update` | 8C082A30 | 200 | **diff** | 83% alike; run: same on 25 calls |
| script.c | `chain_popup_create` | 8C082AF8 | 420 | **diff** | 64% alike; run: same on 25 calls |
| script.c | `chain_add` | 8C082CA0 | 200 | **diff** | 68% alike; run: same on 25 calls |
| script.c | `chain_reset` | 8C082D60 | 24 | **match** |  |
| script.c | `power_add` | 8C082D78 | 184 | **diff** | 82% alike; run: same on 25 calls |
| script.c | `power_sub` | 8C082E28 | 36 | **match** |  |
| script.c | `script_op00` | 8C082E4C | 4 | **match** |  |
| script.c | `script_op01` | 8C082E50 | 44 | **match** |  |
| script.c | `script_op02` | 8C082E7C | 24 | **match** |  |
| script.c | `script_op03` | 8C082E94 | 40 | **match** |  |
| script.c | `script_op04` | 8C082EBC | 32 | **near** | differs in a doubled extu; run: same on 25 calls |
| script.c | `script_op05` | 8C082EDC | 44 | **match** |  |
| script.c | `script_op06` | 8C082F08 | 32 | **match** |  |
| script.c | `script_op07` | 8C082F28 | 104 | **match** |  |
| script.c | `script_op08` | 8C082F90 | 18 | **match** |  |
| script.c | `script_op09` | 8C082FA4 | 18 | **match** |  |
| script.c | `script_op0a` | 8C082FB8 | 20 | **match** |  |
| script.c | `script_op0b` | 8C082FCC | 22 | **match** |  |
| script.c | `script_op0c` | 8C082FE4 | 24 | **match** |  |
| script.c | `script_op0d` | 8C082FFC | 60 | **match** |  |
| script.c | `script_op0e` | 8C083038 | 60 | **match** |  |
| script.c | `script_op0f` | 8C083074 | 60 | **match** |  |
| script.c | `script_op10` | 8C0830B0 | 60 | **match** |  |
| script.c | `script_op11` | 8C0830EC | 60 | **match** |  |
| script.c | `script_op12` | 8C083128 | 28 | **match** |  |
| script.c | `script_op13` | 8C083144 | 60 | **match** |  |
| script.c | `script_op14` | 8C083180 | 68 | **diff** | 62% alike; run: same on 25 calls |
| script.c | `script_op15` | 8C0831C4 | 60 | **match** |  |
| script.c | `script_op16` | 8C083200 | 12 | **match** |  |
| script.c | `script_op17` | 8C08320C | 60 | **match** |  |
| script.c | `script_op18` | 8C083248 | 56 | **diff** | 61% alike; run: same on 25 calls |
| script.c | `script_op19` | 8C083280 | 60 | **match** |  |
| script.c | `stage_brake_update` | 8C0832BC | 52 | **match** |  |
| script.c | `stage_brake_create` | 8C0832F0 | 96 | **diff** | 52% alike; run: same on 25 calls |
| script.c | `script_op1a` | 8C083348 | 52 | **match** |  |
| script.c | `script_run` | 8C08337C | 96 | **diff** | 58% alike; run: same on 25 calls |
| script.c | `stage_join` | 8C0833DC | 176 | **match** |  |
| script.c | `stage_join_both` | 8C08348C | 24 | **match** |  |
| script.c | `stage_continue_voice` | 8C0834A4 | 92 | **match** |  |
| script.c | `stage_task_draw` | 8C083500 | 588 | **diff** | 76% alike; run: same on 25 calls |
| script.c | `stage_task_update` | 8C083730 | 592 | **diff** | 43% alike; run: same on 25 calls |
| script.c | `stage_task_end` | 8C083970 | 24 | **match** |  |
| script.c | `stage_begin_q` | 8C083988 | 436 | **diff** | 72% alike; run: same on 25 calls |
| script.c | `script_ops` | 8C0E0010 | 108 | **match** | data |
| sd2_snd.c | `sdSndClearFxPrg` | 8C063CF4 | 80 | **diff** | 62% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndMemAllocateBank` | 8C063D44 | 12 | **diff** | 17% alike; computed jump: blocks not compared; run: same on 25 calls |
| sd2_snd.c | `sdSndMemBlockAllocate` | 8C063D48 | 412 | **diff** | 12% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndMemBlockGetMap` | 8C063EE4 | 372 | **diff** | 16% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndMemClear` | 8C06405C | 60 | **diff** | 33% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndMemWriteWord` | 8C0641FC | 80 | **diff** | 48% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndSetFxPrg` | 8C0642FC | 140 | **diff** | 37% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndSetMasterVol` | 8C064388 | 88 | **diff** | 50% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndSetPanMode` | 8C0643E4 | 116 | **diff** | 53% alike; run: same on 25 calls |
| sd2_snd.c | `sdSndStopAll` | 8C064460 | 148 | **diff** | 27% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysErrTrap` | 8C064510 | 56 | **diff** | 32% alike; computed jump: blocks not compared; run: same on 25 calls |
| sd2_sys.c | `sdSysFinish` | 8C064548 | 200 | **diff** | 37% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysHostCmdOnce` | 8C06461C | 48 | **diff** | 54% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysG2DmaGetSoftInterrupt` | 8C064648 | 100 | **diff** | 36% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysG2DmaSetSoftInterrupt` | 8C0646C0 | 84 | **diff** | 31% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysHostCmdBufFlush` | 8C064728 | 140 | **diff** | 43% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysServer` | 8C0647AC | 80 | **diff** | 25% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysSetErrCallback` | 8C06480C | 64 | **diff** | 66% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysSetSlotNum` | 8C06484C | 192 | **diff** | 43% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysVsyncServer` | 8C064918 | 96 | **diff** | 31% alike; run: same on 25 calls |
| sd2_sys.c | `sdSysInit` | 8C06498C | 280 | **diff** | 30% alike; run: same on 25 calls |
| sd2_sys.c | `sdUtilCalculationFade` | 8C064AA4 | 96 | **diff** | 52% alike; run: same on 25 calls |
| sd_a_arm7.c | `sdArm7ResetKeep` | 8C05D390 | 96 | **diff** | 17% alike; run: same on 25 calls |
| sd_a_arm7.c | `sdArm7ResetRel` | 8C05D400 | 104 | **diff** | 8% alike; run: same on 25 calls |
| sd_a_bank.c | `sdBankDownloadCalculateCheckSum` | 8C05DA5C | 192 | **diff** | 15% alike; run: same on 25 calls |
| sd_a_bank.c | `sdBankIsHeader` | 8C05DB40 | 172 | **diff** | 47% alike; run: same on 25 calls |
| sd_a_drv.c | `sdDrvCheckExecute` | 8C05DBFC | 136 | **diff** | 51% alike; run: same on 25 calls |
| sd_a_drv.c | `sdDrvGetExecCounter` | 8C05DE1C | 112 | **diff** | 54% alike; run: same on 25 calls |
| sd_a_drv.c | `sdDrvGetInfo` | 8C05DE90 | 312 | **diff** | 15% alike; run: same on 25 calls |
| sd_a_finish.c | `sdDrvFinish` | 8C05DC84 | 392 | **diff** | 22% alike; run: same on 25 calls |
| sd_a_init.c | `sdDrvInit` | 8C05DF8C | 432 | **diff** | 26% alike; run: same on 25 calls (calls noted, not run) |
| sd_b_drv.c | `sdDrvMidiSeqSetSpeed` | 8C05E13C | 120 | **diff** | 40% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvMidiSetPan` | 8C05E1C4 | 112 | **diff** | 39% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvMidiSetPitch` | 8C05E23C | 116 | **diff** | 40% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvMidiSetVol` | 8C05E2C0 | 112 | **diff** | 39% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvPstmSetPan` | 8C05E338 | 200 | **diff** | 36% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvPstmSetPitch` | 8C05E3F8 | 252 | **diff** | 35% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvPstmSetVol` | 8C05E4E8 | 200 | **diff** | 36% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvShotSetPan` | 8C05E5A8 | 116 | **diff** | 43% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvShotSetPitch` | 8C05E620 | 124 | **diff** | 40% alike; run: same on 25 calls |
| sd_b_drv.c | `sdDrvShotSetVol` | 8C05E6A4 | 116 | **diff** | 43% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmd2ndBufInit` | 8C05E71C | 168 | **diff** | 35% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmd2ndBufSend` | 8C05E7C8 | 280 | **diff** | 39% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmdPrimBufFlush` | 8C05E8D8 | 144 | **diff** | 14% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmdPrimBufFlushCallback` | 8C05E94C | 132 | **diff** | 27% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmdPrimBufInit` | 8C05E9E0 | 224 | **diff** | 29% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmdPrimBufSet` | 8C05EA94 | 120 | **diff** | 37% alike; run: same on 25 calls |
| sd_b_host.c | `sdHostCmdServer` | 8C05EB10 | 104 | **diff** | 42% alike; run: same on 25 calls |
| sd_b_host.c | `FUN_8c05eb6c` | 8C05EB6C | 216 | **diff** | 31% alike; run: same on 25 calls |
| sd_b_memblk.c | `sdMemBlkCpuTransfer` | 8C05ED50 | 184 | **diff** | 36% alike; run: same on 25 calls |
| sd_b_memblk.c | `sdMemBlkDestroy` | 8C05EEAC | 176 | **diff** | 15% alike; run: same on 25 calls; 8 of 116 instructions never run (8C05EF34, 8C05EF36, 8C05EF38, 8C05EF3A ...), accepted: the wait loop 8C05EF34 to 8C05EF42 (for a busy block) is never entered: its test tst r5,r5 is on r5, which the delay slot of the branch before it zeroes, so the branch always skips it |
| sd_b_start.c | `FUN_8c05ec34` | 8C05EC34 | 180 | **diff** | 37% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sd_memblk_exec_real_trap` | 8C05F2FC | 48 | **diff** | 54% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkExecuteRealUseCallback` | 8C05F328 | 68 | **diff** | 56% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkExecuteUserSetCallback` | 8C05F370 | 68 | **diff** | 56% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkGetRealUseSz` | 8C05F3B8 | 104 | **diff** | 17% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkGetUserSetCallback` | 8C05F4A8 | 116 | **diff** | 17% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkGetUserSetPtr` | 8C05F530 | 104 | **diff** | 17% alike; run: same on 25 calls |
| sd_c_memblk_cb.c | `sdMemBlkGetUserSetSz` | 8C05F5A8 | 104 | **diff** | 17% alike; run: same on 25 calls |
| sd_c_memblk_queue.c | `sdMemBlkQueueGetPushNum` | 8C05F778 | 68 | **diff** | 62% alike; run: same on 25 calls |
| sd_c_memblk_queue.c | `sdMemBlkQueueInit` | 8C05F7B8 | 248 | **diff** | 32% alike; run: same on 25 calls |
| sd_c_memblk_queue.c | `sdMemBlkQueuePop` | 8C05F8A8 | 152 | **diff** | 9% alike; run: same on 25 calls |
| sd_c_memblk_queue.c | `sdMemBlkQueuePush` | 8C05F990 | 180 | **diff** | 12% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkDestroyAll` | 8C05EFC0 | 164 | **diff** | 13% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkDmaTransfer` | 8C05F084 | 336 | **diff** | 18% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sd_memblk_dma_fail` | 8C05F21A | 16 | **diff** | 25% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkEndTransferHandller` | 8C05F234 | 188 | **diff** | 24% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkInit` | 8C05F620 | 300 | **diff** | 23% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkServer` | 8C05FA68 | 116 | **diff** | 22% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkSetTransferMode` | 8C05FCC0 | 116 | **diff** | 22% alike; run: same on 25 calls |
| sd_c_memblk_xfer.c | `sdMemBlkTransfer` | 8C05FE60 | 364 | **diff** | 23% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiClose` | 8C05FFE4 | 172 | **diff** | 48% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiCloseAll` | 8C060088 | 168 | **diff** | 32% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetDrctLev` | 8C060140 | 136 | **diff** | 53% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetErr` | 8C0601C4 | 264 | **diff** | 34% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetFlg` | 8C0602C8 | 240 | **diff** | 31% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetFxInLev` | 8C0603AC | 136 | **diff** | 53% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetPan` | 8C060430 | 136 | **diff** | 53% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetPitch` | 8C0604B4 | 140 | **diff** | 47% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetStat` | 8C06053C | 236 | **diff** | 36% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiGetVol` | 8C06062C | 136 | **diff** | 53% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiOpen` | 8C0606B0 | 140 | **diff** | 53% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiResetPrm` | 8C060734 | 112 | **diff** | 54% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiPrmDefault` | 8C0607AC | 148 | **diff** | 35% alike; run: same on 25 calls |
| sd_d_midi.c | `sdMidiSeqContinue` | 8C060820 | 96 | **diff** | 60% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqGetCurAdr` | 8C060884 | 132 | **diff** | 52% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqGetSpeed` | 8C060904 | 140 | **diff** | 47% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqGetTotalBeatTime` | 8C06098C | 116 | **diff** | 50% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqPause` | 8C0609FC | 108 | **diff** | 37% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqPlay` | 8C060A80 | 220 | **diff** | 31% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqStop` | 8C060C34 | 108 | **diff** | 37% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSeqStopAll` | 8C060CB8 | 76 | **diff** | 68% alike; run: same on 25 calls |
| sd_e_midi.c | `sdMidiSetFxInLev` | 8C060F20 | 128 | **diff** | 30% alike; run: same on 25 calls |
| sd_e_midi_par.c | `sdMidiSeqSetSpeed` | 8C060B70 | 208 | **diff** | 37% alike; run: same on 25 calls |
| sd_e_midi_par.c | `sdMidiSetPan` | 8C060FB4 | 200 | **diff** | 35% alike; run: same on 25 calls |
| sd_e_midi_par.c | `sdMidiSetVol` | 8C0610CC | 200 | **diff** | 35% alike; run: same on 25 calls |
| sd_e_mlt.c | `mlt_set_mode` | 8C061068 | 88 | **diff** | 52% alike; run: same on 25 calls |
| sd_e_mlt.c | `sdMltDownloadEx` | 8C061180 | 48 | **diff** | 54% alike; run: same on 25 calls |
| sd_e_mlt.c | `mlt_download_ex_work` | 8C0611AC | 608 | **diff** | 18% alike; run: same on 25 calls |
| sd_e_mlt.c | `sdMltDownloadExFinish` | 8C0614DA | 88 | **diff** | 11% alike; computed jump: blocks not compared; run: same on 25 calls |
| sd_e_module.c | `sdModuleCheckPort` | 8C061544 | 68 | **diff** | 74% alike; run: same on 25 calls |
| sd_e_module.c | `sdModuleClose` | 8C06158C | 60 | **diff** | 47% alike; run: same on 25 calls |
| sd_e_module.c | `sdModuleOpen` | 8C0615C8 | 244 | **diff** | 16% alike; run: same on 25 calls |
| sd_f_shot_fade.c | `sdShotSetPan` | 8C063A58 | 200 | **diff** | 35% alike; run: same on 25 calls |
| sd_f_shot_fade.c | `sdShotSetVol` | 8C063B70 | 200 | **diff** | 35% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetCurAdr` | 8C062FE0 | 76 | **diff** | 55% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetDrctLev` | 8C063034 | 140 | **diff** | 46% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetErr` | 8C0630BC | 172 | **diff** | 52% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetFlg` | 8C063168 | 248 | **diff** | 36% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetFxInLev` | 8C063254 | 140 | **diff** | 46% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetPan` | 8C0632DC | 140 | **diff** | 46% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetPitch` | 8C063364 | 144 | **diff** | 43% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetTotalSmpFrame` | 8C0634D8 | 124 | **diff** | 47% alike; run: same on 25 calls |
| sd_f_shot_get.c | `sdShotGetVol` | 8C063550 | 128 | **diff** | 45% alike; run: same on 25 calls |
| sd_f_shot_open.c | `sdShotOpen` | 8C0635C8 | 160 | **diff** | 40% alike; run: same on 25 calls |
| sd_f_shot_play.c | `sdShotPlay` | 8C063670 | 220 | **diff** | 30% alike; run: same on 25 calls |
| sd_f_shot_prm.c | `sdShotResetPrm` | 8C063760 | 92 | **diff** | 52% alike; run: same on 25 calls |
| sd_f_shot_prm.c | `sdShotSetDefaultPrm` | 8C0637C4 | 120 | **diff** | 48% alike; run: same on 25 calls |
| sd_f_shot_server.c | `sdShotServer` | 8C063838 | 456 | **diff** | 17% alike; run: same on 25 calls |
| sd_f_shot_set.c | `sdShotSetFxInLev` | 8C0639E4 | 108 | **diff** | 48% alike; run: same on 25 calls |
| sd_f_shot_set.c | `sdShotSetReleaseMode` | 8C063B0C | 92 | **diff** | 54% alike; run: same on 25 calls |
| sd_f_shot_stat.c | `sdShotGetStat` | 8C0633F0 | 224 | **diff** | 45% alike; run: same on 25 calls |
| sd_f_shot_stop.c | `sdShotStop` | 8C063C24 | 108 | **diff** | 37% alike; run: same on 25 calls |
| sd_f_shot_stop.c | `sdShotStopAll` | 8C063CA8 | 76 | **diff** | 68% alike; run: same on 25 calls |
| sd_g_memxfer.c | `FUN_8c0618b8` | 8C0618B8 | 148 | **diff** | 36% alike; run: same on 25 calls; 1 of 65 instructions never run (8C0618FC), accepted: the size is 0 or more once the checks have passed (a negative one is refused before), so the game's add of 3 to a negative size (8C0618FC) never runs |
| sd_g_module.c | `sdModuleRefInit` | 8C0616F0 | 648 | **diff** | 9% alike; run: same on 25 calls; 11 of 199 instructions never run (8C0617F2, 8C0617F4, 8C0617F6, 8C0617F8 ...), accepted: a loop (8C0617F2-8C061806, after the stream records are marked) is guarded by a test of r5, which the routine sets to 0 at its start and never changes: the test is always true, so the loop never runs (no input can reach it) |
| sd_g_pstm_mem.c | `sdPstmGetCurAdr` | 8C061B0C | 276 | **diff** | 33% alike; run: same on 25 calls |
| sd_g_pstm_mem.c | `sdPstmIsTransferWaveData` | 8C061C20 | 340 | **diff** | 31% alike; run: same on 25 calls |
| sd_g_pstm_mem.c | `sdPstmOnMemServer` | 8C061D5C | 464 | **diff** | 24% alike; run: same on 25 calls |
| sd_g_pstm_play.c | `sdPstmPlay` | 8C061FA4 | 456 | **diff** | 13% alike; run: same on 25 calls |
| sd_g_pstm_play.c | `sdPstmCalcHzToBaseNote` | 8C0621A0 | 108 | **diff** | 22% alike; run: same on 25 calls |
| sd_g_pstm_reset.c | `sdPstmResetPrm` | 8C062210 | 212 | **diff** | 37% alike; run: same on 25 calls |
| sd_g_pstm_reset.c | `sdPstmResetPrmWrk` | 8C0622E4 | 204 | **diff** | 8% alike; run: same on 25 calls |
| sd_g_pstm_stop.c | `sdPstmClose` | 8C061958 | 240 | **diff** | 23% alike; run: same on 25 calls |
| sd_g_pstm_stop.c | `sdPstmCloseAll` | 8C061A54 | 144 | **diff** | 11% alike; run: same on 25 calls |
| sd_g_pstm_stop.c | `sdPstmOnMemStop` | 8C061F2C | 128 | **diff** | 39% alike; run: same on 25 calls |
| sd_h_pstm_server.c | `sdPstmServer` | 8C062398 | 764 | **diff** | 7% alike; run: same on 25 calls |
| sd_h_pstm_set.c | `sdPstmSetPan` | 8C0626D0 | 372 | **diff** | 18% alike; run: same on 25 calls |
| sd_h_pstm_set.c | `sdPstmSetPitch` | 8C06283C | 388 | **diff** | 16% alike; run: same on 25 calls |
| sd_h_pstm_set.c | `sdPstmSetVol` | 8C0629A8 | 372 | **diff** | 19% alike; run: same on 25 calls |
| sd_h_pstm_stop.c | `sdPstmStop` | 8C062B10 | 180 | **diff** | 46% alike; run: same on 25 calls |
| sd_h_pstm_stop.c | `sdPstmStopWrk` | 8C062BC4 | 176 | **diff** | 41% alike; run: same on 25 calls |
| sd_h_pstm_xfer.c | `sdPstmTransferWaveData` | 8C062C70 | 440 | **diff** | 23% alike; run: same on 25 calls |
| sd_h_pstm_xfer.c | `sd_pstm_xfer_real_cb` | 8C062E32 | 56 | **diff** | 29% alike; computed jump: blocks not compared; run: same on 25 calls |
| sd_h_shot_close.c | `sdShotClose` | 8C062E84 | 144 | **diff** | 36% alike; run: same on 25 calls |
| sd_h_shot_close.c | `sdShotCloseAll` | 8C062F28 | 144 | **diff** | 10% alike; run: same on 25 calls |
| sd_i_mem_read.c | `sdSndMemRead32` | 8C06409C | 68 | **diff** | 35% alike; run: same on 25 calls |
| sd_i_mem_read.c | `sdSndMemRead8` | 8C0640EC | 64 | **diff** | 22% alike; run: same on 25 calls |
| sd_i_mem_read.c | `sdSndMemRead16` | 8C064128 | 64 | **diff** | 22% alike; run: same on 25 calls |
| sd_i_mem_read.c | `sdSndMemRead32Copy` | 8C064170 | 68 | **diff** | 35% alike; run: same on 25 calls |
| sd_i_mem_read.c | `sdSndMemRead8Copy` | 8C0641C0 | 64 | **diff** | 22% alike; run: same on 25 calls |
| sd_i_mem_write.c | `sdSndMemWrite32` | 8C064254 | 80 | **diff** | 48% alike; run: same on 25 calls |
| sd_i_mem_write.c | `sdSndMemWrite8` | 8C0642AC | 80 | **diff** | 42% alike; run: same on 25 calls |
| sd_j_dl.c | `FUN_8c05d478` | 8C05D478 | 476 | **diff** | 18% alike; run: same on 25 calls (calls noted, not run) |
| sd_j_dl.c | `sdBankDownloadSimple` | 8C05D5D6 | 292 | **diff** | 23% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sd_j_dl.c | `sdBankDownloadCallback` | 8C05D6BC | 192 | **diff** | 36% alike; run: same on 25 calls (calls noted, not run) |
| sd_j_seg.c | `FUN_8c05d774` | 8C05D774 | 664 | **diff** | 20% alike; run: same on 25 calls (calls noted, not run) |
| sd_j_seg.c | `mlt_download_ex_cb` | 8C06138C | 332 | **diff** | 13% alike; run: same on 25 calls (calls noted, not run) |
| sd_k_midi_server.c | `sdMidiServer` | 8C060D04 | 572 | **diff** | 14% alike; run: same on 25 calls |
| sd_l_dlcb.c | `sdBankDownloadExCallback` | 8C05D9A8 | 220 | **diff** | 18% alike; run: same on 25 calls |
| sd_log10.c | `sd_log10_checked` | 8C074E68 | 84 | **diff** | 38% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkCheck` | 8C05ECE0 | 112 | **diff** | 61% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkCreate` | 8C05EDE8 | 208 | **diff** | 42% alike; run: same on 25 calls; 3 of 81 instructions never run (8C05EE18, 8C05EE1A, 8C05EE1C), accepted: sd_state is set by sdSysInit before any sound call; the read of sd_state->memblk (address 0x4C, the boot ROM on the board) comes before the check, so the branch only follows that read |
| sd_memblk.c | `sdMemBlkGetStat` | 8C05F430 | 132 | **diff** | 41% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetPrm` | 8C05FAE8 | 180 | **diff** | 38% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetRealUseCallback` | 8C05FB88 | 44 | **diff** | 27% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetRealUseAll` | 8C05FBB8 | 156 | **diff** | 44% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetRealUsePtr` | 8C05FC48 | 36 | **diff** | 22% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetRealUseSz` | 8C05FC70 | 36 | **diff** | 22% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetStat` | 8C05FC98 | 36 | **diff** | 22% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetUserSetCallback` | 8C05FD50 | 44 | **diff** | 27% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetUserSetAll` | 8C05FD80 | 156 | **diff** | 44% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetUserSetPtr` | 8C05FE10 | 36 | **diff** | 22% alike; run: same on 25 calls |
| sd_memblk.c | `sdMemBlkSetUserSetSz` | 8C05FE38 | 36 | **diff** | 22% alike; run: same on 25 calls |
| seeker.c | `seeker_draw` | 8C091A24 | 336 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| seeker.c | `seeker_update` | 8C091B84 | 1056 | **diff** | 68% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD01870 the game leaves 3E29FB5A (0.165998), ours 3E29FB5C (0.165998)) |
| seeker.c | `seeker_create` | 8C091FB8 | 300 | **diff** | 69% alike; run: same on 25 calls |
| seeker.c | `seeker_create_a` | 8C0920F0 | 36 | **diff** | 44% alike; computed jump: blocks not compared; run: same on 25 calls |
| serpent.c | `serpent_update` | 8C098510 | 1600 | **diff** | 59% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 2 of 685 instructions never run (8C09872A, 8C09872C), accepted: the switch on the state byte tests it for below 0 (8C09872A): the byte is read unsigned, so it never is |
| serpent.c | `serpent_end` | 8C098B38 | 20 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls |
| serpent.c | `serpent_create` | 8C098B48 | 512 | **diff** | 69% alike; run: same on 25 calls |
| serpent.c | `serpent_group_update` | 8C098D40 | 204 | **diff** | 83% alike; run: same on 25 calls |
| serpent.c | `serpent_group_create` | 8C098E0C | 112 | **near** | differs in order; run: same on 25 calls |
| shape_pts.c | `shape_matrix_save` | 8C0C517C | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls |
| shape_pts.c | `shape_points_a` | 8C0C5190 | 76 | **diff** | 37% alike; run: same on 25 calls |
| shape_pts.c | `shape_points_b` | 8C0C51F0 | 88 | **diff** | 43% alike; run: same on 25 calls |
| shape_pts.c | `shape_draw` | 8C0C52AC | 128 | **diff** | 33% alike; run: same on 25 calls (calls noted, not run) |
| shard.c | `shard_draw` | 8C095310 | 172 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| shard.c | `shard_update` | 8C0953CC | 132 | **diff** | 85% alike; run: same on 25 calls (calls noted, not run) |
| shard.c | `shard_create` | 8C095454 | 136 | **diff** | 74% alike; run: same on 25 calls |
| ship_aim.c | `aim_at_players` | 8C0CA394 | 152 | **diff** | 79% alike; run: same on 25 calls |
| ship_emit.c | `ship_glow_draw` | 8C0A1EF4 | 336 | **diff** | 31% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: call 4 of the routine: the game sprite_draw_here_nearer(0x40200000, 0x1840000, 0x10a02, cdcce6c0cdcc66c0, 0x0), ours sprite_draw_here_nearer(0x40200000, 0x1840000, 0x10a02, cecce6c0cecc66c0, 0x0)) |
| ship_emit.c | `ship_draw` | 8C0A2064 | 876 | **diff** | 39% alike; run: same on 25 calls |
| ship_emit.c | `ship_trail_calc` | 8C0A23F0 | 244 | **diff** | 40% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_debris_emit` | 8C0A2504 | 280 | **diff** | 34% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_emit_one` | 8C0A2620 | 176 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_seq_draw` | 8C0A26CC | 216 | **diff** | 36% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_seq_update` | 8C0A27C0 | 216 | **diff** | 52% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_seq_create` | 8C0A288C | 68 | **match** |  |
| ship_emit.c | `ship_flash_burst` | 8C0A28D0 | 308 | **diff** | 56% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: call 18 of the routine: the game flash_create(0x0, stack, 9a99e9bf67661fc000000000, 0x2, 0xffffff81, 0x0, 0x0, 0x0, 0x3f79999a, 0x3fc00000), ours flash_create(0x0, stack, 9a99e9bf66661fc000000000, 0x2, 0xffffff81, 0x0, 0x0, 0x0, 0x3f79999a, 0x3fc00000)) |
| ship_emit.c | `ship_part_a_update` | 8C0A2A14 | 488 | **diff** | 28% alike; run: same on 25 calls (calls noted, not run) |
| ship_emit.c | `ship_part_b_update` | 8C0A2C18 | 496 | **diff** | 26% alike; run: same on 25 calls (calls noted, not run) |
| ship_fx.c | `glow_draw` | 8C0896A8 | 208 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| ship_fx.c | `glow_update` | 8C08976C | 228 | **diff** | 61% alike; run: same on 25 calls |
| ship_fx.c | `glow_create` | 8C089860 | 132 | **diff** | 56% alike; run: same on 25 calls |
| ship_fx.c | `charge_draw` | 8C0898E8 | 192 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| ship_fx.c | `charge_update` | 8C0899B8 | 240 | **diff** | 32% alike; run: same on 25 calls |
| ship_fx.c | `charge_create` | 8C089AC4 | 100 | **diff** | 36% alike; run: same on 25 calls |
| ship_fx.c | `ring_draw` | 8C089B2C | 172 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| ship_fx.c | `ring_update` | 8C089BD8 | 140 | **diff** | 20% alike; run: same on 25 calls |
| ship_fx.c | `ring_create` | 8C089C7C | 148 | **diff** | 19% alike; run: same on 25 calls |
| ship_pair.c | `ship_pair_flares` | 8C0B6578 | 136 | **diff** | 38% alike; run: same on 25 calls (calls noted, not run) |
| ship_pair.c | `ship_pair_start` | 8C0B65FC | 340 | **diff** | 4% alike; run: same on 25 calls |
| ship_pair.c | `ship_pair_follow` | 8C0B67DC | 112 | **diff** | 23% alike; run: same on 25 calls |
| ship_pair.c | `ship_pair_return` | 8C0B6858 | 236 | **diff** | 7% alike; run: same on 25 calls |
| ship_pair.c | `ship_pair_frame` | 8C0B69BC | 380 | **diff** | 44% alike; run: same on 25 calls (calls noted, not run) |
| ship_pair.c | `ship_pair_launch` | 8C0B6B48 | 248 | **diff** | 36% alike; run: same on 25 calls |
| ship_pair.c | `ship_pair_point` | 8C0B6C38 | 300 | **diff** | 47% alike; run: same on 25 calls (calls noted, not run) |
| ship_pair.c | `FUN_8c0b6d64` | 8C0B6D64 | 1312 | **diff** | 46% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 73 calls; 2 of 606 instructions never run (8C0B6D8A, 8C0B6D8C), accepted: the signed state is tested for negative only after the unsigned test: never negative there |
| ship_pair_make.c | `ship_pair_create` | 8C0B72B0 | 296 | **diff** | 32% alike; run: same on 25 calls |
| ship_pair_make.c | `ship_pair_rise_create` | 8C0B797C | 288 | **diff** | 31% alike; run: same on 25 calls |
| ship_pair_rise.c | `ship_pair_rise_start` | 8C0B73F0 | 416 | **diff** | 20% alike; run: same on 25 calls |
| ship_pair_rise.c | `ship_pair_rise_goal` | 8C0B75A4 | 232 | **diff** | 34% alike; run: same on 25 calls |
| ship_pair_rise.c | `ship_pair_rise` | 8C0B768C | 760 | **diff** | 59% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 343 instructions never run (8C0B76A6, 8C0B76A8), accepted: the signed state is tested for negative only after the unsigned test: never negative there |
| ship_part.c | `ship_part_step` | 8C0A7D50 | 608 | **diff** | 66% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| ship_part.c | `ship_part_make` | 8C0A7FA4 | 176 | **diff** | 59% alike; run: same on 25 calls |
| ship_part.c | `part_b_spin_step` | 8C0A8064 | 392 | **diff** | 74% alike; run: same on 25 calls |
| ship_pull.c | `pull_follow` | 8C0C0F08 | 120 | **diff** | 32% alike; run: same on 25 calls |
| ship_pull.c | `pull_fly` | 8C0C0F84 | 276 | **diff** | 4% alike; run: same on 25 calls |
| ship_pull.c | `pull_event` | 8C0C1128 | 284 | **diff** | 38% alike; run: same on 25 calls |
| ship_pull.c | `pull_out_a` | 8C0C1250 | 228 | **diff** | 19% alike; run: same on 25 calls |
| ship_pull.c | `pull_update` | 8C0C1340 | 1072 | **diff** | 56% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 117 calls; 2 of 455 instructions never run (8C0C135C, 8C0C135E), accepted: the test for a state below 0 (8C0C1358) never holds: the state is a byte the game zero-extends |
| ship_pull.c | `pull_make` | 8C0C174C | 308 | **diff** | 55% alike; run: same on 25 calls |
| ship_pull.c | `pull_start` | 8C0C1884 | 364 | **diff** | 12% alike; run: same on 25 calls |
| ship_pull.c | `pull_out_b` | 8C0C1A24 | 216 | **diff** | 19% alike; run: same on 25 calls |
| ship_pull.c | `pull_fly_goal` | 8C0F6D04 | 24 | **match** | data |
| ship_pull.c | `pull_fly_vel` | 8C0F6D1C | 24 | **match** | data |
| ship_pull.c | `pull_start_goal` | 8C0F6D40 | 24 | **match** | data |
| ship_pull.c | `pull_start_vel` | 8C0F6D58 | 24 | **match** | data |
| shot.c | `shot_update_q` | 8C088874 | 416 | **diff** | 76% alike; run: same on 25 calls |
| shot.c | `shot_create_q` | 8C088A08 | 212 | **diff** | 55% alike; run: same on 25 calls |
| shot.c | `angle_diff` | 8C088B00 | 52 | **diff** | 8% alike; run: same on 25 calls |
| shot.c | `laser_draw` | 8C088B48 | 504 | **diff** | 55% alike; run: same on 25 calls |
| shot.c | `laser_update` | 8C088D44 | 1948 | **diff** | 58% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| shot.c | `laser_create` | 8C0894CC | 476 | **diff** | 49% alike; run: same on 25 calls |
| shot_fly.c | `piece_make` | 8C0A6DF8 | 336 | **diff** | 31% alike; run: same on 25 calls |
| shot_fly.c | `piece_move` | 8C0A6F68 | 88 | **match** |  |
| shot_fly.c | `piece_make_fly` | 8C0A6FC0 | 80 | **near** | differs in constants and order; run: same on 25 calls |
| shot_fly.c | `piece_make_glow` | 8C0A700C | 88 | **diff** | 64% alike; run: same on 25 calls |
| shot_fly.c | `shot_fly_update` | 8C0A7060 | 252 | **diff** | 82% alike; run: same on 25 calls |
| shot_fly.c | `shot_fly_make` | 8C0A715C | 240 | **diff** | 67% alike; run: same on 25 calls |
| shot_fly.c | `shot_flares_make` | 8C0A7464 | 648 | **diff** | 70% alike; computed jump: blocks not compared; run: same on 25 calls |
| shot_fly.c | `piece_fall` | 8C0A76C0 | 28 | **match** |  |
| shot_fly.c | `piece_make_fall` | 8C0A76DC | 336 | **diff** | 73% alike; run: same on 25 calls |
| shot_fx.c | `shot_side_reset` | 8C0A5F64 | 144 | **diff** | 7% alike; run: same on 25 calls |
| shot_fx.c | `shot_task_start` | 8C0A6744 | 312 | **diff** | 53% alike; run: same on 25 calls |
| shot_fx.c | `hit_marker_draw` | 8C0A6888 | 72 | **match** |  |
| shot_fx.c | `hit_marker_update` | 8C0A68D0 | 32 | **diff** | 75% alike; run: same on 25 calls |
| shot_fx.c | `hit_marker_make` | 8C0A68F0 | 76 | **match** |  |
| shot_fx.c | `shot_part_draw` | 8C0A6BF8 | 176 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| shot_fx.c | `shot_part_update` | 8C0A6CA4 | 340 | **diff** | 60% alike; run: same on 25 calls |
| shot_model.c | `shot_node_draw` | 8C0A9510 | 48 | **diff** | 54% alike; computed jump: blocks not compared; run: same on 25 calls |
| shot_model.c | `shot_model_update` | 8C0A96F8 | 452 | **diff** | 48% alike; run: same on 25 calls |
| shot_model.c | `shot_model_end` | 8C0A98B4 | 64 | **near** | differs in constants; run: same on 25 calls |
| shot_model.c | `shot_model_make` | 8C0A98F4 | 292 | **diff** | 33% alike; run: same on 25 calls |
| shot_pair.c | `shot_pair_draw` | 8C0AE520 | 152 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| shot_pair.c | `shot_pair_step` | 8C0AE5BC | 96 | **diff** | 79% alike; run: same on 25 calls |
| shot_pair.c | `shot_pair_spawn` | 8C0AE61C | 136 | **diff** | 54% alike; run: same on 25 calls |
| shot_pair.c | `shot_pair_make` | 8C0AE6A8 | 20 | **match** |  |
| shot_pair.c | `shot_pair_limit_step` | 8C0AE6BC | 52 | **diff** | 77% alike; run: same on 25 calls |
| shot_pair.c | `shot_pair_limit_make` | 8C0AE6F4 | 20 | **match** |  |
| shot_pair.c | `shot_pair_fire` | 8C0AE708 | 164 | **near** | differs in order; run: same on 25 calls |
| shot_spark.c | `edge_spark_step` | 8C0A724C | 240 | **diff** | 34% alike; run: same on 25 calls |
| shot_spark.c | `edge_spark_make` | 8C0A7348 | 136 | **diff** | 76% alike; run: same on 25 calls |
| shot_spark.c | `shot_edge_update` | 8C0A73CC | 156 | **diff** | 64% alike; run: same on 25 calls |
| shot_spark.c | `bounce_part_step` | 8C0A7810 | 252 | **diff** | 56% alike; run: same on 25 calls |
| shower.c | `shower_step` | 8C0AEBDC | 84 | **near** | differs in a doubled extu; run: same on 25 calls |
| shower.c | `shower_make` | 8C0AEC30 | 76 | **near** | differs in order; run: same on 25 calls |
| shower.c | `shower_grid_make` | 8C0AF2F8 | 276 | **diff** | 44% alike; run: same on 25 calls |
| side_ctl.c | `side_ctl_place` | 8C0CF790 | 188 | **diff** | 36% alike; run: same on 25 calls |
| side_ctl.c | `side_ctl_fire` | 8C0CF868 | 284 | **diff** | 45% alike; run: same on 25 calls |
| side_ctl.c | `side_ctl_make` | 8C0D0204 | 416 | **diff** | 54% alike; run: same on 25 calls |
| side_ctl_update.c | `side_ctl_update` | 8C0CF994 | 2068 | **diff** | 53% alike; computed jump: blocks not compared; run: same on 620 calls; 4 of 923 instructions never run (8C0CF9B0, 8C0CF9B2, 8C0CFEBA, 8C0CFEBC), accepted: the switch's test for a state below 0 (8C0CF9AC) never holds: the state is a byte the game zero-extends; and in state 3 the test frame < 0x104 (8C0CFEB6) always holds after frame < 0x100 did, so its exit (8C0CFEBA) never runs |
| side_mark.c | `side_mark_draw` | 8C0D42AC | 168 | **diff** | 30% alike; run: same on 25 calls (calls noted, not run) |
| side_mark.c | `side_mark_make` | 8C0D4388 | 112 | **diff** | 62% alike; run: same on 25 calls |
| side_mark.c | `side_mark_start` | 8C0D4400 | 80 | **diff** | 92% alike; run: same on 25 calls (calls noted, not run) |
| side_show.c | `side_show_update` | 8C0B10E4 | 3136 | **diff** | 72% alike; computed jump: blocks not compared; run: same on 138 calls; 2 of 1276 instructions never run (8C0B110A, 8C0B110C), accepted: the state byte is unsigned, so the switch's test for a negative state (8C0B110A) never holds |
| six_part.c | `six_part_draw` | 8C0CCA10 | 360 | **diff** | 50% alike; run: same on 25 calls (calls noted, not run) |
| six_part.c | `six_part_make` | 8C0CCF94 | 80 | **match** |  |
| six_part_update.c | `six_part_update` | 8C0CCBA0 | 1012 | **diff** | 77% alike; computed jump: blocks not compared; run: same on 257 calls; 2 of 430 instructions never run (8C0CCBB8, 8C0CCBBA), accepted: the switch's test for a state below 0 (8C0CCBB8) never holds: the state is a byte the game zero-extends |
| slot_seq.c | `slot_seq_draw` | 8C0C919C | 256 | **diff** | 22% alike; run: same on 25 calls |
| slot_seq.c | `slot_seq_update` | 8C0C92C4 | 284 | **diff** | 61% alike; run: same on 25 calls |
| slot_seq.c | `slot_seq_make` | 8C0C93E8 | 80 | **near** | differs in order; run: same on 25 calls |
| slot_spread.c | `slot_spread_set` | 8C0C5ACC | 136 | **diff** | 51% alike; run: same on 25 calls (calls noted, not run) |
| sndstereo.c | `snd_set_stereo` | 8C07D618 | 120 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_set_mono` | 8C07D690 | 128 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_init` | 8C07D710 | 348 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_close` | 8C07D86C | 88 | **match** |  |
| sound.c | `snd_bank_free` | 8C07D8C4 | 44 | **match** |  |
| sound.c | `sfx_bank_load_q` | 8C07D8F0 | 376 | **diff** | 39% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_port_find` | 8C07DAB4 | 322 | **diff** | 32% alike; run: same on 25 calls |
| sound.c | `snd_midi_start` | 8C07DC00 | 328 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_midi_play` | 8C07DD44 | 36 | **match** |  |
| sound.c | `snd_midi_wait_update` | 8C07DD68 | 88 | **match** |  |
| sound.c | `snd_midi_wait_set` | 8C07DDC0 | 64 | **match** |  |
| sound.c | `snd_midi_speed` | 8C07DE00 | 28 | **match** |  |
| sound.c | `snd_midi_stop` | 8C07DE1C | 96 | **match** |  |
| sound.c | `snd_midi_vol` | 8C07DE7C | 28 | **match** |  |
| sound.c | `snd_midi_move` | 8C07DE98 | 100 | **diff** | 84% alike; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_midi_pause` | 8C07DEF8 | 52 | **match** |  |
| sound.c | `snd_midi_resume` | 8C07DF2C | 44 | **match** |  |
| sound.c | `snd_midi_play_wait` | 8C07DF58 | 100 | **match** |  |
| sound.c | `snd_midi_stop_all` | 8C07DFBC | 100 | **match** |  |
| sound.c | `snd_pos_vol` | 8C07E020 | 72 | **near** | differs in a doubled extu; run: same on 25 calls |
| sound.c | `snd_pos_pan` | 8C07E068 | 60 | **diff** | 80% alike; run: same on 25 calls |
| sound.c | `snd_shot_start` | 8C07E0A0 | 292 | **diff** | 49% alike; run: same on 25 calls |
| sound.c | `snd_shot_play` | 8C07E1B0 | 36 | **match** |  |
| sound.c | `snd_shot_stop_all` | 8C07E1D4 | 76 | **match** |  |
| sound.c | `snd_shot_move` | 8C07E220 | 168 | **diff** | 90% alike; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_shot_pause` | 8C07E2C8 | 52 | **match** |  |
| sound.c | `snd_shot_resume` | 8C07E2FC | 44 | **match** |  |
| sound.c | `snd_shot_stop` | 8C07E328 | 96 | **match** |  |
| sound.c | `snd_shot_fade_update` | 8C07E388 | 44 | **match** |  |
| sound.c | `snd_shot_fade` | 8C07E3B4 | 156 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_stop_all` | 8C07E450 | 44 | **match** |  |
| sound.c | `snd_frame` | 8C07E47C | 660 | **diff** | 98% alike; run: same on 25 calls (calls noted, not run) |
| sound.c | `snd_midi_playing` | 8C07E710 | 68 | **match** |  |
| sound.c | `snd_shot_playing` | 8C07E754 | 68 | **match** |  |
| spark.c | `spark_draw` | 8C08BFC0 | 128 | **diff** | 86% alike; run: same on 25 calls (calls noted, not run) |
| spark.c | `spark_update` | 8C08C040 | 120 | **diff** | 88% alike; run: same on 25 calls |
| spark.c | `spark_create` | 8C08C0BC | 156 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| spark_arc.c | `spark_fan_step` | 8C0C6488 | 624 | **diff** | 46% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD008E4 the game leaves 41C80001 (25), ours 41C80000 (25)) |
| spark_arc.c | `spark_aim_step` | 8C0C690C | 560 | **diff** | 46% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD008E8 the game leaves BFEA367B (-1.82979), ours BFEA367A (-1.82979)) |
| spark_arc.c | `spark_piece_make` | 8C0C6B44 | 104 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| spark_mat.c | `spark_mat_draw` | 8C0CE638 | 124 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| spark_mat.c | `spark_mat_update` | 8C0CE6B4 | 132 | **diff** | 64% alike; run: same on 25 calls |
| spark_mat.c | `spark_mat_make` | 8C0CE73C | 284 | **diff** | 58% alike; run: same on 25 calls |
| spark_part.c | `part_b_turned_draw` | 8C0A8C5C | 68 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| spark_part.c | `part_b_shot_make` | 8C0A8CAC | 244 | **diff** | 57% alike; run: same on 25 calls |
| spark_part.c | `spark_step` | 8C0A8F80 | 208 | **diff** | 78% alike; run: same on 25 calls |
| spark_part.c | `spark_make` | 8C0A9050 | 152 | **diff** | 54% alike; run: same on 25 calls |
| spark_part.c | `spark_side_make` | 8C0A90E4 | 96 | **match** |  |
| spark_part.c | `spark_rec_make` | 8C0A9144 | 28 | **match** |  |
| spark_rise.c | `spark_rise_draw` | 8C0C265C | 224 | **diff** | 45% alike; run: same on 25 calls (calls noted, not run) |
| spark_rise.c | `spark_rise_step` | 8C0C2748 | 212 | **diff** | 59% alike; run: same on 25 calls |
| spark_rise.c | `spark_rise_make` | 8C0C281C | 164 | **diff** | 71% alike; run: same on 25 calls |
| spark_seq.c | `spark_seq_update` | 8C0A9160 | 504 | **diff** | 59% alike; run: same on 25 calls |
| spark_seq.c | `spark_seq_make` | 8C0A9354 | 80 | **match** |  |
| spark_seq.c | `spark_seq_event_make` | 8C0A93A4 | 28 | **diff** | 57% alike; computed jump: blocks not compared; run: same on 25 calls |
| spark_seq.c | `spark_flash_draw` | 8C0A93C0 | 316 | **diff** | 48% alike; run: same on 25 calls (calls noted, not run) |
| spark_seq.c | `spark_obj_draw` | 8C0A9540 | 452 | **diff** | 56% alike; run: same on 25 calls |
| spark_stream.c | `spark_stream_part_step` | 8C0C28B4 | 312 | **diff** | 38% alike; run: same on 25 calls |
| spark_stream.c | `spark_stream_part_init` | 8C0C29E0 | 148 | **diff** | 65% alike; run: same on 25 calls |
| spark_stream.c | `spark_stream_part` | 8C0C2A74 | 48 | **match** |  |
| spark_stream.c | `spark_stream_update` | 8C0C2AA4 | 440 | **diff** | 48% alike; run: same on 25 calls |
| spark_stream.c | `spark_stream_make` | 8C0C2C48 | 244 | **diff** | 62% alike; run: same on 25 calls |
| spin_fx.c | `spin_update` | 8C08D6CC | 320 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| spin_fx.c | `spin_create` | 8C08D804 | 208 | **diff** | 75% alike; run: same on 25 calls |
| spin_fx.c | `spin_create_for` | 8C08D8D0 | 52 | **diff** | 81% alike; run: same on 25 calls |
| spin_piece.c | `spin_piece_update` | 8C0A7B9C | 64 | **diff** | 34% alike; computed jump: blocks not compared; run: same on 25 calls |
| spiral.c | `spiral_point` | 8C0A9A24 | 96 | **match** |  |
| spiral.c | `spiral_update` | 8C0A9A84 | 432 | **diff** | 63% alike; run: same on 25 calls |
| spiral.c | `spiral_make` | 8C0A9C1C | 168 | **diff** | 77% alike; run: same on 25 calls |
| spoke.c | `spoke_arm_draw` | 8C0B258C | 576 | **diff** | 45% alike; run: same on 25 calls |
| spoke.c | `spoke_arm_update` | 8C0B27DC | 1592 | **diff** | 45% alike; run: same on 33 calls |
| spoke.c | `spoke_arm_make` | 8C0B2DD8 | 208 | **diff** | 61% alike; run: same on 25 calls |
| spoke.c | `spoke_arm_state` | 8C0B2EA8 | 404 | **diff** | 77% alike; run: same on 25 calls |
| spoke.c | `spoke_arm_spec_make` | 8C0B3040 | 108 | **diff** | 37% alike; run: same on 25 calls |
| spoke.c | `spoke_ctl_update` | 8C0B30A4 | 352 | **diff** | 73% alike; run: same on 25 calls |
| spoke.c | `spoke_ctl_make` | 8C0B31FC | 180 | **diff** | 48% alike; run: same on 25 calls |
| spoke.c | `spoke_track` | 8C0B32AC | 204 | **diff** | 52% alike; run: same on 25 calls |
| spoke.c | `spoke_step` | 8C0B336C | 336 | **diff** | 75% alike; run: same on 25 calls |
| spoke.c | `spoke_part_dying` | 8C0B34B8 | 24 | **match** |  |
| spoke.c | `spoke_make` | 8C0B34D0 | 440 | **diff** | 20% alike; run: same on 25 calls |
| spray.c | `piece_burst` | 8C0901B4 | 476 | **diff** | 74% alike; run: same on 25 calls |
| spray.c | `kill_fx` | 8C0904D0 | 152 | **diff** | 55% alike; run: same on 25 calls (calls noted, not run) |
| spray.c | `kill_fx_b` | 8C090568 | 128 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| spread.c | `spread_piece_make` | 8C0C05D8 | 80 | **match** |  |
| spread.c | `spread_piece_spawn` | 8C0C0628 | 124 | **diff** | 52% alike; run: same on 25 calls |
| spread.c | `spread_emit_update` | 8C0C06A8 | 328 | **diff** | 57% alike; run: same on 25 calls |
| spread.c | `spread_emit_make` | 8C0C07F8 | 132 | **diff** | 86% alike; run: same on 25 calls |
| spread_ship.c | `spread_ship_part_draw` | 8C0C087C | 240 | **diff** | 76% alike; run: same on 25 calls (calls noted, not run) |
| spread_ship.c | `spread_ship_draw` | 8C0C0964 | 32 | **match** |  |
| spread_ship.c | `spread_ship_blend` | 8C0C0984 | 344 | **diff** | 40% alike; run: same on 25 calls |
| spread_ship.c | `spread_ship_step` | 8C0C0B04 | 52 | **near** | differs in constants; run: same on 25 calls |
| spread_ship.c | `spread_ship_setup` | 8C0C0CA8 | 484 | **diff** | 7% alike; run: same on 25 calls |
| spread_wave.c | `spread_wave_close` | 8C0C0B34 | 168 | **diff** | 33% alike; run: same on 25 calls |
| spread_wave.c | `spread_wave_burst` | 8C0C0BE4 | 200 | **diff** | 40% alike; run: same on 25 calls |
| sprite.c | `draw_blend` | 8C07AFB0 | 148 | **diff** | 76% alike; run: same on 25 calls (calls noted, not run) |
| sprite.c | `sprite_tex` | 8C07B044 | 152 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| sprite.c | `sprite_draw_3d` | 8C07B0E4 | 232 | **diff** | 78% alike; run: same on 25 calls |
| sprite.c | `sprite_draw_here` | 8C07B1C8 | 128 | **near** | differs in order; run: same on 25 calls |
| sprite.c | `sprite_draw_here_nearer` | 8C07B244 | 136 | **near** | differs in order; run: same on 25 calls |
| sprite.c | `sprite_draw_here_z` | 8C07B2C8 | 124 | **near** | differs in order; run: same on 25 calls |
| sprite.c | `sprite_quad_field` | 8C07B340 | 280 | **diff** | 39% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| sprite.c | `sprite_quad_field_scaled` | 8C07B454 | 360 | **diff** | 34% alike; run: same on 25 calls |
| sprite.c | `sprite_quad_aspect` | 8C07B580 | 628 | **diff** | 32% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000C0 the game leaves 43CD06D7 (410.053), ours 43CD06D6 (410.053)) |
| sprite.c | `sprite_quad_size` | 8C07B804 | 448 | **diff** | 39% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00090 the game leaves 4336A0FB (182.629), ours 4336A0FA (182.629)) |
| sprite.c | `sprite_quad_pos` | 8C07B9C4 | 556 | **diff** | 44% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00090 the game leaves 422893CD (42.1443), ours 422893CC (42.1443)) |
| sprite.c | `sprite_quad_plain` | 8C07BBD4 | 416 | **diff** | 40% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000A8 the game leaves C1A1138E (-20.1345), ours C1A1138C (-20.1345)) |
| sprite.c | `sprite_quad_aspect_scaled` | 8C07BD74 | 680 | **diff** | 36% alike; run: same on 25 calls |
| sprite.c | `sprite_quad_size_scaled` | 8C07C034 | 504 | **diff** | 30% alike; run: same on 25 calls |
| sprite.c | `sprite_quad_pos_scaled` | 8C07C204 | 624 | **diff** | 43% alike; run: same on 25 calls |
| sprite.c | `draw_color_a` | 8C0DD998 | 4 | **match** | data |
| sprite.c | `draw_color_b` | 8C0DD99C | 4 | **match** | data |
| sprite2d.c | `sprite_quad_plain_scaled` | 8C07C43C | 468 | **diff** | 32% alike; run: same on 25 calls |
| sprite2d.c | `sprite_draw_pos` | 8C07C5F0 | 172 | **diff** | 72% alike; run: same on 25 calls |
| sprite2d.c | `sprite_quads` | 8C0DDA4C | 64 | **match** | data |
| sprite_text.c | `sprite_digits_draw` | 8C0D087C | 152 | **diff** | 63% alike; run: same on 25 calls (calls noted, not run) |
| sprite_text.c | `sprite_text_draw` | 8C0D1678 | 220 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| st_banks.c | `st_load_bg00` | 8C0D40B0 | 24 | **match** |  |
| st_banks.c | `st_load_obj00` | 8C0D40C8 | 24 | **match** |  |
| st_enemy.c | `st_enemy_draw` | 8C0D4528 | 224 | **diff** | 51% alike; run: same on 25 calls (calls noted, not run) |
| st_enemy.c | `st_enemy_update` | 8C0D4608 | 764 | **diff** | 46% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run) |
| st_enemy.c | `st_enemy_create` | 8C0D4908 | 136 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| st_enemy.c | `st_enemy_vec` | 8C116E40 | 12 | **match** | data |
| st_enemy.c | `st_enemy_scale` | 8C116E4C | 8 | **match** | data |
| st_enemy.c | `st_enemy_tab_a` | 8C116E54 | 8 | **match** | data |
| st_enemy.c | `st_enemy_tab_b` | 8C116E5C | 8 | **match** | data |
| st_load.c | `st_load_obj01` | 8C0D40E0 | 24 | **diff** | 58% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| st_load.c | `st_load_all` | 8C0D40F8 | 40 | **match** |  |
| stage1.c | `stage1_free_obj01` | 8C094AA0 | 12 | **match** |  |
| stage1.c | `stage1_load_obj01_bg01` | 8C094AAC | 28 | **match** |  |
| stage1.c | `stage1_load_obj00_bg02` | 8C094AC8 | 40 | **match** |  |
| stage1.c | `stage1_free_bg01` | 8C094AF0 | 12 | **match** |  |
| stage1.c | `stage1_load_bg03` | 8C094AFC | 48 | **match** |  |
| stage1.c | `stage1_free_obj00_bg02` | 8C094B2C | 24 | **match** |  |
| stage1.c | `stage1_load_boss` | 8C094B44 | 40 | **match** |  |
| stage1.c | `stage1_music` | 8C094B6C | 12 | **match** |  |
| stage1.c | `stage1_start` | 8C094B78 | 236 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| stage1_events.c | `stage1_events_a` | 8C099700 | 16 | **match** |  |
| stage1_events.c | `stage1_events_b` | 8C099710 | 16 | **match** |  |
| stage1_events.c | `stage1_events_c` | 8C099720 | 16 | **match** |  |
| stage1_events.c | `stage1_events_d` | 8C099730 | 16 | **match** |  |
| stage1_events.c | `stage1_events_e` | 8C099740 | 16 | **match** |  |
| stage2.c | `stage2_wings_start` | 8C0A10D0 | 320 | **diff** | 61% alike; run: same on 25 calls |
| stage2.c | `stage2_load_obj00` | 8C0A1208 | 24 | **match** |  |
| stage2.c | `stage2_load_obj01` | 8C0A1220 | 24 | **match** |  |
| stage2.c | `stage2_load_bg00` | 8C0A1238 | 24 | **match** |  |
| stage2.c | `stage2_load_bg00b` | 8C0A1250 | 24 | **match** |  |
| stage2.c | `stage2_load_bg01` | 8C0A1268 | 24 | **match** |  |
| stage2.c | `stage2_load_boss` | 8C0A1280 | 24 | **match** |  |
| stage2.c | `stage2_load_first` | 8C0A1298 | 60 | **match** |  |
| stage2.c | `stage2_free_bg00` | 8C0A12D4 | 12 | **match** |  |
| stage2.c | `stage2_load_bg00b_now` | 8C0A12E0 | 12 | **match** |  |
| stage2.c | `stage2_free_bg00b` | 8C0A12EC | 12 | **match** |  |
| stage2.c | `stage2_load_late` | 8C0A12F8 | 40 | **match** |  |
| stage2.c | `stage2_free_obj` | 8C0A1320 | 24 | **match** |  |
| stage2.c | `stage2_load_boss_bank` | 8C0A1338 | 28 | **match** |  |
| stage2.c | `stage2_env_start` | 8C0A1354 | 300 | **diff** | 24% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_fog_dusk` | 8C0A149C | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage2.c | `stage2_fog_dusk_far` | 8C0A1500 | 92 | **match** |  |
| stage2.c | `stage2_light_dusk` | 8C0A155C | 160 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_fog_night` | 8C0A15FC | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage2.c | `stage2_env_night` | 8C0A1660 | 320 | **diff** | 24% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_music` | 8C0A17C0 | 52 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_music_quiet` | 8C0A17F4 | 20 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_music_boss` | 8C0A1808 | 12 | **match** |  |
| stage2.c | `stage2_wipe` | 8C0A1814 | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_start` | 8C0A1824 | 232 | **diff** | 63% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_hud_pair_a` | 8C0A1900 | 172 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_a0_hit` | 8C0A19A8 | 60 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_a0_draw` | 8C0A19F4 | 184 | **diff** | 42% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_a1_hit` | 8C0A1AA8 | 104 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_a1_draw` | 8C0A1B20 | 184 | **diff** | 42% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_hud_pair_b` | 8C0A1BD4 | 160 | **diff** | 90% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_b0_hit` | 8C0A1C74 | 60 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_b0_draw` | 8C0A1CC0 | 168 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_b1_hit` | 8C0A1D70 | 100 | **near** | differs in constants and a doubled extu; run: same on 25 calls (calls noted, not run) |
| stage2.c | `stage2_part_b1_draw` | 8C0A1DE8 | 168 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage2_events.c | `stage2_events_a` | 8C0ABA88 | 16 | **match** |  |
| stage2_events.c | `stage2_events_b` | 8C0ABA98 | 16 | **match** |  |
| stage2_events.c | `stage2_events_c` | 8C0ABAA8 | 16 | **match** |  |
| stage2_events.c | `stage2_events_d` | 8C0ABAB8 | 16 | **match** |  |
| stage3.c | `stage3_fog_a` | 8C0AC454 | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage3.c | `stage3_light_a` | 8C0AC4B8 | 148 | **diff** | 84% alike; run: same on 25 calls (calls noted, not run) |
| stage3.c | `stage3_fog_b` | 8C0AC54C | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage3.c | `stage3_light_b` | 8C0AC5B0 | 152 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| stage3.c | `stage3_music` | 8C0AC648 | 36 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| stage3.c | `stage3_music_quiet` | 8C0AC670 | 20 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage3.c | `stage3_wipe` | 8C0AC684 | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage3.c | `stage3_music_boss` | 8C0AC694 | 12 | **match** |  |
| stage3.c | `stage3_start` | 8C0AC6A0 | 184 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| stage3_events.c | `timed_seq_fast_start` | 8C0B1E40 | 52 | **match** |  |
| stage3_events.c | `timed_seq_slow_start` | 8C0B1E74 | 76 | **match** |  |
| stage3_events.c | `stage3_events_a` | 8C0B3B40 | 16 | **match** |  |
| stage3_events.c | `stage3_events_b` | 8C0B3B50 | 16 | **match** |  |
| stage3_fx.c | `stage3_ship_make` | 8C0D5458 | 44 | **match** |  |
| stage3_fx.c | `stage3_ship_flag_set` | 8C0D5484 | 12 | **match** |  |
| stage3_fx.c | `stage3_caption_draw` | 8C0D5490 | 116 | **diff** | 48% alike; run: same on 25 calls |
| stage3_fx.c | `stage3_caption_update` | 8C0D550C | 36 | **match** |  |
| stage3_fx.c | `stage3_caption_make` | 8C0D5530 | 116 | **diff** | 28% alike; run: same on 25 calls |
| stage3_fx.c | `stage3_pause_count` | 8C0D55B4 | 40 | **match** |  |
| stage3_fx.c | `stage3_pulse_draw` | 8C0D55DC | 148 | **diff** | 69% alike; run: same on 25 calls |
| stage3_fx.c | `stage3_pulse_update` | 8C0D5678 | 28 | **match** |  |
| stage3_fx.c | `stage3_fx_make` | 8C0D5694 | 88 | **diff** | 75% alike; run: same on 25 calls |
| stage3_fx.c | `stage3_timer_update` | 8C0D56F0 | 44 | **match** |  |
| stage3_fx.c | `stage3_timer_make` | 8C0D571C | 40 | **match** |  |
| stage3_set.c | `stage3_grid_draw` | 8C0ABAC8 | 592 | **diff** | 51% alike; run: same on 25 calls |
| stage3_set.c | `stage3_grid_update` | 8C0ABD30 | 40 | **match** |  |
| stage3_set.c | `stage3_grid_start` | 8C0ABD58 | 24 | **match** |  |
| stage3_set.c | `stage3_grid_start_thunk` | 8C0ABD70 | 12 | **match** |  |
| stage3_set.c | `stage3_cue_draw` | 8C0ABD7C | 288 | **diff** | 49% alike; run: same on 25 calls |
| stage3_set.c | `stage3_cue_update` | 8C0ABEBC | 172 | **diff** | 48% alike; run: same on 25 calls (calls noted, not run) |
| stage3_set.c | `stage3_cue_start` | 8C0ABF68 | 88 | **diff** | 82% alike; run: same on 25 calls |
| stage3_set.c | `stage3_cue_start_thunk` | 8C0ABFC0 | 12 | **match** |  |
| stage3_set.c | `stage3_seg_draw` | 8C0ABFCC | 208 | **diff** | 65% alike; run: same on 25 calls |
| stage3_set.c | `stage3_seg_update` | 8C0AC0A4 | 108 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run) |
| stage3_set.c | `stage3_seg_start` | 8C0AC118 | 64 | **match** |  |
| stage3_set.c | `stage3_seg_start_thunk` | 8C0AC158 | 12 | **match** |  |
| stage3_set.c | `stage3_load_bg00` | 8C0AC164 | 24 | **match** |  |
| stage3_set.c | `stage3_load_bg01` | 8C0AC17C | 24 | **match** |  |
| stage3_set.c | `stage3_load_bg02` | 8C0AC194 | 24 | **match** |  |
| stage3_set.c | `stage3_load_obj00` | 8C0AC1AC | 24 | **match** |  |
| stage3_set.c | `stage3_load_obj01` | 8C0AC1C4 | 24 | **match** |  |
| stage3_set.c | `stage3_load_boss` | 8C0AC1DC | 24 | **match** |  |
| stage3_set.c | `stage3_load_first` | 8C0AC1F4 | 48 | **match** |  |
| stage3_set.c | `stage3_free_bg00` | 8C0AC224 | 12 | **match** |  |
| stage3_set.c | `stage3_load_late` | 8C0AC230 | 60 | **match** |  |
| stage3_set.c | `stage3_load_bg02_boss_now` | 8C0AC26C | 28 | **match** |  |
| stage3_set.c | `stage3_free_obj` | 8C0AC288 | 24 | **match** |  |
| stage3_set.c | `stage3_free_bg01` | 8C0AC2A0 | 12 | **match** |  |
| stage3_set.c | `stage3_init` | 8C0AC2AC | 292 | **diff** | 25% alike; run: same on 25 calls (calls noted, not run) |
| stage3_set.c | `stage3_fog_fade` | 8C0AC3F0 | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage3_ship_update.c | `stage3_ship_update` | 8C0D5390 | 184 | **diff** | 48% alike; run: same on 25 calls |
| stage4.c | `stage4_load_bg00` | 8C0B7AB4 | 24 | **match** |  |
| stage4.c | `stage4_load_obj00` | 8C0B7ACC | 24 | **match** |  |
| stage4.c | `stage4_load_obj01` | 8C0B7AE4 | 24 | **match** |  |
| stage4.c | `stage4_load_all` | 8C0B7AFC | 40 | **match** |  |
| stage4.c | `stage4_init` | 8C0B7B24 | 308 | **diff** | 47% alike; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_fog_a` | 8C0B7C68 | 92 | **match** |  |
| stage4.c | `stage4_fog_b` | 8C0B7CC4 | 232 | **diff** | 70% alike; run: same on 25 calls |
| stage4.c | `stage4_fog_c` | 8C0B7DB8 | 232 | **diff** | 78% alike; run: same on 25 calls |
| stage4.c | `stage4_fog_d` | 8C0B7EA8 | 96 | **diff** | 77% alike; run: same on 25 calls |
| stage4.c | `stage4_fog_e` | 8C0B7F08 | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage4.c | `stage4_fog_f` | 8C0B7F6C | 96 | **diff** | 79% alike; run: same on 25 calls |
| stage4.c | `stage4_music` | 8C0B7FCC | 36 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_wipe` | 8C0B7FF4 | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_music_101` | 8C0B8004 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_music_102` | 8C0B8018 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_music_100` | 8C0B802C | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_shot_101` | 8C0B803C | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_music_103` | 8C0B8050 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_music_boss` | 8C0B8064 | 12 | **match** |  |
| stage4.c | `stage4_music_quiet` | 8C0B8070 | 20 | **diff** | 60% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage4.c | `stage4_start` | 8C0B8084 | 204 | **diff** | 65% alike; run: same on 25 calls (calls noted, not run) |
| stage4_arm.c | `stage4_arm_burst` | 8C0BCB78 | 72 | **diff** | 50% alike; run: same on 25 calls |
| stage4_arm.c | `stage4_arm_init` | 8C0BCBC8 | 84 | **diff** | 60% alike; run: same on 25 calls |
| stage4_arm.c | `stage4_arm_draw` | 8C0BCC18 | 292 | **diff** | 47% alike; run: same on 25 calls |
| stage4_arm.c | `stage4_arm_update` | 8C0BCD44 | 428 | **diff** | 65% alike; run: same on 25 calls |
| stage4_arm.c | `stage4_arm_make` | 8C0BCEF8 | 312 | **diff** | 57% alike; run: same on 25 calls |
| stage4_gun.c | `stage4_gun_draw` | 8C0BC204 | 216 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage4_gun.c | `stage4_gun_update` | 8C0BC2E0 | 888 | **diff** | 46% alike; run: same on 25 calls |
| stage4_gun.c | `stage4_gun_make` | 8C0BC660 | 236 | **diff** | 59% alike; run: same on 25 calls |
| stage4_node.c | `stage4_part_node` | 8C0BC180 | 132 | **diff** | 48% alike; run: same on 25 calls |
| stage4_part.c | `stage4_part_update` | 8C0B8554 | 3240 | **diff** | 62% alike; computed jump: blocks not compared; the game has fmac here, which its compiler makes and ours cannot; run: same on 311 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD008AC the game leaves C1155C18 (-9.33498), ours C1155C17 (-9.33498)); 2 of 1373 instructions never run (8C0B8578, 8C0B857A), accepted: the switch's test for a state below 0 (8C0B8574) never holds: the state is a byte the game zero-extends |
| stage4_pod.c | `stage4_pod_init` | 8C0BC754 | 116 | **diff** | 79% alike; run: same on 25 calls |
| stage4_pod.c | `stage4_pod_draw` | 8C0BC7C8 | 196 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage4_pod.c | `stage4_pod_update` | 8C0BC890 | 464 | **diff** | 41% alike; run: same on 25 calls |
| stage4_pod_make.c | `stage4_pod_make` | 8C0BCA74 | 248 | **diff** | 67% alike; run: same on 25 calls |
| stage4_rise.c | `stage4_rise` | 8C0C1B18 | 620 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| stage4_rise.c | `stage4_rise_make` | 8C0C1D7C | 304 | **diff** | 51% alike; run: same on 25 calls |
| stage4_set.c | `stage4_events_a` | 8C0B8148 | 16 | **match** |  |
| stage4_set.c | `stage4_events_b` | 8C0B8158 | 16 | **match** |  |
| stage4_set.c | `stage4_events_c` | 8C0B8168 | 16 | **match** |  |
| stage4_set.c | `stage4_area_update` | 8C0B8178 | 92 | **near** | differs in a doubled extu; run: same on 25 calls (calls noted, not run) |
| stage4_set.c | `stage4_area_make` | 8C0B81D0 | 116 | **near** | differs in order; run: same on 25 calls |
| stage4_set.c | `stage4_part_turn_matrix` | 8C0B826C | 44 | **near** | differs in constants; run: same on 25 calls (calls noted, not run) |
| stage4_set.c | `stage4_part_draw` | 8C0B8380 | 232 | **diff** | 59% alike; run: same on 25 calls (calls noted, not run) |
| stage4_set.c | `stage4_part_init` | 8C0B8474 | 104 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| stage4_spin.c | `stage4_spin_parts_draw` | 8C0C1EB4 | 60 | **match** |  |
| stage4_spin.c | `stage4_spin_parts_update` | 8C0C1EF0 | 32 | **diff** | 75% alike; run: same on 25 calls |
| stage4_spin.c | `stage4_spin_parts_make` | 8C0C1F10 | 56 | **diff** | 75% alike; run: same on 25 calls |
| stage4_spin.c | `stage4_spin_draw` | 8C0C1F48 | 68 | **match** |  |
| stage4_spin.c | `stage4_spin_update` | 8C0C1F8C | 14 | **match** |  |
| stage4_spin.c | `stage4_spin_make` | 8C0C1F9C | 56 | **match** |  |
| stage4_spin.c | `stage4_spin_make_jmp` | 8C0C1FD4 | 12 | **match** |  |
| stage5.c | `stage5_load_obj00` | 8C0C1FE0 | 24 | **match** |  |
| stage5.c | `stage5_load_obj01` | 8C0C1FF8 | 24 | **match** |  |
| stage5.c | `stage5_load_obj02` | 8C0C2010 | 24 | **match** |  |
| stage5.c | `stage5_load_obj03` | 8C0C2028 | 24 | **match** |  |
| stage5.c | `stage5_load_bg00` | 8C0C2040 | 24 | **match** |  |
| stage5.c | `stage5_load_bg01` | 8C0C2058 | 24 | **match** |  |
| stage5.c | `stage5_load_bg02` | 8C0C2070 | 24 | **match** |  |
| stage5.c | `stage5_load_banks_a` | 8C0C2088 | 48 | **match** |  |
| stage5.c | `stage5_free_banks_a` | 8C0C20B8 | 24 | **match** |  |
| stage5.c | `stage5_load_banks_b` | 8C0C20D0 | 48 | **match** |  |
| stage5.c | `stage5_free_banks_b` | 8C0C2100 | 24 | **match** |  |
| stage5.c | `stage5_load_banks_c` | 8C0C2118 | 28 | **match** |  |
| stage5.c | `stage5_init` | 8C0C2134 | 244 | **diff** | 11% alike; run: same on 25 calls (calls noted, not run) |
| stage5.c | `stage5_wipe` | 8C0C2268 | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage5.c | `stage5_objs` | 8C0C2278 | 108 | **diff** | 20% alike; run: same on 25 calls (calls noted, not run) |
| stage5.c | `stage5_music` | 8C0C2304 | 36 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| stage5.c | `stage5_fog_a` | 8C0C232C | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage5.c | `stage5_light_fade` | 8C0C2390 | 160 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| stage5_begin.c | `stage5_sound` | 8C0C2598 | 12 | **match** |  |
| stage5_begin.c | `stage5_start` | 8C0C25A4 | 196 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| stage5_events.c | `stage5_events_start` | 8C0C5048 | 16 | **match** |  |
| stage5_fade_b.c | `stage5_fog_b` | 8C0C2430 | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage5_fade_b.c | `stage5_light_b` | 8C0C2494 | 160 | **diff** | 75% alike; run: same on 25 calls (calls noted, not run) |
| stage5_fade_b.c | `stage5_fog_c` | 8C0C2534 | 96 | **diff** | 60% alike; run: same on 25 calls |
| stage_bar.c | `stage_bar_update` | 8C08FD34 | 348 | **diff** | 25% alike; run: same on 25 calls |
| stage_bar.c | `stage_hud_create_q` | 8C08FEC8 | 140 | **diff** | 14% alike; run: same on 25 calls |
| stage_bar.c | `stage_bar_set` | 8C08FF98 | 84 | **diff** | 45% alike; run: same on 25 calls |
| stage_bar.c | `hud_point_turn` | 8C08FFE8 | 44 | **match** |  |
| stage_bar.c | `hud_point_place` | 8C090014 | 44 | **match** |  |
| stage_end.c | `stage_end_update` | 8C09D488 | 40 | **diff** | 85% alike; run: same on 25 calls |
| stage_end.c | `stage_end_draw` | 8C09D4B0 | 60 | **diff** | 60% alike; run: same on 25 calls (calls noted, not run) |
| stage_end.c | `stage_end_set` | 8C09D4E8 | 12 | **match** |  |
| stage_end.c | `stage_end_create` | 8C09D4F4 | 48 | **diff** | 88% alike; run: same on 25 calls |
| stage_enemy.c | `pod_step` | 8C094C5C | 296 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `pod_update_a` | 8C094D7C | 72 | **match** |  |
| stage_enemy.c | `pod_update_b` | 8C094DC4 | 16 | **match** |  |
| stage_enemy.c | `pod_spawn` | 8C094DD4 | 204 | **diff** | 57% alike; run: same on 25 calls |
| stage_enemy.c | `enemy_draw` | 8C094EA4 | 224 | **diff** | 51% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_update` | 8C094F84 | 744 | **diff** | 45% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_create` | 8C095284 | 136 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind0` | 8C095764 | 264 | **diff** | 84% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind0_init` | 8C095870 | 56 | **near** | differs in constants and order; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind1` | 8C0958A8 | 608 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind1_init` | 8C095B10 | 80 | **diff** | 80% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind2` | 8C095B5C | 568 | **diff** | 74% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_kind2_init` | 8C095D88 | 132 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| stage_enemy.c | `enemy_spawn` | 8C095E04 | 136 | **diff** | 62% alike; run: same on 25 calls |
| stage_env.c | `stage_env_1` | 8C094754 | 276 | **diff** | 22% alike; run: same on 25 calls (calls noted, not run) |
| stage_env.c | `stage_light_warm` | 8C094878 | 48 | **match** |  |
| stage_env.c | `stage_env_2` | 8C0948A8 | 220 | **diff** | 35% alike; run: same on 25 calls (calls noted, not run) |
| stage_events.c | `stage_event_check` | 8C09077C | 264 | **diff** | 33% alike; run: same on 80 calls |
| stage_events.c | `stage_events_update` | 8C090890 | 100 | **diff** | 36% alike; run: same on 25 calls |
| stage_events.c | `stage_events_create` | 8C0908FC | 48 | **match** |  |
| stage_load.c | `stage_clear_lists` | 8C094498 | 48 | **diff** | 75% alike; run: same on 25 calls |
| stage_load.c | `stage_wipe` | 8C09499C | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| stage_load.c | `stage_load_bg00` | 8C0949AC | 24 | **match** |  |
| stage_load.c | `stage_load_bg01` | 8C0949C4 | 24 | **match** |  |
| stage_load.c | `stage_load_obj00` | 8C0949DC | 24 | **match** |  |
| stage_load.c | `stage_load_obj01` | 8C0949F4 | 24 | **match** |  |
| stage_load.c | `stage_load_bg02` | 8C094A0C | 24 | **match** |  |
| stage_load.c | `stage_load_bg02b` | 8C094A24 | 24 | **match** |  |
| stage_load.c | `stage_load_bg03` | 8C094A3C | 24 | **match** |  |
| stage_load.c | `stage_load_boss` | 8C094A54 | 24 | **match** |  |
| stage_load.c | `stage_load_all` | 8C094A6C | 40 | **match** |  |
| stage_load.c | `stage_load_free` | 8C094A94 | 12 | **match** |  |
| stage_obj.c | `stage_obj_draw` | 8C0D03A0 | 92 | **diff** | 72% alike; run: same on 25 calls (calls noted, not run) |
| stage_obj.c | `stage_obj_update` | 8C0D03FC | 132 | **diff** | 62% alike; run: same on 25 calls |
| stage_obj.c | `stage_obj_make` | 8C0D0484 | 128 | **match** |  |
| stage_objs.c | `stage_objs_a` | 8C0C509C | 88 | **diff** | 20% alike; run: same on 25 calls (calls noted, not run) |
| stage_objs.c | `stage_objs_b` | 8C0C510C | 88 | **diff** | 20% alike; run: same on 25 calls (calls noted, not run) |
| stage_objs_c.c | `stage_objs_c` | 8C0CA1DC | 184 | **diff** | 10% alike; run: same on 25 calls (calls noted, not run) |
| stage_objs_c.c | `stage_objs_d` | 8C0CA2F0 | 64 | **diff** | 9% alike; run: same on 25 calls (calls noted, not run) |
| stage_objs_e.c | `stage_objs_e` | 8C0CD1E0 | 160 | **diff** | 9% alike; run: same on 25 calls (calls noted, not run) |
| stage_timer.c | `timer_update` | 8C0CD190 | 40 | **match** |  |
| stage_timer.c | `timer_make` | 8C0CD1B8 | 40 | **match** |  |
| strip_3d.c | `strip_3d_draw` | 8C0CE85C | 144 | **diff** | 39% alike; run: same on 25 calls (calls noted, not run) |
| sun.c | `sun_draw` | 8C09E3B8 | 488 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| sun.c | `sun_update` | 8C09E5BC | 240 | **diff** | 48% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00784 the game leaves 40228DCE (2.53991), ours 40228DCF (2.53991)) |
| sun.c | `sun_start` | 8C09E6C0 | 76 | **diff** | 68% alike; run: same on 25 calls |
| sun.c | `sun_init` | 8C09E710 | 20 | **near** | differs in constants; run: same on 25 calls |
| sun.c | `sun_step` | 8C09E728 | 128 | **diff** | 31% alike; run: same on 25 calls |
| sun.c | `sun_start_default` | 8C09E7A0 | 24 | **match** |  |
| sun.c | `light_sunset_fade` | 8C09E944 | 148 | **near** | differs in constants and order; run: same on 25 calls (calls noted, not run) |
| swarm.c | `swarm_step` | 8C098E7C | 208 | **match** |  |
| swarm.c | `swarm_init` | 8C098F4C | 148 | **near** | differs in order; run: same on 25 calls |
| swarm.c | `swarm_make` | 8C098FE0 | 48 | **match** |  |
| swarm.c | `swarm_spawn_update` | 8C099010 | 320 | **diff** | 78% alike; run: same on 25 calls |
| swarm.c | `swarm_spawn_create` | 8C09915C | 120 | **match** |  |
| swarm.c | `swarm_step_b` | 8C0991D4 | 244 | **diff** | 89% alike; run: same on 25 calls |
| swarm.c | `swarm_init_b` | 8C0992C8 | 152 | **near** | differs in order; run: same on 25 calls |
| swarm.c | `swarm_make_b` | 8C099360 | 48 | **match** |  |
| swarm.c | `swarm_drift_step` | 8C099390 | 84 | **match** |  |
| swarm.c | `swarm_init_drift` | 8C0993E4 | 56 | **match** |  |
| swarm.c | `swarm_make_drift` | 8C09941C | 44 | **match** |  |
| swarm.c | `swarm_row_update` | 8C099448 | 148 | **match** |  |
| swarm.c | `swarm_row_create` | 8C0994DC | 312 | **diff** | 73% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD000F0 the game leaves 404CCCC9 (3.2), ours 404CCCC8 (3.2)) |
| swarm.c | `swarm_rows_update` | 8C099610 | 192 | **diff** | 76% alike; run: same on 25 calls; 2 of 84 instructions never run (8C099676, 8C099678), accepted: the second test of (step & 1) after the first failed (8C099676): the bit is 0 or 1, so the else-if is always true |
| swarm.c | `swarm_rows_create` | 8C0996D0 | 48 | **match** |  |
| sway_grid.c | `sway_place` | 8C0AEEEC | 148 | **diff** | 70% alike; run: same on 25 calls |
| sway_grid.c | `sway_step` | 8C0AEF80 | 228 | **diff** | 57% alike; run: same on 25 calls |
| sway_grid.c | `sway_grid_make` | 8C0AF05C | 204 | **diff** | 54% alike; run: same on 25 calls |
| sway_mine.c | `sway_mine_step` | 8C0BFEEC | 300 | **diff** | 57% alike; run: same on 25 calls |
| sway_mine.c | `sway_mine_make` | 8C0C0014 | 148 | **diff** | 58% alike; run: same on 25 calls |
| sweep_bar.c | `sweep_bar_update` | 8C09D588 | 440 | **diff** | 12% alike; run: same on 25 calls |
| sweep_bar.c | `sweep_bar_create` | 8C09D860 | 92 | **diff** | 26% alike; run: same on 25 calls |
| sweep_draw.c | `sweep_bar_draw` | 8C09D524 | 100 | **diff** | 82% alike; run: same on 25 calls (calls noted, not run) |
| swing.c | `swing_step` | 8C0B1058 | 140 | **diff** | 83% alike; run: same on 25 calls |
| sy_malloc.c | `syMallocInit` | 8C02D5F8 | 100 | **diff** | 14% alike; run: same on 25 calls |
| sy_malloc.c | `syMallocChangeIF` | 8C02D63E | 28 | **diff** | 36% alike; run: same on 25 calls |
| sy_malloc.c | `malloc` | 8C02D6D0 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `syMalloc_default_malloc` | 8C02D6DA | 140 | **diff** | 11% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `free` | 8C02D79E | 16 | **diff** | 12% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `syMalloc_default_free` | 8C02D7A8 | 160 | **diff** | 12% alike; run: same on 25 calls |
| sy_malloc.c | `syRealloc` | 8C02D842 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `realloc` | 8C02D84C | 16 | **diff** | 62% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `syMalloc_default_realloc` | 8C02D860 | 472 | **diff** | 9% alike; run: same on 25 calls |
| sy_malloc.c | `syCalloc` | 8C02D9E8 | 16 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `calloc` | 8C02D9F2 | 16 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls |
| sy_malloc.c | `syMalloc_default_calloc` | 8C02DA08 | 156 | **diff** | 26% alike; run: same on 25 calls |
| sy_rtc.c | `syRtcInit` | 8C029E64 | 76 | **diff** | 16% alike; run: same on 25 calls (calls noted, not run) |
| sy_rtc.c | `syRtcFinish` | 8C029E8E | 28 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_rtc.c | `syRtcGetDate` | 8C029EC6 | 112 | **diff** | 41% alike; run: same on 25 calls (calls noted, not run) |
| sy_rtc.c | `syRtcDateToCount` | 8C029FBC | 140 | **diff** | 23% alike; run: same on 25 calls |
| sy_sys.c | `syFbrInitEx` | 8C029C96 | 68 | **diff** | 6% alike; run: same on 25 calls |
| sy_sys.c | `syFbrExit` | 8C029CE0 | 4 | **match** |  |
| sy_sys.c | `syWaitVBlankBorder` | 8C02A526 | 44 | **diff** | 14% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_sys.c | `sy_hw_ff_and_stop` | 8C02B664 | 40 | **diff** | 45% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_sys.c | `syCallbackInit` | 8C02C00C | 48 | **diff** | 38% alike; run: same on 25 calls |
| sy_sys.c | `syCallbackFinish` | 8C02C092 | 96 | **diff** | 38% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_sys.c | `syFsInit` | 8C02C7B0 | 52 | **diff** | 62% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_sys.c | `syFsFinish` | 8C02C7CA | 12 | **diff** | 33% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| sy_sys.c | `buIsReady` | 8C065D48 | 12 | **diff** | 0% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| task.c | `task_lists_init` | 8C0792EC | 40 | **match** |  |
| task.c | `task_create` | 8C079314 | 112 | **near** | differs in constants and order; run: same on 25 calls |
| task.c | `task_update_list` | 8C079384 | 92 | **match** |  |
| task.c | `task_draw_list` | 8C0793E0 | 52 | **match** |  |
| task.c | `task_remove` | 8C079414 | 96 | **match** |  |
| task.c | `task_end` | 8C079474 | 8 | **match** |  |
| task.c | `task_list_end` | 8C07947C | 52 | **near** | differs in a doubled extu; run: same on 25 calls |
| task.c | `task_list_free` | 8C0794B0 | 68 | **near** | differs in a doubled extu; run: same on 25 calls |
| task.c | `task_list_end_update` | 8C0794F4 | 48 | **match** |  |
| team_setting.c | `team_setting` | 8C0CA368 | 44 | **diff** | 64% alike; run: same on 25 calls |
| text.c | `text_step_side` | 8C07C6A0 | 128 | **near** | differs in constants and order; run: same on 25 calls |
| text.c | `text_step` | 8C07C720 | 112 | **match** |  |
| text.c | `text_step_side_scaled` | 8C07C790 | 172 | **diff** | 72% alike; run: same on 25 calls |
| text.c | `text_step_scaled` | 8C07C83C | 152 | **match** |  |
| text.c | `text_draw` | 8C07C8D4 | 680 | **diff** | 61% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls; 6 of 296 instructions never run (8C07C9F6, 8C07C9F8, 8C07C9FA, 8C07CA12 ...), accepted: its unsigned-to-float fix-ups (8C07C9F6, 8C07CA12) need a value of 2**31 or more, and (c & 0xF) and (c >> 4) are never that |
| text.c | `side_pos` | 8C07CB64 | 60 | **match** |  |
| text.c | `text_printf` | 8C07CBA0 | 128 | **diff** | 81% alike; run: same on 25 calls; 2 of 52 instructions never run (8C07CBBC, 8C07CBBE), accepted: the stack pointer is always 4-aligned (the game pushes and reserves words only), so the va_list adjustment at 8C07CBBC never runs |
| text.c | `text_steps` | 8C0DDA8C | 16 | **match** | data |
| text.c | `text_widths` | 8C0DDA9C | 384 | **match** | data |
| text.c | `text_align` | 8C0DDC1C | 12 | **match** | data |
| timed_seq.c | `timed_seq_step` | 8C0AE3DC | 284 | **diff** | 41% alike; run: same on 25 calls |
| timed_seq.c | `timed_seq_make` | 8C0AE4EC | 52 | **match** |  |
| title.c | `title_menu` | 8C0810D8 | 1112 | **diff** | 75% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 430 instructions never run (8C081152, 8C081154), accepted: the cursor is a byte, so "cmp/pz" after "cmp/hi 6" never fails (8C081152) |
| title.c | `option_step` | 8C081548 | 92 | **near** | differs in constants and a doubled extu; run: same on 25 calls |
| title.c | `title_config` | 8C08159C | 1504 | **diff** | 71% alike; computed jump: blocks not compared; run: same on 25 calls; 16 of 556 instructions never run (8C0815C2, 8C0815C4, 8C08167E, 8C081680 ...), accepted: the same for the cursor (8C0815C2, 8C0818E6); the cursor is a byte |
| title.c | `time_split` | 8C081B70 | 108 | **diff** | 44% alike; run: same on 25 calls |
| title.c | `title_bookkeeping` | 8C081BF4 | 532 | **diff** | 44% alike; run: same on 25 calls; 2 of 263 instructions never run (8C081D02, 8C081D04), accepted: the default of the switch over lines 2 to 4 (8C081D02): the line is 2, 3 or 4 there |
| title.c | `crt_quad` | 8C081E38 | 112 | **near** | differs in order; run: same on 25 calls |
| title.c | `title_crt` | 8C081EA8 | 236 | **diff** | 70% alike; run: same on 25 calls (calls noted, not run); 5 of 103 instructions never run (8C081EE0, 8C081EE2, 8C081EE4, 8C081F08 ...), accepted: the unsigned-to-float fix-up of a count that is never negative (8C081EE0), and the default of the colour switch over a row of 0 to 3 (8C081F08) |
| title.c | `title_sound` | 8C081F94 | 872 | **diff** | 68% alike; run: same on 25 calls; 2 of 375 instructions never run (8C082238, 8C08223A), accepted: the default of the switch over the 3 lines drawn (8C082238) |
| title.c | `title_draw` | 8C08231C | 312 | **diff** | 79% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| title.c | `mode02_title` | 8C082450 | 192 | **diff** | 53% alike; run: same on 25 calls |
| title.c | `score_add` | 8C082514 | 184 | **diff** | 61% alike; run: same on 25 calls |
| title.c | `players_add_06` | 8C0825DC | 48 | **diff** | 25% alike; run: same on 25 calls |
| title.c | `players_dec_26` | 8C08260C | 24 | **match** |  |
| title.c | `players_hold` | 8C082624 | 32 | **match** |  |
| title.c | `players_restore` | 8C082644 | 76 | **match** |  |
| title.c | `extend_names` | 8C0DE730 | 16 | **match** | data |
| title.c | `title_menu_items` | 8C0DE7F0 | 32 | **match** | data |
| title.c | `config_items` | 8C0DE810 | 40 | **match** | data |
| title.c | `screen_names` | 8C0DE838 | 8 | **match** | data |
| title.c | `stereo_names` | 8C0DE840 | 8 | **match** | data |
| title.c | `control_names` | 8C0DE848 | 8 | **match** | data |
| title.c | `button_names` | 8C0DE850 | 36 | **match** | data |
| title.c | `bookkeeping_items` | 8C0DE874 | 108 | **match** | data |
| title.c | `snd_test_items` | 8C0DE8E0 | 12 | **match** | data |
| title.c | `snd_test_files` | 8C0DED2C | 32 | **match** | data |
| track.c | `track_start` | 8C08B248 | 16 | **match** |  |
| track.c | `track_step` | 8C08B258 | 96 | **diff** | 58% alike; run: same on 25 calls |
| trail_shot.c | `trail_shot_draw` | 8C09CEA4 | 232 | **diff** | 49% alike; run: same on 25 calls (calls noted, not run) |
| trail_shot.c | `trail_shot_update` | 8C09CF8C | 992 | **diff** | 50% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00814 the game leaves 3E931293 (0.287251), ours 3E931292 (0.287251)) |
| trail_shot.c | `trail_shot_create` | 8C09D374 | 280 | **diff** | 82% alike; run: same on 25 calls |
| trail_spark.c | `trail_spark_step` | 8C0BFBD8 | 132 | **diff** | 82% alike; run: same on 25 calls |
| trail_spark.c | `trail_spark_make` | 8C0BFC58 | 96 | **diff** | 40% alike; run: same on 25 calls |
| trail_spark.c | `trail_task_update` | 8C0BFCB8 | 256 | **diff** | 74% alike; run: same on 25 calls |
| trail_spark.c | `trail_task_make` | 8C0BFDB0 | 100 | **diff** | 18% alike; run: same on 25 calls |
| tumble.c | `tumble_part_step` | 8C0C00A8 | 408 | **diff** | 72% alike; run: same on 25 calls |
| tumble.c | `tumble_part_make` | 8C0C022C | 140 | **diff** | 56% alike; run: same on 25 calls |
| tumble.c | `tumble_task_update` | 8C0C02B4 | 344 | **diff** | 57% alike; run: same on 25 calls; 2 of 165 instructions never run (8C0C032A, 8C0C032C), accepted: the frame counter is even (0, up by 2): its mod 6 is 0, 2 or 4; the other case has no branch of its own, and would use registers the game leaves unset |
| tumble.c | `tumble_task_make` | 8C0C0414 | 116 | **diff** | 21% alike; run: same on 25 calls |
| tumbler.c | `tumbler_draw` | 8C09C658 | 380 | **diff** | 26% alike; run: same on 25 calls (calls noted, not run) |
| tumbler.c | `tumbler_update` | 8C09C8A8 | 576 | **diff** | 53% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls (calls noted, not run), fmac's product rounded as our fmul's is (unrounded: at 8CD00020 the game leaves C5826DBC (-4173.72), ours C5826DBB (-4173.72)) |
| tumbler.c | `tumbler_create` | 8C09CADC | 348 | **diff** | 41% alike; run: same on 25 calls (calls noted, not run) |
| turn_drop.c | `turn_drop_step` | 8C0AE0E0 | 412 | **diff** | 62% alike; run: same on 25 calls |
| turn_drop_emit.c | `turn_drop_make` | 8C0AE274 | 76 | **match** |  |
| turn_drop_emit.c | `turn_drop_emit_step` | 8C0AE2C0 | 152 | **diff** | 82% alike; run: same on 25 calls |
| turn_drop_emit.c | `turn_drop_emit_make` | 8C0AE354 | 136 | **diff** | 75% alike; run: same on 25 calls |
| turn_task.c | `turn_task_draw` | 8C0D5124 | 120 | **match** |  |
| turn_task.c | `turn_task_update` | 8C0D519C | 32 | **match** |  |
| turn_task.c | `turn_task_make` | 8C0D51BC | 40 | **match** |  |
| turn_task.c | `turn_task_make_jump` | 8C0D51E4 | 12 | **match** |  |
| tween.c | `tween_int_update` | 8C07FE54 | 184 | **diff** | 73% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| tween.c | `tween_int_end` | 8C07FF04 | 14 | **match** |  |
| tween.c | `tween_int_start` | 8C07FF14 | 116 | **diff** | 74% alike; run: same on 25 calls |
| tween.c | `tween_float_update` | 8C07FF88 | 200 | **diff** | 79% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD00000 the game leaves C147E043 (-12.4923), ours C147E042 (-12.4923)) |
| tween.c | `tween_float_end` | 8C080048 | 14 | **match** |  |
| tween.c | `tween_float_start` | 8C080058 | 128 | **diff** | 73% alike; run: same on 25 calls |
| twin_arm.c | `twin_arm_draw` | 8C0D51F0 | 392 | **diff** | 54% alike; run: same on 25 calls (calls noted, not run) |
| watch.c | `watch_add` | 8C0905E4 | 48 | **diff** | 21% alike; run: same on 25 calls |
| watch.c | `watch_remove` | 8C090618 | 180 | **diff** | 20% alike; run: same on 25 calls |
| watch.c | `watch_update` | 8C0906C8 | 116 | **diff** | 43% alike; run: same on 25 calls |
| watch.c | `watch_create_q` | 8C090740 | 60 | **diff** | 77% alike; run: same on 25 calls |
| watch.c | `watch_count` | 8C09092C | 16 | **match** |  |
| wave_fx.c | `wave_draw` | 8C08C6C0 | 260 | **diff** | 64% alike; run: same on 25 calls (calls noted, not run) |
| wave_fx.c | `wave_build` | 8C08C7C4 | 336 | **diff** | 15% alike; run: same on 25 calls |
| wave_fx.c | `wave_update` | 8C08C950 | 328 | **diff** | 84% alike; run: same on 25 calls |
| wave_fx.c | `wave_end` | 8C08CA94 | 12 | **match** |  |
| wave_fx.c | `wave_create` | 8C08CAA0 | 364 | **diff** | 16% alike; run: same on 25 calls |
| wave_fx.c | `wave_spawn` | 8C08CC78 | 240 | **diff** | 28% alike; run: same on 25 calls |
| wave_make.c | `wave_flash_make` | 8C0CD658 | 156 | **diff** | 28% alike; run: same on 25 calls |
| wave_make.c | `wave_fade_make` | 8C0CD710 | 172 | **diff** | 23% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_orb_make` | 8C0BB9F8 | 336 | **diff** | 52% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_place` | 8C0BBB50 | 132 | **diff** | 86% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_aim_step` | 8C0BBBD4 | 252 | **diff** | 75% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_aim_make` | 8C0BBCD8 | 228 | **diff** | 81% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_spin_step` | 8C0BBDBC | 192 | **diff** | 61% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_part_make` | 8C0BBE84 | 244 | **diff** | 80% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_spin_fire` | 8C0BBF74 | 40 | **match** |  |
| wheel_fire.c | `wheel_wobble_step` | 8C0BBF9C | 388 | **diff** | 61% alike; run: same on 25 calls |
| wheel_fire.c | `wheel_wobble_fire` | 8C0BC138 | 72 | **match** |  |
| wheel_fx.c | `wheel_glow_draw` | 8C0BA074 | 208 | **diff** | 67% alike; run: same on 25 calls (calls noted, not run) |
| wheel_fx.c | `wheel_glow_update` | 8C0BA14C | 156 | **diff** | 49% alike; run: same on 25 calls |
| wheel_fx.c | `wheel_glow_make` | 8C0BA1F4 | 80 | **match** |  |
| wheel_fx.c | `wheel_sparks` | 8C0BA244 | 180 | **diff** | 58% alike; run: same on 25 calls |
| wheel_fx.c | `wheel_pieces` | 8C0BA300 | 96 | **diff** | 48% alike; run: same on 25 calls |
| wheel_fx.c | `wheel_watch_update` | 8C0BA350 | 32 | **match** |  |
| wheel_fx.c | `wheel_watch_make` | 8C0BA370 | 40 | **match** |  |
| wheel_make.c | `wheel_end` | 8C0BB3A8 | 64 | **diff** | 66% alike; run: same on 25 calls |
| wheel_make.c | `wheel_make` | 8C0BB3EC | 472 | **diff** | 16% alike; run: same on 25 calls |
| wheel_pellet.c | `wheel_pellet_near_ship` | 8C0BEC48 | 128 | **diff** | 50% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| wheel_pellet.c | `wheel_pellet_draw` | 8C0BECC0 | 328 | **diff** | 54% alike; run: same on 25 calls (calls noted, not run) |
| wheel_pellet.c | `wheel_pellet_update` | 8C0BEE04 | 280 | **diff** | 73% alike; run: same on 25 calls (calls noted, not run) |
| wheel_pellet.c | `wheel_pellet_make` | 8C0BEF14 | 348 | **diff** | 68% alike; run: same on 25 calls; 1 of 152 instructions never run (8C0BF004), accepted: the scale pointer is the address of a constant, never 0 (8C0BF004 is the 0 side) |
| wheel_shot.c | `wheel_shot_draw` | 8C0BB648 | 156 | **diff** | 74% alike; run: same on 25 calls (calls noted, not run) |
| wheel_shot.c | `wheel_shot_place` | 8C0BB6E8 | 184 | **diff** | 38% alike; run: same on 25 calls |
| wheel_shot.c | `wheel_shot_update` | 8C0BB7A4 | 572 | **diff** | 43% alike; run: same on 25 calls |
| wheel_update.c | `wheel_update` | 8C0BA398 | 4008 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 608 calls; 4 of 1855 instructions never run (8C0BA410, 8C0BA412, 8C0BAF20, 8C0BAF22), accepted: two branches no run can test: the switch's test for a state below 0 (8C0BA40C) never holds (the state is a byte the game zero-extends); and a mode above 2 (8C0BAF20: the mode is only ever set to 0, 1 or 2) goes on with the fire's flags unset, read from the stack as the update left it, which differs by frame |
| wide_shot.c | `wide_shot_draw` | 8C0AE900 | 108 | **diff** | 74% alike; run: same on 25 calls |
| wide_shot.c | `wide_shot_step` | 8C0AE970 | 116 | **match** |  |
| wide_shot.c | `wide_shot_make` | 8C0AE9E4 | 368 | **diff** | 64% alike; computed jump: blocks not compared; run: same on 25 calls |
| wide_shot.c | `wide_shot_fire` | 8C0AEB48 | 144 | **diff** | 89% alike; run: same on 25 calls |
| wing.c | `wing_draw_one` | 8C0A003C | 240 | **diff** | 76% alike; run: same on 25 calls (calls noted, not run) |
| wing.c | `wing_draw` | 8C0A0124 | 32 | **match** |  |
| wing.c | `wing_place` | 8C0A0144 | 276 | **diff** | 18% alike; run: same on 25 calls |
| wing.c | `wing_place_all` | 8C0A02C4 | 52 | **diff** | 62% alike; run: same on 25 calls |
| wing.c | `wing_wave_a` | 8C0A02F4 | 152 | **diff** | 30% alike; run: same on 25 calls |
| wing.c | `wing_wave_b` | 8C0A03A4 | 164 | **diff** | 27% alike; run: same on 25 calls |
| wing.c | `wing_setup` | 8C0A0468 | 524 | **diff** | 11% alike; run: same on 25 calls |
| wing.c | `wing_follow` | 8C0A069C | 116 | **diff** | 29% alike; run: same on 25 calls |
| wing.c | `wing_stow` | 8C0A0718 | 284 | **diff** | 5% alike; run: same on 25 calls |
| wing.c | `wing_fly` | 8C0A088C | 440 | **diff** | 24% alike; run: same on 25 calls |
| wing.c | `wing_spread` | 8C0A0A54 | 336 | **diff** | 19% alike; run: same on 25 calls |
| wing.c | `wing_update` | 8C0A0BA0 | 1356 | **diff** | 59% alike; computed jump: blocks not compared; run: same on 25 calls; 2 of 592 instructions never run (8C0A0BBC, 8C0A0BBE), accepted: the switch tests the state, a byte read with extu.b, for under zero (cmp/pz) after testing it above 6: a byte is never negative |
| wing_alt.c | `wing_alt_draw_one` | 8C0B6070 | 440 | **diff** | 62% alike; run: same on 25 calls (calls noted, not run) |
| wing_alt.c | `wing_alt_draw` | 8C0B622C | 32 | **match** |  |
| wing_alt.c | `wing_alt_place` | 8C0B624C | 288 | **diff** | 15% alike; run: same on 25 calls |
| wing_alt.c | `wing_alt_place_all` | 8C0B63CC | 52 | **diff** | 62% alike; run: same on 25 calls |
| wing_alt.c | `wing_alt_wave_a` | 8C0B63FC | 160 | **diff** | 31% alike; run: same on 25 calls |
| wing_alt.c | `wing_alt_wave_b` | 8C0B64B4 | 164 | **diff** | 27% alike; run: same on 25 calls |
| wing_pair.c | `wing_pair_draw` | 8C0A5748 | 432 | **diff** | 46% alike; run: same on 25 calls (calls noted, not run) |
| wing_pair.c | `wing_pair_wave_a` | 8C0A58E4 | 152 | **diff** | 30% alike; run: same on 25 calls |
| wing_pair.c | `wing_pair_wave_b` | 8C0A5994 | 164 | **diff** | 27% alike; run: same on 25 calls |
| wing_pair.c | `wing_pair_ship_apply` | 8C0A5A58 | 212 | **diff** | 45% alike; run: same on 25 calls |
| wing_pair.c | `wing_pair_frame` | 8C0A5B18 | 436 | **diff** | 40% alike; run: same on 25 calls (calls noted, not run) |
| wing_pair.c | `wing_pair_start` | 8C0A5CD0 | 256 | **diff** | 12% alike; run: same on 25 calls |
| wing_pair.c | `wing_pair_follow` | 8C0A5DE4 | 348 | **diff** | 18% alike; run: same on 25 calls |
| wing_pair_update.c | `wing_pair_update` | 8C0A602C | 1808 | **diff** | 59% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run); 2 of 790 instructions never run (8C0A6356, 8C0A6358), accepted: the switch on the mode byte tests it above 5 (unsigned), then for negative: a byte that was extended unsigned is never negative (8C0A6356/8C0A6358) |
| wipe_fx.c | `wipe_mark_draw` | 8C08CD68 | 48 | **diff** | 29% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| wipe_fx.c | `wipe_mark_update` | 8C08CDA0 | 96 | **diff** | 33% alike; run: same on 25 calls |
| wipe_fx.c | `wipe_mark_create` | 8C08CE08 | 60 | **near** | differs in order; run: same on 25 calls |
| wipe_fx.c | `wipe_draw` | 8C08CE44 | 56 | **match** |  |
| wipe_fx.c | `wipe_update` | 8C08CE7C | 288 | **diff** | 58% alike; run: same on 25 calls |
| wipe_fx.c | `wipe_create` | 8C08CFA0 | 204 | **diff** | 72% alike; run: same on 25 calls |
| wisp.c | `wisp_draw` | 8C091434 | 224 | **diff** | 56% alike; run: same on 25 calls (calls noted, not run) |
| wisp.c | `wisp_update` | 8C09150C | 280 | **diff** | 79% alike; run: same on 25 calls (calls noted, not run) |
| wisp.c | `wisp_create` | 8C09161C | 200 | **diff** | 86% alike; run: same on 25 calls |
| wisp.c | `wisp_aim` | 8C0916E4 | 100 | **near** | differs in order; run: same on 25 calls (calls noted, not run) |
| wisp.c | `wisp_aim_a` | 8C091748 | 24 | **diff** | 50% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| wisp.c | `wisp_aim_b` | 8C091764 | 24 | **diff** | 42% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| wisp.c | `wisp_aim_c` | 8C091780 | 24 | **diff** | 42% alike; computed jump: blocks not compared; run: same on 25 calls (calls noted, not run) |
| wisp_part.c | `wisp_fire_step` | 8C0D4994 | 192 | **diff** | 52% alike; run: same on 25 calls |
| wisp_part.c | `wisp_fire_make` | 8C0D4A54 | 72 | **diff** | 67% alike; run: same on 25 calls |
| wisp_part.c | `wisp_x_step` | 8C0D4A9C | 18 | **match** |  |
| wisp_part.c | `wisp_x_make` | 8C0D4AB0 | 72 | **diff** | 94% alike; run: same on 25 calls |
| wisp_part.c | `wisp_rise_step` | 8C0D4AF8 | 248 | **diff** | 56% alike; run: same on 25 calls |
| wisp_part.c | `wisp_rise_make` | 8C0D4BF4 | 72 | **match** |  |
| wisp_part.c | `wisp_arc_step` | 8C0D4C3C | 252 | **diff** | 52% alike; run: same on 25 calls |
| wisp_part.c | `wisp_arc_make` | 8C0D4D34 | 116 | **diff** | 60% alike; run: same on 25 calls |
| zap.c | `zap_step_1` | 8C0B0A28 | 320 | **diff** | 65% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| zap.c | `zap_step_2` | 8C0B0B68 | 292 | **diff** | 59% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| zap.c | `zap_step_3` | 8C0B0C94 | 148 | **diff** | 77% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls, fmac's product rounded as our fmul's is (unrounded: at 8CD006BC the game leaves C0C69032 (-6.2051), ours C0C69031 (-6.2051)) |
| zap.c | `zap_update` | 8C0B0D24 | 148 | **diff** | 73% alike; run: same on 25 calls |
| zap.c | `zap_make` | 8C0B0DC0 | 328 | **diff** | 55% alike; run: same on 25 calls; 2 of 146 instructions never run (8C0B0EAC, 8C0B0EAE), accepted: the callers of the spec pass kind 0 or 1 only (8C0B0F00 and 8C0B1058, whose spec bytes 0x39 are the literal 0 and 1 they pass). Any other kind leaves fr14 and fr15 as the caller had them, which is one bra (8C0B0EAC) the tests do not run |
| zap_fade_step.c | `zap_fade_step` | 8C0B05BC | 196 | **diff** | 62% alike; run: same on 25 calls |
| zap_pair.c | `zap_pair_make` | 8C0B0F00 | 332 | **diff** | 53% alike; run: same on 25 calls |
| zap_part.c | `zap_part_make` | 8C0B0530 | 128 | **diff** | 53% alike; run: same on 25 calls |
| zap_part.c | `zap_fade_make` | 8C0B0670 | 88 | **match** |  |
| zap_part.c | `zap_sway_step` | 8C0B06C8 | 188 | **near** | differs in constants and a doubled extu; run: same on 25 calls |
| zap_part.c | `zap_sway_make` | 8C0B0780 | 124 | **diff** | 89% alike; run: same on 25 calls |
| zap_spark.c | `zap_spark_draw` | 8C0B07F8 | 124 | **diff** | 68% alike; run: same on 25 calls |
| zap_spark.c | `zap_spark_update` | 8C0B0878 | 300 | **diff** | 45% alike; the game has fmac here, which its compiler makes and ours cannot; run: same on 25 calls |
| zap_spark.c | `zap_spark_make` | 8C0B09AC | 120 | **diff** | 62% alike; run: same on 25 calls |
