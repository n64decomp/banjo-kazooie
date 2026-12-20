#include <ultra64.h>
#include "functions.h"
#include "variables.h"
#include "core2/ch/gameSelect.h"

#include "core2/modelRender.h"

#include "core2/gc/zoombox.h"
#include "core2/code_C9E70.h"

#ifndef ABS
#define	ABS(d)		((d) >= 0) ? (d) : -(d)
#endif

void debugScoreStates(void);
void clearScoreStates(void);

Actor *gameSelect_draw(ActorMarker *, Gfx **, Mtx **, Vtx **);
Actor *gameSelect_zoomboxDraw(ActorMarker *, Gfx **, Mtx **, Vtx **);
void gameSelect_update(Actor *this);
void gameSelect_initAndUpdate(Actor *this);

extern void func_802C71F0(Actor *);
extern void func_802C74F4(Actor *, s32, f32 );
extern void warp_lairEnterLairFromSMLevel(s32, s32);
extern void warp_smExitBanjosHouse(s32, s32);
extern void controller_copyJoystick(s32, f32*);

extern char *gcpausemenu_TimeToA(int);
extern Vec3fArray *func_803097A0(void);

u8 SM_func_8038AAB0(void);

/* .data */
f32 INITIAL_CAMERA_POSITIONS[3][3] = {
    { -320.0f, 340.0f, 350.0f },
    { 110.0f, 340.0f, 110.0f },
    { -413.333313f, 353.333313f, -234.305511f }
};

#if VERSION != VERSION_PAL
u8 *CONTROL_STICK_INSTRUCTIONS = "USE THE CONTROL STICK TO SELECT A GAME.";   
u8 *ERASE_INSTRUCTIONS = "PRESS A TO PLAY THE GAME OR Z TO ERASE IT!";
u8 *ERASE_CONFIRMATION = "ARE YOU SURE? PRESS A TO CONFIRM, OR B TO CANCEL";
#else
u8 *CONTROL_STICK_INSTRUCTIONS[3] = {
    "USE THE CONTROL STICK TO SELECT A GAME.",
    "SbLECTIONNEZ UN FICHIER _ L'AIDE DU STICK.",
    "W[HLE MIT DEM 3D-STICK"
};
u8 *ERASE_INSTRUCTIONS[3] = {
    "PRESS A TO PLAY THE GAME OR Z TO ERASE IT!",
    "APPUYEZ SUR A POUR JOUER OU SUR Z POUR EFFACER!",
    "EIN SPIEL AUS. DR]CKE A, UM ZU SPIELEN, ODER DEN Z-TRIGGER, UM DEN SPIELSTAND ZU L\\SCHEN!"
};
u8 *ERASE_CONFIRMATION[3] = {
    "ARE YOU SURE? PRESS A TO CONFIRM, OR B TO CANCEL.",
    "dTES-VOUS SiR? APPUYEZ SUR A POUR CONFIRMER OU SUR B POUR ANNULER.",
    "SICHER? DR]CKE A, UM ZU BEST[TIGEN, ODER B, UM ZU WIDERRUFEN."
};
#endif

s32 gameNumber = -1;

f32 INITIAL_CAMERA_TARGETS[3][3] = {
    { -435.0f,      278.0f,  -159.0f },
    { 444.635437f, 216.0f,  -356.591675f },
    { 55.0f,      191.822906f, -905.96875f }
};

ActorAnimationInfo banjoSleepingAnimations[] = {
    { 0x000, 0.0f },
    { ASSET_24D_ANIM_FSS_BANJO_SLEEPING_unk, 9e+09f },
    { ASSET_24D_ANIM_FSS_BANJO_SLEEPING_unk, 2.0f },  
    { ASSET_24E_ANIM_FSS_BANJO_SLEEPING_unk, 1.0f },
    { ASSET_24F_ANIM_FSS_BANJO_SLEEPING_unk, 0.6f },  
    { ASSET_24D_ANIM_FSS_BANJO_SLEEPING_unk, 2.0f }
};
ActorInfo gameSelect_banjoSleeping = {
    MARKER_E4_CS_BK_SLEEPING, 0x195, ASSET_532_MODEL_BANJO_KAZOOIE_CUTSCENES,
    0x1, banjoSleepingAnimations,
    gameSelect_initAndUpdate, actor_update_func_80326224, gameSelect_zoomboxDraw,
    0, 0, 0.0f, 0
};

