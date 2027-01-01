# A proposed order of work

A proposal for the maintainer. The waves at the end are made by `python tools/make_calls.py` from the measured needs (`docs/calls.md`) by the rules in `tools/order.py`; the tool stops if the plan breaks one of them. After new times or new weights: run it again.

**146 pieces in 39 waves**, up to four side by side, for the 6,859 functions with 1,485,248 bytes.

## What is assumed
- **One sitting is 400 points: about 10,000 bytes, 20 to 100 functions. This is a guess.** Part 1a gives no measure, as it wrote the tools, too. If a sitting turns out to hold half as much, set `SITTING = 200` in `tools/order.py`; the order stays about the same, the number of pieces doubles.
- A piece ends when its functions match or are parked with notes, not when all match.
- One source file per object. No two pieces of a wave work in the same object.
- A header is one outermost class. Its home is the object with its constructor. It is settled when its home object is done.

## Before the first wave: the shared headers
The classes hang together so much that no strict order exists: 45 objects look into `PetSprite`, 113 into `ScriptSprite`, 132 into `XDLink`. So the 111 headers that five or more objects need (`hub` in `docs/calls/headers.csv`) should exist first, made from part 0c: names of the functions, order of the virtual tables, bases, sizes, members with plain names by offset.

- 21 of them have no home object, as they are only inline functions or data. Nobody would write them by the way: `XDLink`, `XSmartObject`, `XRefCountSmartObject`, `XTSmartPtr`, `XTRefCountSmartPtr`, `pfvector` with `_base`, `_safe`, `_unsafe`, `pfarray`, `XTRect`, `XTPoint`, `XTColorRamps`, `XDownloadBase`, `PetzMatch`, `MiceMatch`, `Banner`, `PlanVariablesType`, `DebugInfo`, `DebugStackInfo`, and the headers of the JPEG library.
- The inline functions of these come first of all, because they are expanded in the code of nearly every object.
- During a wave each shared header has one owner. The others write what they need changed into their report, and it goes in between waves. A changed header can undo matches elsewhere, so `progress.py --against` after each merge.

## Rules of the waves
1. No header that is still open is needed or owned by two pieces of one wave. If a piece "opens" a header, it is the first to need one whose home comes later: it writes the part it needs.
2. Bases before what is derived from them, as far as they are not shared headers.
3. First what waits for the fewest others, then the smaller. That puts the engine first, then sprites, states, goals, plans, and last what needs everything (`SBehaviorRegistry`, object 87).
4. Long objects start early enough to end with the rest: goals (99) in 9 parts, plans (101) in 10, `Wintrfce.cpp` (73) in 7, one after the other.
5. The JPEG library is a track of its own, one piece in a wave. **It needs the free source of version 6b, which is not here:** the maintainer has to fetch it or ask. Until then leave these pieces out; no other piece waits for them (objects 40 and 44 call seven of the functions; their declarations are enough).

If the three long objects hold things up: part 99 or 101 into several source pieces that the file includes one after the other. Then they can be worked on side by side. Not planned here, because it needs trying whether the compiler gives the same (it should [likely]).

## Good to know
- Part 1a has begun objects 4, 47, 48, 63, 66 and 196 already, and 1b is at work on others. The plan does not subtract that.
- Families: the first `Clone`, constructor and destructor of goals, plans, states and toys should become a pattern for all. In `docs/calls/functions.csv` the later ones have few points.
- The last waves are not full, as object 87 (its three long functions name every goal, plan and state) can only go one part at a time.
- "Unlocks" names the headers settled, the later functions that are like one just done, and the objects that from then on wait for no other object.

## The waves
<!-- made by tools/make_calls.py: begin -->
### Wave 1
- **1** objects 3-4 47 (Engine: LinezCache.cpp, Wave.cpp, XGUID.cpp); 46 functions, 9,883 bytes, 442 points
- **2** objects 25-29 (Engine: x_jidctflt.cpp, x_jidctfst.cpp, x_jidctint.cpp, x_jidctred.cpp, x_jmemmgr.cpp); 20 functions, 8,390 bytes, 314 points
- **3** object 43 (Engine: XDrawPort.cpp), part 1 of 2 from 0x00439CA0; 29 functions, 8,620 bytes, 402 points
- **4** objects 53 77 105 196-220 (constants only); 0 functions, 0 bytes, 0 points
Unlocks: 4 headers (CWave, LinezCache, LinezDict, XGUID); the first of families with 717 later functions, 23,525 bytes; objects with everything they need settled: 2 60. Done so far: 2 % of the bytes.

