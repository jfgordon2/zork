.section .rodata.audio_samples,"a",%progbits

.balign 4
.global audio_title, audio_title_end
audio_title:
.incbin "assets/audio/title.pcm"
audio_title_end:

.balign 4
.global audio_cave, audio_cave_end
audio_cave:
.incbin "assets/audio/cave.pcm"
audio_cave_end:

.balign 4
.global audio_forest, audio_forest_end
audio_forest:
.incbin "assets/audio/forest.pcm"
audio_forest_end:

.balign 4
.global audio_ominous, audio_ominous_end
audio_ominous:
.incbin "assets/audio/ominous.pcm"
audio_ominous_end:

.balign 4
.global audio_mirror, audio_mirror_end
audio_mirror:
.incbin "assets/audio/mirror.pcm"
audio_mirror_end:

.balign 4
.global audio_click, audio_click_end
audio_click:
.incbin "assets/audio/click.pcm"
audio_click_end:

.balign 4
.global audio_tick, audio_tick_end
audio_tick:
.incbin "assets/audio/tick.pcm"
audio_tick_end:

.balign 4
.global audio_roar, audio_roar_end
audio_roar:
.incbin "assets/audio/roar.pcm"
audio_roar_end:

.balign 4
.global audio_echo_sample, audio_echo_sample_end
audio_echo_sample:
.incbin "assets/audio/echo.pcm"
audio_echo_sample_end:

.macro story_sample name
.balign 4
.global audio_\name, audio_\name\()_end
audio_\name:
.incbin "assets/audio/\name\().pcm"
audio_\name\()_end:
.endm

story_sample pickup
story_sample latch
story_sample mat
story_sample wall
story_sample ignition
story_sample victory
story_sample book
story_sample cyclops_sleep
story_sample cyclops_flee
story_sample bat
story_sample glass
story_sample troll_hit
story_sample troll_defeat
story_sample dragon_finale
story_sample death
story_sample revival
story_sample dam
story_sample leak
story_sample spell
story_sample blast
story_sample well
story_sample beam
story_sample mirror_rotate
story_sample demon
story_sample tether
story_sample collar
story_sample fusion
story_sample banish
story_sample lake
story_sample slide
story_sample hood_hit
story_sample hood_reveal
story_sample cage
story_sample candles
story_sample gnome
story_sample drop
story_sample gem
story_sample stand
story_sample lock
story_sample match
story_sample fuse
story_sample lamp
story_sample coins
story_sample egg
story_sample jewel
story_sample menhir
story_sample quake
story_sample chest
story_sample time_travel
story_sample knock
story_sample manual
story_sample colored_book
story_sample ancient_book
story_sample troll_arrival
story_sample thief_injury
story_sample dragon_pursuit
story_sample riddle
story_sample trap_door
story_sample mailbox
story_sample robot_machine
story_sample rope
story_sample secret
story_sample thief_hit
story_sample violin
story_sample tool
story_sample container
story_sample vial
story_sample cloth
story_sample cyclops_arrival
story_sample cerberus_arrival
story_sample fill
story_sample drink
story_sample wreck
story_sample thief_arrival
story_sample rockfall
story_sample water
story_sample house
story_sample balloon
story_sample volcano
story_sample museum
story_sample still_water
story_sample pool_hiss
story_sample hades_bell
story_sample balloon_lift
story_sample balloon_land
story_sample carousel
story_sample cell_door
story_sample thief_defeat
story_sample mine_ambience
story_sample bank_theme
story_sample wizard_theme
story_sample aragain_falls
story_sample mine_basket
story_sample repellent
story_sample puzzle_ladder
story_sample underwater
story_sample ocean
story_sample machinery
story_sample puzzle_ambience
story_sample maze_ambience
story_sample angled_theme
story_sample dive
story_sample surface
story_sample diamond_machine
story_sample trophy_deposit
story_sample ice_caverns
story_sample royal_theme
story_sample endless_stair
story_sample rainbow
story_sample sword_glow
story_sample pit_fire
story_sample canyon_wind
story_sample parapet_dial
story_sample parapet_button
story_sample encounter
story_sample panel
story_sample send
story_sample back
story_sample page
story_sample hint
story_sample saved
story_sample error
