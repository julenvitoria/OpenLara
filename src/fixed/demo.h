#ifndef H_DEMO
#define H_DEMO

#include "common.h"
#include "lara.h"
#include "inventory.h"

// the recorded demos of the original levels, they start when nobody touches the title

#ifdef __GNW__

#define DEMO_DELAY      (16 * 30)
#define DEMO_MAX_SIZE   4608 // the longest has 4112

// as it is in the original level: a place, and the keys of every step
struct DemoData
{
    int32 pos[3];
    int32 angle[3];
    int32 room;
    uint32 input[1];
};

// the levels that have one, the others were recorded for other versions
static const LevelID gDemoLevels[] = { LVL_TR1_2, LVL_TR1_3A };
#define DEMO_LEVELS     int32(sizeof(gDemoLevels) / sizeof(gDemoLevels[0]))

EWRAM_DATA uint32 gDemoBuffer[DEMO_MAX_SIZE / 4];
EWRAM_DATA int32 gDemoCount;    // steps
EWRAM_DATA int32 gDemoStep;
EWRAM_DATA int32 gDemoIndex;    // the next one
EWRAM_DATA int32 gDemoIdle;
EWRAM_DATA int32 gDemoShown;    // since the last key, every load writes the flash: not all the night
EWRAM_DATA uint16 gDemoSlots[sizeof(gSaveGame.invSlots) / sizeof(gSaveGame.invSlots[0])]; // what the player had
EWRAM_DATA bool gDemoStart;     // its level is the next one
EWRAM_DATA bool gDemoActive;

#define gDemo   ((const DemoData*)gDemoBuffer)

bool demoIsActive()
{
    return gDemoActive;
}

// Lara::updateInput
int32 demoInput()
{
    if (gDemoStep >= gDemoCount)
        return 0;

    uint32 k = gDemo->input[gDemoStep++];
    int32 input = 0;

    if (k & (1 << 0))  input |= IN_UP;
    if (k & (1 << 1))  input |= IN_DOWN;
    if (k & (1 << 2))  input |= IN_LEFT;
    if (k & (1 << 3))  input |= IN_RIGHT;
    if (k & (1 << 4))  input |= IN_JUMP;
    if (k & (1 << 5))  input |= IN_WEAPON;
    if (k & (1 << 6))  input |= IN_ACTION;
    if (k & (1 << 7))  input |= IN_WALK;
    if (k & (1 << 9))  input |= IN_LOOK;
    if (k & (1 << 10)) input |= IN_WALK | IN_LEFT;
    if (k & (1 << 11)) input |= IN_WALK | IN_RIGHT;
    if (k & (1 << 12)) input |= IN_UP | IN_DOWN;

    return input;
}

// something else is loaded
void demoReset()
{
    gDemoActive = false;
    gDemoStart = false;
    gDemoIdle = 0;
}

void demoStop()
{
    if (keys) {
        gDemoShown = 0;
    }
    gDemoActive = false;
    inventory.setSlots(gDemoSlots);
    gDemoStart = false;
    gDemoIdle = 0;
    nextLevel(LVL_TR1_TITLE);
}

// before the update of the game
void demoUpdate(int32 frames)
{
    if (gDemoActive)
    {
        if (keys || (gDemoStep >= gDemoCount) || (players[0]->health <= 0)) {
            demoStop();
        }
        return;
    }

    if (keys || (gLevelID != LVL_TR1_TITLE) || (inventory.page != INV_PAGE_TITLE) || (inventory.state != INV_STATE_READY) || (gNextLevel != LVL_MAX))
    {
        if (keys) {
            gDemoShown = 0;
        }
        gDemoIdle = 0;
        return;
    }

    gDemoIdle += frames;
    if ((gDemoIdle < DEMO_DELAY) || (gDemoShown >= DEMO_LEVELS))
        return;

    gDemoIdle = 0;

    for (int32 i = 0; i < DEMO_LEVELS; i++)
    {
        LevelID id = gDemoLevels[gDemoIndex];
        gDemoIndex = (gDemoIndex + 1) % DEMO_LEVELS;

        int32 size = osLoadDemo(id, gDemoBuffer, sizeof(gDemoBuffer));

        gDemoCount = (size - int32(offsetof(DemoData, input))) / 4;
        if (gDemoCount <= 0)
            continue;

        // it ends with -1
        for (int32 j = 0; j < gDemoCount; j++)
        {
            if (gDemo->input[j] == 0xFFFFFFFF) {
                gDemoCount = j;
            }
        }

        gDemoShown++;
        inventory.getSlots(gDemoSlots);
        inventory.state = INV_STATE_NONE;
        nextLevel(id);
        gNextLevelSelect = true;
        gDemoStart = true;
        return;
    }
}

// the level is ready
void demoLevel()
{
    if (!gDemoStart)
        return;
    gDemoStart = false;

    if ((gDemo->room < 0) || (gDemo->room >= level.roomsCount))
        return;

    Lara* lara = players[0];
    vec3i pos = _vec3i(gDemo->pos[0], gDemo->pos[1], gDemo->pos[2]);

    resetLara(0, gDemo->room, pos, int16(gDemo->angle[1]));

    Location &target = lara->extraL->camera.target;
    target.room = lara->room;
    lara->extraL->camera.view = target;

    // the same luck as when they were recorded
    gRandSeedLogic = int32(0xD371F947);
    gRandSeedDraw = int32(0xD371F947);

    gDemoStep = 0;
    gDemoActive = true;
}

void demoDraw()
{
    if (gDemoActive && (gDemoStep & 16)) {
        drawText(0, FRAME_HEIGHT - 16, "Demo Mode", TEXT_ALIGN_CENTER);
    }
}

#endif
#endif