### Wave 2
- **5** object 2 (Engine: DxSound.cpp), part 1 of 2 from 0x0040A7F0; 16 functions, 7,710 bytes, 299 points
- **6** objects 31-32 (Engine: x_jquant1.cpp, x_jquant2.cpp); 24 functions, 8,001 bytes, 357 points
- **7** object 43 (Engine: XDrawPort.cpp), part 2 of 2 from 0x0043BEF0; 42 functions, 10,755 bytes, 468 points
- **8** object 46 (Engine: XFurInfo.cpp); 58 functions, 10,641 bytes, 424 points
Unlocks: 3 headers (Vertex4List, XDrawPort, XFurInfo); the first of families with 351 later functions, 11,866 bytes. Done so far: 4 % of the bytes.

### Wave 3
- **9** object 2 (Engine: DxSound.cpp), part 2 of 2 from 0x0040C6A0; 25 functions, 8,780 bytes, 340 points
- **10** object 6 (Engine: WDraw.cpp), part 1 of 2 from 0x00412460; 20 functions, 7,933 bytes, 262 points
- **11** objects 18 22-24 30 33 (Engine: x_jdmarker.cpp, x_jdpostct.cpp, x_jdsample.cpp, x_jerror.cpp, x_jmemnobs.cpp, x_jutils.cpp); 51 functions, 10,893 bytes, 426 points
- **12** object 69 (Shell: VoiceRec.cpp); 41 functions, 9,071 bytes, 310 points
Unlocks: 3 headers (CDxSound, DxSHandle, VoiceRec); the first of families with 39 later functions, 914 bytes. Done so far: 7 % of the bytes.

### Wave 4
- **13** object 6 (Engine: WDraw.cpp), part 2 of 2 from 0x00414400; 13 functions, 7,789 bytes, 274 points
- **14** objects 8-14 16 (Engine: x_jcomapi.cpp, x_jdapimin.cpp, x_jdapistd.cpp, x_jdatasrc.cpp, x_jdcoefct.cpp, x_jdcolor.cpp, x_jddctmgr.cpp, x_jdinput.cpp); 47 functions, 11,217 bytes, 436 points
- **15** object 70 (Shell: WarnErr.cpp); 12 functions, 3,808 bytes, 136 points
- **16** object 156 (Petz: VeterinaryInfo.cpp); 53 functions, 7,238 bytes, 297 points
Unlocks: 5 headers (AncestryInfo, BiorhythmInfo, VeterinaryHistory, VeterinaryInfo, WarnErr); the first of families with 6 later functions, 350 bytes. Done so far: 9 % of the bytes.

### Wave 5
- **17** objects 15 17 19-21 (Engine: x_jdhuff.cpp, x_jdmainct.cpp, x_jdmaster.cpp, x_jdmerge.cpp, x_jdphuff.cpp); 29 functions, 11,411 bytes, 440 points
- **18** objects 55 60-62 (Engine: XPolyRegion.cpp, XSkeleton.cpp, XSound.cpp, XSprite.cpp); 75 functions, 11,083 bytes, 444 points
- **19** objects 63 65-67 (Engine: XStack.cpp, XStateMachine.cpp, XStruct.cpp); 79 functions, 7,533 bytes, 384 points
- **20** object 68 (Engine: Xtexture.cpp); 31 functions, 4,676 bytes, 211 points
Unlocks: 13 headers (CXRGBColor, Stack, StateMachine, XPolyRegionQuerry, XRegion, XSkeleton, ...); the first of families with 326 later functions, 9,158 bytes; objects with everything they need settled: 125. Done so far: 11 % of the bytes.

### Wave 6
- **21** objects 5 7 58 (Engine: WDib.cpp, WSystem.cpp, XSecure.cpp); 47 functions, 9,615 bytes, 435 points
- **22** objects 42 45 48 52 (Engine: xdownload.cpp, XFudger.cpp, XLibraryList.cpp); 70 functions, 10,191 bytes, 441 points
- **23** object 44 (Engine: Xflmstrp.cpp), part 1 of 2 from 0x0043EC20; 36 functions, 9,557 bytes, 398 points
- **24** object 64 (Engine: XStage.cpp); 25 functions, 8,315 bytes, 325 points
Unlocks: 10 headers (CDataFile, Fudger, XDownload, XLibraryList, XLibraryListLarge, XLibraryListSmall, ...); the first of families with 348 later functions, 24,523 bytes; objects with everything they need settled: 3 62 65. Done so far: 14 % of the bytes.

