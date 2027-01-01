#ifndef H_ENDING
#define H_ENDING

#include "common.h"
#include "draw.h"
#include "inventory.h"

// what is shown between two levels, and the credits at the end of the game

enum EndScreen {
    END_SCREEN_NONE,
    END_SCREEN_STATS,       // over the last image of the level
    END_SCREEN_PICTURES,    // over the title
    END_SCREEN_TOTALS
};

#define END_PICTURE_TIME    225 // 7.5 seconds

struct EndStats
{
    StringID title; // STR_EMPTY if there is nothing to show
    int32 time;
    int32 kills;
    int32 pickups;
    int32 secrets;
    int32 secretsMax;
};

// END for the game, CRED0 only in the expansion
static const char* const gEndPictures[] = { "END", "CRED0", "CRED1", "CRED2", "CRED3" };

EWRAM_DATA LevelID gEndGame = LVL_MAX;
EWRAM_DATA int32 gEndScreen = END_SCREEN_NONE;
EWRAM_DATA EndStats gEndStats;
EWRAM_DATA const uint8* gEndPicture;
EWRAM_DATA int32 gEndIndex;
EWRAM_DATA int32 gEndTimer;
EWRAM_DATA uint32 gEndKeys;
EWRAM_DATA bool gEndDone; // the key is still down

void endReset()
{
    gEndGame = LVL_MAX;
    gEndScreen = END_SCREEN_NONE;
    gEndDone = false;
}

// only once for every press
bool endKeyHit()
{
    uint32 mask = keys & (IK_A | IK_B | IK_START);
    bool hit = (mask & ~gEndKeys) != 0;
    gEndKeys = mask;
    return hit;
}

// the level is over, not left from the menu
void finishLevel()
{
    if (gNextLevel != LVL_MAX) // the trigger is still under Lara
        return;

    if (!isCutsceneLevel())
    {
        int32 secrets = 0;
        for (int32 i = 0; i < 8; i++)
        {
            secrets += (gSaveGame.secrets >> i) & 1;
        }

        gEndStats.title = gLevelInfo[gLevelID].title;
        gEndStats.time = gSaveGame.time;
        gEndStats.kills = gSaveGame.kills;
        gEndStats.pickups = gSaveGame.pickups;
        gEndStats.secrets = secrets;
        gEndStats.secretsMax = gLevelInfo[gLevelID].secrets;

        if (gLevelID == LVL_TR1_GYM) {
            gEndStats.title = STR_EMPTY;
        } else {
            inventory.totals.time += gEndStats.time;
            inventory.totals.kills += gEndStats.kills;
            inventory.totals.pickups += gEndStats.pickups;
            inventory.totals.secrets += gEndStats.secrets;
            inventory.totals.secretsMax += gEndStats.secretsMax;
        }
    }

    bool last = (gLevelID == LVL_TR1_10C) || (gLevelID == LVL_TR1_END2);
    LevelID next = last ? LVL_TR1_TITLE : LevelID(gLevelID + 1);

    nextLevel(next);

    if (gNextLevel != next)
        return;

    if (last) {
        gEndGame = gLevelID;
    }

    // these scenes belong to the level, its numbers go after them
    if (next == LVL_TR1_CUT_1 || next == LVL_TR1_CUT_2 || next == LVL_TR1_CUT_4)
        return;

    if (gEndStats.title != STR_EMPTY)
    {
        gEndScreen = END_SCREEN_STATS;
        gEndKeys = ~0;
    }
}

// from black and to black, half a second
void endFade()
{
    int32 time = X_MIN(gEndTimer, X_MAX(END_PICTURE_TIME - gEndTimer, 0));
    palSet((const uint16*)gEndPicture, gSettings.video_gamma << 4, (X_MIN(time, 16) << 3) - 128);
}

