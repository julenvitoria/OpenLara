#ifndef H_OBJECT
#define H_OBJECT

#include "item.h"
#include "lara.h"
#include "inventory.h"

vec3i getBlockOffset(int16 angleY, int32 offset)
{
    if (angleY == ANGLE_0)
        return _vec3i(0, 0, -offset);
    if (angleY == ANGLE_180)
        return _vec3i(0, 0, offset);
    if (angleY == ANGLE_90)
        return _vec3i(-offset, 0, 0);
    return _vec3i(offset, 0, 0);
}

struct Limit
{
    AABBs box;
    vec3s angle;
};

// armcpp won't initialize structs

const int16 LIMIT_SWITCH[] = {
    -200, 200, 0, 0, 312, 512,
    ANGLE(10), ANGLE(30), ANGLE(10)
};

const int16 LIMIT_SWITCH_UW[] = {
    -1024, 1024, -1024, 1024, -1024, 1024,
    ANGLE(80), ANGLE(80), ANGLE(80)
};

const int16 LIMIT_BLOCK[] = {
    -300, 300, 0, 0, -692, -512,
    ANGLE(10), ANGLE(30), ANGLE(10)
};

const int16 LIMIT_PICKUP[] = {
    -256, 256, -100, 100, -256, 100,
    ANGLE(10), 0, 0
};

const int16 LIMIT_PICKUP_UW[] = {
    -512, 512, -512, 512, -512, 512,
    ANGLE(45), ANGLE(45), ANGLE(45)
};

const int16 LIMIT_SCION[] = {
    -256, 256, 540, 740, -350, -200,
    ANGLE(10), 0, 0
};

const int16 LIMIT_SCION_HOLDER[] = {
    -256, 256, 206, 306, -862, -200,
    ANGLE(10), 0, 0
};

const int16 LIMIT_HOLE[] = {
    -200, 200, 0, 0, 312, 512,
    ANGLE(10), ANGLE(30), ANGLE(10)
};


struct Object : ItemObj
{
    Object(Room* room) : ItemObj(room) {}

    virtual void update()
    {
        animProcess();
    }

    bool isActive()
    {
        if (((flags & ITEM_FLAG_MASK) != ITEM_FLAG_MASK) || (timer == -1))
            return (flags & ITEM_FLAG_REVERSE) != 0;

        if (timer == 0)
            return (flags & ITEM_FLAG_REVERSE) == 0;

        timer--;

        if (timer == 0)
            timer = -1;

        return (flags & ITEM_FLAG_REVERSE) == 0;
    }

    bool checkLimit(Lara* lara, const int16* limitData)
    {
        Limit* limit = (Limit*)limitData;

        int16 ax = abs(lara->angle.x - angle.x);
        int16 ay = abs(lara->angle.y - angle.y);
        int16 az = abs(lara->angle.z - angle.z);

        if (ax > limit->angle.x || ay > limit->angle.y || az > limit->angle.z)
            return false;

        vec3i d = lara->pos - pos;

        matrixSetIdentity();
        matrixRotateZ(-angle.z);
        matrixRotateX(-angle.x);
        matrixRotateY(-angle.y);

        const Matrix &m = matrixGet();

        vec3i p;
        p.x = DP33(m.e00, m.e01, m.e02, d.x, d.y, d.z) >> FIXED_SHIFT;
        p.y = DP33(m.e10, m.e11, m.e12, d.x, d.y, d.z) >> FIXED_SHIFT;
        p.z = DP33(m.e20, m.e21, m.e22, d.x, d.y, d.z) >> FIXED_SHIFT;

        return boxContains(limit->box, p);
    }

    void collideDefault(Lara* lara, CollisionInfo* cinfo)
    {
        if (!updateHitMask(lara, cinfo))
            return;

        if (!cinfo->enemyPush)
            return;

        collidePush(lara, cinfo, false);
    }
};


struct SpriteEffect : ItemObj
{
    SpriteEffect(Room* room) : ItemObj(room)
    {
        tick = 0;
        timer = 0;
        hSpeed = 0;
        frameIndex = 0;
        activate();
    }

    virtual void update()
    {
        tick++;
        if (tick >= timer)
        {
            tick = 0;

            if (flags & ITEM_FLAG_ANIMATED)
            {
                frameIndex++;
                if (frameIndex >= -level.models[type].count)
                {
                    remove();
                    return;
                }
            } else {
                remove();
                return;
            }
        }

        if (hSpeed)
        {
            int32 s, c;
            sincos(angle.y, s, c);
            pos.x += s * hSpeed >> FIXED_SHIFT;
            pos.z += c * hSpeed >> FIXED_SHIFT;
        }
    }
};


struct Bubble : ItemObj
{
    Bubble(Room* room) : ItemObj(room)
    {
        soundPlay(SND_BUBBLE, &pos);
        frameIndex = rand_draw() % (-level.models[type].count);
        vSpeed = -(10 + (rand_draw() % 6));
        angle = _vec3s(0, 0, ANGLE_90);
        activate();

        roomFloor = getWaterLevel();
    }

    virtual void update()
    {
        pos.y += vSpeed;
        if (roomFloor > pos.y)
        {
            remove();
            return;
        }

        angle.x += ANGLE(9);
        angle.z += ANGLE(13);

        int32 dx = sin(angle.x);
        int32 dz = sin(angle.z);

        pos.x += dx * 11 >> FIXED_SHIFT;
        pos.z += dz * 8 >> FIXED_SHIFT;

        Room* nextRoom = room->getRoom(pos.x, pos.y, pos.z);
        if (nextRoom != room)
        {
            room->remove(this);
            nextRoom->add(this);
        }
    }
};


struct ViewTarget : Object
{
    ViewTarget(Room* room) : Object(room) {}

    virtual void draw() {}
};


struct Waterfall : Object
{
    Waterfall(Room* room) : Object(room) {}

    virtual void draw() {}
};


struct LavaEmitter : Object
{
    LavaEmitter(Room* room) : Object(room) {}

    virtual void draw() {}
};


struct Door : Object
{
    enum {
        STATE_CLOSE,
        STATE_OPEN
    };

    Door(Room* room) : Object(room)
    {
        flags |= ITEM_FLAG_COLLISION;
        action(true);
    }

    virtual void update()
    {
        if (isActive()) {
            if (state == STATE_CLOSE) {
                goalState = STATE_OPEN;
            } else {
                action(false);
            }
        } else {
            if (state == STATE_OPEN) {
                goalState = STATE_CLOSE;
            } else {
                action(true);
            }
        }

        animProcess();
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        // TODO door collision
    }

    void action(bool close)
    {
        vec3i nextPos = getBlockOffset(angle.y, 1);
        nextPos.x = pos.x + (nextPos.x << 10);
        nextPos.z = pos.z + (nextPos.z << 10);

        // use the sector behind the door
        setDoorState(close, false, room, nextPos.x, nextPos.z);

        // keep the same state for the other version of the room
        Room* alternate = room->getAlternate();
        if (alternate) {
            setDoorState(close, false, alternate, nextPos.x, nextPos.z);
        }
    }

    void setDoorState(bool close, bool behind, Room* room, int32 x, int32 z)
    {
        room->modify(); // make room->sectors dynamic (non ROM)

        Sector* sector = (Sector*)room->getSector(x, z); // now we can modify room sectors

        Room* nextRoom;

        if (close) {
            nextRoom = sector->getNextRoom();

            sector->floorIndex = 0;
            sector->boxIndex   = NO_BOX;
            sector->roomBelow  = NO_ROOM;
            sector->floor      = NO_FLOOR;
            sector->roomAbove  = NO_ROOM;
            sector->ceiling    = NO_FLOOR;
        } else {
            *sector = room->data.sectors[sector - room->sectors];

            nextRoom = sector->getNextRoom();
        }

        // TODO modify level.boxes

        if (!behind && nextRoom) {
            setDoorState(close, true, nextRoom, pos.x, pos.z); // use sector from item pos

            nextRoom = nextRoom->getAlternate();
            if (nextRoom) {
                setDoorState(close, true, nextRoom, pos.x, pos.z);
            }
        }
    }
};


struct TrapDoor : Object
{
    enum {
        STATE_CLOSE,
        STATE_OPEN
    };