### Wave 7
- **25** objects 34-35 37 39-40 (Engine: XAbstractDraw.cpp, XBrain.cpp, XCursor.cpp, Xdib.cpp); 59 functions, 10,859 bytes, 429 points
- **26** object 44 (Engine: Xflmstrp.cpp), part 2 of 2 from 0x00441270; 33 functions, 10,748 bytes, 453 points
- **27** objects 50-51 (Engine: XPhenotype.cpp); 44 functions, 9,466 bytes, 444 points
- **28** object 56 (Engine: XScrSprt.cpp), part 1 of 3 from 0x004566F0; 19 functions, 7,502 bytes, 261 points
Unlocks: 11 headers (AxisRotate, Euler, Filmstrip, FurColor, XAbstractDraw, XBrain, ...); the first of families with 34 later functions, 1,730 bytes; objects with everything they need settled: 40 43 46 68. Done so far: 16 % of the bytes.

### Wave 8
- **29** object 56 (Engine: XScrSprt.cpp), part 2 of 3 from 0x004584C0; 29 functions, 10,357 bytes, 387 points
- **30** object 117 (Petz: AlpoSprite.cpp), part 1 of 3 from 0x00520110; 110 functions, 8,845 bytes, 349 points
- **31** objects 136 141 154 (Petz: Match.cpp, PetzIconsAndText.cpp, SurfaceMap.cpp); 57 functions, 10,089 bytes, 445 points
- **32** object 151 (Petz: Sprite_Prop.cpp); 25 functions, 5,235 bytes, 204 points
Unlocks: 11 headers (AdjMatch, GUIDMatch, LiveMatch, ManyMatch, Match, MaxiMatch, ...); the first of families with 108 later functions, 3,226 bytes. Done so far: 19 % of the bytes.

### Wave 9
- **33** object 56 (Engine: XScrSprt.cpp), part 3 of 3 from 0x0045AEE0; 91 functions, 9,175 bytes, 315 points
- **34** object 117 (Petz: AlpoSprite.cpp), part 2 of 3 from 0x00522760; 22 functions, 5,202 bytes, 228 points
- **35** object 131 (Petz: Host.cpp); 38 functions, 9,310 bytes, 398 points
- **36** object 147 (Petz: Sprite_CClo.cpp); 35 functions, 8,383 bytes, 311 points
Unlocks: 4 headers (AlpoInfo, Host, ScriptSprite, Sprite_CClo); the first of families with 74 later functions, 10,210 bytes. Done so far: 21 % of the bytes.

### Wave 10
- **37** object 57 (Engine: names unknown); 9 functions, 15,890 bytes, 515 points
- **38** object 117 (Petz: AlpoSprite.cpp), part 3 of 3 from 0x00523C50; 13 functions, 11,575 bytes, 436 points
- **39** objects 123 126 128 153 (Petz: BannerSprite.cpp, CursorSprite.cpp, DownloadInfo.cpp, Sprite_Util.cpp); 66 functions, 10,412 bytes, 430 points
- **40** objects 145 152 (Petz: Sprite_Cabn.cpp, Sprite_TClo.cpp); 39 functions, 12,943 bytes, 312 points
Unlocks: 8 headers (AlpoSprite, BannerSprite, CursorSprite, DownloadInfo, Sprite_Cabn, Sprite_TClo, ...); the first of families with 28 later functions, 6,375 bytes; objects with everything they need settled: 122 135. Done so far: 24 % of the bytes.

### Wave 11
- **41** object 54 (Engine: XPlatGlobals.cpp); 45 functions, 10,689 bytes, 383 points
- **42** object 75 (Behavior: names unknown); 103 functions, 13,088 bytes, 370 points
- **43** objects 119-122 125 133 149 (Petz: Area_Fullscreen.cpp, Area_Playpen.cpp, Area_ScreenSaver.cpp, BannerAble.cpp, CommentInfo.cpp, Ledge.cpp, Sprite_Foot.cpp); 98 functions, 11,166 bytes, 436 points
- **44** object 124 (Petz: CharacterSprite.cpp), part 1 of 2 from 0x0052E500; 42 functions, 7,540 bytes, 320 points
Unlocks: 14 headers (Area_Fullscreen, Area_Playpen, Area_ScreenSaver, Area_Transitory, BannerAble, CDlgGlobals, ...); the first of families with 27 later functions, 715 bytes; objects with everything they need settled: 6-7 34 39 44 52 55 61 64 66-67 69 136 154. Done so far: 27 % of the bytes.

