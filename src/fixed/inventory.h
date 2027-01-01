#ifndef H_INVENTORY
#define H_INVENTORY

#include "common.h"

#ifdef __GBA__
extern const uint8_t TITLE_SCR[];
#else
extern const void* TITLE_SCR;
#endif

#define INV_CAMERA_HEIGHT   -1536
#define INV_CAMERA_Y        96
#define INV_CAMERA_Z        768
#define INV_RING_RADIUS     688
#define INV_TILT            ANGLE(-45)

enum InvState {
    INV_STATE_NONE,
    INV_STATE_OPENING,
    INV_STATE_CLOSING,
    INV_STATE_CLOSE,
    INV_STATE_READY,
    INV_STATE_DEATH,
    INV_STATE_SPIN,
    INV_STATE_SELECT,
    INV_STATE_DESELECT,
    INV_STATE_SHOW,
    INV_STATE_PAGE_MAIN,
    INV_STATE_PAGE_KEYS,
    INV_STATE_PAGE_OPTIONS
};

enum InvPage {
    INV_PAGE_TITLE,
    INV_PAGE_DEATH,
    INV_PAGE_END,
    INV_PAGE_USE,
    INV_PAGE_MAIN,
    INV_PAGE_KEYS,
    INV_PAGE_OPTIONS
};

enum InvSlot {
// Items
    SLOT_LEADBAR,
    SLOT_KEY_ITEM_1,
    SLOT_KEY_ITEM_2,
    SLOT_KEY_ITEM_3,
    SLOT_KEY_ITEM_4,
    SLOT_PUZZLE_4,
    SLOT_PUZZLE_3,
    SLOT_PUZZLE_2,
    SLOT_PUZZLE_1,
    SLOT_SCION,
// Inventory
    SLOT_COMPASS,
    SLOT_PISTOLS,
    SLOT_AMMO_PISTOLS,
    SLOT_SHOTGUN,
    SLOT_AMMO_SHOTGUN,
    SLOT_MAGNUMS,
    SLOT_AMMO_MAGNUMS,
    SLOT_UZIS,
    SLOT_AMMO_UZIS,
    SLOT_MEDIKIT_BIG,
    SLOT_MEDIKIT_SMALL,
// Options
    SLOT_PASSPORT,
    SLOT_DETAIL,
    SLOT_SOUND,
    SLOT_CONTROLS,
    SLOT_HOME,
    SLOT_MAX
};

enum PassportPage {
    PASSPORT_PAGE_LOAD_GAME,
    PASSPORT_PAGE_SAVE_GAME,
    PASSPORT_PAGE_EXIT_TO_TITLE
};

enum OptionID
{
// controls
    OPT_ID_RUMBLE = 0,
    OPT_ID_SWAP = 1,
// audio
    OPT_ID_SFX = 0,
    OPT_ID_MUSIC = 1,
// video
    OPT_ID_GAMMA = 0,
    OPT_ID_FPS = 1,
    OPT_ID_VSYNC = 2
};

struct InvItem
{
    uint8 type;
    uint8 snd;
    int16 selDist;
    int16 selRotPre;
    int16 selRotX;
    int16 selRotY;
    StringID str;
};

const InvItem INV_SLOTS[SLOT_MAX] = {
    { ITEM_INV_LEADBAR        , SND_INV_SHOW      ,   256   ,   ANGLE(20)   ,   ANGLE(44)   ,   ANGLE(67)  ,   STR_LEAD_BAR      },
    { ITEM_INV_KEY_ITEM_1     , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_KEY           },
    { ITEM_INV_KEY_ITEM_2     , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_KEY           },
    { ITEM_INV_KEY_ITEM_3     , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_KEY           },
    { ITEM_INV_KEY_ITEM_4     , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_KEY           },
    { ITEM_INV_PUZZLE_4       , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_PUZZLE        },
    { ITEM_INV_PUZZLE_3       , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_PUZZLE        },
    { ITEM_INV_PUZZLE_2       , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_PUZZLE        },
    { ITEM_INV_PUZZLE_1       , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(0)   ,   STR_PUZZLE        },
    { ITEM_INV_SCION          , SND_INV_SHOW      ,   296   ,   ANGLE(20)   ,   ANGLE(15)   ,   ANGLE(45)  ,   STR_SCION         },
    { ITEM_INV_COMPASS        , SND_INV_COMPASS   ,   512   ,   ANGLE(20)   ,   ANGLE(70)   ,   ANGLE(0)   ,   STR_COMPASS       },
    { ITEM_INV_PISTOLS        , SND_INV_WEAPON    ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_PISTOLS       },
    { ITEM_INV_AMMO_PISTOLS   , SND_INV_SHOW      ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_AMMO_PISTOLS  },
    { ITEM_INV_SHOTGUN        , SND_INV_WEAPON    ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_SHOTGUN       },
    { ITEM_INV_AMMO_SHOTGUN   , SND_INV_SHOW      ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_AMMO_SHOTGUN  },
    { ITEM_INV_MAGNUMS        , SND_INV_WEAPON    ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_MAGNUMS       },
    { ITEM_INV_AMMO_MAGNUMS   , SND_INV_SHOW      ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_AMMO_MAGNUMS  },
    { ITEM_INV_UZIS           , SND_INV_WEAPON    ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_UZIS          },
    { ITEM_INV_AMMO_UZIS      , SND_INV_SHOW      ,   296   ,   ANGLE(17)   ,   ANGLE(20)   ,   ANGLE(0)   ,   STR_AMMO_UZIS     },
    { ITEM_INV_MEDIKIT_BIG    , SND_INV_SHOW      ,   352   ,   ANGLE(20)   ,   ANGLE(44)   ,   ANGLE(22)  ,   STR_MEDI_BIG      },
    { ITEM_INV_MEDIKIT_SMALL  , SND_INV_SHOW      ,   216   ,   ANGLE(22)   ,   ANGLE(40)   ,   ANGLE(22)  ,   STR_MEDI_SMALL    },
    { ITEM_INV_PASSPORT       , SND_INV_SHOW      ,   384   ,   ANGLE(25)   ,   ANGLE(23)   ,   ANGLE(0)   ,   STR_GAME          },
    { ITEM_INV_DETAIL         , SND_INV_SHOW      ,   424   ,   ANGLE(22)   ,   ANGLE(36)   ,   ANGLE(0)   ,   STR_DETAIL        },
    { ITEM_INV_SOUND          , SND_INV_SHOW      ,   368   ,   ANGLE(26)   ,   ANGLE(12)   ,   ANGLE(0)   ,   STR_SOUND         },
    { ITEM_INV_CONTROLS       , SND_INV_CONTROLS  ,   352   ,   ANGLE(30)   ,   ANGLE(67)   ,   ANGLE(0)   ,   STR_CONTROLS      },
    { ITEM_INV_HOME           , SND_INV_HOME      ,   384   ,   ANGLE(25)   ,   ANGLE(23)   ,   ANGLE(0)   ,   STR_HOME          },
};

#define FRAME_PASSPORT 14
#define FRAME_COMPASS  10

struct Inventory
{
    InvSlot useSlot;

    int32 numKeys;

    int16 counts[SLOT_MAX];
    int16 entryCounts[SLOT_PASSPORT - SLOT_SCION]; // what Lara had when she came into entryLevel
    LevelID entryLevel;

    struct Totals {
        uint32 time;
        uint16 kills;
        uint16 pickups;
        uint16 secrets;
        uint16 secretsMax;
    } totals; // of the levels finished in this game

    int32 height;
    int32 radius;
    int16 pitch;
    int16 rot;
    int16 rotItem;
    int32 selDist;
    int16 selRotPre;
    int16 selRotX;
    int16 selRotY;

    ItemObj* lara;
    InvPage page;
    InvState state;
    InvState nextState;
    int32 timer;

    int32 heightTarget;
    int32 heightInc;
    int32 radiusTarget;
    int32 radiusInc;
    int32 pitchTarget;
    int32 pitchInc;
    int32 rotTarget;
    int32 rotInc;
    int32 rotItemInc;
    int32 selDistTarget;
    int32 selDistInc;
    int32 selRotPreTarget;
    int32 selRotPreInc;
    int32 selRotXTarget;
    int32 selRotXInc;
    int32 selRotYTarget;
    int32 selRotYInc;
 