    TrapDoor(Room* room) : Object(room) {}

    virtual void update()
    {
        if (isActive()) {
            if (state == STATE_CLOSE) {
                goalState = STATE_OPEN;
            }
        } else {
            if (state == STATE_OPEN) {
                goalState = STATE_CLOSE;
            }
        }

        animProcess();
    }
};


struct Gears : Object
{
    enum {
        STATE_STATIC,
        STATE_ROTATE
    };

    Gears(Room* room) : Object(room) {}

    virtual void update()
    {
        goalState = isActive() ? STATE_ROTATE : STATE_STATIC;
        animProcess();
    }
};


struct CinematicObject : Object
{
    CinematicObject(Room* room) : Object(room)
    {
        angle.y = 0;

        if (type == ITEM_CUT_1)
        {
            gCinematicCamera.view.pos = pos;
            gCinematicCamera.view.room = room;
        }

        flags |= ITEM_FLAG_SHADOW;

        activate();
    }

    virtual void update()
    {
        if (type == ITEM_CUT_1 || type == ITEM_CUT_2 || type == ITEM_CUT_3)
        {
            pos = playersExtra[0].camera.view.pos;
            angle.y = playersExtra[0].camera.targetAngle.y;
        }
        animProcess();
    }
};


struct Crystal : Object
{
    Crystal(Room* room) : Object(room)
    {
        flags &= ~ITEM_FLAG_STATUS;
        flags |= ITEM_FLAG_STATUS_INVISIBLE; // disable crystals for now
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        // TODO
    }
};


struct Switch : Object
{
    enum {
        STATE_UP,
        STATE_DOWN
    };

    Switch(Room* room) : Object(room) {}

    virtual void update()
    {
        flags |= ITEM_FLAG_MASK;
        if (!isActive())
        {
            goalState = STATE_DOWN;
            timer = 0;
        }
        Object::update();
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (!(lara->input & IN_ACTION))
            return;

        if (lara->state != Lara::STATE_STOP)
            return;

        if (flags & ITEM_FLAG_STATUS)
            return;

        if (!checkLimit(lara, LIMIT_SWITCH))
            return;

        lara->angle.y = angle.y;

        ASSERT(state == STATE_DOWN || state == STATE_UP);

        bool isDown = (state == STATE_DOWN);

        goalState = isDown ? STATE_UP : STATE_DOWN;
        lara->animSkip(isDown ? Lara::STATE_SWITCH_DOWN : Lara::STATE_SWITCH_UP, Lara::STATE_STOP, true);
        activate();
        flags &= ~ITEM_FLAG_STATUS;
        flags |= ITEM_FLAG_STATUS_ACTIVE;
        lara->extraL->weaponState = WEAPON_STATE_BUSY;
    }

    bool use(int32 t)
    {
        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            flags &= ~ITEM_FLAG_STATUS;

            if (t > 0 && state == Switch::STATE_UP)
            {
                if (t != 1) {
                    t *= 30;
                }
                timer = t;
                flags |= ITEM_FLAG_STATUS_ACTIVE;
            } else {
                deactivate();
            }
            return true;
        }

        return false;
    }
};


struct SwitchWater : Switch
{
    SwitchWater(Room* room) : Switch(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (!(lara->input & IN_ACTION))
            return;

        if (lara->state != Lara::STATE_UW_TREAD)
            return;

        if (flags & ITEM_FLAG_STATUS) // moving or with the timer on
            return;

        if (!checkLimit(lara, LIMIT_SWITCH_UW))
            return;

        if (!lara->moveTo(_vec3i(0, 0, 108), this, true))
            return;

        lara->vSpeed = 0; // underwater speed
        goalState = (state == STATE_UP) ? STATE_DOWN : STATE_UP;

        lara->animSkip(Lara::STATE_SWITCH_DOWN, Lara::STATE_UW_TREAD, true);
        activate();
        flags &= ~ITEM_FLAG_STATUS;
        flags |= ITEM_FLAG_STATUS_ACTIVE;

        //TODO TR2+
        //lara->weaponState = WEAPON_STATE_BUSY;
    }
};


struct Key : Object
{
    Key(Room* room) : Object(room) {}

    bool use(ItemObj* lara)
    {
        if (((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_ACTIVE) && (lara->extraL->weaponState == WEAPON_STATE_FREE)) // TODO check weapons
        {
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INACTIVE;
            return true;
        }
        return false;
    }
};


struct Pickup : Object
{
    Pickup(Room* room) : Object(room)
    {
        frameIndex = 0;
    }

    virtual void update()
    {
        if (level.models[type].count > 0) { // most of them are sprites
            animProcess();
        }
    }

    bool use()
    {
        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INVISIBLE)
        {
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INACTIVE;
            return true;
        }
        return false;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        angle.y = lara->angle.y;
        angle.z = 0;

        if (lara->waterState == WATER_STATE_ABOVE || lara->waterState == WATER_STATE_WADE)
        {
            angle.x = 0;

            if (!checkLimit(lara, LIMIT_PICKUP))
                return;

            if (lara->state == Lara::STATE_PICKUP)
            {
                if (!lara->animIsEnd(23))
                    return;

                lara->take((ItemType)type);
                gSaveGame.pickups++;
                room->remove(this);
                flags &= ~ITEM_FLAG_STATUS;
                flags |= ITEM_FLAG_STATUS_INVISIBLE;
            }
            else if (lara->state == Lara::STATE_STOP)
            {
                if (lara->extraL->weaponState != WEAPON_STATE_FREE)
                    return;

                if (!(lara->input & IN_ACTION))
                    return;

                if (!lara->moveTo(_vec3i(0, 0, -100), this, false))
                    return;

                lara->animSkip(Lara::STATE_PICKUP, Lara::STATE_STOP);
                lara->extraL->weaponState = WEAPON_STATE_BUSY;
            }
        }

        if (lara->waterState == WATER_STATE_UNDER)
        {
            angle.x = ANGLE(-25);

            if (!checkLimit(lara, LIMIT_PICKUP_UW))
                return;

            if (lara->state == Lara::STATE_PICKUP)
            {
                if (!lara->animIsEnd(14))
                    return;

                lara->take((ItemType)type);
                gSaveGame.pickups++;
                room->remove(this);
                flags &= ~ITEM_FLAG_STATUS;
                flags |= ITEM_FLAG_STATUS_INVISIBLE;
            }
            else if (lara->state == Lara::STATE_UW_TREAD)
            {
                // TODO TR2+
                //if (lara->weaponState != WEAPON_STATE_FREE)
                //    return;

                if (!(lara->input & IN_ACTION))
                    return;

                if (!lara->moveTo(_vec3i(0, -200, -350), this, true))
                    return;

                lara->animSkip(Lara::STATE_PICKUP, Lara::STATE_UW_TREAD);

                // TODO TR2+
                //lara->weaponState = WEAPON_STATE_BUSY; // TODO check CMD_EMPTY event
            }
        }
    }
};


bool useSwitch(ItemObj* item, int32 timer)
{
    return ((Switch*)item)->use(timer);
}

bool useKey(ItemObj* item, ItemObj* lara)
{
    return ((Key*)item)->use(lara);
}

bool usePickup(ItemObj* item)
{
    return ((Pickup*)item)->use();
}

struct Hole : Object // parent class for KeyHole and PuzzleHole
{
    Hole(Room* room) : Object(room) {}