### Wave 12
- **45** object 74 (Shell: DirSpyTask.cpp); 19 functions, 9,816 bytes, 372 points
- **46** objects 108-110 116 (Behavior: names unknown); 51 functions, 11,043 bytes, 397 points
- **47** object 124 (Petz: CharacterSprite.cpp), part 2 of 2 from 0x00530390; 59 functions, 9,217 bytes, 335 points
- **48** objects 186-187 193-195 (Toyz: Sprite_Pres.cpp, Sprite_SBox.cpp, Sprite_Toss.cpp, Sprite_Tugs.cpp, Sprite_WCan.cpp); 97 functions, 13,191 bytes, 450 points
Unlocks: 17 headers (CharacterSprite, CharacterVoiceFocus, DirSpyTask, SocialAwareness, Sprite_PLid, Sprite_Pres, ...); the first of families with 520 later functions, 26,168 bytes; objects with everything they need settled: 143. Done so far: 30 % of the bytes.

### Wave 13
- **49** object 113 (Behavior: names unknown); 34 functions, 7,335 bytes, 225 points
- **50** objects 144 150 (Petz: Sprite_Adpt.cpp, Sprite_Hart.cpp); 40 functions, 10,557 bytes, 393 points
- **51** object 155 (Petz: ToySprite.cpp); 52 functions, 9,655 bytes, 356 points
- **52** objects 182-183 190-192 (Toyz: Sprite_PCan.cpp, Sprite_Pict.cpp, Sprite_Stic.cpp, Sprite_Stol.cpp, Sprite_TBox.cpp); 93 functions, 14,098 bytes, 451 points
Unlocks: 18 headers (AlignToyPoints, Sprite_Adpt, Sprite_Hart, Sprite_PBru, Sprite_PCan, Sprite_Pict, ...); the first of families with 19 later functions, 3,827 bytes; objects with everything they need settled: 160 162-168 170 174-176 178-179 184-185 187-188 192-193 195. Done so far: 33 % of the bytes.

### Wave 14
- **53** object 72 (Petz: winmenu.cpp), part 1 of 2 from 0x00476630; 17 functions, 6,965 bytes, 262 points
- **54** objects 79-81 83 95 (Behavior: names unknown); 97 functions, 13,451 bytes, 436 points
- **55** objects 111-112 (Behavior: names unknown); 23 functions, 9,938 bytes, 359 points
- **56** object 140 (Petz: names unknown); 36 functions, 8,593 bytes, 331 points
Unlocks: 20 headers (CMouseTrap, CharacterDebugManager, StateAfterPetting, StateCatFightEnd, StateCatFightee, StateCatFighter, ...). Done so far: 35 % of the bytes.

### Wave 15
- **57** object 72 (Petz: winmenu.cpp), part 2 of 2 from 0x004781F0; 16 functions, 6,894 bytes, 274 points
- **58** objects 76 78 102 (Behavior: names unknown); 84 functions, 13,428 bytes, 431 points
- **59** objects 98 103 106-107 (Behavior: names unknown); 41 functions, 12,196 bytes, 433 points
- **60** object 99 (Behavior: names unknown), part 1 of 9 from 0x004D3F50; 51 functions, 9,963 bytes, 350 points
Unlocks: 15 headers (StateCatJumpToCeiling, StateCatStalking, StateDroppedInBasket, StateEndPeekFromBasket, StateJumpIntoBasket, StateJumpOutOfBasket, ...); the first of families with 246 later functions, 16,724 bytes. Done so far: 38 % of the bytes.

### Wave 16
- **61** object 88 (Behavior: names unknown), part 1 of 2 from 0x004B6900; 56 functions, 9,035 bytes, 331 points; opens WatchWindow
- **62** objects 89 93 (Behavior: names unknown); 32 functions, 11,678 bytes, 428 points
- **63** object 99 (Behavior: names unknown), part 2 of 9 from 0x004D6780; 44 functions, 13,236 bytes, 411 points
- **64** object 127 (Petz: CustomDictionary.cpp); 51 functions, 10,785 bytes, 489 points; opens VoiceRecWordToken
Unlocks: 4 headers (CustomDictionary, DictionaryConceptToken, DictionaryWordToken, StateConceive); the first of families with 49 later functions, 6,347 bytes. Done so far: 41 % of the bytes.