    InvSlot itemsList[SLOT_MAX];
    int32   itemsCount;
    uint32  itemVisMask;
    int32   itemIndex;
    int32   nextIndex;
    int32   optionIndex;
    int32   optionsCount;
    bool    saveMessage;            // saved or not, in place of the list
    SaveInfo saves[SAVE_SLOTS];     // level < 0 if it is empty
    int32   optionsWidth;
    int32   optionsHeight;

    PassportPage passportPage;

    int32 frameIndex;
    int32 frameTarget;

    const void* background;

    enum OptionType {
        OPT_SPACE,
        OPT_BUTTON,
        OPT_BAR,
        OPT_SWITCH,
        OPT_VALUE,
        OPT_TEXT,
        OPT_SAVE
    };

    #define OPTION(t,s,v)\
        options[optionsCount].type  = t;\
        options[optionsCount].str   = s;\
        options[optionsCount].value = v;\
        optionsCount++

    #define OPTION_SPACE()       optionsHeight +=  8; OPTION(OPT_SPACE, STR_EMPTY, 0)
    #define OPTION_BTN(s,v)      optionsHeight += 18; OPTION(OPT_BUTTON, s, v)
    #define OPTION_BAR(s,v)      optionsHeight += 18; OPTION(OPT_BAR, s, v)
    #define OPTION_SWITCH(s,v)   optionsHeight += 18; OPTION(OPT_SWITCH, s, v)
    #define OPTION_SAVE(slot)    optionsHeight += 18; OPTION(OPT_SAVE, STR_EMPTY, slot)
    #define OPTION_TEXT(s)       optionsHeight += 18; OPTION(OPT_TEXT, s, 0)

    struct Option
    {
        OptionType type;
        StringID str;
        int32 value;
    };

    Option options[32];

    void init()
    {
        memset(counts, 0, sizeof(counts));

        useSlot = SLOT_MAX;
        numKeys = 0;

        add(ITEM_INV_PASSPORT);
        add(ITEM_INV_DETAIL);
        add(ITEM_INV_SOUND);
        add(ITEM_INV_CONTROLS);
        add(ITEM_INV_HOME);

        add(ITEM_INV_COMPASS);

        counts[SLOT_PISTOLS] = 1;

        entryLevel = LVL_MAX;
        memset(&totals, 0, sizeof(totals));
    }

    // what Lara carries between levels, the rest stays in the level where it was found
    static bool isCarried(int32 slot)
    {
        return slot >= SLOT_SCION;
    }

    static bool isWeapon(int32 slot)
    {
        return slot == SLOT_PISTOLS || slot == SLOT_SHOTGUN || slot == SLOT_MAGNUMS || slot == SLOT_UZIS;
    }

    // the slot of the ammo is next to the one of its weapon, counted in shots
    static int32 ammoPerItem(int32 ammoSlot)
    {
        switch (ammoSlot)
        {
            case SLOT_AMMO_SHOTGUN : return 2;
            case SLOT_AMMO_MAGNUMS : return 50;
            case SLOT_AMMO_UZIS    : return 100;
            default                : return 0;
        }
    }

    void addAmmo(int32 ammoSlot, int32 items)
    {
        counts[ammoSlot] = X_MIN(counts[ammoSlot] + items * ammoPerItem(ammoSlot), MAX_AMMO);
    }

    InvSlot weaponSlot(int32 weapon)
    {
        switch (weapon)
        {
            case WEAPON_PISTOLS : return SLOT_PISTOLS;
            case WEAPON_SHOTGUN : return SLOT_SHOTGUN;
            case WEAPON_MAGNUMS : return SLOT_MAGNUMS;
            case WEAPON_UZIS    : return SLOT_UZIS;
            default             : return SLOT_MAX;
        }
    }

    bool hasWeapon(int32 weapon)
    {
        InvSlot slot = weaponSlot(weapon);
        return (slot != SLOT_MAX) && (gLevelID != LVL_TR1_GYM) && counts[slot];
    }

    int32 firstWeapon()
    {
        for (int32 i = 0; i < WEAPON_NONE; i++)
        {
            if (hasWeapon(i))
                return i;
        }
        return WEAPON_NONE;
    }

    int32 getAmmo(int32 weapon)
    {
        if (weapon == WEAPON_PISTOLS)
            return -1; // never ends
        InvSlot slot = weaponSlot(weapon);
        return (slot == SLOT_MAX) ? 0 : counts[slot + 1];
    }

    void useAmmo(int32 weapon)
    {
        if (getAmmo(weapon) > 0) {
            counts[weaponSlot(weapon) + 1]--;
        }
    }

    // a weapon that Lara already has is found as ammo
    ItemType remapPickup(ItemType type)
    {
        ItemType ammo;
        int32 weapon;

        switch (type)
        {
            case ITEM_SHOTGUN : ammo = ITEM_AMMO_SHOTGUN; weapon = WEAPON_SHOTGUN; break;
            case ITEM_MAGNUMS : ammo = ITEM_AMMO_MAGNUMS; weapon = WEAPON_MAGNUMS; break;
            case ITEM_UZIS    : ammo = ITEM_AMMO_UZIS;    weapon = WEAPON_UZIS;    break;
            default           : return type;
        }

        if (!hasWeapon(weapon) || !level.models[ammo].count) // no picture of the ammo
            return type;

        return ammo;
    }

    void remapPickups()
    {
        for (int32 i = 0; i < level.itemsCount; i++)
        {
            items[i].type = remapPickup((ItemType)items[i].type);
        }

        for (int32 i = 0; i < level.roomsCount; i++) // dropped by the enemies
        {
            for (ItemObj* item = rooms[i].firstItem; item; item = item->nextItem)
            {
                item->type = remapPickup((ItemType)item->type);
            }
        }
    }

    // Lara goes into a level, [select] is for the levels chosen in the list
    void enterLevel(LevelID id, bool select)
    {
        if (id == LVL_TR1_TITLE || id == LVL_TR1_GYM || id == LVL_LOAD)
            return;

        if (id == LVL_TR1_CUT_1 || id == LVL_TR1_CUT_2 || id == LVL_TR1_CUT_3 || id == LVL_TR1_CUT_4)
            return;

        for (int32 i = 0; i < SLOT_PASSPORT; i++)
        {
            if (!isCarried(i)) {
                counts[i] = 0;
            }
        }
        counts[SLOT_COMPASS] = 1;

        if (select && id == entryLevel) // again from the start
        {
            for (int32 i = SLOT_SCION; i < SLOT_PASSPORT; i++)
            {
                counts[i] = entryCounts[i - SLOT_SCION];
            }
        }
        else
        {
            if (select || id == LVL_TR1_1 || id == LVL_TR1_EGYPT) // the expansion is a game of its own
            {
                memset(&totals, 0, sizeof(totals));
                setDefault(id);
            }

            if (id == LVL_TR1_10A) // her weapons are stolen, not the ammo
            {
                counts[SLOT_PISTOLS] = counts[SLOT_SHOTGUN] = counts[SLOT_MAGNUMS] = counts[SLOT_UZIS] = 0;
                counts[SLOT_SCION] = 0;
            }

            if (id == LVL_TR1_10B) // never without them, it has no other way out
            {
                counts[SLOT_PISTOLS] = 1;
            }
        }

        entryLevel = id;
        for (int32 i = SLOT_SCION; i < SLOT_PASSPORT; i++)
        {
            entryCounts[i - SLOT_SCION] = counts[i];
        }

        setNumKeys();
    }

    // a level chosen in the list without having reached it: the weapons that can be found before it
    void setDefault(LevelID id)
    {
        for (int32 i = SLOT_SCION; i < SLOT_PASSPORT; i++)
        {
            counts[i] = 0;
        }

        counts[SLOT_COMPASS] = 1;
        counts[SLOT_PISTOLS] = 1;

        if (id == LVL_TR1_1 || id == LVL_TR1_EGYPT)
            return;

        if (id > LVL_TR1_3A)
        {
            counts[SLOT_SHOTGUN] = 1;
            addAmmo(SLOT_AMMO_SHOTGUN, 10);
        }

        if (id > LVL_TR1_5)
        {
            counts[SLOT_MAGNUMS] = 1;
            addAmmo(SLOT_AMMO_MAGNUMS, 3);
        }

        if (id > LVL_TR1_8C)
        {
            counts[SLOT_UZIS] = 1;
            addAmmo(SLOT_AMMO_UZIS, 3);
        }

        counts[SLOT_MEDIKIT_SMALL] = 3;
        counts[SLOT_MEDIKIT_BIG] = 1;
    }

