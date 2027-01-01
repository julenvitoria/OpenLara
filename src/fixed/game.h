#ifndef H_GAME
#define H_GAME

#if defined(__GNW__) || defined(HOST_BUILD)
#include "gnw_cam_debug.h"
#endif

#include "common.h"
#include "room.h"
#include "camera.h"
#include "item.h"
#include "draw.h"
#include "nav.h"
#include "level.h"
#include "inventory.h"
#include "ending.h"

EWRAM_DATA LevelID gNextLevel = LVL_MAX;
EWRAM_DATA bool gNextLevelSelect = false;

void nextLevel(LevelID next)
{
#ifdef __GBA__
    /* Upstream GBA demo ends after LEVEL2. */
    if ((next == LVL_TR1_3A) && (inventory.state == INV_STATE_NONE))
    {
        inventory.open(players[0], INV_PAGE_END);
        return;
    }
#endif
    gNextLevel = next;
    gNextLevelSelect = false;
    endReset();
}

EWRAM_DATA EffectType gLevelEffect = FX_NONE;
EWRAM_DATA int32 gLevelEffectTimer = 0;

void shakeCameras(int32 value)
{
    for (int32 i = 0; i < MAX_PLAYERS; i++)
    {
        if (players[i]) {
            players[i]->extraL->camera.addShake(value);
        }
    }
}

// shake depends on the distance to the camera
void shakeFloor(const vec3i &pos)
{
    const int32 maxDist = 16 * 1024;

    for (int32 i = 0; i < MAX_PLAYERS; i++)
    {
        if (!players[i])
            continue;

        Camera &camera = players[i]->extraL->camera;

        vec3i d = pos - camera.view.pos;

        if (abs(d.x) >= maxDist || abs(d.y) >= maxDist || abs(d.z) >= maxDist)
            continue;

        d.x >>= 4;
        d.y >>= 4;
        d.z >>= 4;

        int32 distQ = X_SQR(d.x) + X_SQR(d.y) + X_SQR(d.z);
        int32 maxDistQ = X_SQR(maxDist >> 4);

        if (distQ < maxDistQ) {
            camera.addShake(100 * ((maxDistQ - distQ) >> 8) / (maxDistQ >> 8));
        }
    }
}

void setLevelEffect(EffectType effect)
{
    if (effect == FX_NONE)
        return;

    gLevelEffect = effect;
    gLevelEffectTimer = 0;
}

// 30 updates per second, timings from the original game
void updateLevelEffect()
{
    if (gLevelEffect == FX_NONE)
        return;

    int32 timer = gLevelEffectTimer++;
    bool stop = false;

    switch (int32(gLevelEffect))
    {
        case FX_EARTHQUAKE:
        {
            switch (timer)
            {
                case 0  : soundPlay(SND_ROCK, NULL); shakeCameras(250); break;
                case 3  : soundPlay(SND_STOMP, NULL); break;
                case 20 :
                case 50 : soundPlay(SND_BOULDER, NULL); shakeCameras(100); break;
                case 35 : soundPlay(SND_ROCK, NULL); break;
                case 70 : soundPlay(SND_BOULDER, NULL); shakeCameras(100); stop = true; break;
            }
            break;
        }

        case FX_FLOOD:
        {
            if (timer > 30 * 4 || !players[0])
            {
                soundStop(SND_FLOOD);
                stop = true;
                break;
            }

            // fade in and fade out by the distance
            vec3i pos = players[0]->extraL->camera.target.pos;
            pos.y += (timer < 30) ? ((30 - timer) * 100) : ((timer - 30) * 100);
            soundPlay(SND_FLOOD, &pos);
            break;
        }

        case FX_RAISING_BLOCK:
        {
            if (timer == 0) {
                soundPlay(SND_RAISING_BLOCK, NULL);
            }
            stop = true;
            break;
        }

        case FX_STAIRS2SLOPE:
        {
            if (timer == 5) {
                soundPlay(SND_STAIRS2SLOPE, NULL);
                stop = true;
            }
            break;
        }

        case FX_DROP_SAND:
        {
            if (timer == 0) {
                soundPlay(SND_DROP_SAND, NULL);
            }
            stop = true;
            break;
        }

        case FX_EXPLOSION:
        {
            soundPlay(SND_TNT, NULL);
            shakeCameras(75);
            stop = true;
            break;
        }

        case FX_CHAIN_BLOCK:
        {
            if (timer == 0) {
                soundPlay(SND_CHAIN_BLOCK, NULL);
            } else if (timer == 55) {
                soundPlay(SND_SPLASH, NULL);
                stop = true;
            }
            break;
        }

        case FX_TR1_FLICKER:
        {
            if (timer == 90 || timer == 92 || timer == 105 || timer == 107) {
                flipRooms();
            } else if (timer == 125) {
                flipRooms();
                stop = true;
            }
            break;
        }

        default: stop = true;
    }

    if (stop) {
        gLevelEffect = FX_NONE;
    }
}