### Wave 17
- **65** object 36 (Engine: XBallz.cpp), part 1 of 4 from 0x004267D0; 39 functions, 9,681 bytes, 403 points; opens PaintBallInfo
- **66** object 99 (Behavior: names unknown), part 3 of 9 from 0x004D9C90; 48 functions, 12,235 bytes, 415 points
- **67** objects 129 135 143 157-158 (Petz: DramaManager.cpp, LoadInfo.cpp, SliderWindow.cpp, VoicePhrase.cpp, VoiceRecWordToken.cpp); 55 functions, 10,991 bytes, 438 points
- **68** object 138 (Petz: Oberon.cpp); 54 functions, 10,928 bytes, 464 points; opens Sprite_Case
Unlocks: 10 headers (DramaManager, DramaVariableToken, LoadInfo, LoadInfo_V2, Oberon, SliderWindow, ...); the first of families with 20 later functions, 1,375 bytes; objects with everything they need settled: 42 117 123 126-128 141 145 147-153 161 173 177 180 186 189. Done so far: 44 % of the bytes.

### Wave 18
- **69** object 73 (Petz: Wintrfce.cpp), part 1 of 7 from 0x00479E90; 19 functions, 9,368 bytes, 366 points
- **70** object 88 (Behavior: names unknown), part 2 of 2 from 0x004B8DC0; 44 functions, 7,537 bytes, 328 points
- **71** object 99 (Behavior: names unknown), part 4 of 9 from 0x004DCDD0; 61 functions, 12,143 bytes, 410 points
- **72** objects 137 148 (Petz: MouseSprite.cpp, Sprite_Door.cpp); 81 functions, 10,321 bytes, 359 points
Unlocks: 12 headers (BehaviorToken, GlobalMouseStateMachine, Goal, GoalHistoryToken, GoalManager, GoalRequestToken, ...); the first of families with 12 later functions, 4,413 bytes. Done so far: 47 % of the bytes.

### Wave 19
- **73** object 73 (Petz: Wintrfce.cpp), part 2 of 7 from 0x0047C3B0; 26 functions, 9,362 bytes, 348 points
- **74** object 94 (Behavior: names unknown); 26 functions, 13,494 bytes, 509 points
- **75** object 99 (Behavior: names unknown), part 5 of 9 from 0x004DFEF0; 82 functions, 14,308 bytes, 410 points
- **76** object 104 (Behavior: names unknown), part 1 of 2 from 0x0050BC30; 35 functions, 11,626 bytes, 440 points
Unlocks: 0 headers; the first of families with 3 later functions, 1,328 bytes. Done so far: 50 % of the bytes.

### Wave 20
- **77** object 73 (Petz: Wintrfce.cpp), part 3 of 7 from 0x0047E8E0; 14 functions, 9,534 bytes, 367 points
- **78** object 85 (Behavior: names unknown), part 1 of 2 from 0x0049BA30; 21 functions, 9,315 bytes, 348 points
- **79** object 99 (Behavior: names unknown), part 6 of 9 from 0x004E3910; 36 functions, 11,648 bytes, 389 points
- **80** object 104 (Behavior: names unknown), part 2 of 2 from 0x0050EA80; 21 functions, 13,096 bytes, 444 points
Unlocks: 10 headers (PlanNaughtyHideAllToys, PlanNaughtyMakeAMess, PlanNaughtyMetascript, PlanTrickBounceOnSprite, PlanTrickFetchSprite, PlanTrickPerformLeftOrRight, ...); the first of families with 1 later functions, 129 bytes. Done so far: 53 % of the bytes.

### Wave 21
- **81** object 73 (Petz: Wintrfce.cpp), part 4 of 7 from 0x00480E80; 21 functions, 8,670 bytes, 340 points
- **82** object 85 (Behavior: names unknown), part 2 of 2 from 0x0049DF30; 19 functions, 8,953 bytes, 341 points
- **83** objects 90 96 100 (Behavior: names unknown); 33 functions, 12,017 bytes, 404 points
- **84** object 99 (Behavior: names unknown), part 7 of 9 from 0x004E67B0; 38 functions, 12,723 bytes, 419 points
Unlocks: 5 headers (EventList, EventToken, StateNipToWrestle, StateNippee, StateNipper); the first of families with 221 later functions, 2,448 bytes. Done so far: 56 % of the bytes.

### Wave 22
- **85** object 73 (Petz: Wintrfce.cpp), part 5 of 7 from 0x00483110; 13 functions, 10,860 bytes, 390 points
- **86** objects 82 84 114 (Behavior: names unknown); 106 functions, 12,874 bytes, 422 points
- **87** object 91 (Behavior: names unknown); 48 functions, 13,752 bytes, 446 points
- **88** object 99 (Behavior: names unknown), part 8 of 9 from 0x004E9A90; 47 functions, 12,783 bytes, 433 points
Unlocks: 21 headers (EmotionManager, EmotionToken, StateBeOnLedge, StateBlendDock, StateBounceContactDock, StateBounceDock, ...); the first of families with 3 later functions, 777 bytes. Done so far: 59 % of the bytes.