    ItemType remapToInv(ItemType type)
    {
        switch (type)
        {
            case ITEM_PISTOLS               : return ITEM_INV_PISTOLS;
            case ITEM_SHOTGUN               : return ITEM_INV_SHOTGUN;
            case ITEM_MAGNUMS               : return ITEM_INV_MAGNUMS;
            case ITEM_UZIS                  : return ITEM_INV_UZIS;
            case ITEM_AMMO_PISTOLS          : return ITEM_INV_AMMO_PISTOLS;
            case ITEM_AMMO_SHOTGUN          : return ITEM_INV_AMMO_SHOTGUN;
            case ITEM_AMMO_MAGNUMS          : return ITEM_INV_AMMO_MAGNUMS;
            case ITEM_AMMO_UZIS             : return ITEM_INV_AMMO_UZIS;
            case ITEM_MEDIKIT_SMALL         : return ITEM_INV_MEDIKIT_SMALL;
            case ITEM_MEDIKIT_BIG           : return ITEM_INV_MEDIKIT_BIG;
            case ITEM_PUZZLE_1              : return ITEM_INV_PUZZLE_1;
            case ITEM_PUZZLE_2              : return ITEM_INV_PUZZLE_2;
            case ITEM_PUZZLE_3              : return ITEM_INV_PUZZLE_3;
            case ITEM_PUZZLE_4              : return ITEM_INV_PUZZLE_4;
            case ITEM_LEADBAR               : return ITEM_INV_LEADBAR;
            case ITEM_KEY_ITEM_1            : return ITEM_INV_KEY_ITEM_1;
            case ITEM_KEY_ITEM_2            : return ITEM_INV_KEY_ITEM_2;
            case ITEM_KEY_ITEM_3            : return ITEM_INV_KEY_ITEM_3;
            case ITEM_KEY_ITEM_4            : return ITEM_INV_KEY_ITEM_4;
            case ITEM_SCION_PICKUP_QUALOPEC :
            case ITEM_SCION_PICKUP_DROP     :
            case ITEM_SCION_PICKUP_HOLDER   : return ITEM_INV_SCION;
            default                         : ;
        }
        return type;
    }

    InvSlot remapToSlot(ItemType type)
    {
        type = remapToInv(type);

        for (int32 i = 0; i < X_COUNT(INV_SLOTS); i++)
        {
            if (INV_SLOTS[i].type == type)
                return (InvSlot)i;
        }

        ASSERT(false);
        return SLOT_COMPASS;
    }

    InvSlot remapHoleToSlot(ItemType type)
    {
        switch (type)
        {
            case ITEM_PUZZLEHOLE_1 : return SLOT_PUZZLE_1;
            case ITEM_PUZZLEHOLE_2 : return SLOT_PUZZLE_2;
            case ITEM_PUZZLEHOLE_3 : return SLOT_PUZZLE_3;
            case ITEM_PUZZLEHOLE_4 : return SLOT_PUZZLE_4;
            case ITEM_KEYHOLE_1    : return SLOT_KEY_ITEM_1;
            case ITEM_KEYHOLE_2    : return SLOT_KEY_ITEM_2;
            case ITEM_KEYHOLE_3    : return SLOT_KEY_ITEM_3;
            case ITEM_KEYHOLE_4    : return SLOT_KEY_ITEM_4;
            default                : ;
        }
        return SLOT_MAX;
    }

    void add(ItemType type, int32 count = 1)
    {
        InvSlot slot = remapToSlot(type);

        if (slot == SLOT_AMMO_PISTOLS)
            return;

        if (ammoPerItem(slot))
        {
            addAmmo(slot, count);
            return;
        }

        if (isWeapon(slot)) // with its first ammo
        {
            counts[slot] = 1;
            addAmmo(slot + 1, count);
            return;
        }

        counts[slot] += count;
        // TODO check max

        if (slot < SLOT_COMPASS) {
            numKeys += count;
        }
    }

    void remove(InvSlot slot, int32 count)
    {
        counts[slot] -= count;

        if (slot < SLOT_COMPASS) {
            numKeys -= count;
        }
    }

    void setNumKeys()
    {
        numKeys = 0;

        for (int32 i = 0; i < SLOT_COMPASS; i++)
        {
            numKeys += counts[i];
        }
    }

    // after the slots there are the ones of the start of the level
    enum {
        SAVE_ENTRY = 32,                            // entryCounts
        SAVE_TOTALS = 48,
        SAVE_LEVEL = 62,                            // entryLevel + 1
        SAVE_RULES = 63,                            // 0 in the games where the ammo had no end
        START_MAX  = SLOT_PASSPORT - SLOT_SCION,
        MAX_AMMO   = 9999
    };

    void getSlots(uint16* invSlots)
    {
        memset(invSlots, 0, sizeof(gSaveGame.invSlots));
        memcpy(invSlots, counts, sizeof(counts));
        memcpy(invSlots + SAVE_ENTRY, entryCounts, sizeof(entryCounts));
        memcpy(invSlots + SAVE_TOTALS, &totals, sizeof(totals));
        invSlots[SAVE_LEVEL] = entryLevel + 1;
        invSlots[SAVE_RULES] = 1;
    }

    void setSlots(const uint16* invSlots)
    {
        memcpy(counts, invSlots, sizeof(counts));

        if (invSlots[SAVE_RULES])
        {
            memcpy(entryCounts, invSlots + SAVE_ENTRY, sizeof(entryCounts));
            memcpy(&totals, invSlots + SAVE_TOTALS, sizeof(totals));
            entryLevel = LevelID(invSlots[SAVE_LEVEL] - 1);
        }
        else // every weapon and ammo that she took were only counted
        {
            entryLevel = LVL_MAX;
            memset(&totals, 0, sizeof(totals));

            for (int32 i = SLOT_PISTOLS; i <= SLOT_UZIS; i += 2)
            {
                int32 found = counts[i] + counts[i + 1];
                counts[i] = (counts[i] > 0) ? 1 : 0;
                counts[i + 1] = 0;
                addAmmo(i + 1, found);
            }
        }

        setNumKeys();
    }

    bool applyItem(ItemObj* hole)
    {
        #define CHECK_CASE(A, B) case A: { if (useSlot != B) return false; break; }

        switch (hole->type)
        {
            CHECK_CASE(ITEM_PUZZLEHOLE_1, SLOT_PUZZLE_1);
            CHECK_CASE(ITEM_PUZZLEHOLE_2, SLOT_PUZZLE_2);
            CHECK_CASE(ITEM_PUZZLEHOLE_3, SLOT_PUZZLE_3);
            CHECK_CASE(ITEM_PUZZLEHOLE_4, SLOT_PUZZLE_4);
            CHECK_CASE(ITEM_KEYHOLE_1,    SLOT_KEY_ITEM_1);
            CHECK_CASE(ITEM_KEYHOLE_2,    SLOT_KEY_ITEM_2);
            CHECK_CASE(ITEM_KEYHOLE_3,    SLOT_KEY_ITEM_3);
            CHECK_CASE(ITEM_KEYHOLE_4,    SLOT_KEY_ITEM_4);
            default: return false;
        }

        remove(useSlot, 1);
        useSlot = SLOT_MAX;

        return true;
    }

    void setState(InvState state, InvState nextState, int32 timer)
    {
        this->state = state;
        this->nextState = nextState;
        this->timer = timer;

        rotItemInc = -rotItem / timer;
    }

    void setHeight(int32 target)
    {
        heightTarget = target;
        heightInc = (target - height) / timer;
    }

    void setRadius(int32 target)
    {
        radiusTarget = target;
        radiusInc = (target - radius) / timer; 
    }

    void setPitch(int32 target)
    {
        pitchTarget = target;
        pitchInc = (target - pitch) / timer; 
    }

    void setRot(int32 delta, int32 target)
    {
        rotTarget = target;
        rotInc = delta / timer;
    }