    void apply(int32 offset, Lara* lara, Lara::State stateUse)
    {
        if (lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (flags & ITEM_FLAG_STATUS)
            return;

        if (lara->state != Lara::STATE_STOP || lara->animIndex != Lara::ANIM_STAND_NORMAL)
            return;

        if (!(lara->input & IN_ACTION) && (inventory.useSlot == SLOT_MAX))
            return;

        if (!checkLimit(lara, LIMIT_HOLE))
            return;

        if (inventory.useSlot == SLOT_MAX)
        {
            if (inventory.numKeys > 0) {
                inventory.open(lara, INV_PAGE_USE, type);
                return;
            }
        } else {
            if (inventory.applyItem(this))
            {
                lara->moveTo(_vec3i(0, 0, offset), this, false);
                lara->animSkip(stateUse, Lara::STATE_STOP);
                lara->extraL->weaponState = WEAPON_STATE_BUSY;
                flags &= ~ITEM_FLAG_STATUS;
                flags |= ITEM_FLAG_STATUS_ACTIVE;
                return;
            }
            inventory.useSlot = SLOT_MAX;
        }
        soundPlay(SND_NO, &lara->pos);
    }
};


struct KeyHole : Hole
{
    KeyHole(Room* room) : Hole(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        apply(362, lara, Lara::STATE_USE_KEY);
    }
};


struct PuzzleHole : Hole
{
    PuzzleHole(Room* room) : Hole(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (lara->state == Lara::STATE_USE_PUZZLE)
        {
            if (!checkLimit(lara, LIMIT_HOLE))
                return;

            if (!lara->animIsEnd(28))
                return;

            switch (type) {
                case ITEM_PUZZLEHOLE_1 : type = ITEM_PUZZLEHOLE_DONE_1; break;
                case ITEM_PUZZLEHOLE_2 : type = ITEM_PUZZLEHOLE_DONE_2; break;
                case ITEM_PUZZLEHOLE_3 : type = ITEM_PUZZLEHOLE_DONE_3; break;
                case ITEM_PUZZLEHOLE_4 : type = ITEM_PUZZLEHOLE_DONE_4; break;
            }

            return;
        }

        apply(327, lara, Lara::STATE_USE_PUZZLE);
    }
};


struct MidasHand : Object
{
    MidasHand(Room* room) : Object(room)
    {
        activate();
    }

    void applyLeadBar(Lara* lara)
    {
        if (lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (inventory.counts[SLOT_LEADBAR] <= 0)
            return;

        lara->angle.y = ANGLE_90;
        lara->pos.x = pos.x - 612;

        inventory.remove(SLOT_LEADBAR, 1);
        inventory.add(ITEM_PUZZLE_1);
        inventory.useSlot = SLOT_MAX;

        lara->meshSwap(ITEM_LARA_SPEC, 0xFFFFFFFF);
        lara->animSet(level.models[ITEM_LARA_SPEC].animIndex, true);
        lara->extraL->weaponState = WEAPON_STATE_BUSY;
    }

    void applyGoldDeath(Lara* lara)
    {
        if (lara->state == Lara::STATE_USE_MIDAS ||
            lara->state == Lara::STATE_DEATH_MIDAS)
            return;

        lara->health = 0;
        lara->flags &= ~ITEM_FLAG_GRAVITY;
        lara->meshSwap(ITEM_LARA_SPEC, 0xFFFFFFFF);
        lara->animSet(level.models[ITEM_LARA_SPEC].animIndex + 1, true);
        lara->extraL->weaponState = WEAPON_STATE_BUSY;
    }

    virtual void update()
    {
        Object::update();

        Lara* lara = getLara(pos);
        if (!lara || lara->health <= 0)
            return;

        if (lara->waterState != WATER_STATE_ABOVE)
            return;

        if (lara->room != room)
            return;

        vec3i d = lara->pos - pos;
        d.x = abs(d.x);
        d.z = abs(d.z);

        if (d.x < 512 && d.z < 512)
        {
            applyGoldDeath(lara);
            return;
        }

        bool interaction = (d.x < 700 && d.z < 700) &&
                           (lara->state == Lara::STATE_STOP);

        if (!interaction)
            return;

        if (inventory.useSlot == SLOT_LEADBAR)
        {
            applyLeadBar(lara);
            return;
        }

        if (lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (lara->isKeyHit(IN_ACTION) && inventory.useSlot == SLOT_MAX)
        {
            if (inventory.counts[SLOT_LEADBAR] > 0)
            {
                inventory.open(lara, INV_PAGE_KEYS);
                inventory.itemIndex = inventory.nextIndex =
                    inventory.getItemIndexForSlot(SLOT_LEADBAR);
                inventory.setRot(ANGLE_180,
                    inventory.itemIndex * ANGLE_360 / inventory.itemsCount);
                inventory.rot = inventory.rotTarget - ANGLE_180;
            }
            else
            {
                soundPlay(SND_NO, &lara->pos);
            }
        }
    }
};


struct TrapFloor : Object
{
    enum {
        STATE_STATIC,
        STATE_SHAKE,
        STATE_FALL,
        STATE_DOWN
    };

    TrapFloor(Room* room) : Object(room) {}

    virtual void update()
    {
        switch (state)
        {
            case STATE_STATIC:
                if (getLara(pos)->pos.y != pos.y - 512)
                {
                    flags &= ~ITEM_FLAG_STATUS;
                    deactivate();
                    return;
                }
                goalState = STATE_SHAKE;
                break;
            case STATE_SHAKE:
                goalState = STATE_FALL;
                break;
            case STATE_FALL:
                if (goalState != STATE_DOWN)
                {
                    flags |= ITEM_FLAG_GRAVITY;
                }
                break;
        }

        animProcess();

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            deactivate();
            return;
        }

        if (state == STATE_FALL) {
            updateRoom();
        }

        if (state == STATE_FALL && pos.y >= roomFloor)
        {
            pos.y = roomFloor;
            vSpeed = 0;
            flags &= ~ITEM_FLAG_GRAVITY;
            goalState = STATE_DOWN;
        }
    }

#ifdef LOD_TRAP_FLOOR
    virtual void draw()
    {
        int32 oldAnimIndex = animIndex;
        if ((state == STATE_STATIC) && level.models[ITEM_TRAP_FLOOR_LOD].type) {
            type = ITEM_TRAP_FLOOR_LOD;
            animIndex = level.models[type].animIndex;
        }
        Object::draw();
        type = ITEM_TRAP_FLOOR;
        animIndex = oldAnimIndex;
    }
#endif
};


struct TrapSwingBlade : Object
{
    enum {
        STATE_STATIC,
        STATE_BEGIN,
        STATE_SWING,
        STATE_END
    };

    TrapSwingBlade(Room* room) : Object(room)
    {
        flags |= ITEM_FLAG_SHADOW;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_ACTIVE)
            return;

        if (state != STATE_SWING)
            return;

        if (!updateHitMask(lara, cinfo))
            return;

        vec3i offsetPos = _vec3i((rand_logic() - 0x4000) >> 8, -256 - (rand_logic() >> 6), (rand_logic() - 0x4000) >> 8);
        int32 offsetAngle = (rand_logic() - 0x4000) >> 3;
        lara->fxBlood(lara->pos + offsetPos, lara->angle.y + offsetAngle, lara->hSpeed);
        lara->hit(100, pos, 0); // TODO TR2 50?
    }

    virtual void update()
    {
        if (isActive()) {
            if (state == STATE_STATIC) {
                goalState = STATE_SWING;
            }
        } else {
            if (state == STATE_SWING) {
                goalState = STATE_STATIC;
            }
        }

        animProcess();
    }
};


struct TrapSpikes : Object
{
    TrapSpikes(Room* room) : Object(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (lara->health <= 0)
            return;

        if (!updateHitMask(lara, cinfo))
            return;

        int32 bloodCount = rand_logic() / 24576;
        int32 damage = 15;

        if (lara->flags & ITEM_FLAG_GRAVITY)
        {
            if (lara->vSpeed > 0) // fall on spikes
            {
                damage = LARA_MAX_HEALTH;
                bloodCount = 20;
            }
        }
        else if (lara->hSpeed < 30) // it's safe to walk
        {
            return;
        }

        lara->hit(damage, pos, 0);

        while (bloodCount-- > 0)
        {
            vec3i offsetPos = _vec3i((rand_logic() - 0x4000) >> 8, -(rand_logic() >> 6), (rand_logic() - 0x4000) >> 8);
            lara->fxBlood(lara->pos + offsetPos, angle.y, 20);
        }

        if (lara->health <= 0)
        {
            lara->animSet(Lara::ANIM_DEATH_SPIKES, true, 0);
            lara->flags &= ~ITEM_FLAG_GRAVITY;
            lara->hSpeed = 0;
            lara->vSpeed = 0;
            lara->pos.y = pos.y;
        }
    }
};


struct TrapBoulder : Object
{
    enum {
        STATE_STATIC,
        STATE_ROLL
    };

    TrapBoulder(Room* room) : Object(room) {}