### Wave 23
- **89** object 73 (Petz: Wintrfce.cpp), part 6 of 7 from 0x00485BF0; 14 functions, 11,658 bytes, 415 points
- **90** object 99 (Behavior: names unknown), part 9 of 9 from 0x004ECDD0; 35 functions, 11,498 bytes, 400 points
- **91** object 101 (Behavior: names unknown), part 1 of 10 from 0x004F02C0; 32 functions, 10,154 bytes, 384 points
- **92** object 139 (Petz: PetSprite.cpp), part 1 of 2 from 0x0054BBC0; 42 functions, 10,114 bytes, 349 points
Unlocks: 109 headers (GoalActNeglected, GoalAdoptionKitFaceoff, GoalAdultAndChildTogether, GoalAffectionToCursor, GoalBattEyes, GoalBeOnLedge, ...); the first of families with 2 later functions, 710 bytes. Done so far: 62 % of the bytes.

### Wave 24
- **93** object 36 (Engine: XBallz.cpp), part 2 of 4 from 0x00428F10; 33 functions, 10,512 bytes, 385 points; opens PaintBallInfo
- **94** object 73 (Petz: Wintrfce.cpp), part 7 of 7 from 0x004889F0; 49 functions, 11,217 bytes, 360 points
- **95** object 101 (Behavior: names unknown), part 2 of 10 from 0x004F2B20; 29 functions, 10,683 bytes, 405 points
- **96** object 139 (Petz: PetSprite.cpp), part 2 of 2 from 0x0054E4A0; 50 functions, 6,160 bytes, 194 points
Unlocks: 9 headers (AdoptFonts, AllCommentInfo, CatSprite, DogSprite, GlobalPetStateMachine, PetSprite, ...); the first of families with 7 later functions, 2,302 bytes; objects with everything they need settled: 75 84 90 98 104 108 114 129 157. Done so far: 65 % of the bytes.

### Wave 25
- **97** object 36 (Engine: XBallz.cpp), part 3 of 4 from 0x0042B9E0; 32 functions, 10,764 bytes, 408 points; opens PaintBallInfo
- **98** object 97 (Behavior: names unknown), part 1 of 3 from 0x004CCEB0; 50 functions, 7,329 bytes, 316 points; opens Chromosome
- **99** object 101 (Behavior: names unknown), part 3 of 10 from 0x004F5590; 35 functions, 10,747 bytes, 383 points
- **100** object 118 (Petz: Area.cpp), part 1 of 2 from 0x00526C00; 84 functions, 7,396 bytes, 315 points; opens Sprite_Hole
Unlocks: 0 headers; the first of families with 5 later functions, 618 bytes. Done so far: 67 % of the bytes.

### Wave 26
- **101** object 36 (Engine: XBallz.cpp), part 4 of 4 from 0x0042E4D0; 55 functions, 10,299 bytes, 343 points; opens PaintBallInfo
- **102** object 97 (Behavior: names unknown), part 2 of 3 from 0x004CECA0; 62 functions, 7,972 bytes, 310 points; opens Chromosome
- **103** object 101 (Behavior: names unknown), part 4 of 10 from 0x004F8040; 34 functions, 11,286 bytes, 417 points
- **104** object 118 (Petz: Area.cpp), part 2 of 2 from 0x00528BF0; 50 functions, 7,884 bytes, 318 points; opens Sprite_Hole
Unlocks: 12 headers (Area, BallFrameEx, BallState, DownloadArea, PetSavedColorInfo, TransitionArea, ...); the first of families with 8 later functions, 304 bytes; objects with everything they need settled: 50 72 94 119-120 131 171 181 190-191 194. Done so far: 70 % of the bytes.

### Wave 27
- **105** object 38 (Engine: names unknown); 18 functions, 11,702 bytes, 371 points
- **106** object 41 (Engine: names unknown); 9 functions, 11,433 bytes, 305 points
- **107** object 101 (Behavior: names unknown), part 5 of 10 from 0x004FAD20; 33 functions, 11,454 bytes, 401 points
- **108** object 146 (Petz: Sprite_Case.cpp); 36 functions, 13,389 bytes, 484 points
Unlocks: 1 headers (Sprite_Case). Done so far: 73 % of the bytes.