    void setSelection(bool selected)
    {
        InvSlot slot = itemsList[itemIndex];

        if (selected) {
            const InvItem &item = INV_SLOTS[slot];
            selDistTarget = item.selDist;
            selRotPreTarget = item.selRotPre;
            selRotXTarget = item.selRotX;
            selRotYTarget = item.selRotY;
        } else {
            selDistTarget = 0;
            selRotPreTarget = 0;
            selRotXTarget = 0;
            selRotYTarget = 0;
        }

        selDistInc = (selDistTarget - selDist) / timer;
        selRotPreInc = (selRotPreTarget - selRotPre) / timer;
        selRotXInc = (selRotXTarget - selRotX) / timer;
        selRotYInc = (selRotYTarget - selRotY) / timer;

        frameTarget = (selected) ? getAnimLength() : 0;
        itemVisMask = 0xFFFFFFFF;

        if (selected && slot == SLOT_PASSPORT) {
            passportPage = (page == INV_PAGE_OPTIONS) ? PASSPORT_PAGE_SAVE_GAME : PASSPORT_PAGE_LOAD_GAME;
            frameTarget += passportPage * 5;
        }
    }

    void setPage(InvPage page)
    {
        this->page = page;

        itemsCount = 0;

        #define ADD_SLOT(slot) if (counts[slot]) itemsList[itemsCount++] = slot;
        #define ADD_WEAPON(slot) if (counts[slot]) { itemsList[itemsCount++] = slot; } else if (counts[slot + 1]) { itemsList[itemsCount++] = InvSlot(slot + 1); }

        switch (page)
        {
            case INV_PAGE_TITLE:
            case INV_PAGE_DEATH:
            case INV_PAGE_OPTIONS:
            {
                ADD_SLOT(SLOT_PASSPORT);
                ADD_SLOT(SLOT_CONTROLS);
                ADD_SLOT(SLOT_DETAIL);
                ADD_SLOT(SLOT_SOUND);
                if (page == INV_PAGE_TITLE)
                {
                    ADD_SLOT(SLOT_HOME);
                }
                break;
            }

            case INV_PAGE_MAIN:
            {
                ADD_SLOT(SLOT_COMPASS);

                if (gLevelID != LVL_TR1_GYM)
                {
                    ADD_SLOT(SLOT_PISTOLS);
                    ADD_WEAPON(SLOT_SHOTGUN);
                    ADD_WEAPON(SLOT_MAGNUMS);
                    ADD_WEAPON(SLOT_UZIS);
                    ADD_SLOT(SLOT_MEDIKIT_BIG);
                    ADD_SLOT(SLOT_MEDIKIT_SMALL);
                }
                break;
            }

            case INV_PAGE_USE:
            case INV_PAGE_KEYS:
            {
                ADD_SLOT(SLOT_LEADBAR);
                ADD_SLOT(SLOT_KEY_ITEM_1);
                ADD_SLOT(SLOT_KEY_ITEM_2);
                ADD_SLOT(SLOT_KEY_ITEM_3);
                ADD_SLOT(SLOT_KEY_ITEM_4);
                ADD_SLOT(SLOT_PUZZLE_4);
                ADD_SLOT(SLOT_PUZZLE_3);
                ADD_SLOT(SLOT_PUZZLE_2);
                ADD_SLOT(SLOT_PUZZLE_1);
                ADD_SLOT(SLOT_SCION);
                break;
            }
            default: ;
        }

        itemIndex = nextIndex = 0;

        if (itemsCount > 0) {
            setRot(ANGLE_180, itemIndex * ANGLE_360 / itemsCount);
        }

        rot = rotTarget - ANGLE_180;
    }

    int32 getItemIndexForSlot(InvSlot slot)
    {
        for (int32 i = 0; i < itemsCount; i++)
        {
            if (itemsList[i] == slot)
                return i;
        }
        return 0;
    }

    void open(ItemObj* lara, InvPage page, int32 arg = 0)
    {
        this->lara = lara;

        if (page == INV_PAGE_TITLE) {
            background = osLoadScreen(LVL_TR1_TITLE);
        } else {
            background = copyBackground();
        }

        height = INV_CAMERA_HEIGHT;
        pitch = (page == INV_PAGE_TITLE) ? 1024 : 0;
        radius = 0;
        frameIndex = 0;
        useSlot = SLOT_MAX;
        itemVisMask = 0xFFFFFFFF;

        if (page == INV_PAGE_END)
        {
            sndPlayTrack(3);
            soundPlay(SND_HEALTH, NULL);
            this->page = page;
            this->state = INV_STATE_READY;
            return;
        }

        setState(INV_STATE_OPENING, (page == INV_PAGE_DEATH) ? INV_STATE_DEATH : INV_STATE_READY, 16);
        setHeight(-256);
        setRadius(INV_RING_RADIUS);
        setPage(page);

        if (page == INV_PAGE_USE)
        {
            itemIndex = nextIndex = getItemIndexForSlot(remapHoleToSlot((ItemType)arg));
            setRot(ANGLE_180, itemIndex * ANGLE_360 / itemsCount);
            rot = rotTarget - ANGLE_180;
        }

        soundPlay(SND_INV_SHOW, NULL);

        update(1);
    }

    void close()
    {
        setState(INV_STATE_CLOSING, INV_STATE_NONE, 16);
        setHeight(-1536);
        setRadius(0);
        setRot(ANGLE_180, rot - ANGLE_180);
    }

    StringID getTitleStr()
    {
        StringID title = STR_EMPTY;

        switch (page)
        {
            case INV_PAGE_MAIN:
            {
                title = STR_INV_TITLE_MAIN;
                break;
            }

            case INV_PAGE_USE:
            case INV_PAGE_KEYS:
            {
                title = STR_INV_TITLE_KEYS;
                break;
            }

            case INV_PAGE_OPTIONS:
            {
                title = STR_INV_TITLE_OPTIONS;
                break;
            }
            default: ;
        }
        return title;
    }

    StringID getItemStr()
    {
        const InvItem &item = INV_SLOTS[itemsList[itemIndex]];
        int32 type = item.type;

        #define LVLCHECK(L, T, S) if (gLevelID == L && type == ITEM_INV_##T) return S;

        LVLCHECK(LVL_TR1_2,     KEY_ITEM_1, STR_KEY_SILVER);
        LVLCHECK(LVL_TR1_2,     PUZZLE_1,   STR_PUZZLE_GOLD_IDOL);

        LVLCHECK(LVL_TR1_3A,    PUZZLE_1,   STR_PUZZLE_COG);

        LVLCHECK(LVL_TR1_4,     KEY_ITEM_1, STR_KEY_NEPTUNE);
        LVLCHECK(LVL_TR1_4,     KEY_ITEM_2, STR_KEY_ATLAS);
        LVLCHECK(LVL_TR1_4,     KEY_ITEM_3, STR_KEY_DAMOCLES);
        LVLCHECK(LVL_TR1_4,     KEY_ITEM_4, STR_KEY_THOR);

        LVLCHECK(LVL_TR1_5,     KEY_ITEM_1, STR_KEY_RUSTY);

        LVLCHECK(LVL_TR1_6,     PUZZLE_1,   STR_PUZZLE_GOLD_BAR);

        LVLCHECK(LVL_TR1_7A,    KEY_ITEM_1, STR_KEY_GOLD);
        LVLCHECK(LVL_TR1_7A,    KEY_ITEM_2, STR_KEY_SILVER);
        LVLCHECK(LVL_TR1_7A,    KEY_ITEM_3, STR_KEY_RUSTY);

        LVLCHECK(LVL_TR1_7B,    KEY_ITEM_1, STR_KEY_GOLD);
        LVLCHECK(LVL_TR1_7B,    KEY_ITEM_2, STR_KEY_RUSTY);
        LVLCHECK(LVL_TR1_7B,    KEY_ITEM_3, STR_KEY_RUSTY);

        LVLCHECK(LVL_TR1_8A,    KEY_ITEM_1, STR_KEY_SAPPHIRE);

        LVLCHECK(LVL_TR1_8B,    KEY_ITEM_1, STR_KEY_SAPPHIRE);
        LVLCHECK(LVL_TR1_8B,    PUZZLE_2,   STR_PUZZLE_SCARAB);
        LVLCHECK(LVL_TR1_8B,    PUZZLE_3,   STR_PUZZLE_HORUS);
        LVLCHECK(LVL_TR1_8B,    PUZZLE_4,   STR_PUZZLE_ANKH);
        LVLCHECK(LVL_TR1_8B,    PUZZLE_1,   STR_PUZZLE_HORUS);

        LVLCHECK(LVL_TR1_8C,    KEY_ITEM_1, STR_KEY_GOLD);
        LVLCHECK(LVL_TR1_8C,    PUZZLE_1,   STR_PUZZLE_ANKH);
        LVLCHECK(LVL_TR1_8C,    PUZZLE_2,   STR_PUZZLE_SCARAB);

        LVLCHECK(LVL_TR1_10A,   PUZZLE_1,   STR_PUZZLE_FUSE);
        LVLCHECK(LVL_TR1_10A,   PUZZLE_2,   STR_PUZZLE_PYRAMID);

        LVLCHECK(LVL_TR1_EGYPT, KEY_ITEM_1, STR_KEY_GOLD);
        LVLCHECK(LVL_TR1_CAT,   KEY_ITEM_1, STR_KEY_ORNATE);

        if (state == INV_STATE_SHOW)
        {
            if (type == ITEM_INV_PASSPORT)
            {
                if (passportPage == PASSPORT_PAGE_LOAD_GAME)
                    return STR_LOAD_GAME;
                if (passportPage == PASSPORT_PAGE_SAVE_GAME)
                    return STR_SAVE_GAME;
                if (passportPage == PASSPORT_PAGE_EXIT_TO_TITLE)
                    return STR_EXIT_TO_TITLE;
            }
        }

        return item.str;
    }