    virtual void activate()
    {
        Object::activate();
        flags &= ~ITEM_FLAG_STATUS; // some boulders are invisible until activation
        flags |= ITEM_FLAG_STATUS_ACTIVE;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_ACTIVE)
        {
            collideDefault(lara, cinfo);
            return;
        }

        if (lara->health <= 0)
            return;

        if (!updateHitMask(lara, cinfo))
            return;

        if (lara->flags & ITEM_FLAG_GRAVITY)
        {
            if (cinfo->enemyPush) {
                collidePush(lara, cinfo, false);
            }

            lara->hit(100, pos, 0);
            lara->fxBlood(_vec3i((lara->pos.x + pos.x) >> 1, lara->pos.y - 350, (lara->pos.z + pos.z) >> 1), angle.y, hSpeed);
            return;
        }

        lara->hit(LARA_MAX_HEALTH, pos, 0);
        lara->angle.x = 0;
        lara->angle.y = angle.y;
        lara->angle.z = 0;
        lara->animSet(Lara::ANIM_DEATH_BOULDER, true, 0);
        lara->goalState = lara->state;

        for (int32 i = 0; i < 15; i++)
        {
            vec3i offsetPos = _vec3i((rand_logic() - 0x4000) >> 8, -(rand_logic() >> 6), (rand_logic() - 0x4000) >> 8);
            lara->fxBlood(lara->pos + offsetPos, angle.y, hSpeed * 2);
        }
    }

    void reset()
    {
        const ItemObjInfo* info = level.itemsInfo + ((ItemObj*)this - items);
        Room* startRoom = rooms + info->roomIndex;

        if (room != startRoom)
        {
            room->remove(this);
            startRoom->add(this);
        }

        pos.x = info->pos.x + (room->info->x << 8);
        pos.y = info->pos.y;
        pos.z = info->pos.z + (room->info->z << 8);

        hSpeed = 0;
        vSpeed = 0;
        flags &= ~(ITEM_FLAG_STATUS | ITEM_FLAG_GRAVITY);
        animSet(level.models[type].animIndex, true, 0);
        nextState = goalState = state;

        deactivate();
    }

    virtual void update()
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_ACTIVE)
        {
            if (((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE) && !isActive()) {
                reset(); // ready to roll again
            }
            return;
        }

        roomFloor = room->getSector(pos.x, pos.z)->getFloor(pos.x, pos.y, pos.z);

        if (pos.y < roomFloor)
        {
            if (!(flags & ITEM_FLAG_GRAVITY))
            {
                flags |= ITEM_FLAG_GRAVITY;
                vSpeed = -10;
            }
        }
        else if (state == STATE_STATIC)
        {
            goalState = STATE_ROLL;
        }

        vec3i oldPos = pos;

        animProcess();
        updateRoom();
        checkHeavyTriggers(pos, room);

        if (pos.y >= roomFloor - 256)
        {
            flags &= ~ITEM_FLAG_GRAVITY;
            vSpeed = 0;
            pos.y = roomFloor;
        }

        // check the wall ahead
        int32 s, c;
        sincos(angle.y, s, c);

        int32 x = pos.x + (s >> 5); // 512 units
        int32 z = pos.z + (c >> 5);

        if (room->getRoom(x, pos.y, z)->getSector(x, z)->getFloor(x, pos.y, z) < pos.y)
        {
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INACTIVE;
            pos.x = oldPos.x;
            pos.y = roomFloor;
            pos.z = oldPos.z;
            hSpeed = 0;
            vSpeed = 0;
            hitMask = 0;
            updateRoom();
        }
    }
};


struct Dart : Object
{
    Dart(Room* room) : Object(room)
    {
        flags |= ITEM_FLAG_SHADOW;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (!updateHitMask(lara, cinfo))
            return;

        if (hitMask)
        {
            lara->fxBlood(pos, lara->angle.y, lara->hSpeed);
            lara->hit(50, pos, 0);
        }
    }

    virtual void update()
    {
        animProcess();
        updateRoom();

        if (pos.y < roomFloor)
            return;

        remove();

        fxRicochet(room, pos, false);
    }
};


struct BodyPart : Object // frameIndex is the mesh, health is the damage
{
    enum {
        TIME_LIFE = 10 * 30
    };

    BodyPart(Room* room) : Object(room)
    {
        flags &= ~ITEM_FLAG_COLLISION;
        timer = TIME_LIFE;
        activate();
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo) {}

    virtual void update()
    {
        angle.x += ANGLE(5);
        angle.z += ANGLE(10);

        vSpeed += GRAVITY;

        int32 s, c;
        sincos(angle.y, s, c);
        pos.x += s * hSpeed >> FIXED_SHIFT;
        pos.y += vSpeed;
        pos.z += c * hSpeed >> FIXED_SHIFT;

        updateRoom();

        const Sector* sector = room->getSector(pos.x, pos.z);
        int32 ceiling = sector->getCeiling(pos.x, pos.y, pos.z);

        Lara* lara = getLara(pos);
        vec3i d = lara->pos - pos;
        int32 range = health * 2;

        if ((lara->health > 0) && (abs(d.x) < range) && (abs(d.y) < range) && (abs(d.z) < range))
        {
            lara->hit(health, pos, 0);
        }
        else if (pos.y < roomFloor)
        {
            if (pos.y < ceiling)
            {
                pos.y = ceiling;
                vSpeed = -vSpeed;
            }

            if (--timer <= 0) { // out of the level
                remove();
            }
            return;
        }

        fxExplosion(pos);
        remove();
    }

    virtual void draw()
    {
        vec3i d = pos - gCameraViewPos;

        if (!sphereIsVisible(d.x, d.y, d.z, 256))
            return;

        matrixPush();
        matrixTranslateAbs(pos.x, pos.y, pos.z);
        matrixRotateYXZ(angle.x, angle.y, angle.z);

        if (intensity) {
            calcLightingStatic(intensity << 5);
        } else {
            calcLightingDynamic(room, pos);
        }

        drawMesh(frameIndex);

        matrixPop();
    }
};

struct Bullet : Object // of Natla: angle is the direction, it is not saved
{
    enum {
        SPEED_MUTANT   = 250,
        SPEED_CENTAUR  = 220,
        DAMAGE_MUTANT  = 30,
        DAMAGE_CENTAUR = 100,
        DIST_EXPLOSION = 1024,
        RADIUS         = 128,
        STEPS          = 2,
        TIME_LIFE      = 4 * 30
    };

    Bullet(Room* room) : Object(room)
    {
        timer = TIME_LIFE;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo) {}

    bool hitLara(Lara* lara) const
    {
        if (lara->health <= 0)
            return false;

        if (abs(lara->pos.x - pos.x) > RADIUS || abs(lara->pos.z - pos.z) > RADIUS)
            return false;

        const AABBs &box = lara->getBoundingBox(false);
        int32 y = pos.y - lara->pos.y;

        return (y > box.minY) && (y < box.maxY);
    }

    virtual void update()
    {
        Lara* lara = getLara(pos);
        int32 speed = ((type == ITEM_CENTAUR_BULLET) ? SPEED_CENTAUR : SPEED_MUTANT) / STEPS;

        int32 s, c;
        sincos(angle.x, s, c);
        int32 dy = -s * speed >> FIXED_SHIFT;
        int32 dist = c * speed >> FIXED_SHIFT;
        sincos(angle.y, s, c);

        bool direct = false;
        bool wall = false;

        for (int32 i = 0; i < STEPS && !direct && !wall; i++)
        {
            pos.x += s * dist >> FIXED_SHIFT;
            pos.y += dy;
            pos.z += c * dist >> FIXED_SHIFT;

            updateRoom();

            direct = hitLara(lara);

            const Sector* sector = room->getSector(pos.x, pos.z);
            wall = (pos.y >= sector->getFloor(pos.x, pos.y, pos.z)) || (pos.y <= sector->getCeiling(pos.x, pos.y, pos.z));
        }

        if (!direct && !wall)
        {
            if (--timer <= 0) { // out of the level
                remove();
            }
            return;
        }

        if (type == ITEM_CENTAUR_BULLET)
        {
            int32 damage = DAMAGE_CENTAUR;

            if (!direct)
            {
                vec3i d = lara->pos - pos;
                int32 r = fastLength(fastLength(d.x, d.z), d.y);
                damage = (r < DIST_EXPLOSION) ? (DAMAGE_CENTAUR * (DIST_EXPLOSION - r) >> 10) : 0;
            }

            if (damage > 0 && lara->health > 0) {
                lara->hit(damage, pos, 0);
            }
            fxExplosion(pos);
        }
        else if (direct)
        {
            lara->hit(DAMAGE_MUTANT, pos, 0);
        }
        else
        {
            fxRicochet(room, pos, true);
        }

        if (direct)
        {
            fxBlood(pos, 0, 0);
            soundPlay(SND_HIT, &lara->pos);
        }

        remove();
    }
};