ActorAnimationInfo banjoGameboyAnimations[] = {
    { 0x000, 0.0f }, 
    { ASSET_250_ANIM_FSS_BANJO_GAMEBOY_unk, 9e+09f },
    { ASSET_250_ANIM_FSS_BANJO_GAMEBOY_unk, 4.5f }, 
    { ASSET_251_ANIM_FSS_BANJO_GAMEBOY_unk, 1.0f },
    { ASSET_252_ANIM_FSS_BANJO_GAMEBOY_unk, 0.67f }, 
    { ASSET_250_ANIM_FSS_BANJO_GAMEBOY_unk, 4.5f }
};
ActorInfo gameSelect_banjoGameboy = {
    MARKER_E5_CS_BK_GAMEBOY, 0x196, ASSET_532_MODEL_BANJO_KAZOOIE_CUTSCENES,
    0x1, banjoGameboyAnimations,
    gameSelect_update, actor_update_func_80326224, gameSelect_draw,
    0, 0, 0.0f, 0
};

ActorAnimationInfo banjoCookingAnimations[] = {
    { 0x000, 0.0f },
    { ASSET_24A_ANIM_FSS_BANJO_COOKING_unk, 9e+09f },  
    { ASSET_24A_ANIM_FSS_BANJO_COOKING_unk, 1.0f },
    { ASSET_24B_ANIM_FSS_BANJO_COOKING_unk, 1.0f },  
    { ASSET_24C_ANIM_FSS_BANJO_COOKING_unk, 1.0f },
    { ASSET_24A_ANIM_FSS_BANJO_COOKING_unk, 1.0f }
};
ActorInfo gameSelect_banjoCooking = {
    MARKER_E6_CS_BK_COOKING, 0x197, ASSET_532_MODEL_BANJO_KAZOOIE_CUTSCENES,
    0x1, banjoCookingAnimations,
    gameSelect_update, actor_update_func_80326224, gameSelect_draw,
    0, 0, 0.0f, 0
};

// Yes, Gaming Chair is before Kitchen
enum chgameselect_savefile_e {
    CH_GAME_SELECT_SAVEFILE_0_BED,
    CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR,
    CH_GAME_SELECT_SAVEFILE_2_KITCHEN
};

/* .bss */
// Fun level specific things- why would the devs define these here?
s32 mmhut_smashCount;
u32 chtreasureHunt_puzzleCurrentStep;

struct FF_StorageStruct* ffStorage;
s32 D_8037DCBC;
u8 gCompletedBottleBonusGames[7]; // bottle bonus puzzle?
u8 D_8037DCC7;
u8 D_8037DCC8;
u8 D_8037DCC9;
u8 D_8037DCCA;
u8 D_8037DCCB;
u8 D_8037DCCC;
u8 D_8037DCCD;
u8 D_8037DCCE[3];
s32 pad_8037DCD4;
s32 pad_8037DCD8;

struct {
    u8 *controlInstruction;
    u8 *eraseInstruction;
} selectInstructions;

s32 previousGameNumber;
bool isFileMoving; // Is the camera / player moving between save files?
GcZoombox *chGameSelectTopZoombox;
GcZoombox *chGameSelectBottomZoombox;
f32 cameraPositions[2][3];
f32 cameraDelta[2][3];
s32 cookingSoundEffectIndex;
bool isTopTextNotFinishedDisplaying;
f32 gameSelectCameraDelta;
f32 cycleInstructionsTimer;

/* .code */
Actor *gameSelect_draw(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) {
    // Get the game number from the actor. The actor ids start at 0xE4 so this will turn into 0 - 2.
    s32 game_number = marker->id - 0xE4;

    modelRender_setAppendageVisibility(3, game_number);
    modelRender_setAppendageVisibility(1, 1);
    modelRender_setAppendageVisibility(4, 1);
    modelRender_setAppendageVisibility(9, 1);
    modelRender_setAppendageVisibility(5, 0);
    modelRender_setAppendageVisibility(8, 0);
    modelRender_setAppendageVisibility(6, 0);
    modelRender_setAppendageVisibility(7, 0);
    modelRender_setAppendageVisibility(0xC, 1);
    modelRender_setAppendageVisibility(0xF, 1);

    // If this is the actor for the selected game, make Banjo normal- otherwise grey him out
    if (game_number == gameNumber) {
        modelRender_setEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    } else {
        modelRender_setEnvColor(0x64, 0x64, 0x64, 0xFF);
    }

    return actor_draw(marker, gfx, mtx, vtx);
}