    int32 getAnimLength()
    {
        int32 type = INV_SLOTS[itemsList[itemIndex]].type;

        // HACK! override max animation length
        if (type == ITEM_INV_PASSPORT)
        {
            return FRAME_PASSPORT;
        }

        if (type == ITEM_INV_COMPASS)
        {
            return FRAME_COMPASS;
        }

        const Anim &anim = level.anims[level.models[type].animIndex];

        return anim.frameEnd - anim.frameBegin;
    }

    bool animate(int32 frames)
    {
        if (frameIndex == frameTarget)
            return false;

        if (frameIndex < frameTarget)
        {
            frameIndex += frames;
            if (frameIndex >= frameTarget)
            {
                frameIndex = frameTarget;
                updateVisMask();
                return false;
            }
        }

        if (frameIndex > frameTarget)
        {
            frameIndex -= frames;
            if (frameIndex <= frameTarget)
            {
                frameIndex = frameTarget;
                updateVisMask();
                return false;
            }
        }

        updateVisMask();
        return true;
    }

    void updateVisMask()
    {
        #define PM(x) (1 << x)

        if (itemsList[itemIndex] == SLOT_PASSPORT)
        {
            itemVisMask = PM(0) | PM(1) | PM(4);
            if (frameIndex <= 14) {
                itemVisMask |= PM(2) | PM(6);
            } else if (frameIndex > 14 && frameIndex < 19) {
                itemVisMask |= PM(2) | PM(3) | PM(6);
            } else if (frameIndex == 19) {
                itemVisMask |= PM(3) | PM(6);
            } else if (frameIndex > 19 && frameIndex < 24) {
                itemVisMask |= PM(3) | PM(5) | PM(6);
            } else if (frameIndex >= 24 && frameIndex < 29) {
                itemVisMask |= PM(3) | PM(5);
            }
        }
    }

    void onOption()
    {
        if (optionsCount == 0)
            return;

        if (lara->isKeyHit(IN_DOWN))
        {
            for (int32 i = 0; i < optionsCount; i++)
            {
                optionIndex++;

                if (optionIndex >= optionsCount) {
                    optionIndex = 0;
                }

                if ((options[optionIndex].type == OPT_SPACE) || (options[optionIndex].type == OPT_TEXT)) {
                    continue;
                }

                break;
            }
        }

        if (lara->isKeyHit(IN_UP))
        {
            for (int32 i = 0; i < optionsCount; i++)
            {
                optionIndex--;

                if (optionIndex < 0) {
                    optionIndex = optionsCount - 1;
                }

                if ((options[optionIndex].type == OPT_SPACE) || (options[optionIndex].type == OPT_TEXT)) {
                    continue;
                }

                break;
            }
        }

        Option &opt = options[optionIndex];

        switch (opt.type)
        {
            case OPT_BAR:
            {
                if (lara->isKeyHit(IN_LEFT))
                {
                    opt.value -= 16;
                    if (opt.value < 0) {
                        opt.value = 0;
                    }
                }

                if (lara->isKeyHit(IN_RIGHT))
                {
                    opt.value += 16;
                    if (opt.value > 256) {
                        opt.value = 256;
                    }
                }
                break;
            }

            case OPT_SWITCH:
            {
                if (lara->isKeyHit(IN_LEFT) || lara->isKeyHit(IN_RIGHT))
                {
                    opt.value = !opt.value;
                }
                break;
            }

            default: ;
        }
    }

    void onKey()
    {
        if (lara->input & IN_ACTION)
        {
            nextState = INV_STATE_CLOSE;
            useSlot = itemsList[itemIndex];
        }
    }

    void onCompass()
    {
        if (lara->input & IN_ACTION)
        {
            frameTarget = 0;
            nextState = INV_STATE_CLOSE;
        }
    }

    void onPassport()
    {
        if (saveMessage)
        {
            if (lara->isKeyHit(IN_ACTION) || lara->isKeyHit(IN_JUMP))
            {
                frameTarget = 0;
                nextState = INV_STATE_CLOSE;
            }
            return;
        }

        if ((page == INV_PAGE_OPTIONS) || (page == INV_PAGE_DEATH))
        {
            if ((passportPage == PASSPORT_PAGE_LOAD_GAME) && lara->isKeyHit(IN_RIGHT)) {
                passportPage = PASSPORT_PAGE_SAVE_GAME;
                frameTarget += 5;
                initOptions();
                soundPlay(SND_INV_PAGE, NULL);
            } else if ((passportPage == PASSPORT_PAGE_SAVE_GAME) && lara->isKeyHit(IN_RIGHT)) {
                passportPage = PASSPORT_PAGE_EXIT_TO_TITLE;
                frameTarget += 5;
                initOptions();
                soundPlay(SND_INV_PAGE, NULL);
            } else if ((passportPage == PASSPORT_PAGE_EXIT_TO_TITLE) && lara->isKeyHit(IN_LEFT)) {
                passportPage = PASSPORT_PAGE_SAVE_GAME;
                frameTarget -= 5;
                initOptions();
                soundPlay(SND_INV_PAGE, NULL);
            } else if ((passportPage == PASSPORT_PAGE_SAVE_GAME) && lara->isKeyHit(IN_LEFT)) {
                passportPage = PASSPORT_PAGE_LOAD_GAME;
                frameTarget -= 5;
                initOptions();
                soundPlay(SND_INV_PAGE, NULL);
            }
        }

        if (lara->isKeyHit(IN_ACTION))
        {
            Option &opt = options[optionIndex];

            if (passportPage == PASSPORT_PAGE_LOAD_GAME)
            {
                if (opt.type == OPT_SAVE) {
                    gSettings.save_slot = opt.value;
                    nextLevel(LVL_LOAD);
                } else {
                    nextLevel(LevelID(opt.value));
                    gNextLevelSelect = true;
                }
                frameTarget = 0;
                nextState = INV_STATE_CLOSE;
            }
            
            if (passportPage == PASSPORT_PAGE_SAVE_GAME)
            {
                int32 last = gSettings.save_slot;
                gSettings.save_slot = opt.value;

                bool saved = gameSave();

                if (!saved) {
                    gSettings.save_slot = last;
                } else if (last != opt.value) {
                    osSaveSettings();
                }

                saveMessage = true;

                optionsHeight = 4;
                optionsCount = 0;
                OPTION_SPACE();
                if (saved) {
                    OPTION_TEXT(STR_HINT_SAVING_DONE);
                } else {
                    OPTION_TEXT(STR_GBA_SAVE_WARNING_1);
                    OPTION_TEXT(STR_GBA_SAVE_WARNING_2);
                    OPTION_TEXT(STR_GBA_SAVE_WARNING_3);
                }
                OPTION_SPACE();
                OPTION_BTN(STR_OK, 0);
                optionIndex = optionsCount - 1;

                soundPlay(saved ? SND_INV_PAGE : SND_NO, NULL);
            }

            if (passportPage == PASSPORT_PAGE_EXIT_TO_TITLE)
            {
                nextLevel(LVL_TR1_TITLE);
                frameTarget = 0;
                nextState = INV_STATE_CLOSE;
            }
        }
    }