struct TrapDartEmitter : Object
{
    enum {
        STATE_IDLE,
        STATE_FIRE
    };

    TrapDartEmitter(Room* room) : Object(room) {}

    virtual void update()
    {
        goalState = isActive() ? STATE_FIRE : STATE_IDLE;

        if (state == STATE_IDLE && state == goalState)
        {
            deactivate();
            return;
        }

        if (state == STATE_FIRE && frameIndex == level.anims[animIndex].frameBegin)
        {
            vec3i p = getBlockOffset(angle.y, 412);
            p.y = -512;
            p += pos;

            ItemObj* dart = ItemObj::add(ITEM_DART, room, p, angle.y);

            if (dart)
            {
                soundPlay(SND_DART, &pos);

                dart->intensity = 0;
                dart->flags &= ~ITEM_FLAG_STATUS;
                dart->flags |= ITEM_FLAG_STATUS_ACTIVE;
                dart->activate();

                fxSmoke(p);
            }
        }

        animProcess();
    }
};


struct ScionPickup : Pickup
{
    ScionPickup(Room* room) : Pickup(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        angle.x = 0;
        angle.y = lara->angle.y;
        angle.z = 0;

        if (!checkLimit(lara, LIMIT_SCION))
            return;

        if (lara->state == Lara::STATE_PICKUP)
        {
            if (lara->frameIndex != level.anims[lara->animIndex].frameBegin + 44)
                return;

            inventory.add((ItemType)type);
            gSaveGame.pickups++;
            room->remove(this);
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
        }
        else if (lara->state == Lara::STATE_STOP)
        {
            if (lara->extraL->weaponState != WEAPON_STATE_FREE)
                return;

            if (!(lara->input & IN_ACTION) || (lara->flags & ITEM_FLAG_GRAVITY))
                return;

            lara->moveTo(_vec3i(0, 640, -310), this, false);
            lara->animSet(level.models[ITEM_LARA_SPEC].animIndex, true, 0);
            lara->state = lara->goalState = Lara::STATE_PICKUP;
            lara->extraL->weaponState = WEAPON_STATE_BUSY;
            lara->extraL->camera.startCutscene();
        }
    }
};
void sectorUpdateFloor(Room* room, const vec3i &pos, int32 offset)
{
    room->modify();
    
    Sector* sector = (Sector*)room->getSector(pos.x, pos.z);

    if (sector->floor == NO_FLOOR) {
        sector->floor = sector->ceiling + (offset >> 8); 
    } else {
        sector->floor += (offset >> 8);
        if (sector->floor == sector->ceiling && sector->roomAbove == NO_ROOM) { // open above, Lara can climb on it
            sector->floor = NO_FLOOR;
        }
    }

    // TODO modify level.boxes
}

struct Block : Object
{
    enum {
        STATE_NONE,
        STATE_READY,
        STATE_PUSH,
        STATE_PULL
    };

    Block(Room* room) : Object(room)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) {
            updateFloor(-1024);
        }
    }

    void updateFloor(int32 offset)
    {
        sectorUpdateFloor(room, pos, offset);
    }

    bool checkBlocking()
    {
        const Sector* sector = room->getSector(pos.x, pos.z);

        return (sector->floor == NO_FLOOR) || ((sector->floor << 8) + 1024 == pos.y);
    }

    bool checkObstacles(int32 x, int32 z, int32 height)
    {
        Room* nextRoom = room->getRoom(x, pos.y, z);
        const Sector* sector = nextRoom->getSector(x, z);

        int32 floor = pos.y;
        int32 ceiling = pos.y - height;

        if ((sector->floor << 8) != floor)
            return false;

        nextRoom = nextRoom->getRoom(x, ceiling, z);
        sector = nextRoom->getSector(x, z);

        if ((sector->ceiling << 8) > ceiling)
            return false;

        return true;
    }

    bool checkPush()
    {
        if (!checkBlocking())
            return false;

        vec3i offset = getBlockOffset(angle.y, -1024);

        return checkObstacles(pos.x + offset.x, pos.z + offset.z, 1024);
    }

    bool checkPull(ItemObj* lara)
    {
        if (!checkBlocking())
            return false;

        vec3i offset = getBlockOffset(angle.y, 1024);

        if (!checkObstacles(pos.x + offset.x, pos.z + offset.z, 1024))
            return false;

        return checkObstacles(lara->pos.x + offset.x, lara->pos.z + offset.z, LARA_HEIGHT);
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (!(lara->input & IN_ACTION))
            return;

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_ACTIVE)
            return;

        if (lara->pos.y != pos.y)
            return;

        uint16 quadrant = uint16(lara->angle.y + ANGLE_45) >> ANGLE_SHIFT_90;

        if ((lara->animIndex == Lara::ANIM_BLOCK_READY) && (lara->input & (IN_UP | IN_DOWN)))
        {
            if (!lara->animIsEnd(0))
                return;

            if (!checkLimit(lara, LIMIT_BLOCK))
                return;

            if (lara->input & IN_UP)
            {
                if (!checkPush())
                    return;

                lara->goalState = Lara::STATE_BLOCK_PUSH;
                goalState = STATE_PUSH;
            }
            else
            {
                if (!checkPull(lara))
                    return;

                lara->goalState = Lara::STATE_BLOCK_PULL;
                goalState = STATE_PULL;
            }

            updateFloor(1024);

            activate();
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_ACTIVE;

            animProcess();
            lara->animProcess();
        }

        if (lara->state == Lara::STATE_STOP)
        {
            if (lara->extraL->weaponState != WEAPON_STATE_FREE)
                return;

            if (lara->input & (IN_UP | IN_DOWN))
                return;

            angle.y = quadrant * ANGLE_90;

            if (!checkLimit(lara, LIMIT_BLOCK))
                return;

            lara->goalState = Lara::STATE_BLOCK_READY;
            lara->angle.y = angle.y;
            lara->alignWall(LARA_RADIUS);
            lara->animProcess();
            if (lara->state == Lara::STATE_BLOCK_READY) {
                lara->setWeaponState(WEAPON_STATE_BUSY);
            }
        }
    }

    virtual void update()
    {
        if (flags & ITEM_FLAG_ONCE)
        {
            updateFloor(1024);
            remove();
            return;
        }

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INVISIBLE)
        {
            flags &= ~ITEM_FLAG_STATUS; // a hidden block appears when it's activated
            flags |= ITEM_FLAG_STATUS_ACTIVE;
        }

        animProcess();

        updateRoom(); // it'll get roomFloor and gLastFloorData

        if (pos.y < roomFloor)
        {
            flags |= ITEM_FLAG_GRAVITY;
        }
        else if (flags & ITEM_FLAG_GRAVITY)
        {
            flags &= ~(ITEM_FLAG_GRAVITY | ITEM_FLAG_STATUS);
            flags |= ITEM_FLAG_STATUS_INACTIVE;
            pos.y = roomFloor;
            shakeFloor(pos);
            soundPlay(SND_BOULDER, &pos);
        }

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            deactivate();
            flags &= ~ITEM_FLAG_STATUS;

            updateFloor(-1024);

            checkTrigger(gLastFloorData, NULL);
        }
    }

    virtual uint8* load(uint8* data)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) {
            updateFloor(1024);
        }

        data = ItemObj::load(data);

        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) {
            updateFloor(-1024);
        }

        return data;
    }
};

// movable objects change the floor of the room, so move them to another version of the room
struct MovingBlock : Block
{
    enum {
        STATE_BEGIN,
        STATE_END,
        STATE_MOVE
    };

