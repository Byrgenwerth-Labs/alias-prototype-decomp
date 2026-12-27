# What is known about this game

What is said here is about the prototype of 2002-11-05, version 12.56, `SLES_999.99`.

## State

**1,742 of 1,775 functions match** (557,220 of 588,508 bytes, 94.68 %) and have no [match] finding (2026-12-26).

- **Open functions:** 33, with 31,288 bytes. Their source is written and stands in `notes/open/`. Each differs from the original only by the place of a division, which no compiler at hand gives: "The division" below.
- `python tools/compare.py`, `build/bin/rules` and `python tools/build.py --types` (3,189 of 3,189 layout checks) end with exit code 0.
- `LATER` lines of `compare.py` name files whose constants can only be checked when the files next to them are complete: "The files' constants" below says why. With the open functions put in their places the constants of all files agree.

## What the executable holds

`.text` from 0x100000 (718,724 bytes), `.data` 0x1B3D80, `.rodata` 0x3F1A80, `.sdata` 0x3F9F80, `gp` 0x401A70. The debug info (`.mdebug`, 4.4 MB) has source files, lines, functions, types, parameters, locals with their registers, and variables.

**The game's own code** is what was compiled below `C:\code\Arden\GAME\shell/`, the folder that its records name: 158 C files with 1,775 functions and 588,508 bytes. `Arden` was the project's name; `Core` has what isn't special to this game.

| folder | files | functions | bytes | |
|---|---|---|---|---|
| `Arden/game/shell` | 3 | 55 | 22,900 | the start, the main loop, and jon_test.c, the program that runs the levels |
| `Arden/game/Dbg` | 12 | 48 | 30,576 | the developers' pages on the screen |
| `Arden/game/GameObj` | 21 | 465 | 146,620 | everything that stands in a level: characters, weapons, volumes, points, cameras |
| `Arden/game/CollisionDetect` | 1 | 54 | 33,876 | what characters and objects run into |
| `Arden/game/GamePlay` | 2 | 4 | 892 | what belongs to one mission |
| `Arden/game/scriptvm` | 8 | 39 | 12,232 | the machine that runs the levels' scripts |
| `Arden/game/AI` | 22 | 376 | 63,992 | what enemies see, decide and do |
| `Arden/game/menu` | 9 | 79 | 31,072 | menus, texts, the display during the game |
| `Arden/game/camera` | 9 | 57 | 33,780 | cameras |
| `Arden/game/PORTALS` | 5 | 34 | 9,296 | which rooms can be seen, and their light |
| `Arden/game/SFX` | 7 | 33 | 20,632 | coronas, hair, fire, debris |
| `Core/game/collision` | 2 | 52 | 39,492 | intersection tests |
| `Arden/game/BCWorld` | 1 | 1 | 3,364 | a loaded level |
| `Arden/game/Cutscene` | 6 | 31 | 11,956 | cutscenes |
| `Core/game/err` | 1 | 3 | 300 | errors |
| `Core/game/inp` | 2 | 18 | 4,556 | controllers |
| `Core/game/maths` | 4 | 37 | 13,032 | maths |
| `Core/game/res` | 2 | 22 | 3,276 | files of the game |
| `Core/game/crunch` | 1 | 10 | 3,564 | unpacking |
| `Core/game/mem` | 2 | 16 | 2,732 | memory |
| `Core/game/rdr2` | 20 | 145 | 43,380 | drawing |
| `Core/game/Stream` | 1 | 17 | 1,816 | streams from the disc |
| `Core/game/anim` | 3 | 36 | 27,768 | animation |
| `Core/game/timer` | 2 | 8 | 2,376 | the clock |
| `Core/game/mc` | 2 | 40 | 7,416 | memory card |
| `Core/game/Mpeg` | 2 | 26 | 3,880 | films |
| `Core/game/snd` | 6 | 58 | 6,972 | sound |
| `Core/game/Dynobanim` | 1 | 7 | 6,332 | animated objects |
| `Core/game/std` | 1 | 4 | 428 | small things for the C library |

**Not the game's own, and left out:** the start-up code; GCC's library (`libgcc2`, `dp-bit`, `fp-bit`) and newlib, whose records have another folder and 24 octal digits for `int`, the sign of Sony's compiler; and Sony's libraries, which have no records and name themselves in texts (`PsII...`, version 2.4). No library of a third company was found.

All 1,775 functions have names of their own; no two are alike. 790 lines of inline functions stand in the code, from 30 headers and seven .c files.