    void onDetail()
    {
        Option &opt = options[optionIndex];
        
        if (optionIndex == OPT_ID_GAMMA)
        {
            int32 gamma = opt.value >> 4;

            if (gSettings.video_gamma != gamma)
            {
                gSettings.video_gamma = gamma;
                palSet(level.palette, gamma << 4, gBrightness);
                osSaveSettings();
            }
        }

        if (optionIndex == OPT_ID_FPS)
        {
            if (gSettings.video_fps != opt.value)
            {
                gSettings.video_fps = opt.value;
                osSaveSettings();
            }
        }

        if (optionIndex == OPT_ID_VSYNC)
        {
            if (gSettings.video_vsync != opt.value)
            {
                gSettings.video_vsync = opt.value;
                osSaveSettings();
            }
        }
    }

    void onSound()
    {
        Option &opt = options[optionIndex];
        
    #ifdef __GNW__
        int32 volume = opt.value >> 4;

        if ((optionIndex == OPT_ID_SFX) && (gSettings.volume_sfx != volume))
        {
            gSettings.volume_sfx = volume;
            gSettings.audio_sfx = (volume > 0);
            soundPlay(SND_INV_PAGE, NULL); // to hear it
            osSaveSettings();
        }

        if ((optionIndex == OPT_ID_MUSIC) && (gSettings.volume_music != volume))
        {
            gSettings.volume_music = volume;
            gSettings.audio_music = (volume > 0);
            osSaveSettings();
        }
    #else
        if ((optionIndex == OPT_ID_SFX) && (gSettings.audio_sfx != opt.value))
        {
            gSettings.audio_sfx = opt.value;
            osSaveSettings();
        }

        if ((optionIndex == OPT_ID_MUSIC) && (gSettings.audio_music != opt.value))
        {
            gSettings.audio_music = opt.value;
            osSaveSettings();
        }
    #endif
    }

    void onControls()
    {
        Option &opt = options[optionIndex];

        if ((optionIndex == OPT_ID_RUMBLE) && (gSettings.controls_vibration != opt.value))
        {
            gSettings.controls_vibration = opt.value;
            osJoyVibrate(0, 0xFF, 0xFF);
            osSaveSettings();
        }

        if ((optionIndex == OPT_ID_SWAP) && (gSettings.controls_swap != opt.value))
        {
            gSettings.controls_swap = opt.value;
            osSaveSettings();
        }
    }

    void onHome()
    {
        if (lara->input & IN_ACTION)
        {
            nextState = INV_STATE_CLOSE;
            useSlot = itemsList[itemIndex];
            nextLevel(LVL_TR1_GYM);
        }
    }

    void onEnd()
    {
        if (lara->isKeyHit(IN_ACTION) || lara->isKeyHit(IN_JUMP) || lara->isKeyHit(IN_SELECT))
        {
            nextLevel(LVL_TR1_TITLE);
            state = INV_STATE_NONE;
        }
    }

    bool onItem()
    {
        onOption();

        if ((lara->input & (IN_JUMP | IN_SELECT)) && (nextState == INV_STATE_NONE))
        {
            frameTarget = 0;
            nextState = INV_STATE_READY;
        }

        InvSlot slot = itemsList[itemIndex];

        switch (slot)
        {
            case SLOT_LEADBAR:
            case SLOT_KEY_ITEM_1:
            case SLOT_KEY_ITEM_2:
            case SLOT_KEY_ITEM_3:
            case SLOT_KEY_ITEM_4:
            case SLOT_PUZZLE_4:
            case SLOT_PUZZLE_3:
            case SLOT_PUZZLE_2:
            case SLOT_PUZZLE_1:
            case SLOT_SCION:
            case SLOT_PISTOLS:
            case SLOT_SHOTGUN:
            case SLOT_MAGNUMS:
            case SLOT_UZIS:
            case SLOT_MEDIKIT_BIG:
            case SLOT_MEDIKIT_SMALL:
                nextState = INV_STATE_CLOSE;
                useSlot = slot;
                break;
            case SLOT_COMPASS:
                onCompass();
                break;
            case SLOT_PASSPORT:
                onPassport();
                break;
            case SLOT_DETAIL:
                onDetail();
                break;
            case SLOT_SOUND:
                onSound();
                break;
            case SLOT_CONTROLS:
                onControls();
                break;
            case SLOT_HOME:
                onHome();
                break;
            default: ;
        }

        return nextState == INV_STATE_NONE;
    }

    void update(int32 frames)
    {
        updateFading(frames);

        if (page == INV_PAGE_END)
        {
            onEnd();
            return;
        }

        if (state != INV_STATE_SHOW)
        {
            rotItem += rotItemInc * frames;
        }

        if (timer > 0)
        {
            timer -= frames;

            height += heightInc * frames;
            radius += radiusInc * frames;
            pitch += pitchInc * frames;
            rot += rotInc * frames;
            selDist += selDistInc * frames;
            selRotPre += selRotPreInc * frames;
            selRotX += selRotXInc * frames;
            selRotY += selRotYInc * frames;

            if (timer <= 0)
            {
                timer = 0;
                state = nextState;
                nextState = INV_STATE_NONE;
                height = heightTarget;
                radius = radiusTarget;
                pitch = pitchTarget;
                rot = rotTarget;
                selDist = selDistTarget;
                selRotPre = selRotPreTarget;
                selRotX = selRotXTarget;
                selRotY = selRotYTarget;

                heightInc = 0;
                radiusInc = 0;
                pitchInc = 0;
                rotInc = 0;
                rotItem = 0;
                rotItemInc = 512;
                selDistInc = 0;
                selRotPreInc = 0;
                selRotXInc = 0;
                selRotYInc = 0;

                itemIndex = nextIndex;
            }
        }

        switch (state)
        {
            case INV_STATE_CLOSE:
            {
                close();
                break;
            }

            case INV_STATE_READY:
            {
                if ((lara->input & IN_LEFT) && (itemsCount > 1))  {
                    soundPlay(SND_INV_SPIN, NULL);
                    nextIndex = itemIndex + 1;
                    if (nextIndex >= itemsCount) {
                        nextIndex -= itemsCount;
                    }
                    setState(INV_STATE_SPIN, INV_STATE_READY, 12);
                    setRot(ANGLE_360 / itemsCount, nextIndex * ANGLE_360 / itemsCount);
                } else if ((lara->input & IN_RIGHT) && (itemsCount > 1)) {
                    soundPlay(SND_INV_SPIN, NULL);
                    nextIndex = itemIndex - 1;
                    if (nextIndex < 0) {
                        nextIndex += itemsCount;
                    }
                    setState(INV_STATE_SPIN, INV_STATE_READY, 12);
                    setRot(-ANGLE_360 / itemsCount, nextIndex * ANGLE_360 / itemsCount);
                } else {
                    if (lara->input & IN_UP) {
                        if (page == INV_PAGE_OPTIONS) {
                            setState(INV_STATE_CLOSING, INV_STATE_PAGE_MAIN, 12);
                            setRadius(0);
                            setRot(ANGLE_180, rot - ANGLE_180);
                            setPitch(ANGLE_45);
                        } else if ((page == INV_PAGE_MAIN) && (numKeys > 0)) {
                            setState(INV_STATE_CLOSING, INV_STATE_PAGE_KEYS, 12);
                            setRadius(0);
                            setRot(ANGLE_180, rot - ANGLE_180);
                            setPitch(ANGLE_45);
                        }
                    } else if (lara->input & IN_DOWN) {
                        if (page == INV_PAGE_KEYS) {
                            setState(INV_STATE_CLOSING, INV_STATE_PAGE_MAIN, 12);
                            setRadius(0);
                            setRot(ANGLE_180, rot - ANGLE_180);
                            setPitch(-ANGLE_45);
                        } else if (page == INV_PAGE_MAIN) {
                            setState(INV_STATE_CLOSING, INV_STATE_PAGE_OPTIONS, 12);
                            setRadius(0);
                            setRot(ANGLE_180, rot - ANGLE_180);
                            setPitch(-ANGLE_45);
                        }
                    } else if ((lara->isKeyHit(IN_SELECT) || lara->isKeyHit(IN_JUMP)) && (page != INV_PAGE_TITLE)) {
                        soundPlay(SND_INV_HIDE, NULL);
                        useSlot = SLOT_MAX;
                        close();
                    } else if (lara->input & IN_ACTION) {
                        soundPlay(INV_SLOTS[itemsList[itemIndex]].snd, NULL);
                        setState(INV_STATE_SELECT, INV_STATE_SHOW, 8);
                        setSelection(true);
                        initOptions();
                    }
                }

                break;
            }

            case INV_STATE_DEATH:
            {
                soundPlay(INV_SLOTS[itemsList[itemIndex]].snd, NULL);
                setState(INV_STATE_SELECT, INV_STATE_SHOW, 8);
                setSelection(true);
                initOptions();
                break;
            }

            case INV_STATE_SHOW:
            {
                rotItem = 0;

                if (animate(frames))
                    break;

                if (!onItem() && (frameIndex == frameTarget))
                {
                    setState(INV_STATE_DESELECT, nextState, 8);
                    setSelection(false);
                    break;
                }

                break;
            }

            case INV_STATE_PAGE_MAIN:
            {
                pitch = -pitch;
                setState(INV_STATE_OPENING, INV_STATE_READY, 12);
                setRadius(INV_RING_RADIUS);
                setPitch(0);
                setPage(INV_PAGE_MAIN);
                break;
            }

            case INV_STATE_PAGE_KEYS:
            {
                pitch = -pitch;
                setState(INV_STATE_OPENING, INV_STATE_READY, 12);
                setRadius(INV_RING_RADIUS);
                setPitch(0);
                setPage(INV_PAGE_KEYS);
                break;
            }

            case INV_STATE_PAGE_OPTIONS:
            {
                pitch = -pitch;
                setState(INV_STATE_OPENING, INV_STATE_READY, 12);
                setRadius(INV_RING_RADIUS);
                setPitch(0);
                setPage(INV_PAGE_OPTIONS);
                break;
            }

            default: ;
        }
    }