### Wave 28
- **109** object 59 (Engine: XSex.cpp), part 1 of 2 from 0x004618A0; 29 functions, 8,769 bytes, 345 points; opens PaintBallInfo
- **110** object 71 (Petz: WinMain32.cpp), part 1 of 2 from 0x00471AA0; 24 functions, 9,585 bytes, 356 points; opens PetModule
- **111** object 97 (Behavior: names unknown), part 3 of 3 from 0x004D0DA0; 57 functions, 7,802 bytes, 327 points; opens Chromosome
- **112** object 101 (Behavior: names unknown), part 6 of 10 from 0x004FDA90; 27 functions, 12,013 bytes, 433 points
Unlocks: 11 headers (AffinityDescriptor, AssociationKey, AssociationMatrix, BehaviorDescriptor, GoalDescriptor, GoalKey, ...); the first of families with 5 later functions, 659 bytes; objects with everything they need settled: 85 88 103 106 112. Done so far: 76 % of the bytes.

### Wave 29
- **113** object 101 (Behavior: names unknown), part 7 of 10 from 0x00500A00; 29 functions, 10,241 bytes, 380 points
- **114** object 115 (Petz: Utility.cpp), part 1 of 2 from 0x0051A830; 41 functions, 9,300 bytes, 348 points
- **115** object 130 (Petz: Genome.cpp), part 1 of 2 from 0x00538570; 45 functions, 6,993 bytes, 280 points
- **116** object 132 (Petz: Import.cpp), part 1 of 2 from 0x0053EEF0; 15 functions, 8,856 bytes, 325 points
Unlocks: 0 headers; the first of families with 6 later functions, 1,614 bytes. Done so far: 78 % of the bytes.

### Wave 30
- **117** object 101 (Behavior: names unknown), part 8 of 10 from 0x00503290; 22 functions, 10,859 bytes, 403 points
- **118** object 115 (Petz: Utility.cpp), part 2 of 2 from 0x0051CDB0; 26 functions, 8,824 bytes, 339 points
- **119** object 130 (Petz: Genome.cpp), part 2 of 2 from 0x0053A220; 37 functions, 9,295 bytes, 279 points
- **120** object 132 (Petz: Import.cpp), part 2 of 2 from 0x00541210; 14 functions, 7,247 bytes, 288 points
Unlocks: 8 headers (Allele, BehaviorChromosome, Chromosome, DataValue, Genome, LooksChromosome, ...); objects with everything they need settled: 89 97 124. Done so far: 80 % of the bytes.

### Wave 31
- **121** object 59 (Engine: XSex.cpp), part 2 of 2 from 0x00463C80; 60 functions, 9,313 bytes, 335 points; opens PaintBallInfo
- **122** object 71 (Petz: WinMain32.cpp), part 2 of 2 from 0x004740A0; 46 functions, 8,961 bytes, 376 points; opens PetModule
- **123** object 101 (Behavior: names unknown), part 9 of 10 from 0x00505D80; 33 functions, 10,409 bytes, 385 points
- **124** object 134 (Petz: LnzInfo.cpp); 38 functions, 8,202 bytes, 333 points
Unlocks: 3 headers (LnzInfo, PetzApp, XSex); the first of families with 3 later functions, 249 bytes; objects with everything they need settled: 70 121 138 142 182-183. Done so far: 83 % of the bytes.

### Wave 32
- **125** object 49 (Engine: XLinez.cpp), part 1 of 3 from 0x00448480; 43 functions, 10,345 bytes, 412 points; opens ClothingAdjustment
- **126** object 92 (Behavior: names unknown), part 1 of 2 from 0x004C2010; 14 functions, 9,867 bytes, 350 points; opens Sprite_Hole
- **127** object 101 (Behavior: names unknown), part 10 of 10 from 0x005086D0; 35 functions, 10,379 bytes, 369 points
- **128** object 142 (Petz: PetzInfo.cpp), part 1 of 2 from 0x00553180; 32 functions, 9,748 bytes, 371 points
Unlocks: 101 headers (PlanActNeglected, PlanAdoptionKitFaceoff, PlanAffectionToCursor, PlanAmbushPet, PlanBattEyes, PlanBeOnLedge, ...); the first of families with 6 later functions, 171 bytes. Done so far: 86 % of the bytes.