// what the enemies drop is not in the level items, it goes after them in the saved game
struct SavedDrop
{
    vec3i pos;
    uint16 type;
    uint16 room;
};

static bool isDrop(int32 type)
{
    return type == ITEM_MAGNUMS || type == ITEM_SHOTGUN || type == ITEM_UZIS ||
           type == ITEM_AMMO_MAGNUMS || type == ITEM_AMMO_SHOTGUN || type == ITEM_AMMO_UZIS ||
           type == ITEM_SCION_PICKUP_DROP || type == ITEM_KEY_ITEM_1;
}

static uint8* storeDrops(uint8* ptr)
{
    for (int32 i = 0; i < level.roomsCount; i++)
    {
        for (ItemObj* item = rooms[i].firstItem; item; item = item->nextItem)
        {
            if (item < items + level.itemsCount || !isDrop(item->type))
                continue;

            if (((item->flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INVISIBLE) || (ptr + sizeof(SavedDrop) > gSaveData + sizeof(gSaveData)))
                continue;

            SavedDrop drop;
            drop.pos = item->pos;
            drop.type = item->type;
            drop.room = i;
            memcpy(ptr, &drop, sizeof(drop));
            ptr += sizeof(drop);
        }
    }
    return ptr;
}

static void restoreDrops(const uint8* ptr)
{
    while (ptr + sizeof(SavedDrop) <= gSaveData + gSaveGame.dataSize)
    {
        SavedDrop drop;
        memcpy(&drop, ptr, sizeof(drop));
        ptr += sizeof(drop);

        if (!isDrop(drop.type) || drop.room >= level.roomsCount)
            break;

        ItemObj* item = ItemObj::add((ItemType)drop.type, rooms + drop.room, drop.pos, 0);
        if (item) item->activate();
    }
}

void gameStore() // to gSaveGame and gSaveData
{
    gSaveGame.version = SAVEGAME_VER;
    gSaveGame.level = gLevelID;
    gSaveGame.track = gCurTrack;
    gSaveGame.randSeedLogic = gRandSeedLogic;
    gSaveGame.randSeedDraw = gRandSeedDraw;

    inventory.getSlots(gSaveGame.invSlots);

    uint8* ptr = gSaveData;
    ItemObj* item = items;
    for (int32 i = 0; i < level.itemsCount; i++, item++)
    {
        ptr = item->save(ptr);
    }
    ptr = storeDrops(ptr);
    gSaveGame.dataSize = ptr - gSaveData;
    gSaveGame.itemsCount = level.itemsCount;
    ASSERT(gSaveGame.dataSize <= sizeof(gSaveData));
}

bool gameSave()
{
    gameStore();
    return osSaveGame();
}

bool gameLoad()
{
    if (!osLoadGame())
    {
        if (gSaveGame.dataSize == 0)
            return false;
    }

    return gameRestore();
}

bool gameRestore() // from gSaveGame and gSaveData
{
    SaveGame tmp = gSaveGame;
    gLevelID = (LevelID)gSaveGame.level;
    inventory.setSlots(tmp.invSlots); // before the level, its pickups depend on the weapons
    startLevel(gLevelID);
    if (tmp.itemsCount != level.itemsCount) { // the level file is not the same
        return true;
    }
    if (tmp.flipped != gSaveGame.flipped) {
        flipRooms(); // before the items, blocks change the floor
    }
    gSaveGame = tmp;

    ItemObj::sFirstActive = NULL;
    ItemObj::sFirstFree = items + level.itemsCount;

    uint8* ptr = gSaveData;
    ItemObj* item = items;
    for (int32 i = 0; i < level.itemsCount; i++, item++)
    {
        ptr = item->load(ptr);

        if (item->flags & ITEM_FLAG_ACTIVE) {
            item->flags &= ~ITEM_FLAG_ACTIVE; // not in the list yet
            item->activateLoaded();
        }
    }

    restoreDrops(ptr);

    if (gSaveGame.track != -1) {
        sndPlayTrack(gSaveGame.track);
    }

    gRandSeedLogic = gSaveGame.randSeedLogic;
    gRandSeedDraw = gSaveGame.randSeedDraw;

    return true;
}

void gameInit()
{
    drawInit();

    gSaveGame.dataSize = 0;

    gSettings.version = SETTINGS_VER;
    gSettings.controls_vibration = 1;
    gSettings.controls_swap = 0;
    gSettings.audio_sfx = 1;
    gSettings.audio_music = 1;
    gSettings.volume_sfx = SND_VOLUME_MAX;
    gSettings.volume_music = SND_VOLUME_MAX;
    gSettings.save_slot = 0;
    gSettings.video_gamma = 0;
    gSettings.video_fps = 1;
    gSettings.video_vsync = 0;
    osLoadSettings();

    inventory.init();

    startLevel(gLevelID);
}

void gameFree()
{
    drawLevelFree();
    drawFree();
}

void resetLara(int32 index, int32 roomIndex, const vec3i &pos, int32 angleY)
{
    Lara* lara = players[index];

    lara->room->remove(lara);

    lara->pos = pos;
    lara->angle.y = angleY;
    lara->health = LARA_MAX_HEALTH;

    lara->extraL->camera.target.pos = lara->pos;
    lara->extraL->camera.target.room = lara->room;
    lara->extraL->camera.view = lara->extraL->camera.target;

    rooms[roomIndex].add(lara);
}

#include "demo.h"

// enemies inside of statues and eggs, they are part of the saved game like any other item
void createHiddenEnemies()
{
    int32 count = level.itemsCount;

    for (int32 i = 0; i < count; i++)
    {
        ItemObj* item = items + i;
        ItemType type = ITEM_CENTAUR;

        if (item->type == ITEM_MUTANT_EGG_SMALL || item->type == ITEM_MUTANT_EGG_BIG)
        {
            // the activation mask is the type of the enemy
            switch ((item->flags & ITEM_FLAG_MASK) >> ITEM_FLAGS_MASK_SHIFT)
            {
                case 1  : type = ITEM_MUTANT_2; break;
                case 2  : type = ITEM_CENTAUR;  break;
                case 4  : type = ITEM_ADAM;     break;
                case 8  : type = ITEM_MUTANT_3; break;
                default : type = ITEM_MUTANT_1; break;
            }
            item->flags &= ~ITEM_FLAG_MASK;
        }
        else if (item->type != ITEM_CENTAUR_STATUE)
            continue;

        if (level.models[type].count <= 0)
            continue;

        ItemObj* enemy = ItemObj::add(type, item->room, item->pos, item->angle.y);

        if (!enemy)
            return;

        ASSERT(enemy == items + level.itemsCount);
        level.itemsCount++;

        enemy->flags |= ITEM_FLAG_STATUS_INVISIBLE;
        enemy->intensity = item->intensity;

        if (item->type == ITEM_CENTAUR_STATUE) {
            enemy->animSet(level.models[ITEM_CENTAUR].animIndex + 7, true, 36);
            enemy->goalState = enemy->state;
        }
    }
}

void gameLoadLevel(const void* data)
{
    drawLevelFree();

    memset(&gSaveGame, 0, sizeof(gSaveGame));
    memset(enemiesExtra, 0, sizeof(enemiesExtra));

    ItemObj::sFirstActive = NULL;
    ItemObj::sFirstFree = NULL;

    gCurTrack = -1;
    gLevelEffect = FX_NONE;

    readLevel((uint8*)data);

    // prepare rooms
    for (int32 i = 0; i < level.roomsCount; i++)
    {
        rooms[i].reset();
    }

    // prepare items free list
    items[MAX_ITEMS - 1].nextItem = NULL;
    for (int32 i = MAX_ITEMS - 2; i >= level.itemsCount; i--)
    {
        items[i].nextItem = items + i + 1;
    }
    ItemObj::sFirstFree = items + level.itemsCount;

    for (int32 i = 0; i < MAX_PLAYERS; i++)
    {
        players[i] = NULL;
    }

    if (gLevelID == LVL_TR1_TITLE) {
        // init dummy Lara for updateInput()
        items->extraL = playersExtra;
        items->extraL->camera.mode = CAMERA_MODE_FOLLOW;
        inventory.open(items, INV_PAGE_TITLE);
    } else {
        inventory.page = INV_PAGE_MAIN;

        // init items
        for (int32 i = 0; i < level.itemsCount; i++)
        {
            const ItemObjInfo* info = level.itemsInfo + i;
            ItemObj* item = items + i;

            item->type = info->type;
            item->intensity = uint8(info->intensity);

            item->pos.x = info->pos.x + (rooms[info->roomIndex].info->x << 8);
            item->pos.y = info->pos.y;
            item->pos.z = info->pos.z + (rooms[info->roomIndex].info->z << 8);

            item->angle.y = ((info->flags >> 14) - 2) * ANGLE_90;
            item->flags = info->flags;

            if (item->type == ITEM_LARA) {
                players[0] = (Lara*)item;
            }

            item->init(rooms + info->roomIndex);
        }

        createHiddenEnemies();

        inventory.remapPickups();

        if (isCutsceneLevel())
        {
            gCinematicCamera.initCinematic();
        }


    // gym
        //resetLara(0, 7, _vec3i(39038, -1280, 51712), ANGLE_90); // start
        //resetLara(0, 8, _vec3i(55994, 0, 52603), ANGLE_90); // piano
        //resetLara(0, 9, _vec3i(47672, 256, 40875), ANGLE_90); // hall
        //resetLara(0, 13, _vec3i(38953, 3328, 63961), ANGLE_90 + ANGLE_45); // pool
    // level 1
        //resetLara(0, 0, _vec3i(74588, 3072, 19673), ANGLE_0); // first darts
        //resetLara(0, 9, _vec3i(49669, 7680, 57891), ANGLE_0); // first door
        //resetLara(0, 10, _vec3i(43063, 7168, 61198), ANGLE_0); // transp
        //resetLara(0, 14, _vec3i(20215, 6656, 52942), ANGLE_90 + ANGLE_45); // bridge
        //resetLara(0, 25, _vec3i(8789, 5632, 80173), 0); // portal
        //resetLara(0, 17, _vec3i(16475, 6656, 59845), ANGLE_90); // bear
        //resetLara(0, 26, _vec3i(24475, 6912, 83505), ANGLE_90); // switch timer 1
        //resetLara(0, 35, _vec3i(35149, 2048, 74189), ANGLE_90); // switch timer 2
    // level 2
        //resetLara(0, 15, _vec3i(66179, 0, 25920), -ANGLE_90 - ANGLE_45); // sprites
        //resetLara(0, 19, _vec3i(61018, 1024, 31214), ANGLE_180); // block
        //resetLara(0, 14, _vec3i(64026, 512, 20806), ANGLE_0); // key and puzzle
        //resetLara(0, 5, _vec3i(55644, 0, 29155), -ANGLE_90); // keyhole
        //resetLara(0, 71, _vec3i(12705, -768, 30195), -ANGLE_90); // puzzle
        //resetLara(0, 63, _vec3i(31055, -2048, 33406), ANGLE_0); // right room
        //resetLara(0, 44, _vec3i(27868, -1024, 29191), -ANGLE_90); // swing blades
    // level 3a
        //resetLara(0, 44, _vec3i(73798, 2304, 9819), ANGLE_90); // uw gears
        //resetLara(0, 51, _vec3i(41015, 3584, 34494), ANGLE_180); // valley

        // Level-start sector triggers (fixed cameras, doors, etc.).
        if (players[0])
        {
            Lara* lara = players[0];

#if defined(__GNW__) || defined(HOST_BUILD)
            gnwCamDbgReset();
            CAM_LOG("cam: load level=%d lara=(%ld,%ld,%ld) room=%d\n",
                    (int)gLevelID,
                    (long)lara->pos.x, (long)lara->pos.y, (long)lara->pos.z,
                    (int)(lara->room - rooms));
#endif

            gLastFloorData = NULL;
            int32 floorDummy = 1;
            const Sector* sector = lara->room->getSector(lara->pos.x, lara->pos.z);
            sector->getTriggerFloorCeiling(lara->pos.x, lara->pos.y, lara->pos.z, &floorDummy, NULL);

#if defined(__GNW__) || defined(HOST_BUILD)
            CAM_LOG("cam: spawn trigger fd=%p floorIdx=%ld\n",
                    (void*)gLastFloorData,
                    gLastFloorData ? (long)(gLastFloorData - level.floors) : -1L);
#endif

            if (gLastFloorData) {
                checkTrigger(gLastFloorData, lara);
                /* Spawn timer==0 cinematics (e.g. Midas CAM#5) must stay OBJECT;
                 * runtime pad triggers use FIXED and return to FOLLOW. */
                if (lara->extraL->camera.index >= 0 &&
                    lara->extraL->camera.timer == 0)
                {
                    lara->extraL->camera.mode = CAMERA_MODE_OBJECT;
                }
                lara->extraL->camera.update();

#if defined(__GNW__) || defined(HOST_BUILD)
                Camera* cam = &lara->extraL->camera;
                CAM_LOG("cam: after spawn trigger mode=%d idx=%ld timer=%ld view=(%ld,%ld,%ld) lookAt=%p\n",
                        (int)cam->mode, (long)cam->index, (long)cam->timer,
                        (long)cam->view.pos.x, (long)cam->view.pos.y, (long)cam->view.pos.z,
                        (void*)cam->lookAtItem);
#endif
            }
            gLastFloorData = NULL;
        }
    }

    drawLevelInit();
}

void startLevel(LevelID id)
{
    gLevelID = id;

    gRandSeedLogic = osGetSystemTimeMS() * 3;
    gRandSeedDraw = osGetSystemTimeMS() * 7;

    sndStop();
    sndFreeSamples();

    const void* data = osLoadLevel(id);
    gameLoadLevel(data);

    sndInitSamples();
    sndPlayTrack(getAmbientTrack());
}

void updateItems()
{
    updateLevelEffect();

    ItemObj* item = ItemObj::sFirstActive;
    while (item)
    {
        ItemObj* next = item->nextActive;
        item->update();
        item = next;
    }

    if (isCutsceneLevel())
    {
        gCinematicCamera.updateCinematic();
    }
    else
    {
        for (int32 i = 0; i < MAX_PLAYERS; i++)
        {
            if (players[i]) {
                players[i]->update();
            }
        }
    }
}

void gameUpdate(int32 frames)
{
    PROFILE(CNT_UPDATE);

    if (frames > MAX_UPDATE_FRAMES) {
        frames = MAX_UPDATE_FRAMES;
    }

    // the sound of a cutscene is played only once
    if (!sndTrackIsPlaying() && !isCutsceneLevel()) {
        gCurTrack = -1;
        sndPlayTrack(getAmbientTrack());
    }

    if (endUpdate(frames))
        return;

#ifdef __GNW__
    demoUpdate(frames);
#endif

    if (inventory.state != INV_STATE_NONE)
    {
        Lara* lara = (Lara*)inventory.lara;
        ASSERT(lara);
        lara->updateInput();
        inventory.update(frames);

        if ((inventory.page != INV_PAGE_TITLE) && (inventory.state == INV_STATE_NONE))
        {
            if (lara->useItem(inventory.useSlot)) {
                inventory.useSlot = SLOT_MAX;
            }
        }
    }

    if ((inventory.page != INV_PAGE_TITLE) && (inventory.state == INV_STATE_NONE) && (gNextLevel == LVL_MAX))
    {
        for (int32 i = 0; i < frames; i++)
        {
            updateItems();
        }
        updateLevel(frames);

        gSaveGame.time += frames;

        if (gEndScreen != END_SCREEN_NONE)
            return;
    }

    if ((gNextLevel != LVL_MAX) && (inventory.state == INV_STATE_NONE))
    {
        gLevelID = gNextLevel;
        gNextLevel = LVL_MAX;
        if (gLevelID == LVL_LOAD) {
            if (!gameLoad()) {
                startLevel(LVL_TR1_TITLE);
            }
        } else {
            inventory.enterLevel(gLevelID, gNextLevelSelect);
            startLevel(gLevelID);

        #ifdef __GNW__
            demoLevel();
        #endif

            if (gLevelID == LVL_TR1_TITLE) {
                endStartCredits();
            }
        }
        gameUpdate(1);
    }
}

void gameRender()
{
    {
        PROFILE(CNT_RENDER);

        setViewport(RectMinMax(0, 0, FRAME_WIDTH, FRAME_HEIGHT));

        if (endDraw())
        {
            // the credits
        }
        else if (inventory.state == INV_STATE_NONE)
        {
            clear();

            for (int32 i = 0; i < MAX_PLAYERS; i++)
            {
                // TODO set viewports for coop
            #ifndef PROFILE_SOUNDTIME
                if (isCutsceneLevel()) {
                    drawCinematicRooms();
                } else {
                    drawRooms(&players[i]->extraL->camera);
                }
            #endif

                if (players[i] && (gEndScreen == END_SCREEN_NONE))
                {
                    drawHUD(players[i]);
                #ifdef __GNW__
                    demoDraw();
                #endif
                }
            }

            if (gEndScreen == END_SCREEN_STATS) {
                endDrawStats();
            }
        } else {
            inventory.draw();
        }

        //if (inventory.state == INV_STATE_NONE)
        {
            drawFPS();
        }

        flush();
    }

#ifdef PROFILING
    drawProfiling();
    #ifndef PROFILE_SOUNDTIME
        PROFILE_CLEAR();
    #endif
#endif
}

#endif