    void readSaves()
    {
        for (int32 i = 0; i < SAVE_SLOTS; i++)
        {
            if (!osGetSaveInfo(i, saves[i])) {
                saves[i].level = -1;
            }
        }
    }

    // 1 Caves
    void drawSave(int32 slot, int32 y)
    {
        const SaveInfo &save = saves[slot];
        char buf[32];
        int32 x = (FRAME_WIDTH - optionsWidth) / 2 + 6;

        int2str(slot + 1, buf);
        drawText(x, y, buf, TEXT_ALIGN_LEFT);
        x += 12;

        if (save.level < 0)
        {
            drawText(x, y, STR[STR_EMPTY_SLOT], TEXT_ALIGN_LEFT);
            return;
        }

        int32 title = gLevelInfo[save.level].title;
        const char* str = STR[(title == STR_EMPTY) ? STR_CURRENT_POSITION : title];
        drawText(x, y, str, TEXT_ALIGN_LEFT);
    }

    // the time played in the level, small
    void drawSaveTime(int32 slot, int32 y)
    {
        const SaveInfo &save = saves[slot];

        if (save.level < 0 || save.time == 0) // empty, or of a version that did not count it
            return;

        char buf[32];
        time2str(save.time, buf);

        for (char* ptr = buf; *ptr; ptr++) {
            if (*ptr != ':') {
                *ptr -= 47; // small digits
            }
        }

        drawText(0, y, buf, TEXT_ALIGN_CENTER);
    }

    void initOptions()
    {
        optionsCount = 0;
        optionIndex = 0;
        optionsWidth = 216;
        optionsHeight = 4;
        saveMessage = false;

        InvSlot slot = itemsList[itemIndex];

        switch (slot)
        {
            case SLOT_PASSPORT:
            {
                if (passportPage == PASSPORT_PAGE_LOAD_GAME)
                {
#if defined(__GNW__)
                    /* Full campaign + Unfinished Business (skip cuts / title / gym). */
                    for (int32 id = (int32)LVL_TR1_1; id <= (int32)LVL_TR1_END2; id++)
                    {
                        if (id == (int32)LVL_TR1_CUT_1 || id == (int32)LVL_TR1_CUT_2 ||
                            id == (int32)LVL_TR1_CUT_3 || id == (int32)LVL_TR1_CUT_4)
                            continue;
                        if (!gLevelInfo[id].data)
                            continue;
                        OPTION_BTN(gLevelInfo[id].title, id);
                    }
#else
                    /* Upstream GBA demo ships LEVEL1/LEVEL2 only. */
                    OPTION_BTN(STR_TR1_LEVEL1, LVL_TR1_1);
                    OPTION_BTN(STR_TR1_LEVEL2, LVL_TR1_2);
#endif
                    readSaves();

                    bool space = false;
                    int32 last = -1;

                    for (int32 i = 0; i < SAVE_SLOTS; i++)
                    {
                        if (saves[i].level < 0)
                            continue;

                        if (!space) {
                            OPTION_SPACE();
                            space = true;
                        }

                        OPTION_SAVE(i);

                        if (last != gSettings.save_slot) { // that one, or any other
                            last = i;
                            optionIndex = optionsCount - 1;
                        }
                    }
                }

                if (passportPage == PASSPORT_PAGE_SAVE_GAME)
                {
                    readSaves();

                    for (int32 i = 0; i < SAVE_SLOTS; i++)
                    {
                        OPTION_SAVE(i);
                    }

                    optionIndex = gSettings.save_slot;
                }
                break;
            }
            case SLOT_DETAIL:
            {
                OPTION_BAR(STR_OPT_DETAIL_GAMMA, gSettings.video_gamma << 4);
                OPTION_SWITCH(STR_OPT_DETAIL_FPS, gSettings.video_fps);
                OPTION_SWITCH(STR_OPT_DETAIL_VSYNC, gSettings.video_vsync);
                break;
            }
            case SLOT_SOUND:
            {
            #ifdef __GNW__
                OPTION_BAR(STR_OPT_SOUND_SFX, gSettings.audio_sfx ? (gSettings.volume_sfx << 4) : 0);
                OPTION_BAR(STR_OPT_SOUND_MUSIC, gSettings.audio_music ? (gSettings.volume_music << 4) : 0);
            #else
                OPTION_SWITCH(STR_OPT_SOUND_SFX, gSettings.audio_sfx);
                OPTION_SWITCH(STR_OPT_SOUND_MUSIC, gSettings.audio_music);
            #endif
                break;
            }
            case SLOT_CONTROLS:
            {
                OPTION_SWITCH(STR_OPT_CONTROLS_VIBRATION, gSettings.controls_vibration);
                OPTION_SWITCH(STR_OPT_CONTROLS_SWAP, gSettings.controls_swap);
            /*
                OPTION_SPACE();
                OPTION_CTRL(STR_CTRL_RUN, 0);
                OPTION_CTRL(STR_CTRL_BACK, 0);
                OPTION_CTRL(STR_CTRL_RIGHT, 0);
                OPTION_CTRL(STR_CTRL_LEFT, 0);
                OPTION_CTRL(STR_CTRL_WALK, 0);
                OPTION_CTRL(STR_CTRL_JUMP, 0);
                OPTION_CTRL(STR_CTRL_ACTION, 0);
                OPTION_CTRL(STR_CTRL_WEAPON, 0);
                OPTION_CTRL(STR_CTRL_LOOK, 0);
                OPTION_CTRL(STR_CTRL_ROLL, 0);
                OPTION_CTRL(STR_CTRL_INVENTORY, 0);
                OPTION_CTRL(STR_CTRL_PAUSE, 0);
            */
                break;
            }
            default: ;
        }
    }