Actor *gameSelect_zoomboxDraw(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) {
    Actor *ret_val = gameSelect_draw(marker, gfx, mtx, vtx);

    if (chGameSelectBottomZoombox) {
        gczoombox_draw(chGameSelectBottomZoombox, gfx, mtx, vtx);
    }

    if (chGameSelectTopZoombox) {
        gczoombox_draw(chGameSelectTopZoombox, gfx, mtx, vtx);
    }
    
    return ret_val;    
}

void topZoomboxCallback(s32 portraitId, s32 state) {
    // Is the zoombox state in finished?
    if (state == 3) {
        isTopTextNotFinishedDisplaying = FALSE;
    }
}

// Fancy trigonometry- please update the descriptions if you understand them  
void *calculateGameSelectCameraPosition(f32 from[3], f32 to[3], f32 deltaTime) {
    f32 sqrt_totals;
    f32 delta[3];
    s32 i;

    static s32 dummy_index; // Always zero
    static f32 bounciness; // This helps give the camera that "rubber band" quality when moving between saves
    static f32 sin_bounciness_half_pi;

    // At max, this can take ~3/4s of a second- this acts as that upper bound
    deltaTime = (deltaTime > 0.75) ? 0.75 : deltaTime;

    delta[0] = to[0] - from[0];
    delta[1] = to[1] - from[1];
    delta[2] = to[2] - from[2];
    dummy_index = dummy_index^1;

    sqrt_totals = sqrtf((delta[0] * delta[0]) + (delta[1] * delta[1]) + (delta[2] * delta[2]));

    if (sqrt_totals < 10.0f) {
        sqrt_totals = 500.0f;
    }

    bounciness = 1.0 + (9.0f / sqrtf(sqrt_totals));
    sin_bounciness_half_pi = sinf(bounciness * 1.5707963267948966);

    for (i = 0; i < 3; i++) {
        cameraDelta[dummy_index][i] = from[i] + 
            (
                ((to[i] - from[i]) * sinf((((deltaTime / 0.75) * 3.1415926535897931) / 2) * bounciness)) 
                / sin_bounciness_half_pi
            );
        cameraPositions[dummy_index][i] += (cameraDelta[dummy_index][i] - cameraPositions[dummy_index][i]) / 5.0;
    }

    return &cameraPositions[dummy_index];
}

void setGameInformationZoombox(s32 gamenum) {
    u8 *zoombox_strings[2];
    static u8 upperTextLine[0x20];
    static u8 lowerTextLine[0x20];

    debugScoreStates();
    gameNumber = gamenum;
    clearScoreStates();

    if (gameFile_isNotEmpty(gamenum)) {
        gameFile_load(gamenum);
        D_8037DCCE[gamenum] = (itemscore_timeScores_get(LEVEL_6_LAIR)) ? 1 : 0;
    
        bk_strcpy(upperTextLine, "");

#if VERSION != VERSION_PAL
        bk_strcat(upperTextLine, "GAME ");
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(upperTextLine, "FICHIER "); break;
            case 2: bk_strcat(upperTextLine, "SPIEL "); break;
            default: bk_strcat(upperTextLine, "GAME "); break;
        }
#endif

        // Game number to human readable. Interestingly, gamenumber 1 is Banjo playing gameboy as opposed to cooking
        switch (gamenum) {
            case CH_GAME_SELECT_SAVEFILE_0_BED: //L802C4820
                bk_strIToA(upperTextLine, 1);
                break;
            case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR: //L802C4838
                bk_strIToA(upperTextLine, 3);
                break;
            case CH_GAME_SELECT_SAVEFILE_2_KITCHEN: //L802C484C
                bk_strIToA(upperTextLine, 2);
                break;
        } //L802C4858

#if VERSION != VERSION_PAL
        bk_strcat(upperTextLine, ": TIME ");
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(upperTextLine, ": TEMPS "); break;
            case 2: bk_strcat(upperTextLine, ": ZEIT "); break;
            default: bk_strcat(upperTextLine, ": TIME "); break;
        }
#endif

        bk_strcat(upperTextLine, gcpausemenu_TimeToA(itemscore_timeScores_getTotal()));
        bk_strcat(upperTextLine, ",");
        bk_strcat(upperTextLine, "");

        bk_strcpy(lowerTextLine, "");
        bk_strIToA(lowerTextLine, jiggyscore_total());