    // two sectors high and always solid, except while it moves
    MovingBlock(Room* room) : Block(room)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) {
            updateFloor(-1024);
        }
    }

    bool isMoving() const
    {
        return (state == STATE_MOVE) || (goalState != state);
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        collideDefault(lara, cinfo);
    }

    virtual void update()
    {
        if (isActive())
        {
            if ((state == STATE_BEGIN) && (goalState != STATE_END))
            {
                updateFloor(2048);
                goalState = STATE_END;
            }
        }
        else if ((state == STATE_END) && (goalState != STATE_BEGIN))
        {
            updateFloor(2048);
            goalState = STATE_BEGIN;
        }

        animProcess();
        updateRoom();

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_ACTIVE; // it can come back
            goalState = state;
            pos.x = (pos.x & ~1023) + 512;
            pos.z = (pos.z & ~1023) + 512;
            updateFloor(-2048);
        }
    }

    virtual uint8* load(uint8* data)
    {
        if (!isMoving()) {
            updateFloor(2048);
        }

        data = ItemObj::load(data);

        if (!isMoving()) {
            updateFloor(-2048);
        }

        return data;
    }
};

struct TrapCeiling : Object
{
    enum {
        STATE_STATIC,
        STATE_FALL,
        STATE_DOWN
    };

    TrapCeiling(Room* room) : Object(room) {}

    virtual void activate()
    {
        Object::activate();
        flags &= ~ITEM_FLAG_STATUS; // invisible until activation
        flags |= ITEM_FLAG_STATUS_ACTIVE;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_ACTIVE) {
            updateHitMask(lara, cinfo);
        } else if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) {
            collideDefault(lara, cinfo);
        }
    }

    virtual void update()
    {
        if (state == STATE_STATIC)
        {
            goalState = STATE_FALL;
            flags |= ITEM_FLAG_GRAVITY;
        }
        else if ((state == STATE_FALL) && hitMask)
        {
            getLara(pos)->hit(300, pos, 0);
        }

        animProcess();

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            deactivate();
            return;
        }

        updateRoom();

        if ((state == STATE_FALL) && (pos.y >= roomFloor))
        {
            pos.y = roomFloor;
            vSpeed = 0;
            flags &= ~ITEM_FLAG_GRAVITY;
            goalState = STATE_DOWN;
        }
    }
};

struct DrawBridge : Object
{
    enum {
        STATE_UP,
        STATE_DOWN
    };

    DrawBridge(Room* room) : Object(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (state == STATE_UP) {
            collideDefault(lara, cinfo);
        }
    }

    virtual void update()
    {
        goalState = isActive() ? STATE_DOWN : STATE_UP;
        animProcess();
    }
};

struct TrapSlam : Object
{
    enum {
        STATE_OPEN,
        STATE_SLAM
    };

    TrapSlam(Room* room) : Object(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_ACTIVE)
        {
            collideDefault(lara, cinfo);
            return;
        }

        if ((state != STATE_SLAM) || (mood != 0)) // mood is set after the bite
            return;

        if (!updateHitMask(lara, cinfo))
            return;

        mood = 1;
        lara->hit(400, pos, 0);

        for (int32 i = 0; i < 6; i++)
        {
            vec3i offsetPos = _vec3i((rand_logic() - 0x4000) >> 7, -256 - (rand_logic() >> 6), (rand_logic() - 0x4000) >> 7);
            lara->fxBlood(lara->pos + offsetPos, lara->angle.y, 10);
        }
    }

    virtual void update()
    {
        goalState = isActive() ? STATE_SLAM : STATE_OPEN;

        if (frameIndex - level.anims[animIndex].frameBegin >= 20) {
            mood = 0;
        }

        animProcess();
    }
};

// flame on Lara
struct Flame : SpriteEffect
{
    // state: joint of Lara
    Flame(Room* room) : SpriteEffect(room)
    {
        state = 0;
    }

    virtual void update()
    {
        Lara* lara = getLara(pos);

        pos = lara->pos + lara->getJoint(state, _vec3i(0, (state == 0) ? -100 : 0, 0));

        if (room != lara->room)
        {
            room->remove(this);
            lara->room->add(this);
        }

        int32 waterLevel = lara->getWaterLevel();
        if ((waterLevel != WALL) && (pos.y >= waterLevel))
        {
            remove();
            return;
        }

        if (++frameIndex >= -level.models[type].count) {
            frameIndex = 0;
        }

        soundPlay(SND_FLAME, &pos);

        lara->hit(7, pos, 0);
    }

    static void add(Lara* lara, int32 joint)
    {
        if (level.models[ITEM_FLAME].count >= 0) // no sprites in this level
            return;

        ItemObj* flame = ItemObj::add(ITEM_FLAME, lara->room, lara->pos, 0);

        if (!flame)
            return;

        flame->state = joint;
        flame->frameIndex = rand_draw() * -level.models[ITEM_FLAME].count >> 15;
    }
};

struct FlameEmitter : Object
{
    // state: burning, hSpeed: frames without damage after setting fire to Lara
    FlameEmitter(Room* room) : Object(room)
    {
        state = 0;
        frameIndex = 0;
        hSpeed = 0;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo) {}

    virtual void update()
    {
        state = isActive(); // stays in the list, it can be off just for a while

        if (!state)
            return;

        if (++frameIndex >= -level.models[ITEM_FLAME].count) {
            frameIndex = 0;
        }

        soundPlay(SND_FLAME, &pos);

        if (hSpeed)
        {
            hSpeed--;
            return;
        }

        Lara* lara = getLara(pos);

        if (lara->health <= 0)
            return;

        // distance to the body of Lara
        const AABBs &box = lara->getBoundingBox(false);
        vec3i d = lara->pos - pos;
        d.y = X_CLAMP(0, d.y + box.minY, d.y + box.maxY);

        if (abs(d.x) > 600 || abs(d.y) > 600 || abs(d.z) > 600)
            return;

        int32 dist = X_SQR(d.x) + X_SQR(d.y) + X_SQR(d.z);

        if (dist > X_SQR(600))
            return;

        lara->hit(3, pos, 0);

        if (dist < X_SQR(300))
        {
            hSpeed = 100;
            Flame::add(lara, 0);
        }
    }

    virtual void draw()
    {
        if (!state)
            return;

        if (level.models[ITEM_FLAME].count >= 0)
            return;

        renderSprite(pos.x, pos.y, pos.z, 0, level.models[ITEM_FLAME].start + frameIndex);
    }
};

// Lara falls in the lava
void burnLara(Lara* lara)
{
    for (int32 i = 0; i < 10; i++) {
        Flame::add(lara, rand_draw() * JOINT_MAX >> 15);
    }
}

// objects with an enemy inside, it waits hidden in the same place (see createHiddenEnemies)
struct EnemyHolder : Object
{
    EnemyHolder(Room* room) : Object(room) {}

    ItemObj* release()
    {
        for (int32 i = 0; i < level.itemsCount; i++)
        {
            ItemObj* item = items + i;

            if ((item == this) || !(item->pos == pos))
                continue;

            if ((item->flags & (ITEM_FLAG_STATUS | ITEM_FLAG_ACTIVE)) != ITEM_FLAG_STATUS_INVISIBLE)
                continue;

            item->flags &= ~ITEM_FLAG_STATUS;
            item->flags |= ITEM_FLAG_STATUS_ACTIVE | ITEM_FLAG_MASK;
            item->activate();
            return item;
        }

        return NULL;
    }
};

struct CentaurStatue : EnemyHolder
{
    CentaurStatue(Room* room) : EnemyHolder(room) {}

    virtual void update()
    {
        vec3i d = getLara(pos)->pos - pos;

        if (X_MAX(abs(d.x), X_MAX(abs(d.y), abs(d.z))) >= 3584)
            return;

        if (X_SQR(d.x >> 4) + X_SQR(d.y >> 4) + X_SQR(d.z >> 4) >= X_SQR(3584 >> 4))
            return;

        // TODO flying mesh parts
        soundPlay(SND_EXPLOSION, &pos);
        for (int32 i = 1; i < level.models[type].count; i += 3) {
            fxSmoke(pos + getJoint(i, _vec3i(0, 0, 0)));
        }

        deactivate();
        flags |= ITEM_FLAG_STATUS_INVISIBLE;
        flags &= ~ITEM_FLAG_COLLISION;

        release();
    }
};

