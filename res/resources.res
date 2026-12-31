# Samus: rows are animations of 64x64 frames, built by scripts/build_player_sheet.py
# (row order in inc/player_anim.h). Palette: Power Suit, original SNES colors.
PALETTE		pal_samus_power_suit	"images/samus-original-sgdk/palettes/pal_samus_power_suit.png"
# The other suit and the original glow cycles: white (hit, charged beam) and green (screw attack).
PALETTE		pal_samus_varia_suit	"images/samus-original-sgdk/palettes/pal_samus_varia_suit.png"
PALETTE		pal_samus_power_white_0	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_0.png"
PALETTE		pal_samus_power_white_1	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_1.png"
PALETTE		pal_samus_power_white_2	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_2.png"
PALETTE		pal_samus_power_white_3	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_3.png"
PALETTE		pal_samus_power_white_4	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_4.png"
PALETTE		pal_samus_power_white_5	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_5.png"
PALETTE		pal_samus_power_white_6	"images/samus-original-sgdk/palettes/pal_samus_power_suit_long_white_cycle_6.png"
PALETTE		pal_samus_power_green_0	"images/samus-original-sgdk/palettes/pal_samus_power_suit_green_cycle_0.png"
PALETTE		pal_samus_power_green_1	"images/samus-original-sgdk/palettes/pal_samus_power_suit_green_cycle_1.png"
PALETTE		pal_samus_power_green_2	"images/samus-original-sgdk/palettes/pal_samus_power_suit_green_cycle_2.png"
PALETTE		pal_samus_varia_white_0	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_0.png"
PALETTE		pal_samus_varia_white_1	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_1.png"
PALETTE		pal_samus_varia_white_2	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_2.png"
PALETTE		pal_samus_varia_white_3	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_3.png"
PALETTE		pal_samus_varia_white_4	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_4.png"
PALETTE		pal_samus_varia_white_5	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_5.png"
PALETTE		pal_samus_varia_white_6	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_long_white_cycle_6.png"
PALETTE		pal_samus_varia_green_0	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_green_cycle_0.png"
PALETTE		pal_samus_varia_green_1	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_green_cycle_1.png"
PALETTE		pal_samus_varia_green_2	"images/samus-original-sgdk/palettes/pal_samus_varia_suit_green_cycle_2.png"
SPRITE		player_sprite		"images/player/samus_sheet.png"		8			8			NONE		5		NONE
# SPRITE		player_sprite		"images/samus_defaul_suit.png"				5			6			FAST		5		BOX
# SPRITE		player_sprite		"images/sonic.png"								6			6			FAST		5
# SPRITE		player_sprite		"images/penitent_full_anim.png"		10		10		NONE		5