#if VERSION != VERSION_PAL
        bk_strcat(lowerTextLine, " JIGSAW");
        if (jiggyscore_total() != 1) {
            bk_strcat(lowerTextLine, "S");
        }
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(lowerTextLine, " PIcCE"); break;
            case 2: bk_strcat(lowerTextLine, " PUZZLETEIL"); break;
            default: bk_strcat(lowerTextLine, " JIGSAW"); break;
        }
        if (jiggyscore_total() != 1) {
            if (code94620_func_8031B5B0() == 2) bk_strcat(lowerTextLine, "E");
            else bk_strcat(lowerTextLine, "S");
        }
#endif

        bk_strcat(lowerTextLine, ", ");
        bk_strIToA(lowerTextLine, itemscore_noteScores_getTotal());


#if VERSION != VERSION_PAL
        bk_strcat(lowerTextLine, " NOTE");
        if (itemscore_noteScores_getTotal() != 1) {
            bk_strcat(lowerTextLine, "S");
        }
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(lowerTextLine, " NOTE"); break;
            case 2: bk_strcat(lowerTextLine, " NOTE"); break;
            default: bk_strcat(lowerTextLine, " NOTE"); break;
        }
        if (itemscore_noteScores_getTotal() != 1) {
            if (code94620_func_8031B5B0() == 2) bk_strcat(lowerTextLine, "N");
            else bk_strcat(lowerTextLine, "S");
        }
#endif

        bk_strcat(lowerTextLine, ".");
        bk_strcat(lowerTextLine, "");
    } else { //L802C49AC
        D_8037DCCE[gamenum] = 0;
        bk_strcpy(upperTextLine, "");

#if VERSION != VERSION_PAL
        bk_strcat(upperTextLine, "GAME ");
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(upperTextLine, "FICHIER "); break;
            case 2: bk_strcat(upperTextLine, "SPIEL "); break;
            default: bk_strcat(upperTextLine, "GAME "); break;
        }
#endif

        // Game number to human readable
        switch (gamenum){
            case CH_GAME_SELECT_SAVEFILE_0_BED:
                bk_strIToA(upperTextLine, 1);
                break;
            case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR:
                bk_strIToA(upperTextLine, 3);
                break;
            case CH_GAME_SELECT_SAVEFILE_2_KITCHEN:
                bk_strIToA(upperTextLine, 2);
                break;
        } //L802C4A40

#if VERSION != VERSION_PAL
        bk_strcat(upperTextLine, ": EMPTY");
#else
        switch (code94620_func_8031B5B0()) {
            case 1: bk_strcat(upperTextLine, ": VIDE"); break;
            case 2: bk_strcat(upperTextLine, ": LEER"); break;
            default: bk_strcat(upperTextLine, ": EMPTY"); break;
        }
#endif

        bk_strcpy(lowerTextLine, "");
    } //L802C4A68

    // Can't delete backslash
    zoombox_strings[0] = upperTextLine;\
    zoombox_strings[1] = lowerTextLine;

#if VERSION == VERSION_PAL
    chGameSelectBottomZoombox->unk1A4_9 = 1;
#endif

    func_8031877C(chGameSelectBottomZoombox);
    gczoombox_setStrings(chGameSelectBottomZoombox, 2, zoombox_strings);
    gczoombox_maximize(chGameSelectBottomZoombox);
    gczoombox_resolve_minimize(chGameSelectBottomZoombox);
}

void eraseGame(s32 gamenum) {
    gameFile_clear(gamenum);
    setGameInformationZoombox(gamenum);
}

void gameSelect_free(Actor *this){
    int i;

    if (chGameSelectTopZoombox) {
        gczoombox_free(chGameSelectTopZoombox);
        chGameSelectTopZoombox = NULL;
    }

    if (chGameSelectBottomZoombox) {
        gczoombox_free(chGameSelectBottomZoombox);
        chGameSelectBottomZoombox = NULL;
    }

    for (i = 0; i < 3; i++) {
        gameFile_8033CFD4(i);
    }

    if (cookingSoundEffectIndex) {
        func_802F9D38(cookingSoundEffectIndex);
        cookingSoundEffectIndex = NULL;
    }

    comusic_8025AB44(COMUSIC_73_GAMEBOY, 0, 4000);
    func_8025AABC(COMUSIC_73_GAMEBOY);
    func_8025AB00();
}