struct MutantEgg : EnemyHolder
{
    enum {
        STATE_IDLE,
        STATE_EXPLOSION
    };

    enum {
        RANGE = 4096,
        MASK_IDLE = 0xFF0001FF, // without the flying parts
        MASK_OPEN = 0x00FFFFFF & ~0x00FFFE00
    };

    MutantEgg(Room* room) : EnemyHolder(room) {}

    virtual void update()
    {
        if (state != STATE_EXPLOSION && goalState != STATE_EXPLOSION)
        {
            vec3i d = getLara(pos)->pos - pos;

            if ((flags & ITEM_FLAG_ONCE) || (type == ITEM_MUTANT_EGG_BIG) ||
                (abs(d.x) < RANGE && abs(d.y) < RANGE && abs(d.z) < RANGE))
            {
                goalState = STATE_EXPLOSION;
                flags &= ~ITEM_FLAG_COLLISION;

                // TODO flying mesh parts
                for (int32 i = 9; i < X_MIN(24, level.models[type].count); i += 4) {
                    fxSmoke(pos + getJoint(i, _vec3i(0, 0, 0)));
                }

                release();
            }
        }

        animProcess();
    }

    virtual void draw()
    {
        visibleMask = (state == STATE_IDLE && goalState == STATE_IDLE) ? MASK_IDLE : MASK_OPEN;
        Object::draw();
    }
};

struct TrapLava : Object
{
    enum {
        SPEED = 25
    };

    // mood: stopped by a wall
    TrapLava(Room* room) : Object(room)
    {
        mood = 0;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (!(flags & ITEM_FLAG_ACTIVE))
        {
            collideDefault(lara, cinfo);
            return;
        }

        if (lara->health <= 0 || !collideBounds(lara, cinfo))
            return;

        lara->hit(LARA_MAX_HEALTH, lara->pos, 0);
        burnLara(lara);
    }

    virtual void update()
    {
        if (mood)
            return;

        int32 s, c;
        sincos(angle.y, s, c);

        vec3i p;
        p.x = pos.x + (s * 2048 >> FIXED_SHIFT);
        p.y = pos.y;
        p.z = pos.z + (c * 2048 >> FIXED_SHIFT);

        const Room* nextRoom = room->getRoom(p.x, p.y, p.z);

        if (nextRoom->getSector(p.x, p.z)->getFloor(p.x, p.y, p.z) != pos.y)
        {
            mood = 1;
            return;
        }

        pos.x += s * SPEED >> FIXED_SHIFT;
        pos.z += c * SPEED >> FIXED_SHIFT;
        updateRoom();
    }
};

struct Cabin : Object
{
    enum {
        STATE_UP,
        STATE_DOWN_1,
        STATE_DOWN_2,
        STATE_DOWN_3,
        STATE_GROUND
    };

    enum {
        FLIPMAP = 3
    };

    Cabin(Room* room) : Object(room) {}

    virtual void update()
    {
        // every fuse drops it a bit
        if ((flags & ITEM_FLAG_MASK) == ITEM_FLAG_MASK)
        {
            if (state <= STATE_DOWN_2) {
                goalState = state + 1;
            }
            flags &= ~ITEM_FLAG_MASK;
        }

        if (state == STATE_GROUND)
        {
            gSaveGame.flipmaps[FLIPMAP] |= FLIPMAP_FLAG_MASK;
            flipRooms();

            deactivate();
            flags &= ~(ITEM_FLAG_STATUS | ITEM_FLAG_COLLISION);
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
            return;
        }

        animProcess();
    }
};

struct Boat : Object
{
    enum {
        STATE_NONE,
        STATE_IDLE,
        STATE_MOVE,
        STATE_STOP
    };

    Boat(Room* room) : Object(room) {}

    virtual void update()
    {
        switch (state)
        {
            case STATE_IDLE : goalState = STATE_MOVE; break;
            case STATE_MOVE : goalState = STATE_STOP; break;
            case STATE_STOP :
            {
                deactivate();
                flags &= ~(ITEM_FLAG_STATUS | ITEM_FLAG_COLLISION);
                flags |= ITEM_FLAG_STATUS_INVISIBLE;
                return;
            }
        }

        animProcess();
        updateRoom();
    }
};

struct Earthquake : Object
{
    Earthquake(Room* room) : Object(room) {}

    virtual void draw() {}

    virtual void update()
    {
        if (!isActive())
            return;

        int32 r = rand_draw();

        if (r < 0x0100) {
            shakeCameras(150);
            soundPlay(SND_BOULDER, NULL);
        } else if (r < 0x0400) {
            shakeCameras(50);
            soundPlay(SND_STOMP, NULL);
        }
    }
};

struct ScionTarget : Object
{
    enum {
        HEALTH = 5,
        TIME_EXPLOSION = 90
    };

    // goalState: frames of explosions
    ScionTarget(Room* room) : Object(room)
    {
        health = HEALTH;
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        if (health > 0) {
            health -= damage;
        }
    }

    virtual void update()
    {
        if (health > 0 && (flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE)
        {
            animProcess();
            return;
        }

        if ((flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE)
        {
            health = NOT_ENEMY;
            flags &= ~(ITEM_FLAG_STATUS | ITEM_FLAG_COLLISION);
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
            goalState = 0;
            checkHeavyTriggers(pos, room);
        }

        if (goalState % 10 == 0)
        {
            vec3i p = pos;
            p.x += (rand_draw() - 0x4000) >> 5;
            p.y += ((rand_draw() - 0x4000) >> 8) - 500;
            p.z += (rand_draw() - 0x4000) >> 5;
            fxExplosion(p);
            shakeCameras(200);
        }

        if (++goalState >= TIME_EXPLOSION) {
            deactivate();
        }
    }
};

struct ScionHolderPickup : Object
{
    ScionHolderPickup(Room* room) : Object(room) {}

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        angle.x = 0;
        angle.z = 0;

        if (lara->state != Lara::STATE_STOP || lara->extraL->weaponState != WEAPON_STATE_FREE)
            return;

        if (!(lara->input & IN_ACTION) || (lara->flags & ITEM_FLAG_GRAVITY))
            return;

        if (!checkLimit(lara, LIMIT_SCION_HOLDER))
            return;

        lara->moveTo(_vec3i(0, 280, -612), this, false);
        lara->animSet(level.models[ITEM_LARA_SPEC].animIndex, true, 0);
        lara->state = lara->goalState = Lara::STATE_PICKUP;
        lara->extraL->weaponState = WEAPON_STATE_BUSY;
        lara->extraL->camera.startCutscene();
    }
};

struct TrapSword : Object
{
    // state, nextState: speed to the target along x and z
    // goalState: rotation speed
    TrapSword(Room* room) : Object(room)
    {
        angle.y = rand_logic() << 1;
        goalState = (rand_logic() - 0x4000) >> 7;
        state = nextState = 0;
        flags |= ITEM_FLAG_SHADOW;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (!(flags & ITEM_FLAG_GRAVITY))
        {
            collideDefault(lara, cinfo);
            return;
        }

        if (!collideBounds(lara, cinfo))
            return;

        lara->hit(100, pos, 0);

        vec3i offsetPos = _vec3i((rand_logic() - 0x4000) >> 8, -256 - (rand_logic() >> 6), (rand_logic() - 0x4000) >> 8);
        lara->fxBlood(lara->pos + offsetPos, lara->angle.y, lara->hSpeed);
    }

    virtual void update()
    {
        angle.y += int8(goalState) << 3;

        if (!(flags & ITEM_FLAG_GRAVITY))
        {
            vec3i d = getLara(pos)->pos - pos;

            if (d.y <= 0 || d.y >= 3072 || abs(d.x) > 1536 || abs(d.z) > 1536)
                return;

            state = d.x >> 5;
            nextState = d.z >> 5;
            vSpeed = 50;
            flags |= ITEM_FLAG_GRAVITY;
            return;
        }

        vSpeed += (vSpeed < 128) ? 6 : 1;
        pos.x += int8(state);
        pos.y += vSpeed;
        pos.z += int8(nextState);

        updateRoom();

        if (pos.y > roomFloor)
        {
            soundPlay(SND_SWORD, &pos);
            pos.y = roomFloor + 10;
            vSpeed = 0;
            flags &= ~(ITEM_FLAG_GRAVITY | ITEM_FLAG_STATUS);
            flags |= ITEM_FLAG_STATUS_INACTIVE;
            deactivate();
        }
    }
};

struct MovingObject : Object
{
    enum {
        STATE_CLOSE,
        STATE_OPEN
    };