### Wave 33
- **129** object 1 (Engine: Clothing.cpp), part 1 of 4 from 0x00401000; 36 functions, 9,439 bytes, 386 points; opens PaintBallInfo
- **130** object 92 (Behavior: names unknown), part 2 of 2 from 0x004C4720; 27 functions, 10,277 bytes, 383 points; opens Sprite_Hole
- **131** object 142 (Petz: PetzInfo.cpp), part 2 of 2 from 0x005558C0; 51 functions, 10,285 bytes, 375 points
- **132** objects 172 174 178-181 184 189 (Toyz: Sprite_Danc.cpp, Sprite_FBug.cpp, Sprite_Hoop.cpp, Sprite_HotC.cpp, Sprite_Lair.cpp, Sprite_Milk.cpp, Sprite_Pill.cpp, Sprite_Spra.cpp); 109 functions, 14,362 bytes, 443 points
Unlocks: 22 headers (PetzInfo, PetzInfoPOD, PetzInfoPODandThumb, Sprite_Danc, Sprite_FBug, Sprite_Hoop, ...); the first of families with 15 later functions, 4,768 bytes; objects with everything they need settled: 54 73-74 76 78-79 81-83 91 93 96 99 101 110-111 113 116 132 144 146 156 172. Done so far: 89 % of the bytes.

### Wave 34
- **133** object 1 (Engine: Clothing.cpp), part 2 of 4 from 0x004035E0; 30 functions, 10,197 bytes, 408 points; opens PaintBallInfo
- **134** object 86 (Behavior: names unknown), part 1 of 3 from 0x004A03B0; 40 functions, 10,551 bytes, 302 points; opens Sprite_Hole
- **135** object 159 (Petz: Xmain.cpp); 40 functions, 7,183 bytes, 274 points
- **136** objects 160-168 175 185 188 (constants only); 131 functions, 14,613 bytes, 364 points
Unlocks: 16 headers (PetModule, Sprite_Ball, Sprite_Balloon, Sprite_Bask, Sprite_Bone, Sprite_Bowl, ...); the first of families with 1 later functions, 136 bytes; objects with everything they need settled: 71. Done so far: 91 % of the bytes.

### Wave 35
- **137** object 49 (Engine: XLinez.cpp), part 2 of 3 from 0x0044AF10; 12 functions, 9,883 bytes, 378 points; opens ClothingAdjustment
- **138** object 86 (Behavior: names unknown), part 2 of 3 from 0x004A2DC0; 18 functions, 9,019 bytes, 299 points; opens Sprite_Hole
Unlocks: 0 headers. Done so far: 93 % of the bytes.

### Wave 36
- **139** object 49 (Engine: XLinez.cpp), part 3 of 3 from 0x0044D600; 49 functions, 9,402 bytes, 353 points; opens ClothingAdjustment
- **140** object 86 (Behavior: names unknown), part 3 of 3 from 0x004A5170; 40 functions, 12,574 bytes, 403 points; opens Sprite_Hole
Unlocks: 16 headers (ClothingSpec, EyelidInfo, Linez, PaintBallInfo, StateCatMoment, StateDropped, ...); objects with everything they need settled: 1 35 38 41 56-57 59 87 107 115 130 137 140 155. Done so far: 94 % of the bytes.

### Wave 37
- **141** object 1 (Engine: Clothing.cpp), part 3 of 4 from 0x00405F50; 67 functions, 8,701 bytes, 333 points
- **142** object 87 (Behavior: names unknown), part 1 of 3 from 0x004A85D0; 17 functions, 9,071 bytes, 397 points
Unlocks: 0 headers; the first of families with 2 later functions, 273 bytes. Done so far: 95 % of the bytes.

### Wave 38
- **143** object 1 (Engine: Clothing.cpp), part 4 of 4 from 0x00408350; 74 functions, 8,808 bytes, 300 points
- **144** object 87 (Behavior: names unknown), part 2 of 3 from 0x004AA9E0; 330 functions, 22,267 bytes, 407 points
Unlocks: 5 headers (AddClothingInfo, Clothing, ClothingAdjustment, ClothingInfo, FlatClothingInfo); objects with everything they need settled: 36 49 51 134 169. Done so far: 98 % of the bytes.

### Wave 39
- **145** object 87 (Behavior: names unknown), part 3 of 3 from 0x004B0530; 404 functions, 23,999 bytes, 346 points
- **146** objects 169-171 173 176-177 (Toyz: Sprite_Clot.cpp, Sprite_Crab.cpp, Sprite_Crpt.cpp, Sprite_Dirt.cpp, Sprite_Fthr.cpp, Sprite_Hole.cpp); 89 functions, 13,081 bytes, 422 points
Unlocks: 9 headers (Clot, SBehaviorRegistry, Sprite_Clot_Flat, Sprite_Clot_More, Sprite_Crab, Sprite_Crpt, ...); objects with everything they need settled: 80 86 92 100 102 118 139 159. Done so far: 100 % of the bytes.
<!-- made by tools/make_calls.py: end -->