// Using the Banjo actor, spawn in the needed actors for their "scene"
void spawnGameSelectProps(ActorMarker *marker) {
    Actor *this;
    s32 game_number;
    Actor *prop;
    f32 scale;
    game_number = marker->id - 0xE4; // Actor ID to game number
    this = marker_getActor(marker);
    scale = this->scale;
    prop = actor_spawnWithYaw_f32(game_number + ACTOR_198_BANJOS_BED, // Bed -> Chair -> Stove 
        this->position, (s32)this->yaw);
    prop->scale = scale;
}

void gameSelect_update(Actor *this) {
    int game_number;
    int game_numbers_match;
    s32 side_buttons[3];

    s32 *unused_padding;
    s32 unused_padding_2;
    s32 unused_padding_3;

    s32 face_buttons[3];

    s32 unused_padding_4;

    f32 joystick;
    f32 delta_time; 
    int i;
    Vec3fArray *sp48;
    f32 function_time;
    s32 previous_game_number;
    f32 sp34[3];

    // Actor ID to game number
    game_number = this->marker->id - 0xE4;

    game_numbers_match = (game_number == gameNumber);
    delta_time = time_getDelta();

    if (chGameSelectBottomZoombox == NULL) {
        return;
    }

    if (!this->initialized) {
        SPAWNQUEUE_ADD_1(spawnGameSelectProps, reinterpret_cast(s32, this->marker));
        func_802C7318(this);
        this->unk130 = func_802C71F0;

        if (game_number == CH_GAME_SELECT_SAVEFILE_0_BED) {
            func_802C75A0(this, 1);
            func_802C74F4(this, 0, 1.0f);
            func_802C74F4(this, 1, 1.0f);
        }

        this->initialized = TRUE;
    }

    func_802C7478(this);

    if (!game_numbers_match) {
        if (this->state != GAME_SELECT_INITIALIZE) {
            subaddie_set_state(this, GAME_SELECT_INITIALIZE);
        }

        return;
    }

    controller_copySideButtons(0, side_buttons);
    controller_copyFaceButtons(0, face_buttons);
    controller_copyJoystick(0, &joystick);

    switch (this->state) {
        case GAME_SELECT_IDLE:
        case GAME_SELECT_ERASE_CONFIRMATION:
            switch (game_number) {
                case CH_GAME_SELECT_SAVEFILE_0_BED: // Sleeping Banjo; cycle his snoring sfx
                    if (actor_animationIsAt(this, 0.1f)) {
                        gcsfx_playAtSampleRate(SFX_5D_BANJO_RAAOWW, 8000);
                    }

                    if (actor_animationIsAt(this, 0.7f)) {
                        gcsfx_playAtSampleRate(SFX_5E_BANJO_PHEWWW, 8000);
                    }

                    break;

                case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR: // Gaming Banjo; randomly play some game low bloop sounds
                    if (randf() < 0.1) {
                        gcsfx_playWithPitch(MIN(2.0f, randf() * 3.0f) + SFX_137_GAMEBOY_BOIN, 1.0f, 12000);
                    }

                    break;

                case CH_GAME_SELECT_SAVEFILE_2_KITCHEN: // Cooking Banjo; randomly play bubble popping at random pitch
                    if (randf() < 0.03) {
                        gcsfx_playWithPitch(SFX_3ED_BUBBLE_POP, randf() * 0.3 + 0.7, 15000);
                    }

                    break;
            }
            break;
    }

    if (!SM_func_8038AAB0()) {
        switch (this->state) {
            case GAME_SELECT_INITIALIZE:
                if (game_number == CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR) {
                    gcsfx_playAtSampleRate(SFX_136_GAMEBOY_STARTUP, 15000);
                    timedFunc_set_3(0.25f, (GenFunction_3)comusic_8025AB44, COMUSIC_73_GAMEBOY, -1, 2000);
                    func_8025A58C(0, 2000);
                } else {
                    comusic_8025AB44(COMUSIC_73_GAMEBOY, 0, 4000);
                    func_8025A58C(-1, 2000);
                }

                if (game_number == CH_GAME_SELECT_SAVEFILE_2_KITCHEN) {
                    cookingSoundEffectIndex = func_802F9AA8(SFX_12B_BOILING_AND_BUBBLING);
                    func_802F9F80(cookingSoundEffectIndex, 0.5f, 9000000000.0f, 0.5f);
                    func_802F9DB8(cookingSoundEffectIndex, 0.9f, 0.9f, 0.0f);
                    func_802FA060(cookingSoundEffectIndex, 15000, 15000, 0.0f);
                } else if (cookingSoundEffectIndex) {
                    func_802F9D38(cookingSoundEffectIndex);
                    cookingSoundEffectIndex = NULL;
                }

                setGameInformationZoombox(game_number);
                subaddie_set_state(this, GAME_SELECT_IDLE);
                break;

            case GAME_SELECT_ERASE_CONFIRMATION:
                // Don't let the player make a decision until the text has gone through                
                if (isTopTextNotFinishedDisplaying == FALSE 
                    && (face_buttons[FACE_BUTTON(BUTTON_A)] == 1 || face_buttons[FACE_BUTTON(BUTTON_B)] == 1)) {

                    if (face_buttons[FACE_BUTTON(BUTTON_A)] == 1) {
                        eraseGame(game_number);
                        coMusicPlayer_playMusic(COMUSIC_2B_DING_B, 22000);
                    }

                    subaddie_set_state(this, GAME_SELECT_IDLE);
                    func_8031877C(chGameSelectTopZoombox);
                    gczoombox_setStrings(chGameSelectTopZoombox, 2, (char **)&selectInstructions);
                    cycleInstructionsTimer = 0.0f;
                }

                break;

            case GAME_SELECT_STARTING:
            case GAME_SELECT_STARTING_SILLY:
                if (anctrl_isStopped(this->anctrl)) {
                    chBottlesBonus_resetCompleted();

                    if (!gameFile_isNotEmpty(game_number)) { // New game
                        timedFunc_set_3(0.0f, (GenFunction_3) transitionToMap, MAP_85_CS_SPIRAL_MOUNTAIN_3, 0, 1);
                    } else {
                        function_time = 0.0f;

                        // Add a little extra time for the silly animation
                        if (this->state == GAME_SELECT_STARTING_SILLY
                            && (game_number == CH_GAME_SELECT_SAVEFILE_0_BED || game_number == CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR)) {
                            function_time = 0.25f;
                        }

                        // If player has gone into the lair, spawn them there
                        if (chmole_learnedAllSpiralMountainAbilities() && fileProgressFlag_get(FILEPROG_BD_ENTER_LAIR_CUTSCENE)) {
                            timedFunc_set_2(function_time, (GenFunction_2) warp_lairEnterLairFromSMLevel, 0, 0);
                        } else { // Otherwise, they're still in Spiral Mountain
                            timedFunc_set_2(function_time, (GenFunction_2) warp_smExitBanjosHouse, 0, 0);
                        }

                        timedFunc_set_1(function_time, (GenFunction_1) gsworld_setEnableUpdate, 1);
                    }

                    this->state = GAME_SELECT_DONE;
                }
                break;

            case GAME_SELECT_IDLE:
                if (side_buttons[SIDE_BUTTON(BUTTON_Z)] == 1) { // Delete file
                    if (gameFile_isNotEmpty(game_number)) {
                        func_8031877C(chGameSelectTopZoombox);
#if VERSION != VERSION_PAL
                        func_803183A4(chGameSelectTopZoombox, (&ERASE_CONFIRMATION)[code94620_func_8031B5B0()]);
#else
                        func_803183A4(chGameSelectTopZoombox, ERASE_CONFIRMATION[code94620_func_8031B5B0()]);
#endif
                        isTopTextNotFinishedDisplaying = TRUE;
                        subaddie_set_state(this, GAME_SELECT_ERASE_CONFIRMATION);
                    } else {
                        coMusicPlayer_playMusic(COMUSIC_2C_BUZZER, 22000);
                    }
                } else if (face_buttons[FACE_BUTTON(BUTTON_A)] == 1) { // Select file
                    if (gameFile_isNotEmpty(game_number)) {
                        if (randf() < 0.1) { // Rarely activate "silly" animations
                            switch (game_number) {
                                case CH_GAME_SELECT_SAVEFILE_0_BED: // Sleeping Banjo; Out the window
                                    gcsfx_playAtSampleRate(SFX_31_BANJO_OHHWAAOOO, 28000);
                                    gcsfx_play(SFX_135_CARTOONY_SPRING);
                                    timedFunc_set_2(0.4f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_13A_GLASS_BREAKING_7, 0x7FFF);
                                    timedFunc_set_2(0.9f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_150_PORCELAIN_CRASH, 0x7FFF);
                                    timedFunc_set_2(1.0f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_151_CAT_MEOW, 0x7FFF);
                                    break;
                                case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR: // Gaming Banjo; Springy chair
                                    timedFunc_set_2(0.4f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_31_BANJO_OHHWAAOOO, 28000);
                                    timedFunc_set_2(0.2f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_E_SHOCKSPRING_BOING, 28000);
                                    gcsfx_play(SFX_2D_KABOING);
                                    break;
                                case CH_GAME_SELECT_SAVEFILE_2_KITCHEN: // Cooking Banjo; Spin the kitchen
                                    timedFunc_set_2(0.15f, (GenFunction_2)gcsfx_playAtSampleRate, SFX_32_BANJO_EGHEE, 28000);
                                    gcsfx_playAtSampleRate(SFX_3F6_RUBBING, 28000);
                                    gcsfx_play(SFX_8F_SNOWBALL_FLYING);
                                    break;
                            }

                            subaddie_set_state(this, GAME_SELECT_STARTING_SILLY);
                            levelSpecificFlags_set(game_number + LEVEL_FLAG_35_UNKNOWN, 1);
                        } else {
                            sfxsource_playHighPriority(SFX_3EA_BANJO_GUH_HUH);
                            subaddie_set_state(this, GAME_SELECT_STARTING);
                        }
                    } else { // Start new game
                        gcsfx_playAtSampleRate(SFX_4F_BANJO_WAHOO, 28000);
                        subaddie_set_state(this, GAME_SELECT_STARTING);
                    }

                    if (game_number == CH_GAME_SELECT_SAVEFILE_0_BED) {
                        func_802C75A0(this, 2);
                    }

                    if (game_number == CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR) {
                        comusic_8025AB44(COMUSIC_73_GAMEBOY, 0, 4000);
                    }
                    
                    func_8025A58C(0, 0x1f4);
                    actor_playAnimationOnce(this);

                } else {
                    if ((0.7 < ((0.0f <= joystick) ? joystick : -joystick)) && isFileMoving == FALSE) {
                        previous_game_number = gameNumber;

                        // Joystick went left
                        if (joystick < 0.0f) {
                            isFileMoving = TRUE;

                            // Switch to file to the left
                            switch (gameNumber) {
                                case CH_GAME_SELECT_SAVEFILE_0_BED:
                                    isFileMoving = FALSE;
                                    break;

                                case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR:
                                    gameNumber = CH_GAME_SELECT_SAVEFILE_2_KITCHEN;
                                    break;

                                case CH_GAME_SELECT_SAVEFILE_2_KITCHEN:
                                    gameNumber = CH_GAME_SELECT_SAVEFILE_0_BED;
                                    break;
                            }
                        } else { // Joystick went right
                            isFileMoving = TRUE;

                            // Switch to file to the right
                            switch (gameNumber) {
                                case CH_GAME_SELECT_SAVEFILE_0_BED:
                                    gameNumber = CH_GAME_SELECT_SAVEFILE_2_KITCHEN;
                                    break;
                                case CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR:
                                    isFileMoving = FALSE;
                                    break;
                                case CH_GAME_SELECT_SAVEFILE_2_KITCHEN:
                                    gameNumber = CH_GAME_SELECT_SAVEFILE_1_GAMING_CHAIR;
                                    break;
                            }
                        }

                        if (isFileMoving) {
                            previousGameNumber = previous_game_number;
                            gameSelectCameraDelta = 0.0f;
                        }
                    } else {
                        if (((0.0f <= joystick) ? joystick : -joystick) < 0.3) {
                            isFileMoving = FALSE;
                        }
                    }
                }

                if (isTopTextNotFinishedDisplaying == FALSE) {
                    cycleInstructionsTimer += delta_time;
                    if (20.0 < cycleInstructionsTimer) {
                        func_8031877C(chGameSelectTopZoombox);
                        gczoombox_setStrings(chGameSelectTopZoombox, 2, (char **)&selectInstructions);
                        cycleInstructionsTimer = 0.0f;
                    }
                }

                break;

            case GAME_SELECT_DONE:
                break;
        }
    }

    gameSelectCameraDelta += delta_time;
    sp48 = func_803097A0();

    if (this->marker->unk14_21) {
        for (i = 0; i < 3; i++) {
            vec3fArray_get_vec3f(sp48, i + 5, sp34);
            ml_vec3f_copy(INITIAL_CAMERA_POSITIONS[i], sp34);
        }
    }

    ncStaticCamera_setPositionAndTarget(
        calculateGameSelectCameraPosition(INITIAL_CAMERA_POSITIONS[previousGameNumber], INITIAL_CAMERA_POSITIONS[gameNumber], gameSelectCameraDelta), 
        calculateGameSelectCameraPosition(INITIAL_CAMERA_TARGETS[previousGameNumber], INITIAL_CAMERA_TARGETS[gameNumber], gameSelectCameraDelta)
    );

    if (this->marker->unk14_21) {
        osViBlack(0);
    }
}

