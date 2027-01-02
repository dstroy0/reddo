# The motions

**Purpose:** Each motion of the library and each mix, with its numbers.

**Scope:** `stick.skeleton`, and the mixes of `person_mixes.skeleton`. `reddo measure` gives the numbers. A gap is in pixels, from
the start of the motion to its end. A motion with a gap does not repeat, as it ends in another pose or in another place.

## The library

| Motion | Group | Seconds | Keys | Gap |
|---|---|---|---|---|
| `stand` | the body | 1.60 | 72 | 0.00 |
| `walk` | the body | 0.90 | 232 | 0.00 |
| `run` | the body | 0.56 | 247 | 0.00 |
| `sneak` | the body | 1.60 | 186 | 0.00 |
| `crouch` | the body | 1.20 | 39 | 0.00 |
| `sit` | the body | 2.00 | 25 | 0.00 |
| `get_up` | the body | 0.80 | 208 | 46.09 |
| `jump` | the body | 0.90 | 253 | 0.00 |
| `tumble` | the body | 0.56 | 104 | 0.00 |
| `tuck` | the body | 0.70 | 145 | 0.00 |
| `stagger` | the body | 1.00 | 206 | 33.80 |
| `hop` | the way | 0.90 | 17 | 0.00 |
| `pushed` | the way | 0.26 | 18 | 46.00 |
| `thrown` | the way | 0.56 | 42 | 100.00 |
| `rolled` | the way | 0.70 | 57 | 110.00 |
| `dashed` | the way | 0.22 | 13 | 120.00 |
| `walked` | the way | 0.90 | 2 | 66.00 |
| `ran` | the way | 0.56 | 2 | 111.11 |
| `sneaked` | the way | 1.60 | 2 | 45.45 |
| `floats` | the way | 2.00 | 8 | 0.00 |
| `circles` | the way | 2.40 | 54 | 0.00 |
| `wave` | the arms | 0.50 | 15 | 0.00 |
| `point` | the arms | 1.00 | 8 | 0.00 |
| `hands_up` | the arms | 1.00 | 28 | 0.00 |
| `flail` | the arms | 0.40 | 48 | 0.00 |
| `flex` | the arms | 1.00 | 30 | 0.00 |
| `clap` | the arms | 0.40 | 44 | 0.00 |
| `hold_head` | the arms | 1.00 | 5 | 0.00 |
| `hold_chest` | the arms | 1.00 | 5 | 0.00 |
| `on_hips` | the arms | 1.00 | 5 | 0.00 |
| `breathe` | what adds | 2.00 | 20 | 0.00 |
| `sway` | what adds | 1.60 | 20 | 0.00 |
| `nod` | what adds | 0.60 | 11 | 0.00 |
| `shake` | what adds | 0.20 | 12 | 0.00 |
| `face_happy` | the face | 0.00 | 2 | 0.00 |
| `face_angry` | the face | 0.00 | 2 | 0.00 |
| `face_scared` | the face | 0.00 | 2 | 0.00 |
| `face_dizzy` | the face | 0.00 | 2 | 0.00 |
| `face_pain` | the face | 0.00 | 2 | 0.00 |
| `face_asleep` | the face | 0.00 | 2 | 0.00 |
| `face_glad` | the face | 0.00 | 2 | 0.00 |
| `face_sad` | the face | 0.00 | 2 | 0.00 |
| `color_fire` | the color | 0.00 | 10 | 0.00 |
| `color_ice` | the color | 0.00 | 10 | 0.00 |
| `color_storm` | the color | 0.00 | 10 | 0.00 |
| `color_poison` | the color | 0.00 | 10 | 0.00 |
| `color_blood` | the color | 0.00 | 10 | 0.00 |
| `color_void` | the color | 0.00 | 10 | 0.00 |
| `color_light` | the color | 0.00 | 10 | 0.00 |
| `color_stone` | the color | 0.00 | 10 | 0.00 |

## The mixes

| Mix | Motions | Seconds | Gap |
|---|---|---|---|
| `run_and_wave` | `run`, `wave`, `face_happy` | 14.00 | 0.00 |
| `walk_in_fear` | `walk`, `hold_head`, `+shake`, `face_scared` | 1.80 | 0.00 |
| `power_of_fire` | `crouch`, `flex`, `+shake`, `face_angry`, `color_fire` | 6.00 | 0.00 |
| `jump_for_joy` | `jump`, `hop`, `clap`, `face_glad` | 3.60 | 0.00 |
| `float_in_light` | `stand`, `floats`, `hands_up`, `+sway`, `face_glad`, `color_light` | 8.00 | 0.00 |
| `thrown_by_storm` | `tumble`, `+thrown`, `+shake`, `face_pain`, `color_storm` | 0.56 | 101.60 |
| `sit_and_wave` | `sit`, `wave`, `+sway`, `face_happy` | 8.00 | 0.00 |
| `sneak_with_poison` | `sneak`, `hold_chest`, `+sway`, `face_sad`, `color_poison` | 1.60 | 0.00 |
| `run_from_ghosts` | `run`, `flail`, `+nod`, `face_scared`, `color_void` | 8.40 | 0.00 |
| `walk_in_fire` | `walk`, `hold_chest`, `face_angry`, `color_fire`, `effect_fire_aura` | 25.20 | 0.00 |
| `thrown_in_fire` | `tumble`, `+thrown`, `face_pain`, `effect_fire_aura` | 0.56 | 100.00 |
| `roll` | `tuck`, `+rolled` | 0.70 | 110.00 |
| `knocked_down` | `tumble`, `+thrown`, `+shake`, `face_pain`, `+shake`, `sit`, `face_dizzy`, `get_up`, `face_dizzy`, `+walked`, `walk`, `face_angry`, `+walked` | 3.46 | 80.73 |