**Files without functions.** Nine more files of the game are in the executable and hold neither a function nor a variable: `ExecptionHandler.c` (the original's spelling), `obj.c`, `obj_moveSet.c`, `gamecutscene.c`, `err.c`, `ps2_inp_usb.c`, `strm.c`, `mc.c` and `mpeg.c`. They are not in `src/`. `config/files.csv` has all 167 files in the program's order.

### The files' constants

The constants of each file (`.rodata`) stand together, in the order of the files. The first 12 bytes are nearly always 0, -1, 0: the start values of `yUpVec` in Mat33_SetLookAtUp (`ps2_vecmat.h`), which the compiler writes for every file that includes this header, also when nothing there calls the function. **So the constants show which files included `ps2_vecmat.h`,** and the ones in `src/` do so as well, even if they use nothing of it.

- Without it are `ps2_strm.c`, `res.c`, `crunch.c`, `mem.c`, `ps2_mem.c`, `timer.c`, `ps2_timer.c`, `ps2_mc.c`, `scriptmanager.c` and `cons_xtoa.c`.
- `ps2_inp_usb.c`, one of the files without functions, has it, too.
- Not to be told: `err.c` or `ps2_err.c` has it, not both; of `jis.c`, `mpeg.c`, `ps2_mpeg.c` and `ldimage.c` one, if `snd.c` and `ps2_snd_EE_main.c` have it as the four other files of the sound do; and of the 53 files from `vmUtil.c` to `Sfx_Debris.c` all but one.
- `compare.py` puts the constants that nothing refers to behind those of the file before or in front of those of the file behind, and reports what is missing or too much between two complete files that stand next to each other.

## The compiler

**SN Systems' `ee-gcc2.95.3-114` with its own `as.exe`, `-O2 -g -G8 -ffast-math -fno-common`, one setting for all files.**

Tried with machine drafts that nobody had touched, 708 functions of 28 folders. A function counts when all its instructions and addresses are the original's.

| compiler and assembler | options | functions that match |
|---|---|---|
| **2.95.3-114, `as.exe`** | **-O2 -G8** | **596** |
| 2.95.2-273a | -O2 -G8 | 596 |
| 2.95.3-114, `ps2eeas.exe` | -O2 -G8 | 539 |
| 2.95.3-136 | -O2 -G8 | 263 |
| 2.9-991111b | -O2 -G8 | 250 |
| 2.95.3-114, `as.exe` | -O2 -G0 | 521 |
| | -O3 -G8 | 507 (88 are gone: inlined) |
| | -Os -G8 | 425 |
| | -O1 -G8 | 175 |
| | -O2 -G8 -funroll-loops | 582 |
| | -O2 -G8 with -ffast-math, -fno-strict-aliasing, -fno-common or -fno-builtin | 596 each |

- **114 or 273a:** the drafts don't decide, and neither do the first 101 functions of `src/`. Of 47 more that match with 114, one doesn't with 273a: Rdr_BasicPrimShader_AlphaMask (7 of 69 instructions). 114 is also what the studio's later game XGRA was made with.
- **-ffast-math:** no `div.s` in the game divides by a constant, and 32 products have factors like 0.0039215689 (1/255), 1/127, 1/500 and 1/1000, which nobody types: divisions that the compiler turned into products, which it does only with this option. `invert_affine` (vecmat.c) matches only with it.
- **-fno-common:** variables without a value stand among the file's others, not at the end of the program. It changes no function. The studio's game XGIII has it as well.
- **The 44 octal digits** for `int` in the debug info are not the sign of 2.9-991111b alone: 2.95.3 writes them, too.
- No file needs other options.

### The division

The original has no `div.s` in the slot behind a jump, not once among 378. Where one stands right in front of a jump that has nothing else for its slot, there is a `nop`: 23 places in 21 functions. The compilers at hand differ: 2.95.3-114, 2.95.2-273a and 2.9-991111b put the `div.s` into the slot; 2.95.3-136 doesn't, but saves registers in another way.
XGRA (USA) has 71 divisions in slots, Dakar 2 57, XGIII 38, so the studio's other games don't share the trait, and no form of the source gives it. No option of the compiler does, either (tried: `-mfix4300`, `-mcpu`, `-mips3`, `-msingle-float`, `-fno-schedule-insns2`, `-fno-opt-stack`).
So this game was probably made with a build between 114 and 136 that isn't public. Every function of the game is written, and the 33 where the trait shows are the only ones that don't match.

Another 63 divisions stand right in front of a jump that has another instruction in its slot. 52 of them come out right. In Col_TriQuadIntersect and ObjCharacter_InitPosFudge, two places each, and in Col_FindClosestWaypoint, Col_DrawGrid, BuildAABBColListFromCell and CamFollow_ApplyRotationAboutCharacter, one each, the slot has the instruction from in front of the division (`lwc1`; `lw` and `addu`; `move`; `mov.s`): the original's compiler passed the `div.s` over and took the one before it. The same in Hud_Update, twice (`li`, `move`). In Cutscene_ProcessCamera it took the first instruction of the other way (`bnel` with `lwc1`).

The third form: a jump leads to a `div.s` and has a `nop` in its slot. The compilers at hand take the division into the slot, the original leaves it where it is. There are eleven such places. Those in Thug_SetupMovesArray, Thug_SetupBatonMovesArray and Master_SetupMovesArray are the only difference in their functions, two are in Timer_StopFrame and Timer_StopSection, one is in Rdr_SetProjectionPersp, two are in Menu_DrawDocumentSliderMarker and in Sfx_FireUpdate, and one is in Sfx_HairUpdate.

A function that differs by nothing else has its natural source in `notes/open/` and isn't counted as matched. These are the places of the first form, the eleven of the second, and those of the third with the jump's address:

| function | file | bytes | division at | line |
|---|---|---|---|---|
| Test_Update | jon_test.c | 1,080 | 100E20 | ps2_timer.h:64 |
| ObjCharacter_InitPosFudge | obj_character.c | 1,088 | 11A964, 11A98C | maths.h:192, maths.h:192 |
| ObjCharacter_QueueAnimation | obj_character.c | 300 | 118BA4 | maths.h:192 |
| ObjCharacter_UpdateMovement | obj_character.c | 1,480 | 11CEE0 | 2498 |
| ObjCharacter_UpdateTriggers | obj_character.c | 876 | 11D16C, 11D310 | maths.h:192, maths.h:192 |
| ObjPlayer_DrawTargetBoxes | obj_characterplayer.c | 1,072 | 11FFF0 | maths.h:192 |
| ObjPlayer_GetVolume | obj_characterplayer.c | 152 | 12B314 | 4964 |
| ObjCharacterNPC_GetVolume | obj_characterNPC.c | 136 | 12EAD4 | 2189 |
| Rdr_SetProjectionPersp | ps2_rdr_Transformation.c | 920 | 17873C, jump at 178720 | 101 |
| Thug_SetupMovesArray | thug.c | 260 | 142E90, jump at 142E74 | |
| Thug_SetupBatonMovesArray | thug.c | 260 | 142F98, jump at 142F7C | |
| Master_SetupMovesArray | master.c | 260 | 149FA0, jump at 149F84 | |
| Col_FindClosestWaypoint | CollisionDetect.c | 304 | 13400C, 134024 | 2454, 2455 |
| Col_DrawGrid | CollisionDetect.c | 1,380 | 134CC4, 134CDC | 2863, 2864 |
| BuildAABBColListFromCell | CollisionDetect.c | 784 | 138B28, 138B40 | 4890, 4891 |
| Cam_GetFrameCompensateMultiplier | Cameras.c | 28 | 155948 | 874 |
| Col_TriQuadIntersect | Collision.c | 2,164 | 165B3C, 165C7C | 894, 918 |
| Col_RayCylinderIntersect | Collision.c | 1,012 | 16A870 | 2034 |
| polar_decomp | vecmat.c | 1,140 | 1740DC | 617 |
| Anim_GetDistanceOverTime | anim.c | 288 | 187408, 187464 | maths.h:192, maths.h:192 |
| Anim_FindTransitionAtTime | anim_animset.c | 640 | 18977C | maths.h:192 |
| Anim_FindFirstTransition | anim_animset.c | 492 | 189954 | maths.h:192 |
| Anim_InterpolateTransition | anim_animset.c | 672 | 189B48 | maths.h:192 |
| Timer_StartFrame | timer.c | 464 | 189F58 | ps2_timer.h:64 |
| Timer_StopFrame | timer.c | 528 | 18A128 | ps2_timer.h:64 |
| Timer_StartSection | timer.c | 316 | 18A424 | ps2_timer.h:64 |
| Timer_StopSection | timer.c | 616 | 18A564 | ps2_timer.h:64 |
| CamFollow_ApplyRotationAboutCharacter | cam_follow.c | 3,252 | 15A4B8 | 796 |
| Cutscene_ProcessCamera | cutscenecamera.c | 2,332 | 16F3E4 | 355 |
| Hud_Update | hud.c | 416 | 153B3C, 153B84 | 162, 163 |
| Menu_DrawDocumentSliderMarker | menu_draw.c | 744 | 1515EC, jump at 1515C8; 1516AC, jump at 151690 | 274, 282 |
| Sfx_FireUpdate | Sfx_Fire.c | 3,220 | 161C34, jump at 161C18; 162108, jump at 1620EC | 563, 638 |
| Sfx_HairUpdate | Sfx_Hair.c | 2,612 | 160788, jump at 160768 | 369 |

## Relatives

Acclaim's studio in Cheltenham also made XGIII, XGRA and Dakar 2. Their source is the best help there is, and their decompilations are public.

- **[XGRA](https://github.com/lemiur/xgra-prototype-decomp)** (prototype of September 2002): 49 functions have the same names, 45 of them in `Collision.c`; its unoptimised build names the inline functions of the headers for maths, vectors and collision.
- **[XGIII](https://github.com/lemiur/xgiii-usa-decomp)**: 35 functions have the same names, 25 of them in `vecmat.c`, most others in the drawing.
- Many functions there are the same source as here, others an older or newer version. What was taken over was compared with this game's own instructions, lines and types.

## The three builds

| build | functions | different from this one |
|---|---|---|
| 2002-11-05, v11.53 | 1,775 | one: ObjPlayer_ImpactResponse |
| 2002-11-04 | 1,769 | 98 are different or missing; `Dbg_menu_info_geomcol.c`, `vmUtil.c` and ObjPlayer_ImpactResponseBlocked are new |

Compared with all addresses left out. The other builds aren't decompiled.

## Types

`include/types.h` has 1,113 types from the records, `include/globals.h` 379 variables that several files use. Every size and offset that the records have is checked by the compiler (`tools/build.py --types`).

- `sObjGame` is what stands in a level. Its `pInfo` leads to what is special about its kind, a `sObjInteractive` for example, and that one's `pInfo` to the next level, a `sObjCharacter` for example, whose `pInfo` is the player's or the enemy's own part.
- `_eMenuDebug` is the name of two enumerations, one in Dbg_menu_ai.c and one in Dbg_menu_debug.c, so each file defines its own. `_eMenuCam` and `_eMenuCamFollow` have a name in common and stand in their files as well.
- `sQtn`, `sVec4` and `sMat44` are aligned to 16 bytes: the code copies them with one 16-byte load and store, and they always lie at such an address inside other structures.
- `tAngle` has 65536 units for the full circle. The code turns degrees into it with two factors, 65535 / 360 (ObjCharacter_StartAttack) and 65536 / 360 (the script functions for rotations): `DEG2ANGLE_65535` and `DEG2ANGLE_65536` in `mathtrig.h`. `gaSinTab` has the sine of each; the cosine is read 0x4000 further on.
- `sAnim.nFlags & 0x2`: the animation repeats. `sAnimMoveSet.nFlags & 0x1`: the set has directions. SetUpWorld sets 0x200 in the `flags` of every skin; what reads it isn't known.
- An address in a file of the game is an offset until its `..._Construct` function has added the start of the data.

## Accepted forms

`config/accepted.csv` has them function by function. The numbers are the ones in front of its evidence.

1. **Assembly of six inline functions of the headers** for vector unit 0 (`Math_Sqrt`, `Math_SqrtAcc`, `Vec4_MulMat`, `Mat44_SetIdentity`, `Mat44_CopyTransp`, `Mat44_Mul`): C can't give these instructions. Both square roots also name register 7, which they don't use: the 15 functions with `Qtn_FromMat` (`Math_SqrtAcc`) leave that register free around it, and ObjCharacterNPC_CanMoveToPoint (12BEC8, `Math_Sqrt`) has other registers in 6 of 173 instructions without it. `tools/inline_asm.py` compares them with all 237 places of the original.
2. **The hardware's registers** as `volatile` addresses with Sony's names (`include/library.h`): the original reads and writes each one as often as the source says, and nothing is kept in a register across it.
3. **Assembly in nine functions that draw**, for vector unit 0, each on one line of the original. In five of them it is the whole loop: `Rdr_LightProcSkin` (179AC8, line 257), `Rdr_LightProcShape` (179EF0, line 412), `Rdr_SkinProc` (17ED38, line 191), `Rdr_DSVProc` (180138, line 478), `Rdr_DSVSkinProc` (1801C0, line 535).
   In four it is one piece with C around it: `Rdr_LightSkin` (179A54, line 227), `Rdr_LightShape` (179E5C, line 371), `Rdr_DSVRenderSkin` (17F8DC, line 256), `Rdr_DSVRender` (17FF28, line 388). It holds only what stands on that line.
4. **`SYNC()`, `ExitHandler()` and `BREAKPOINT()`**. The first two are macros of `include/library.h` for `sync.l` and for `sync.l; ei` at the end of an interrupt handler, which can't come from C. XGRA and XGIII have both. `SYNC()`: `Rdr_VU0UploadMpg` (181A84), `Rdr_VU0Process` (181BD8, 181C0C, 181C48), `Rdr_VU0SendDma` (181DD4). `ExitHandler()`: `Rdr_Vif1IntHandler` (177F90), `Mpeg_Handler` (18CA08).
   `BREAKPOINT()`, a name of ours, is the one instruction `break 1`, which stops the program for the debugger: `Err_AssertFail` (171324), `Strm_OpenFromBank` (182F84). XGRA, XGIII and Dakar 2 have the same form.
5. **An empty branch** in DynobAnim_OutputGameFrame (18F014, line 135) and DynobAnim_OutputCutsceneFrame (1900F0, line 353): `if (pCtrl->oldTime <= time) { } else { pCtrl->curFrame = 0; }`. The original compares with `c.le.s` and jumps over the assignment. `oldTime > time`, `time < oldTime`, `!(oldTime <= time)` and `!(time >= oldTime)` all give another comparison, 4 of 1,083 and 4 of 339 instructions differ; `?:` gives 7 and 24, a statement in the branch 16 and 24.
   Besides the empty branch only a comparison with 0 and an assignment of a variable to itself match, and those would be stranger. The next statement stands eleven lines further on in both functions, so there was more than a plain `if`.
6. **A start value that nothing reads or that seems needless:** `u32 nMove = 0;` in Anim_MoveSetFindMoveFromAngle, which a loop sets again. Without it 1 of 113 instructions differs, `move t1,zero` for `move t1,t4` at 1892B0. The line for it is free among the declarations.
   `sMenuOption *pMOpt = NULL;` in Menu_Display: 13 of 330 instructions differ without it, two registers that change places.
   `s32 iLeft = 0;` and `s32 iRight = 0;` in SurroundPositions_GetClosest, which both are set again in every branch: without them three registers change places, 13 of 78 instructions. One of the two is enough, and which one the original had doesn't show.
   `PtrStackObj pObj = pIter;` in VirtualMachine_CopyParams (vmachine.c): without it 20 of the 2,065 instructions of VirtualMachine_RunExec differ. `s32 nummeshes = 0;` in Cutscene_InitStaticMesh and `f32 fDistance1 = 0.0f;` in ObjCharacter_ScriptGetClosestCharacter: only its record shows that it had a start value, the code is the same without it, and the 0 is a guess. The same with `fDistance1` in ObjCamera_ScriptGetPlayerDistance and `fDistance` in SearchSpace_GetClosestWaypoint, Thug_MoveToFiringPosEntry, Thug_SpawnedMoveToFiringPosEntry and Master_MoveToFiringPosEntry.
7. **The bits of a float** as `*(s32 *) &f` in Math_SqrtNoTable and Math_InvSqrtNoTable, which take a number apart into exponent and mantissa. The records have `f` as a `float` and `i` as a `s32`, and no union.
8. **Calls of inline functions whose result nothing reads.** The original has all of their code and the records of their variables: `Script_GetGameObjectArg(pMachine, 2)` in ObjCharacterNPC_ScriptMoveToObject (12C78C to 12C7C8; 16 of 58 instructions differ without it), `Script_GetGameObjectArg(pMachine, 1)` in Script_GetClosestPortal (13C8E8 to 13C918), and `Anim_FindTriggerAtFrame(...)` twice in ObjCharacter_UpdateTriggers (11D208, 11D3A8), which is open because of the division.
9. **Two statements whose result nothing reads** in ObjCharacter_UpdateLimbRotation: `fAngleDiff = Math_Fabs(fAngleDiff) - Math_Fabs(pLimbTurn->fTurn);` and the limits 0 and 1 for it. The original works out both absolute values (11EF4C to 11EFB0) and uses neither; its lines 3291 and 3292 have no code and are where these two stand. Without the limits 4 of 531 instructions differ, without both statements 72, in one statement 137. What was really worked out there is a guess: `MIN(MAX(...))` matches as well.
10. **Code behind a `return`** in Strm_GetSize: the frame has room for a call with nine arguments, and there is none. Without the call 2 of 5 instructions differ, and the lines 252 and 259 have no code. Which command it sent is a guess.
11. **`goto`** in Mem_DefragHeap (`again`) and Mem_Malloc (`found`), as in XGRA and XGIII, and in Col_LineOfSightMultiBlocked (`nextRay`), out of two loops at once: with `break` 125 to 131 of 218 instructions differ.
12. **Something is set that nothing reads, and what it was isn't known** (marked `guess`): `pObj = NULL;` behind the count in Obj_GetNumCameras (112B10, line 168) and Obj_GetNumSplines (111770, line 138), and `pObjGame = NULL;` at the end of the outer loop of Obj_PrepareAll (10DCD8, line 1417).
   In the first two the original adds 1 behind a branch of its own. As soon as only the count is in the branch, the compiler makes a sum without a jump, whether it is written with `switch`, `continue`, an empty `else`, `++n` or `n = n + 1`: 21 of 24 instructions differ. The lines have room for about three more. In the third one an instruction has a line of its own; without a statement there 7 of 55 instructions differ in the best of about 90 forms of the loops. Any assignment that nothing reads gives the original's code.
   `angleInput -= DEG2ANGLE_65535(270.0f);` in ObjPlayer_TriggerAutomaticDefensiveAction, in the branch of the flip to the left: that branch has a line more than its statement needs, as those of the flips to the right and backwards have, and is one of its own in the original (10 of 570 instructions differ without it; 14 other forms of the choice were tried).
13. **Values that nothing reads,** in locals that the records have. Each has its own instructions in the original: `vel` in CollideAABB (138E2C to 138E40; 27 of 89 instructions differ without it), the first `vPos` in Col_FindPeerEdge (13352C to 133544; 67 of 183), and `vDir` in Col_FindFirstDropEdgeInPath (132EEC, 132EF0; 8 of 146) and Col_FindPlayerDropEdge (13317C, 133180; 14 of 266), `vMove` in ObjPlayer_TriggerAutomaticNormalAction (129B5C to 129B68; 40 of 244), and `vPos` in ObjPlayer_DrawTargetBoxes (`notes/open/`). Left over from drawing: the colours `blue` and `red` in CamFollow_Collide (15BA64 to 15BA80; 192 of 269) and `red` in CamBox_GetClampedPoint (158A70, 158A74; 76 of 140), and the twelve corners `colPoint` in CamFollow_Collide (15BAA0 to 15BD08; 225 of 269). A member of a global that the next line overwrites: `gViewMatrix.Zz = (f32) zmax;` in Rdr_SetViewport (179284, 1792A0; 18 of 160).
   `calc_pos` in Menu_DrawDocumentSliderMarker, in the arm of the upright bar (54 of 186 instructions differ without it), and `pScan++;` at the end of mFnt_StrUnicodeWordCharCount (14F8C0; 6 of 32).
14. **A loop that is never entered** in Ptl_UpdateRuntimeLightInfo: `while (0) { }`. A `nop` of its own at 15DDC4 and an empty block in the records are left of it, and the lines 282 to 310 have no code. Without it, with `if (0)` or with a plain block 2 of 246 instructions differ; every loop that never runs matches. So about 25 lines were switched off there, and that they were in a loop is all that still shows.
15. **Code behind `return FALSE;`** in ObjPlayer_TriggerAutoJump (12ABB0). The function only returns FALSE, but it makes a frame of 0x20 bytes, so all 4 instructions differ without the code. Its records name what stood there: `vOffset`, and the calls of ObjCharacter_TriggerAction, Vec3_Set, Math_ArcTan2, Qtn_SetFromAxisAngle, Qtn_ToMat and Qtn_RotPoint, whose lines in the headers follow in this order. The animation, the direction, the distance and the condition are guesses. The records have one more block around all of it.
16. **`abs` of an angle** in CamFollow_FindBestFollowCamPoint: `abs(rotX) > 16 || abs(rotY) > 16`. An angle (`tAngle`) has no sign, so `abs` does nothing, but the comparison stays one of numbers with a sign (`slti` at 159508). Without it 4 of 983 instructions differ (`sltiu`), with a cast as well.
17. **A register of 64 bits, changed by halves:** the member `tex0` of a picture in Rdr_TexUploadPath2 (17B744 to 17B75C, 17B7D0 to 17B7E8) and Rdr_SetSubTexture (17B944), through `TEX0_LOW` and `TEX0_HIGH`, macros of ours, and `tex0`'s upper half in Sfx_CoronasRender (15FC7C; a shift of the whole number gives 4 other instructions). The original has `lw` and `sw` there. With Sony's bit fields or sums of 64 bits 74 of 140 and 26 of 95 instructions differ.
18. **`CLIP_CODE`,** a macro of ours in ps2_rdr_primbuffers.c for Rdr_PrimDrawLinesPersp: four comparisons with their assignments stand on one line of the original (486, 487), and the same again further down. An inline function would have left lines of its own.
19. **Calls without a declaration or with empty brackets:** Menu_UpdateInput calls `Menu_UpdatePage`, which stands behind it, as a function that isn't declared (150070 to 150078; 3 of 108 instructions differ with a prototype). `Inp_FrameUpdate` is called without the argument that it has and never reads.

`config/proposed.csv` is the list for new ones, which `rules` counts apart. It is empty.

## Mistakes of the original

Each has a comment `BUG` in the source, unless it is a guess.

- **CalculateEdgeSpans, CalculateLineSpans** (gridcollision.c): a flat edge or line is entered as many rows too far down as its own row's number, `pSpan[y1]` where pSpan is the row already.
- **Anim_GetTotalDistance** (anim_animset.c): works out the distance and never writes it to pvDistance.
- **Anim_MoveToOrigin** (anim.c): Anim_Install looks at the animation that a control had before, and this one, on the stack, was never set.
- **DynobAnim_OutputGameFrame** (dynobanim.c): without pQtnAdjust an object takes the turn of the frame before, not the one between two frames that was worked out for it.
- **Col_Tri2DCircleIntersect** (Collision.c): the edges aren't brought to the length 1, and the second and the third are tested with the corner in front of theirs. Only a circle that reaches a corner, or whose centre lies in the triangle, is certain to be found.
- **ObjInstanceManager_Init** (Obj_InstanceManager.c): the pieces of the memory lie 8 bytes apart instead of 2,048, so all objects made while a level runs overlap.
- **ObjObject_ConstructColisionVolume** (obj_object.c): the largest corner starts with FLT_MIN, a small positive number, so the box of a shape that lies on the negative side of an axis reaches to 0.
- **Obj_PrepareAll** (obj_game.c): goes on by 12 messages instead of one, and not at all behind a message that it passes over.
- **Obj_ScriptSendDestroyMessage** (obj_game.c): a destroy message without an object doesn't go on to the next one.
- **TempFixupNameSpace** (obj_game.c): an empty or too long name goes on with the next number but the same object, so the last ones are left out.
- **ObjSpline_GetNearestPointFixedLine** (obj_spline.c): works out the distance from a vector that never got a value.
- **ObjCamera_ScriptGetPlayerDistance** (obj_scriptcamera.c): measures from an object that is still NULL at the first player.
- **ObjRangedWeapon_Load** (obj_rangedweapon.c), a guess: it tests `iLengthOfFire` where `iRateOfFire` seems to be meant, so rifles and pistols stay unloaded after the first shot.
- **Anim_OutputMix** (anim.c), a guess: the second animation's frame is worked out with the frame length of the first one.
- **ObjCharacterNPC_ImpactResponse** (obj_characterNPC.c): at a knockout the animations for head and body are the wrong way round. A blow below 140 units plays the one for the head.
- **ObjCharacterNPC_ScriptMoveToObject** (obj_characterNPC.c): reads the object to walk to and forgets it, so the character walks to its old target.
- **ObjSquad_CameraUpdate** (obj_squad.c): without a stimulus the number is -1, and it reads the time in front of the table.
- **ObjCharacter_CheckTriangleCollision** (obj_character.c): when the third corner is the lowest it takes the height of the second.
- **Queue_Remove** (queue.c): counts one less even if the node isn't in the queue.
- **AStar_FindPath** (pathfinder.c): compares a neighbour's new cost with the cost of the present node, which is never higher, so a better way to a known waypoint isn't noticed.
- **PathManager_Init** (pathmanager.c): writes 64 elements into two arrays of 16. What it writes behind the first one makes all elements of the second 1 until PathManager_ResetMemory.
- **SetupObjectSearchSpace** (searchspace.c): adds an object's height twice.
- **SearchSpace_GetVisibleWaypointDistance** (searchspace.c): returns the distance of the last waypoint that it looked at, not that of the nearest one.
- **SurroundPositions_Update** (agentsurround.c): its table has six angles, and up to nine attackers are counted.
- **CombatMove_GetLineOfFireObject** (agentcombat.c): returns the last object that it looked at when nobody is in the way.
- **Thug_AvoidFriendlyFireEntry, Thug_SpawnedAvoidFriendlyFireEntry, Master_AvoidFriendlyFireEntry:** take the nearer of two places only if somebody is in the way there, too.
- **Ptl_UpdateRuntimeLightInfo** (Ptl_RTLighting.c): both loops that close gaps look at a place of the table before they test whether it is still in it.
- **LLLinkLists** (Ptl_LinkedList.c): moves only the first node of the second list; the others are lost.
- **ObjPlayer_TriggerDefensiveAction** (obj_characterplayer.c): when the opponent isn't between two animations, the time of the wrong one is made longer.
- **ObjPlayer_TriggerAutomaticClimbAction** (obj_characterplayer.c): sets a flag that ObjCharacter_SetAction clears in the next line.
- **ObjPlayer_ImpactResponse** (obj_characterplayer.c): while the player blocks, fire makes it read a direction through a NULL pointer and divide by a distance without a value. A guess: a blow with a weapon on the head has the animation for the front from every side, although there are some for the other three (`PLAYERACTIONS_HIT_RMD_HD_LEFT_MED` and so on). It is the one function that version 11.53 of the same day has in another form, so it was being worked on.
- **ObjPlayer_TriggerAutomaticNormalAction** (obj_characterplayer.c): the turn for running back is an angle of 2 or 3 where a half turn is 32,768. A guess: `PI` was written, as if angles were in radians.
- **ObjPlayer_ActionDropDown** (obj_characterplayer.c): at a pole it tests what the player ran into before, not what it has just looked for.
- **ObjPlayer_UpdateNeighbourhoodOpps** (obj_characterplayer.c): a volume of interest gets the level of the last point of interest.
- **CamFollow_FindBestFollowCamPoint** (cam_follow.c): takes `abs` of an angle, which has no sign, so the smallest turn of the stick one way counts as a large one.
- **CamFollow_AvoidBlockedLOS** (cam_follow.c): when nothing was in the way for some time it makes a matrix of a quaternion that never got a value. Its caller doesn't use the matrix afterwards.
- **Cam_IsTransActive** (cameras.h, for Cam_DisplayDebugInfo): returns a local that never got a value (`sll v0,a1,4` at 1547D4 reads the register as it comes). A guess: an `extern` is missing in front of it. With `extern u32 gCamMode;` inside of Cam_GetMode, too, the records would be the same.
- **CamSpline_SetTrans** (cam_spline.c): with a fixed direction it looks for the point of the spline that is nearest to the address of a pointer, not to the target.
- **CamSpline_BlendPosToNearestPoint, CamSpline_BlendTargetToNearestPoint** (cam_spline.c): the way is worked out from the goal to the camera and then added, so the blend leads away from the goal.
- **CamBox_Update** (cam_box.c), twice: tests `d` before it has a value.
- **Cam_CreateLookAtMatFixedTest** (cam_global.c): the cross product is the wrong way round, so the up axis points down, and the old matrix goes back into the camera instead of pMat.
- **Cam_MoveOutOfPath** (cam_global.c): x isn't negated, so the way out isn't at a right angle to the movement.
- **Test_Init** (jon_test.c): sets the clock for a PAL picture, while the picture is an NTSC one, so it runs 0.7 per cent too fast.
- **Test_RenderCharShadow** (jon_test.c): the value of a light that fades in or out starts with that of the light before.
- **Dbg_DrawCross, Dbg_DrawConeAngle** (Dbg_draw.c): use pMat without the test for NULL that the others have. **Dbg_DrawBoxCentred:** writes the colour of a ninth corner behind an array of eight. **Dbg_DrawCircle:** the last line of a half circle ends at a point that was never set. **Dbg_DrawCylinder, Dbg_DrawCylinderCentred:** move the circles along the world's Y axis, not along pMat's.
- **mFnt_Strlen** (menu_fnt.c): looks for the values behind `fmt` in memory, where they aren't on this machine. So the text gets none of them.
- **Menu_DrawDocumentSliderMarker** (menu_draw.c): works out the place of an upright bar's marker and doesn't use it, so the marker never leaves the upper end.
- **Menu_DisplayHowToSelect** (menu.c): draws a button at 104 where `xPos` should stand.
- **Sfx_FireRender** (ps2_sfx_fire.c): the column of a picture in the texture goes with vDelta and the row with uDelta. It doesn't show, because both are 0.25 for every fire.
- **Menu_DrawBorder** (menu_draw.c), a guess: takes a height of 0 in the texture for the upper edge.
- **Rdr_MemTerm** (ps2_rdr_mem.c): sets the pointer to NULL first and then frees it, so the memory stays taken.
- **Rdr_DmaSendData** (ps2_rdr_dma.c): clears channel 1's bit when it sends on channel 2.
- **Rdr_Sprite** (ps2_rdr_sprite.c): works out its packet and never sends it.
- **Rdr_FntStrlen** (ps2_rdr_font.c): looks for the arguments behind `fmt` in memory (`ori a2,sp,4` at 17B360), where they aren't on this machine.
- **Rdr_ShapeRender** (ps2_rdr_shape.c): a kind of primitives that comes behind a transparent one is drawn with that one's primitives.
- **Col_GetCellHdr** (CollisionDetect.c): lets the number behind the last cell's through.
- **Col_LineOfSightMultiBlocked** (CollisionDetect.c): tests the caller's cell where it means the one that it searches.
- **Col_TestDropEdgePlayer** (CollisionDetect.c), twice: works out the point on the edge with the distance to the edge, not with the one along it.
- **Col_FindDropEdgeBelow** (CollisionDetect.c): asks for the number of the other kind of edges, and never raises the height that it compares with, so the last edge that fits is taken and not the highest.
- **Col_TestRayAgainstDynob** (CollisionDetect.c), twice: divides by the ray's length although its direction is 1 long already, so the point lies too near to the start.
- **CollideCharacterAABBStepUp** (CollisionDetect.c): nothing calls it.
- **Inp_Term** (ps2_inp.c): the outer loop tests the inner loop's counter, which has no value at first and is 2 later, so it never ends.
- **Res_Wait** (ps2_res.c): while a picture is being drawn it waits for nothing and returns a variable without a value.
- **Res_AddRefToEmpty** (res.c): writes through a NULL pointer when all entries were in use.
- **Snd_UpdateSources** (ps2_snd_EE_source.c): a source that couldn't be started lowers the number of sources, and that is lost when another one ends in the same call.
- **Mc_Update** (ps2_mc.c): chooses card 1 when only card 2 is there. When it erases a game it builds a name that it doesn't use.
- **Mpeg_AddMovie** (ps2_mpeg.c): lets a ninth film in, which is written behind the table.
- **FindStringInHashTable** (natives.c): reads a name through a NULL pointer when the table has nothing at that place.
- **VirtualMachine_RunExec** (vmachine.c): OP_SET_TOP between an integer and a real takes the number from the top of the stack, also when a reference stands there; OP_NOT changes the variable itself; OP_INC and OP_DEC let one operand through that isn't a number, and go on after the error.

## Not checked

- The game was never run from this source, nor for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one.

## Tests of the tools

- `tools/selftest.sh` with Hard Hitter Tennis's folder (it needs that game's executable and compiler, `ee-gcc2.96`): both comparison programs accept each of 23 right answers and report each of the 53 and 54 planted mistakes; the rule checker gives the 248 findings that its examples ask for.
- `tools/tests/planted.sh`, a part of it: 65 cases in this project's own files, among them a missing variable, a header missing or too much, also where only the neighbours place a file's constants, one of two enumerations with the same name, a changed half of an address, a letter of a text, the last place of a float, a member of the same type, a number in a table, two functions in the wrong order, a register, macro, `volatile`, assembly or a loop that never runs in a function that isn't on the list: all as expected.
- `tools/tests/pairtest.py 100000` changed each of the 14,307 addresses in the matching functions once: 14,219 were noticed. In the other 88 the same number stands at the other address, too (most of them 0.00001f, 0.001f, FLT_MAX or 65536 / 2 pi, several times in a row).
- `tools/records.py`: 1,731 of the 1,742 matching functions have the original's blocks and variables, with their types and registers. In ObjInstanceManager_Term, ObjInteractive_Construct, Queue_DeleteElement and AgentUtil_AllowAgentDebug, whose body is empty, the original has one more block without variables around the whole function.
  A local that nothing uses leaves such a block, and so does a call of a function that no header declares (Mem_Free, ObjLight_Construct in the first two); in ObjInteractive_Construct such a call would leave two blocks. The code is the same, and the source has neither. In Ptl_UpdateRuntimeLightInfo the missing block is that of the loop that is never entered (accepted form 14): something with a local of its own stood in it. In ObjPlayer_TriggerAutoJump the missing block is one around the code behind the `return` (form 15), in Cam_DisplayDebugInfo one around `return gCamMode;` in Cam_GetMode, and in Rdr_AAEndFrame one around the whole function (a guess: sceGsPutDispEnv had no prototype), in PageAIUpdate one that is empty, and in Menu_Update one inside another, both without variables. In LaunchAttackSquad ours has a local more, `pSquad`: the original reads gpSquadAttack 24 lines before the call that uses it, and has no record of where to.
- **Planted mistakes:** `build/bin/mutate -s src -n 1 -r 20261226` changed one thing in each matching function that has something to change, and compared again: 1,246 changes, 1,215 noticed, and 25 that didn't compile. The six left give the same code: `while (2)` for `while (1)` in main; numbers in the code behind a `return` (accepted forms 10 and 15) and the start value of form 6; a flag set again that is set already; and the last argument of `SCE_GS_SET_CLAMP` in Sfx_CoronasInit, whose bits a member of 32 bits loses.
- **Values that nothing reads:** clang's analyser went over all files. It finds four, all accepted: `fAngleDiff` in ObjCharacter_UpdateLimbRotation (form 9), `angleInput` in ObjPlayer_TriggerAutomaticDefensiveAction (12), `pPlayer` in ObjPlayer_TriggerAutoJump (15) and `pObj` in VirtualMachine_CopyParams (6). The locals that it calls unused are in the debug info.
- `tools/extract.py` refuses arguments, and writes the same files twice.