// Update function for when the scene first loads, set on the sleeping Banjo actor
void gameSelect_initAndUpdate(Actor * this){
    int i = code94620_func_8031B5B0();

#if VERSION != VERSION_PAL
    selectInstructions.controlInstruction = (&CONTROL_STICK_INSTRUCTIONS)[i];
    selectInstructions.eraseInstruction = (&ERASE_INSTRUCTIONS)[i];
#else
    selectInstructions.controlInstruction = CONTROL_STICK_INSTRUCTIONS[i];
    selectInstructions.eraseInstruction = ERASE_INSTRUCTIONS[i];
#endif

    if (!this->initialized) {
        gameFile_8033CE40();

        if (chGameSelectBottomZoombox == NULL) {
            chGameSelectBottomZoombox = gczoombox_new(0xA0, ZOOMBOX_SPRITE_C_BANJO_2, 2, 0, NULL);
            gczoombox_open(chGameSelectBottomZoombox);
            gczoombox_func_803184C8(chGameSelectBottomZoombox, 30.0f, 5, 2, 0.4f, 0, 0);
        }

        if (chGameSelectTopZoombox == NULL) {
            chGameSelectTopZoombox = gczoombox_new(0xA, ZOOMBOX_SPRITE_D_KAZOOIE_1, 2, 1, topZoomboxCallback);
            gczoombox_setStrings(chGameSelectTopZoombox, 2, (char **)&selectInstructions);
            gczoombox_open(chGameSelectTopZoombox);
            gczoombox_maximize(chGameSelectTopZoombox);
        }

        marker_setFreeMethod(this->marker, gameSelect_free);
        isFileMoving = FALSE;
        debugScoreStates();
        clearScoreStates();
        gameNumber = previousGameNumber = CH_GAME_SELECT_SAVEFILE_0_BED;
        cameraPositions[1][0] = INITIAL_CAMERA_POSITIONS[0][0];
        cameraPositions[1][1] = INITIAL_CAMERA_POSITIONS[0][1];
        cameraPositions[1][2] = INITIAL_CAMERA_POSITIONS[0][2];

        cameraPositions[0][0] = INITIAL_CAMERA_TARGETS[0][0];
        cameraPositions[0][1] = INITIAL_CAMERA_TARGETS[0][1];
        cameraPositions[0][2] = INITIAL_CAMERA_TARGETS[0][2];
        gameSelectCameraDelta = 0.75f;
        cycleInstructionsTimer = SM_func_8038AAB0() ? 20.0 : 0.0;
        actor_collisionOff(this);
        coMusicPlayer_playMusic(COMUSIC_73_GAMEBOY, 0);
    }

    if (!SM_func_8038AAB0()) {
        if (chGameSelectBottomZoombox) {
            gczoombox_update(chGameSelectBottomZoombox);
        }

        if (chGameSelectTopZoombox) {
            gczoombox_update(chGameSelectTopZoombox);
        }
    }

    gameSelect_update(this);
}

void gameSelect_saveAndExit(void) {
    s32 level_id = level_get();
    s32 is_map_game_over = gsworld_getMap() == MAP_83_CS_GAME_OVER_MACHINE_ROOM;

    // Within bounds of levels. 0xD is 1 more than the amount of levels in the game.
    s32 is_level_id_valid = (0 < level_id && level_id < 0xD);

    if ((is_level_id_valid || is_map_game_over)
        && (gameNumber != -1 && !func_802E4A08() && gsworld_getMap() != MAP_91_FILE_SELECT)) {

        gameFile_save(gameNumber);
        gameFile_8033CFD4(gameNumber);
    }
}

s32 gameSelect_getGameNumber(void) {
    return gameNumber;
}

void gameSelect_setGameNumber(s32 num) {
    gameNumber = num;
}

void gameSelect_resetGameNumber(void) {
    gameNumber = -1;
}