    MovingObject(Room* room) : Object(room) {}

    virtual void update()
    {
        goalState = isActive() ? STATE_OPEN : STATE_CLOSE;
        animProcess();
        updateRoom();
    }
};

// handle and head (ITEM_HAMMER_BLOCK) of the Thor's hammer in one item
struct Hammer : Object
{
    enum {
        STATE_IDLE,
        STATE_START,
        STATE_FALL,
        STATE_DOWN
    };

    Hammer(Room* room) : Object(room) {}

    vec3i getHeadPos() const
    {
        int32 s, c;
        sincos(angle.y, s, c);
        return _vec3i(pos.x + (3 * s >> 4), pos.y, pos.z + (3 * c >> 4)); // 3072 units
    }

    void setHead(bool head)
    {
        int32 index = animIndex - level.models[type].animIndex;
        type = head ? ITEM_HAMMER_BLOCK : ITEM_HAMMER_HANDLE;
        animIndex = level.models[type].animIndex + index;
    }

    // the head on the floor is solid
    void updateFloor(int32 offset)
    {
        vec3i p = getHeadPos();
        sectorUpdateFloor(room->getRoom(p.x, p.y, p.z), p, offset);
    }

    bool isDown() const
    {
        return (state == STATE_DOWN) && ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE);
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        collideDefault(lara, cinfo);

        if (state != STATE_FALL)
        {
            setHead(true);
            collideDefault(lara, cinfo);
            setHead(false);
        }
    }

    virtual void draw()
    {
        Object::draw();
        setHead(true);
        Object::draw();
        setHead(false);
    }

    virtual void update()
    {
        switch (state)
        {
            case STATE_IDLE:
                if (!isActive())
                {
                    deactivate();
                    flags &= ~ITEM_FLAG_STATUS;
                    return;
                }
                goalState = STATE_START;
                break;
            case STATE_START:
                goalState = isActive() ? STATE_FALL : STATE_IDLE;
                break;
            case STATE_FALL:
            {
                if (frameIndex - level.anims[animIndex].frameBegin <= 30)
                    break;

                Lara* lara = getLara(pos);
                vec3i d = getHeadPos() - lara->pos;

                if (lara->health > 0 && abs(d.x) < 520 && abs(d.z) < 520)
                {
                    lara->hit(LARA_MAX_HEALTH, pos, 0);
                    lara->pos.y = pos.y;
                    lara->flags &= ~ITEM_FLAG_GRAVITY;
                    lara->animSet(Lara::ANIM_DEATH_BOULDER, true, 0);
                    lara->goalState = lara->state;
                }
                break;
            }
            case STATE_DOWN:
            {
                checkHeavyTriggers(pos, room); // under the handle, not under the head

                if (getLara(pos)->health > 0) {
                    updateFloor(-2048);
                }

                deactivate();
                flags &= ~ITEM_FLAG_STATUS;
                flags |= ITEM_FLAG_STATUS_INACTIVE;
                return;
            }
        }

        animProcess();
    }

    virtual uint8* load(uint8* data)
    {
        if (isDown()) {
            updateFloor(2048);
        }

        data = ItemObj::load(data);

        if (isDown()) {
            updateFloor(-2048);
        }

        return data;
    }
};

struct Lightning : Object
{
    // state: flash is on, nextState: joint of the target (0 is Lara)
    // hSpeed: frames to the next change
    Lightning(Room* room) : Object(room)
    {
        state = nextState = 0;
        hSpeed = 0;
    }

    bool hasTargets() const
    {
        return level.models[type].count > 1; // LEVEL4 has, LEVEL10C not
    }

    void setFlash(bool flash)
    {
        state = flash;

        if (flash != (gSaveGame.flipped != 0)) {
            flipRooms();
        }
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo) {}

    virtual void update()
    {
        if (!isActive())
        {
            setFlash(false);
            hSpeed = 0;
            deactivate();
            flags &= ~ITEM_FLAG_STATUS;
            return;
        }

        if (--hSpeed > 0)
            return;

        soundPlay(SND_LIGHTNING, &pos);

        if (state)
        {
            setFlash(false);
            hSpeed = 35 + (rand_logic() * 45 >> 15);
            return;
        }

        setFlash(true);
        hSpeed = 20;

        Lara* lara = getLara(pos);
        vec3i d = lara->pos - pos;
        int32 radius = (hasTargets() ? 2560 : 1024) >> 4;

        d.x >>= 4;
        d.y >>= 4;
        d.z >>= 4;

        if (X_SQR(d.x) + X_SQR(d.y) + X_SQR(d.z) < X_SQR(radius)) {
            nextState = 0;
            lara->hit(400, pos, 0);
        } else {
            nextState = 1 + (rand_logic() * 5 >> 15);
        }
    }

    virtual void draw()
    {
        Object::draw();

    #ifdef __GNW__
        if (!state)
            return;

        // brightest color of the level
        int32 color = 0;
        int32 maxValue = -1;
        for (int32 i = 1; i < 256; i++)
        {
            int32 c = level.palette[i];
            int32 value = (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
            if (value > maxValue)
            {
                maxValue = value;
                color = i;
            }
        }

        vec3i from = pos + getJoint(0, _vec3i(0, 0, 0));
        vec3i to;

        if (nextState == 0) {
            to = getLara(pos)->pos;
            to.y -= 512;
        } else if (hasTargets()) {
            to = pos + getJoint(X_MIN(nextState, level.models[type].count - 1), _vec3i(0, 0, 0));
        } else {
            to = pos;
            to.y += 1024;
        }

        renderLightning(from, to, color);

        // branches
        vec3i d = to - from;
        for (int32 i = 1; i < 3; i++)
        {
            vec3i a = from + _vec3i(d.x * i >> 2, d.y * i >> 2, d.z * i >> 2);
            vec3i b = _vec3i(a.x + ((rand_draw() - 0x4000) >> 5), to.y, a.z + ((rand_draw() - 0x4000) >> 5));
            renderLightning(a, b, color);
        }
    #endif
    }
};

void blocksUpdateFloor(Room* room, bool raise)
{
    ItemObj* item = room->firstItem;

    while (item)
    {
        switch (item->type)
        {
            case ITEM_BLOCK_1:
            case ITEM_BLOCK_2:
            case ITEM_BLOCK_3:
            case ITEM_BLOCK_4:
            {
                uint32 status = item->flags & ITEM_FLAG_STATUS;

                if ((status != ITEM_FLAG_STATUS_INVISIBLE) && (status != ITEM_FLAG_STATUS_ACTIVE)) {
                    ((Block*)item)->updateFloor(raise ? -1024 : 1024);
                }
                break;
            }
            case ITEM_HAMMER_HANDLE:
            {
                if (((Hammer*)item)->isDown()) {
                    ((Hammer*)item)->updateFloor(raise ? -2048 : 2048);
                }
                break;
            }
            case ITEM_MOVING_BLOCK:
            {
                if (((item->flags & ITEM_FLAG_STATUS) != ITEM_FLAG_STATUS_INVISIBLE) && !((MovingBlock*)item)->isMoving()) {
                    ((Block*)item)->updateFloor(raise ? -2048 : 2048);
                }
                break;
            }
        }
        item = item->nextItem;
    }
}

void flipRooms()
{
    for (int32 i = 0; i < level.roomsCount; i++)
    {
        Room* room = rooms + i;
        Room* alternate = room->getAlternate();

        if (!alternate)
            continue;

        blocksUpdateFloor(room, false);

        // items stay in the original room, geometry and collision are swapped
        const RoomInfo* info = room->info;
        const Sector* sectors = room->sectors;
        RoomData data = room->data;

        room->info = alternate->info;
        room->sectors = alternate->sectors;
        room->data = alternate->data;

        alternate->info = info;
        alternate->sectors = sectors;
        alternate->data = data;

        blocksUpdateFloor(room, true);
    }

    gSaveGame.flipped ^= 1;
}

#endif