void endNextPicture()
{
    const int32 count = int32(sizeof(gEndPictures) / sizeof(gEndPictures[0]));

    gEndPicture = NULL;
    gEndTimer = 0;

    while (!gEndPicture && (++gEndIndex < count))
    {
        if (gEndIndex == 1 && gEndGame != LVL_TR1_END2)
            continue;

        gEndPicture = (const uint8*)osLoadPicture(gEndPictures[gEndIndex]);
    }

    if (gEndPicture) {
        endFade();
        return;
    }

    // the title again, its background was in the same memory
    inventory.open(items, INV_PAGE_TITLE);
    palSet(level.palette, gSettings.video_gamma << 4, 0);

    gEndStats.title = STR_FINAL_STATS;
    gEndStats.time = inventory.totals.time;
    gEndStats.kills = inventory.totals.kills;
    gEndStats.pickups = inventory.totals.pickups;
    gEndStats.secrets = inventory.totals.secrets;
    gEndStats.secretsMax = inventory.totals.secretsMax;
    gEndScreen = END_SCREEN_TOTALS;
}

// the title is ready, after the last level
void endStartCredits()
{
    if (gEndGame == LVL_MAX)
        return;

    gEndScreen = END_SCREEN_PICTURES;
    gEndIndex = -1;
    gEndKeys = ~0;
    endNextPicture();
}

// true if the game has to wait
bool endUpdate(int32 frames)
{
    if (gEndScreen == END_SCREEN_NONE)
        return false;

    bool hit = endKeyHit();

    if (gEndScreen == END_SCREEN_PICTURES)
    {
        gEndTimer += frames;
        if (hit || (gEndTimer > END_PICTURE_TIME)) {
            endNextPicture();
        } else {
            endFade();
        }
        return true;
    }

    gEndDone |= hit;

    if (gEndDone && !gEndKeys) // released, or the menu would take it too
    {
        gEndDone = false;
        if (gEndScreen == END_SCREEN_TOTALS) {
            gEndGame = LVL_MAX;
        }
        gEndScreen = END_SCREEN_NONE;
        gEndStats.title = STR_EMPTY;
    }
    return true;
}

char* endTime(char* ptr, int32 value, bool two)
{
    if (two && value < 10) {
        *ptr++ = '0';
    }
    int2str(value, ptr);
    while (*ptr) ptr++;
    return ptr;
}

// STR_LEVEL_STATS: %s title, %d kills, pickups, secrets, secrets of the level, %s time; @ is half a line
void endDrawStats()
{
    char time[32];
    char* t = time;
    int32 seconds = gEndStats.time / 30;
    if (seconds >= 3600)
    {
        t = endTime(t, seconds / 3600, false);
        *t++ = ':';
    }
    t = endTime(t, seconds / 60 % 60, seconds >= 3600);
    *t++ = ':';
    endTime(t, seconds % 60, true);

    const char* strings[2] = { STR[gEndStats.title], time };
    const int32 numbers[4] = { gEndStats.kills, gEndStats.pickups, gEndStats.secrets, gEndStats.secretsMax };
    int32 s = 0;
    int32 n = 0;

    const int32 w = 208;
    const int32 h = 116;
    int32 y = (FRAME_HEIGHT - h) / 2;

    renderFill((FRAME_WIDTH - w) / 2 + 1, y + 1, w - 2, h - 2, 25, 2);
    renderBorder((FRAME_WIDTH - w) / 2, y, w, h, 14, 10, 2);

    y += 20;

    char line[64];
    int32 len = 0;
    const char* ptr = STR[STR_LEVEL_STATS];

    while (true)
    {
        char c = *ptr++;

        if (c == '@' || c == 0)
        {
            line[len] = 0;
            drawText(0, y, line, TEXT_ALIGN_CENTER);
            len = 0;
            if (c == 0)
                break;
            y += 9;
            continue;
        }

        char number[16];
        const char* arg = NULL;

        if (c == '%')
        {
            c = *ptr++;
            if (c == 's' && s < 2) {
                arg = strings[s++];
            } else if (c == 'd' && n < 4) {
                int2str(numbers[n++], number);
                arg = number;
            } else {
                arg = "";
            }
        }

        if (arg)
        {
            while (*arg && len < 63) {
                line[len++] = *arg++;
            }
        }
        else if (len < 63)
        {
            line[len++] = c;
        }
    }
}

// true if there is nothing else to draw
bool endDraw()
{
    if (gEndScreen < END_SCREEN_PICTURES)
        return false;

    if (gEndScreen == END_SCREEN_PICTURES)
    {
        if (gEndPicture) {
            renderBackground(gEndPicture + 512);
        }
        return true;
    }

    renderBackground(inventory.background);
    endDrawStats();
    return true;
}

#endif