# Sound effects from Super Metroid (res/sound/Sound-Effects); rescomp converts them to 13.3 kHz PCM.
SPRITE beam_sprite "images/player/beam.png" 1 1 NONE 0 NONE
SPRITE beam_impact_sprite "images/player/beam_impact.png" 2 2 NONE 0 NONE
# Ice Beam sheets and the Wave Beam palette (scripts/build_beam_upgrades.py).
SPRITE beam_ice_sprite "images/player/beam_ice.png" 1 1 NONE 0 NONE
SPRITE beam_ice_impact_sprite "images/player/beam_ice_impact.png" 2 2 NONE 0 NONE
PALETTE pal_beam_wave "images/player/pal_beam_wave.png"
# Missile frames 0-7, super frames 8-15, eight directions each, one 12-colour
# palette. Built by scripts/build_missile_sheet.py from the original sheets.
SPRITE missile_sprite "images/player/missile.png" 2 2 NONE 0 NONE
# Bombs: fuse and blast, in the suit palette (scripts/build_bomb_sprite.py).
SPRITE bomb_sprite "images/player/bomb.png" 1 1 NONE 0 NONE
SPRITE bomb_blast_sprite "images/player/bomb_blast.png" 4 4 NONE 0 NONE
# Door caps: frames 0 shut, 1-3 opening, 4 open jamb. Built by scripts/build_door_cap.py
# from doors_door_r00 frames 0-4, columns 16..31, in the Landing Site PAL1 door colors.
SPRITE door_cap "images/doors/door_cap.png" 4 8 NONE 0 NONE
SPRITE door_cap_lock "images/doors/door_cap_lock.png" 4 8 NONE 0 NONE
SPRITE ship_hatch "images/ship_hatch.png" 4 1 NONE 0 NONE
SPRITE door_cap_vertical "images/doors/door_cap_vertical.png" 8 4 NONE 0 NONE
# Enemies of the Crateria caves, from the original's frames, in the PAL1 of their rooms
# (scripts/build_cave_art.py). The Zoomer has one strip for floors and one for walls.
SPRITE zoomer_sprite "images/enemies/zoomer.png" 3 3 NONE 0 NONE
SPRITE zoomer_wall_sprite "images/enemies/zoomer_wall.png" 3 3 NONE 0 NONE
SPRITE skree_sprite "images/enemies/skree.png" 3 4 NONE 0 NONE
SPRITE ripper_sprite "images/enemies/ripper.png" 3 2 NONE 0 NONE
SPRITE waver_sprite "images/enemies/waver.png" 4 3 NONE 0 NONE
SPRITE alcoon_sprite "images/enemies/alcoon.png" 5 7 NONE 0 NONE
SPRITE maw_sprite "images/enemies/maw.png" 6 6 NONE 0 NONE
SPRITE maw_body_sprite "images/enemies/maw_body.png" 2 2 NONE 0 NONE
SPRITE skree_chip_sprite "images/enemies/skree_chip.png" 1 1 NONE 0 NONE
SPRITE mellow_sprite "images/enemies/mellow.png" 2 2 NONE 0 NONE
SPRITE zebbo_sprite "images/enemies/zebbo.png" 2 2 NONE 0 NONE
# The parts of the Bomb Torizo, in the order of scripts/build_torizo.py.
TILESET torizo_tiles "images/enemies/torizo.png" NONE NONE
# Faces and eye of Brinstar (scripts/build_watchers.py). The light of the eye is the room itself in lit colors, a
# drawing for each direction, that goes to VRAM as she moves.
SPRITE face_sprite "images/enemies/face.png" 2 2 NONE 0 NONE
SPRITE face_glow_sprite "images/enemies/face_glow.png" 2 2 NONE 0 NONE
SPRITE eye_sprite "images/enemies/eye.png" 3 2 NONE 0 NONE
SPRITE eye_pupil_sprite "images/enemies/eye_pupil.png" 3 2 NONE 0 NONE
SPRITE eye_beam_sprite "images/enemies/eye_beam.png" 31 24 NONE 0 NONE
SPRITE rio_sprite "images/enemies/rio.png" 4 4 NONE 0 NONE
SPRITE sciser_sprite "images/enemies/sciser.png" 4 4 NONE 0 NONE
SPRITE sciser_wall_sprite "images/enemies/sciser_wall.png" 4 4 NONE 0 NONE
SPRITE kihunter_sprite "images/enemies/kihunter.png" 8 7 NONE 0 NONE
SPRITE kihunter_wings_sprite "images/enemies/kihunter_wings.png" 6 4 NONE 0 NONE
SPRITE kihunter_wings_loose_sprite "images/enemies/kihunter_wings_loose.png" 4 2 NONE 0 NONE
SPRITE acid_sprite "images/enemies/acid.png" 6 2 NONE 0 NONE
SPRITE death_body_sprite "images/death/body.png" 3 7 NONE 0 NONE
SPRITE death_pieces_sprite "images/death/pieces.png" 9 11 NONE 0 NONE
SPRITE fireball_sprite "images/enemies/fireball.png" 1 1 NONE 0 NONE
# Rain of the Landing Site (scripts/extract_original_art.py): five frames of four 32x32 sprites, tiles in the
# order of a sprite.
TILESET rain_tiles "images/maps/crateria/original-rain.png" NONE NONE COLUMN
# Drops, explosions and smoke of the original (scripts/extract_original_art.py). A row of the drops per kind:
# energy, big energy, missiles (scripts/build_missile_drop.py) and supers; which palette each drawing uses is in render_drops().
SPRITE drop_sprite "images/objects/drops.png" 2 2 NONE 0 NONE
SPRITE explosion_sprite "images/objects/explosion.png" 4 4 NONE 0 NONE
SPRITE super_explosion_sprite "images/objects/super_explosion.png" 6 6 NONE 0 NONE
SPRITE smoke_sprite "images/objects/smoke.png" 1 1 NONE 0 NONE
SPRITE elevator_sprite "images/objects/elevator.png" 4 1 NONE 0 NONE
# Water: diving in or out, steps on its shore, and the air Samus lets out.
SPRITE splash_sprite "images/objects/splash.png" 4 6 NONE 0 NONE
SPRITE step_splash_sprite "images/objects/step_splash.png" 1 1 NONE 0 NONE
SPRITE bubbles_sprite "images/objects/bubbles.png" 3 4 NONE 0 NONE
# Tanks and upgrades (scripts/build_item_sprite.py): a two-frame row per MM_ITEM_*; banks in inc/item_art.h.
SPRITE items_sprite "images/objects/items.png" 2 2 NONE 0 NONE
WAV				beam_sfx				"sound/Sound-Effects/beam_shot.wav"							XGM2
WAV				ice_sfx				"sound/Sound-Effects/beam_ice_shot.wav"						XGM2
WAV				wave_sfx				"sound/Sound-Effects/beam_wave_shot.wav"						XGM2
WAV				charged_sfx				"sound/Sound-Effects/beam_shot2.wav"						XGM2
WAV				ice_charged_sfx				"sound/Sound-Effects/beam_ice_charge_shot.wav"						XGM2
WAV				charge_sfx				"sound/Sound-Effects/beam_charge_start.wav"						XGM2
WAV				missile_sfx				"sound/Sound-Effects/ammo_missile_shot.wav"					XGM2
WAV				super_sfx				"sound/Sound-Effects/ammo_supermissile_shot.wav"			XGM2
WAV				select_sfx				"sound/Sound-Effects/ammo_select.wav"							XGM2
WAV				spin_sfx				"sound/Sound-Effects/samus_flip.wav"						XGM2
WAV				screw_sfx				"sound/Sound-Effects/screwattack_loop.wav"					XGM2
WAV				land_sfx				"sound/Sound-Effects/samus_land.wav"						XGM2
WAV				door_sfx				"sound/Sound-Effects/door_open.wav"							XGM2
WAV				hurt_sfx				"sound/Sound-Effects/samus_damage.wav"						XGM2
WAV				enemy_hurt_sfx			"sound/Sound-Effects/enemy_damage.wav"						XGM2
WAV				enemy_death_sfx			"sound/Sound-Effects/enemy_death.wav"						XGM2
# Played by the sound program of the original (scripts/build_original_sounds.py).
WAV				skree_dive_sfx			"sound/original/skree_dive.wav"								XGM2
WAV				skree_burrow_sfx		"sound/original/skree_burrow.wav"							XGM2
WAV				maw_bite_sfx			"sound/original/maw_bite.wav"								XGM2
WAV				alcoon_rise_sfx			"sound/original/alcoon_rise.wav"							XGM2
WAV				alcoon_spit_sfx			"sound/original/alcoon_spit.wav"							XGM2
WAV				rio_swoop_sfx			"sound/original/rio_swoop.wav"								XGM2
WAV				kihunter_spit_sfx		"sound/original/kihunter_spit.wav"							XGM2
WAV				torizo_cry_sfx		"sound/original/torizo_cry.wav"							XGM2
WAV				torizo_step_sfx		"sound/original/torizo_step.wav"							XGM2
WAV				torizo_wave_sfx		"sound/original/torizo_wave.wav"							XGM2
WAV				eye_ray_sfx			"sound/original/eye_ray.wav"							XGM2
WAV				water_enter_sfx			"sound/original/water_enter.wav"							XGM2
WAV				water_leave_sfx			"sound/original/water_leave.wav"							XGM2
WAV				bubble_1_sfx			"sound/original/bubble_1.wav"								XGM2
WAV				bubble_2_sfx			"sound/original/bubble_2.wav"								XGM2
WAV				spin_water_sfx			"sound/original/spin_water.wav"							XGM2
WAV				low_energy_sfx			"sound/original/low_energy.wav"								XGM2
WAV				elevator_sfx			"sound/original/elevator.wav"								XGM2
WAV				hatch_open_sfx			"sound/original/hatch_open.wav"								XGM2 6650
WAV				hatch_shut_sfx			"sound/original/hatch_shut.wav"								XGM2 6650
WAV				save_sfx				"sound/original/save.wav"									XGM2
WAV				death_music				"sound/original/death_music.wav"							XGM2 6650
WAV				item_fanfare			"sound/original/item_fanfare.wav"							XGM2 6650
WAV				bomb_sfx				"sound/Sound-Effects/explosion_cut.wav"						XGM2
WAV				map_sfx					"sound/Sound-Effects/ui_map.wav"							XGM2
WAV				toggle_sfx				"sound/Sound-Effects/ui_switch.wav"						XGM2
WAV				bomb_lay_sfx			"sound/Sound-Effects/ui_click.wav"							XGM2
WAV				block_sfx				"sound/Sound-Effects/impact_low.wav"						XGM2
WAV				energy_sfx				"sound/Sound-Effects/pickup_heal.wav"						XGM2
WAV				item_sfx				"sound/Sound-Effects/refill_start.wav"						XGM2
WAV				ammo_sfx				"sound/Sound-Effects/pickup_ammo.wav"						XGM2
# Music as PCM at half rate (ADR 0008) on XGM2 channel 1: the intro plays once, then the loop body repeats.
# Converted from res/sound/musics/*.mp3 by scripts/convert_music.py.
WAV				music_crateria_arrival_intro	"sound/music/music_crateria_arrival_intro_half.wav"	XGM2 6650
# From scripts/build_title_music.py.
WAV				music_title_loop				"sound/music/music_title_loop.wav"	XGM2 6650
WAV				music_crateria_arrival_loop		"sound/music/music_crateria_arrival_loop_half.wav"	XGM2 6650
# Status bar (7.1): tiles in the Power Suit palette (PAL2) and SGDK's font with an opaque
# background, built by scripts/build_hud.py. NONE keeps every tile in order (inc/core/hud.h).
TILESET hud_tiles "images/hud/hud_tiles.png" NONE NONE
TILESET hud_font "images/hud/hud_font.png" NONE NONE
# Menus outside the game (scripts/build_menu.py): Zebes, the fonts and the sprites of the original.
TILESET menu_font "images/menu/font.png" BEST NONE
TILESET menu_backdrop "images/menu/backdrop.png" BEST NONE
TILESET menu_sprites "images/menu/sprites.png" BEST NONE
# Map and equipment screens (scripts/build_pause.py): frames and Samus's outline of the original.
PALETTE pause_colors "images/pause/pause_tiles.png"
TILESET pause_tiles "images/pause/pause_tiles.png" NONE NONE
# Title screen (scripts/build_title.py): the original laboratory, its map in src/title_art.c, and the port's own lettering.
TILESET title_scene "images/title/scene.png" NONE NONE
IMAGE title_lettering "images/title/lettering.png" NONE ALL
IMAGE title_notice "images/title/notice.png" NONE ALL
# The opening of the title (scripts/build_opening.py), already packed: src/opening_art.c tells where each block is.
BIN opening_blocks "images/title/opening.bin" 2