    void drawOptions()
    {
        if (state != INV_STATE_SHOW)
            return;

        if (optionsCount == 0)
            return;

        int32 maxRows = (FRAME_HEIGHT - 28) / 18;
        if (maxRows < 1)
            maxRows = 1;

        int32 first = 0;
        int32 visible = optionsCount;
        if (optionsCount > maxRows) {
            visible = maxRows;
            first = optionIndex - maxRows / 2;
            if (first < 0)
                first = 0;
            if (first > optionsCount - maxRows)
                first = optionsCount - maxRows;
        }

        int32 w = optionsWidth;
        int32 h = visible * 18 + 4;
        int32 y = (FRAME_HEIGHT - h) / 2 - 12;
        int32 bottom = y + h;

        renderFill((FRAME_WIDTH - w) / 2 + 1, y + 1, w - 2, h - 2, 25, 2);
        renderBorder((FRAME_WIDTH - w) / 2, y, w, h, 14, 10, 2);

        w -= 4;
        h = 18;
        y += 2;

        for (int32 i = first; i < first + visible; i++)
        {
            const Option &opt = options[i];

            if (optionIndex == i) {
                renderBorder((FRAME_WIDTH - w) / 2, y, w, h, 15, 15, 1);
            }

            switch (opt.type)
            {
                case OPT_SPACE:
                {
                    y -= 10;
                    break;
                }

                case OPT_BUTTON:
                {
                    drawText(0, y + 16, STR[opt.str], TEXT_ALIGN_CENTER);
                    break;
                }

                case OPT_BAR:
                {
                    renderBar(FRAME_WIDTH / 2, y + 6, 80, opt.value, BAR_OPTION);
                    drawText(-FRAME_WIDTH / 2 - 8, y + 16, STR[opt.str], TEXT_ALIGN_RIGHT);
                    break;
                }

                case OPT_SWITCH:
                {
                    drawText(-FRAME_WIDTH / 2 - 8, y + 16, STR[opt.str], TEXT_ALIGN_RIGHT);
                    drawText(44, y + 16, STR[opt.value ? STR_ON : STR_OFF], TEXT_ALIGN_CENTER);
                    break;
                }

                case OPT_VALUE:
                {
                    break;
                }

                case OPT_TEXT:
                {
                    drawText(0, y + 16, STR[opt.str], TEXT_ALIGN_CENTER);
                    break;
                }

                case OPT_SAVE:
                {
                    drawSave(opt.value, y + 16);
                    break;
                }
            }

            y += 18;
        }

        if (options[optionIndex].type == OPT_SAVE) {
            drawSaveTime(options[optionIndex].value, bottom + 12);
        }
    }

    void drawSlot(InvSlot slot)
    {
        int32 type = INV_SLOTS[slot].type;

        bool current = itemsList[itemIndex] == slot;
        bool selected = current && ((state == INV_STATE_SHOW) || (frameTarget != frameIndex));

        if ((type == ITEM_INV_PASSPORT) && !selected) {
            type = ITEM_INV_PASSPORT_CLOSED;
        }

        ItemObj item;
        memset(&item, 0, sizeof(item));
        item.type        = type;
        item.intensity   = 255;
        item.visibleMask = itemVisMask;
        item.animIndex   = level.models[type].animIndex;
        item.frameIndex  = level.anims[item.animIndex].frameBegin + (selected ? frameIndex : 0);

        const AnimFrame *frameA, *frameB;
    
        int32 frameRate;
        int32 frameDelta = item.getFrames(frameA, frameB, frameRate);

        calcLightingStatic(255 << 5);
        drawNodesLerp(&item, frameA, frameB, frameDelta, frameRate);

        int32 count = counts[slot];

        if (isWeapon(slot)) { // the shots that are left
            count = (slot == SLOT_PISTOLS) ? 0 : counts[slot + 1];
        } else if (ammoPerItem(slot)) {
            count /= ammoPerItem(slot);
        }

        if ((state == INV_STATE_READY) && current && ((count > 1) || (isWeapon(slot) && slot != SLOT_PISTOLS)))
        {
            char buf[32];
            int2str(count, buf);

            // convert ASCII to small digits (TR glyph)
            char* ptr = buf;
            while (*ptr)
            {
                *ptr -= 47;
                ptr++;
            }

            drawText(FRAME_WIDTH / 2 + 32, FRAME_HEIGHT - 32, buf, TEXT_ALIGN_LEFT);

            if (slot == SLOT_MEDIKIT_SMALL || slot == SLOT_MEDIKIT_BIG)
            {
                int32 v = (lara->health << 8) / LARA_MAX_HEALTH;
                renderBar((FRAME_WIDTH - 104) / 2, 24, 100, v, BAR_HEALTH);
            }
        }
    }

    void drawPage()
    {
        int16 angleX, angleY;

        anglesFromVector(0, -(height + INV_CAMERA_Y), -INV_CAMERA_Z, angleX, angleY);

        vec3i pos = _vec3i(0, height, radius + INV_CAMERA_Z);

        matrixSetView(pos, angleX + pitch, angleY);
        matrixTranslateAbs(0, 0, 0);

        for (int32 i = itemsCount - 1; i >= 0; i--)
        {
            matrixPush();
            matrixRotateY(i * ANGLE_360 / itemsCount - rot - ANGLE_90);
            matrixTranslateRel(radius, 0, 0);
            matrixRotateYXZ(0, ANGLE_90, 0);

            if (itemIndex == i)
            {
                matrixRotateX(selRotPre);
                matrixTranslateRel(0, 0, selDist);
                matrixRotateYXZ(-selRotX, -selRotY, 0);
                matrixRotateY(rotItem);
            }

            drawSlot(itemsList[i]);

            matrixPop();
        }

        if (frameIndex == frameTarget) {
            drawOptions();
        }
    }

    void drawEndPage()
    {
        int32 y = 48;
        for (int32 i = 0; i <= STR_ALPHA_END_6 - STR_ALPHA_END_1; i++)
        {
            drawText(0, y, STR[STR_ALPHA_END_1 + i], TEXT_ALIGN_CENTER);
            y += 16;
        }
    }

    void draw()
    {
        //clear();
        ASSERT(background);
        renderBackground(background);

        if (page == INV_PAGE_END)
        {
            drawEndPage();
            return;
        }

        drawPage();

        if (state == INV_STATE_READY    ||
            state == INV_STATE_SPIN     ||
            state == INV_STATE_SELECT   ||
            state == INV_STATE_DESELECT ||
            state == INV_STATE_SHOW)
        {
            if (state != INV_STATE_SHOW   &&
                state != INV_STATE_SELECT &&
                state != INV_STATE_DESELECT)
            {
                drawText(0, 20, STR[getTitleStr()], TEXT_ALIGN_CENTER);

                if ((page == INV_PAGE_OPTIONS) || (page == INV_PAGE_MAIN && numKeys))
                {
                    drawText(4, 4 + 16, "[", TEXT_ALIGN_LEFT);
                    drawText(-6, 4 + 16, "[", TEXT_ALIGN_RIGHT);
                }

                if (page == INV_PAGE_MAIN || page == INV_PAGE_KEYS)
                {
                    drawText(4, FRAME_HEIGHT - 5, "]", TEXT_ALIGN_LEFT);
                    drawText(-6, FRAME_HEIGHT - 5, "]", TEXT_ALIGN_RIGHT);
                }
            }

            if ((frameIndex == frameTarget) && (state != INV_STATE_SPIN))
            {
                const char* str = STR[getItemStr()];

                drawText(0, FRAME_HEIGHT - 8, str, TEXT_ALIGN_CENTER);

                if ((state == INV_STATE_SHOW) && (itemsList[itemIndex] == SLOT_PASSPORT))
                {
                    if (!saveMessage && ((page == INV_PAGE_OPTIONS) || (page == INV_PAGE_DEATH)))
                    {
                        int32 len = getTextWidth(str);
                        if ((passportPage == PASSPORT_PAGE_LOAD_GAME) || (passportPage == PASSPORT_PAGE_SAVE_GAME)) {
                            drawText((FRAME_WIDTH + len) / 2 + 4, FRAME_HEIGHT - 8, "$\x6D", TEXT_ALIGN_LEFT);
                        }
                        if ((passportPage == PASSPORT_PAGE_SAVE_GAME) || (passportPage == PASSPORT_PAGE_EXIT_TO_TITLE)) {
                            drawText((FRAME_WIDTH - len) / 2 - 18, FRAME_HEIGHT - 8, "$\x6C", TEXT_ALIGN_LEFT);
                        }
                    }
                }
            }

        }
    }
};

EWRAM_DATA Inventory inventory;

ItemType remapDrop(ItemType type)
{
    return inventory.remapPickup(type);
}

int32 getWeaponAmmo(int32 weapon)
{
    return inventory.getAmmo(weapon);
}

#endif
