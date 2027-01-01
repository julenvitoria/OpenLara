#ifndef H_ENEMY
#define H_ENEMY

#include "common.h"
#include "item.h"

#define ENEMY_TURN_1    ANGLE(1)
#define ENEMY_TURN_2    ANGLE(2)
#define ENEMY_TURN_4    ANGLE(4)
#define ENEMY_TURN_5    ANGLE(5)

#define HUMAN_DIST_WALK  (1024 * 3)
#define HUMAN_DIST_SHOT  (1024 * 7)
#define MAX_SHOT_DIST    (64 * 1024)

EWRAM_DATA ExtraInfoEnemy enemiesExtra[MAX_ENEMIES];
EWRAM_DATA Nav::Cell navCells[MAX_NAV_CELLS];

// enemies that can be active at the same time in the current level
int32 getMaxEnemies()
{
    if (level.boxesCount == 0)
        return MAX_ENEMIES;

    int32 count = MAX_NAV_CELLS / level.boxesCount; // @DIV
    return X_MIN(count, MAX_ENEMIES);
}

enum AggressionLevel
{
    AGGRESSION_LVL_1   = 0x400,
    AGGRESSION_LVL_2   = 0x2000,
    AGGRESSION_LVL_3   = 0x4000,
    AGGRESSION_LVL_MAX = 0x7FFF
};

struct Enemy : ItemObj
{
    Enemy(Room* room, int32 _health, int32 _radius, int32 _headOffset, int32 _aggression) : ItemObj(room)
    {
        flags |= ITEM_FLAG_SHADOW;

    #ifndef STATIC_ITEMS
        angle.y += (rand_logic() - 0x4000) >> 1;
    #endif

        ASSERT(_radius < 512);

        health = _health;
        radius = _radius >> 1;
        headOffset = _headOffset;
        aggression = _aggression;
    }

    void setExtra(ExtraInfoEnemy* extra)
    {
        ASSERT(!extraE);
        ASSERT(extra);

        if (extra->enemy)
        {
            extra->enemy->flags &= ~ITEM_FLAG_STATUS;
            extra->enemy->flags |= ITEM_FLAG_STATUS_INVISIBLE;
            extra->enemy->disable();
        }

        extra->enemy = this;
        extra->rotHead = extra->rotNeck = 0;
        extra->maxTurn = 0;
        extra->nav.cells = navCells + (extra - enemiesExtra) * level.boxesCount;
        extra->nav.stepHeight = 256;
        extra->nav.dropHeight = -256;
        extra->nav.vSpeed = 0;
        extraE = extra;

        initExtra();

        const Sector* sector = room->getSector(pos.x, pos.z);
        ASSERT(sector->boxIndex != NO_BOX);
        extraE->nav.init(sector->boxIndex);
    }

    bool enable(bool forced)
    {
        if (extraE)
            return true;

        int32 index = -1;
        int32 maxEnemies = getMaxEnemies();

        for (int32 i = 0; i < maxEnemies; i++)
        {
            if (!enemiesExtra[i].enemy)
            {
                index = i;
                break;
            }
        }

        if (index == -1)
        {
            for (int32 i = 0; i < MAX_PLAYERS; i++)
            {
                if (!players[i])
                    continue;

                vec3i &viewPos = players[i]->extraL->camera.view.pos;

                int32 maxDistQ = 0;

                if (!forced)
                {
                    vec3i d = pos - viewPos;
                    maxDistQ = X_SQR(d.x >> 8) + X_SQR(d.y >> 8) + X_SQR(d.z >> 8);
                }

                for (int32 j = 0; j < maxEnemies; j++)
                {
                    vec3i d = enemiesExtra[j].enemy->pos - viewPos;
                    int32 distQ = X_SQR(d.x >> 8) + X_SQR(d.y >> 8) + X_SQR(d.z >> 8);
                    if (distQ > maxDistQ)
                    {
                        maxDistQ = distQ;
                        index = j;
                    }
                }
            }
        }

        if (index == -1)
            return false;

        setExtra(enemiesExtra + index);
        return true;
    }

    void disable()
    {
        ASSERT(extraE);
        extraE->enemy = NULL;
        extraE = NULL;
    }

    void updateTargetInfo()
    {
        tinfo.target = getLara(pos);

        tinfo.tilt = 0;
        tinfo.turn = 0;
        tinfo.pos = pos;

        tinfo.dist = 16 * 1024;
        tinfo.angle = 0;
        tinfo.front = false;
        tinfo.behind = false;
        tinfo.canAttack = false;
        tinfo.rotHead = 0;

        // update navigation target
        const uint16* zones = getZones();

        tinfo.boxIndex = room->getSector(pos.x, pos.z)->boxIndex;
        tinfo.boxIndexTarget = tinfo.target->room->getSector(tinfo.target->pos.x, tinfo.target->pos.z)->boxIndex;
        tinfo.zoneIndex = zones[tinfo.boxIndex];
        tinfo.zoneIndexTarget = zones[tinfo.boxIndexTarget];

        //@TODO blocking

        if (health <= 0)
            return;

        if (tinfo.target->health <= 0)
        {
            hitMask = 0;
            return;
        }

        int32 dx = tinfo.target->pos.x - pos.x;
        int32 dz = tinfo.target->pos.z - pos.z;

        if (headOffset)
        {
            int32 s, c;
            sincos(angle.y, s, c);
            dx -= s * headOffset >> FIXED_SHIFT;
            dz -= c * headOffset >> FIXED_SHIFT;
        }

        int16 rot = phd_atan(dz, dx);

        tinfo.dist = fastLength(dx, dz);
        tinfo.angle = rot - angle.y;
        tinfo.front = abs(tinfo.angle) < ANGLE_90;
        tinfo.behind = abs(rot - tinfo.target->angle.y - ANGLE_180) < ANGLE_90;
        tinfo.canAttack = tinfo.front && (abs(tinfo.target->pos.y - pos.y) < 256);
        tinfo.rotHead = (tinfo.front && mood != MOOD_SLEEP) ? tinfo.angle : 0;
    }

    void updateMood()
    {
        //if (extraE->nav.cells[extraE->boxIndex].weight == ) //@TODO blocking

        if (mood != MOOD_ATTACK && extraE->nav.nextBox != NO_BOX && !checkZone(extraE->nav.endBox))
        {
            bool inZone = checkZone();
            if (!inZone) {
                mood = MOOD_SLEEP;
            }
            extraE->nav.nextBox = NO_BOX;
        }

        uint32 nextMood = tinfo.target->health <= 0 ? MOOD_SLEEP : ((flags & ITEM_FLAG_ANIMATED) ? getMoodWild() : getMoodNormal());

        flags &= ~ITEM_FLAG_INJURED;

        if (mood != nextMood)
        {
            if (mood == MOOD_ATTACK && extraE->nav.endBox != NO_BOX) {
                setNextBox(extraE->nav.endBox);
            }
            extraE->nav.nextBox = NO_BOX;
            mood = nextMood;
        }

        switch (mood)
        {
            case MOOD_SLEEP  : moodSleep();  break;
            case MOOD_STALK  : moodStalk();  break;
            case MOOD_ATTACK : moodAttack(); break;
            case MOOD_ESCAPE : moodEscape(); break;
        }

        if (extraE->nav.endBox == NO_BOX) {
            setNextBox(tinfo.boxIndex);
        }
    }

    void moodSleep()
    {
        int32 boxIndex = getRandomBox();

        if (!checkZone(boxIndex))
            return;

        if (checkStalk(boxIndex))
        {
            mood = MOOD_STALK;
            setNextBox(boxIndex);
            return;
        }

        if (extraE->nav.nextBox != NO_BOX)
            return;

        setNextBox(boxIndex);
    }

    void moodStalk()
    {
        if (extraE->nav.nextBox != NO_BOX && checkStalk(extraE->nav.nextBox))
            return;

        int32 boxIndex = getRandomBox();

        if (!checkZone(boxIndex))
            return;

        if (checkStalk(boxIndex))
        {
            setNextBox(boxIndex);
            return;
        }

        if (extraE->nav.nextBox != NO_BOX)
            return;

        setNextBox(boxIndex);

        if (tinfo.zoneIndex != tinfo.zoneIndexTarget) {
            mood = MOOD_SLEEP;
        }
    }

    void moodAttack()
    {
        if (rand_logic() >= aggression)
            return;

        extraE->nav.pos = tinfo.target->pos;
        extraE->nav.nextBox = tinfo.boxIndexTarget;

        if (extraE->nav.zoneType == ZONE_FLY) {
            extraE->nav.pos.y += tinfo.target->getFrame()->box.minY; // attack Laras head
        }
    }

    void moodEscape()
    {
        int32 boxIndex = getRandomBox();

        if (!checkZone(boxIndex) || (extraE->nav.nextBox != NO_BOX))
            return;

        if (checkEscape(boxIndex))
        {
            setNextBox(boxIndex);
            return;
        }

        if ((tinfo.zoneIndex != tinfo.zoneIndexTarget) || !checkStalk(boxIndex))
            return;

        mood = MOOD_STALK;
        setNextBox(boxIndex);
    }

    void updateNavigation()
    {
        tinfo.waypoint = extraE->nav.getWaypoint(tinfo.boxIndex, pos);

        int16 maxTurn = extraE->maxTurn;

        if (health <= 0 || !hSpeed || !maxTurn)
            return;

        int32 dx = tinfo.waypoint.x - pos.x;
        int32 dz = tinfo.waypoint.z - pos.z;
        int16 turn = phd_atan(dz, dx) - angle.y;
        int32 r = (hSpeed << FIXED_SHIFT) / maxTurn; //@DIV
        int32 d = fastLength(dx, dz);
        bool aim = (turn > -ANGLE_90) && (turn < ANGLE_90);

        if (!aim && (d < r))
            maxTurn >>= 1;

        tinfo.turn = X_CLAMP(turn, -maxTurn, maxTurn);
    }

    void setNextBox(int16 boxIndex)
    {
        boxIndex &= 0x7FFF;
        const Box* box = level.boxes + boxIndex;

        int32 bMinX = (box->minX << 10) + 512;
        int32 bMaxX = (box->maxX << 10) - 512;
        int32 bMinZ = (box->minZ << 10) + 512;
        int32 bMaxZ = (box->maxZ << 10) - 512;
    
        extraE->nav.nextBox = boxIndex;
        extraE->nav.pos.x = bMinX + RAND_LOGIC(bMaxX - bMinX);
        extraE->nav.pos.z = bMinZ + RAND_LOGIC(bMaxZ - bMinZ);
        extraE->nav.pos.y = box->floor;
        if (extraE->nav.zoneType != ZONE_FLY)
            extraE->nav.pos.y -= 384;
    }

    uint32 getMoodWild()
    {
        bool inZone = checkZone();

        if (mood == MOOD_SLEEP || mood == MOOD_STALK)
            return inZone ? MOOD_ATTACK : ((flags & ITEM_FLAG_INJURED) ? MOOD_ESCAPE : mood);

        if (mood == MOOD_ATTACK)
            return inZone ? mood : MOOD_SLEEP;

        return inZone ? MOOD_ATTACK : mood;
    }

    uint32 getMoodNormal()
    {
        bool inZone = checkZone();

        if (mood == MOOD_SLEEP || mood == MOOD_STALK)
        {
            if ((flags & ITEM_FLAG_INJURED) && (rand_logic() < 0x800 || !inZone))
                return MOOD_ESCAPE;
            if (inZone)
                return ((tinfo.dist < 3072) || (mood == MOOD_STALK && extraE->nav.nextBox == NO_BOX)) ? MOOD_ATTACK : MOOD_STALK;
            return mood;
        }
         
        if (mood == MOOD_ATTACK)
            return ((flags & ITEM_FLAG_INJURED) && rand_logic() < 0x800) ? MOOD_ESCAPE : (!inZone ? MOOD_SLEEP : mood);

        return (inZone && rand_logic() < 0x100) ? MOOD_STALK : mood;
    }

    X_INLINE bool checkZone()
    {
        return tinfo.zoneIndex == tinfo.zoneIndexTarget;
    }

    X_INLINE int32 getRandomBox()
    {
        return extraE->nav.cells[RAND_LOGIC(extraE->nav.cellsCount)].boxIndex;
    }

    bool checkZone(int16 boxIndex)
    {
        if (getZones()[boxIndex] != tinfo.zoneIndex)
            return false;

        const Box &b = level.boxes[boxIndex];

        //@TODO blocking

        return (pos.x <= (b.minX << 10)) || (pos.x >= ((b.maxX << 10) - 1)) || 
               (pos.z <= (b.minZ << 10)) || (pos.z >= ((b.maxZ << 10) - 1));
    }

    bool checkStalk(int16 boxIndex)
    {
        const Box &b = level.boxes[boxIndex];

        int32 dx = (((b.minX + b.maxX) << 10) >> 1) - tinfo.target->pos.x;
        int32 dz = (((b.minZ + b.maxZ) << 10) >> 1) - tinfo.target->pos.z;

        if (X_MAX(abs(dx), abs(dz)) > 3072)
            return false;

        int32 qLara = (tinfo.target->angle.y >> 14) + 2;
        int32 qBox = (dz > 0) ? ((dx > 0) ? 2 : 1) : ((dx > 0) ? 3 : 0);

        if (qLara == qBox) // Lara looks at this box
            return false;

        if (abs(qLara - qBox) != 2) // Lara looks in the opposite direction
            return true;

        dx = pos.x - tinfo.target->pos.x;
        dz = pos.z - tinfo.target->pos.z;

        int32 qEnemy = (dz > 0) ? ((dx > 0) ? 2 : 1) : ((dx > 0) ? 3 : 0);

        return qLara != qEnemy; // Lara looks at enemy
    }

    bool checkEscape(int16 boxIndex)
    {
        const Box &b = level.boxes[boxIndex];

        int32 dx = (((b.minX + b.maxX) << 10) >> 1) - tinfo.target->pos.x;
        int32 dz = (((b.minZ + b.maxZ) << 10) >> 1) - tinfo.target->pos.z;

        if (X_MAX(abs(dx), abs(dz)) < 5120)
            return false;

        int32 px = pos.x - tinfo.target->pos.x;
        int32 pz = pos.z - tinfo.target->pos.z;

        return !(((dx ^ px) & 0x80000000) && ((dz ^ pz) & 0x80000000));
    }

    const uint16* getZones()
    {
        return level.zones[gSaveGame.flipped][extraE->nav.zoneType];
    }

    void bite(int32 damage, const vec3i &offset, int32 joint)
    {
        if (!tinfo.target)
            return;
        
        vec3i fxPos = pos + getJoint(joint, offset);
        fxBlood(fxPos, 0, 0);
        
        tinfo.target->hit(damage, offset, 0);
    }

    bool targetIsVisible(int32 maxDist) const
    {
        return tinfo.front && tinfo.dist < maxDist;
    }

    void setFly(bool fly, bool drop)
    {
        const int32 DROP_FLY = 20 * 1024;

        int32 zoneType = extraE->nav.zoneType;

        extraE->nav.stepHeight = fly ? DROP_FLY : 256;
        extraE->nav.dropHeight = (fly || drop) ? -DROP_FLY : -256;
        extraE->nav.vSpeed = fly ? 17 : 0; // 512 per second

        if ((zoneType == ZONE_FLY) != fly) {
            extraE->nav.init(room->getSector(pos.x, pos.z)->boxIndex);
        }
    }

    // Lara can be reached on foot, even if the enemy is flying now
    bool checkZoneGround()
    {
        const uint16* zones = level.zones[gSaveGame.flipped][ZONE_GROUND_1];
        return zones[tinfo.boxIndex] == zones[tinfo.boxIndexTarget];
    }

    void bulletShot(ItemType bulletType, int32 joint, const vec3i &offset, int32 spread)
    {
        vec3i p = pos + getJoint(joint, offset);

        ItemObj* bullet = ItemObj::add(bulletType, room, p, 0);

        if (!bullet)
            return;

        const AABBs &box = tinfo.target->getBoundingBox(false);

        vec3i d = tinfo.target->pos - p;
        d.y += (box.minY + box.maxY) >> 1;

        bullet->angle.x = phd_atan(fastLength(d.x, d.z), -d.y) + RAND_LOGIC(ANGLE(3)) - ANGLE(3) / 2;
        bullet->angle.y = phd_atan(d.z, d.x) + RAND_LOGIC(ANGLE(3)) - ANGLE(3) / 2;
        if (spread) {
            bullet->angle.y += RAND_LOGIC(spread * 2) - spread;
        }
        bullet->intensity = 0;
        bullet->flags |= ITEM_FLAG_STATUS_ACTIVE;
        bullet->activate();
    }

    void humanShot(int32 damage)
    {
        if (!tinfo.target || tinfo.target->health <= 0)
            return;

        if (tinfo.dist < HUMAN_DIST_SHOT)
        {
            int32 threshold = ((HUMAN_DIST_SHOT - tinfo.dist) << 14) / HUMAN_DIST_SHOT - (1 << 13);
            if (rand_logic() < threshold)
            {
                tinfo.target->hit(damage, tinfo.target->pos, 0);
                fxBlood(tinfo.target->pos, 0, 0);
                return;
            }
        }

        vec3i p = tinfo.target->pos;
        p.x += RAND_LOGIC(512) - 256;
        p.z += RAND_LOGIC(512) - 256;
        fxRicochet(tinfo.target->room, p, true);
    }

    void updateLocation()
    {
        Room* oldRoom = room;

        updateRoom();

        int32 h = pos.y - roomFloor; 
        bool badPos = (h > extraE->nav.stepHeight) || (h < extraE->nav.dropHeight);

        if (!badPos)
        {
            if (extraE->nav.zoneType == ZONE_FLY)
            {
                int32 dy = X_CLAMP(tinfo.waypoint.y - pos.y, -extraE->nav.vSpeed, extraE->nav.vSpeed);
                int32 y = pos.y + dy;

                const Sector* sector = room->getSector(pos.x, pos.z);

                int32 floor = sector->getFloor(pos.x, y, pos.z);
                if (y > floor)
                {
                    if (pos.y > floor)
                    {
                        pos.x = tinfo.pos.x;
                        pos.z = tinfo.pos.z;
                        dy = -extraE->nav.vSpeed; // go up
                    } else {
                        pos.y = floor;
                        dy = 0;
                    }
                }

                int32 ceiling = sector->getCeiling(pos.x, y, pos.z);
                if (y < ceiling)
                {
                    if (pos.y < ceiling)
                    {
                        pos.x = tinfo.pos.x;
                        pos.z = tinfo.pos.z;
                        dy = extraE->nav.vSpeed; // go down
                    } else {
                        pos.y = ceiling;
                        dy = 0;
                    }
                }

                // update vertical position
                pos.y += dy;

                // update pitch
                int32 pitch = 0;
                if (hSpeed) {
                    pitch = phd_atan(hSpeed, -dy);
                }
                angle.x = angleLerp(angle.x, pitch, ANGLE_1);

                updateRoom();
            } else {
                if (pos.y > roomFloor) {
                    pos.y = roomFloor;
                } else if (pos.y < roomFloor - 64) {
                    pos.y += 64;
                } else {
                    pos.y = roomFloor;
                }
            }
        }

        if (!badPos) // check for enemy vs enemy collision
        {
            ItemObj* item = room->firstItem;
            while (item)
            {
                if (item->type != ITEM_LARA && item != this && item->health > 0 && ((item->flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_ACTIVE))
                {
                    int32 dx = item->pos.x - pos.x;
                    int32 dz = item->pos.z - pos.z;
                    int32 d = fastLength(dx, dz);

                    if ((d < (radius << 1)) && hSpeed)
                    {
                        tinfo.turn = ANGLE(8);
                        badPos = true;
                        break;
                    }
                }
                item = item->nextItem;
            }
        }

        if (!badPos) // check for wrong zone or wall
        {
            const uint16* zones = getZones();
            uint32 boxIndex = room->getSector(pos.x, pos.z)->boxIndex;
            badPos = (boxIndex == NO_BOX) || (tinfo.zoneIndex != zones[boxIndex]);
        }

        if (badPos)
        {
            angle.y += tinfo.turn; // apply turn again for double rotation speed if blocked by something
            pos = tinfo.pos;

            if (room != oldRoom)
            {
                room->remove(this);
                oldRoom->add(this);
            }
        }

    #ifdef _DEBUG
        {// TODO investigate enemies respawn
            const Sector* sector = room->getSector(pos.x, pos.z);
            ASSERT(sector->boxIndex != NO_BOX);
        }
    #endif
    }

    virtual void activateLoaded()
    {
        int32 oldHealth = health;

        if (health <= 0 && health != NOT_ENEMY) { // it was dying, it has to finish
            health = 1;
        }
        activate();

        health = oldHealth;
    }

    virtual void activate()
    {
        if (health <= 0)
            return;

        ItemObj::activate();

        if (!enable(!(flags & ITEM_FLAG_STATUS))) {
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
        }
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        ASSERT(health > 0);

        health -= damage;

        if (health > 0)
        {
            if (soundId) {
                soundPlay(soundId, &pos);
            }
        } else {
            gSaveGame.kills++;
        #ifdef HIDE_CORPSES
            corpseTimer = HIDE_CORPSES;
        #endif
        }

        if (type != ITEM_MUMMY) {
            fxBlood(point, 0, 0);
        }

        flags |= ITEM_FLAG_INJURED;
    }

    virtual void collide(Lara* lara, CollisionInfo* cinfo)
    {
        if (!extraE) // disabled
            return;

        if (!updateHitMask(lara, cinfo))
            return;

        if (!cinfo->enemyPush)
            return;
        
        int32 r = cinfo->radius;
        cinfo->radius = 0;
        collidePush(lara, cinfo, true);
        cinfo->radius = r;
    }

    virtual void update()
    {
        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INVISIBLE)
        {
            if (!enable(false))
                return;
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_ACTIVE;
        }

    #ifdef HIDE_CORPSES
        if ((health <= 0) && !corpseTimer--)
        {
            deactivate();
            flags &= ~ITEM_FLAG_STATUS;
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
        }
    #endif

        if (!extraE)
            return;

        updateTargetInfo();

        if (health > 0)
        {
            updateMood();
            updateNavigation();
        }

        goalState = updateState();

        animProcess();

        updateLocation();

        extraE->rotHead = angleLerp(extraE->rotHead, tinfo.rotHead, ANGLE(5));
        angle.z += X_CLAMP((tinfo.tilt << 2) - angle.z, -ANGLE(3), ANGLE(3));
        angle.y += tinfo.turn;

        if ((flags & ITEM_FLAG_STATUS) == ITEM_FLAG_STATUS_INACTIVE)
        {
            flags &= ~ITEM_FLAG_COLLISION;
            health = NOT_ENEMY;
            disable();
        #ifndef HIDE_CORPSES
            deactivate();
        #endif
        }
    }

    virtual int32 updateState()
    {
        return goalState;
    }

    virtual void initExtra()
    {
        // empty
    }

    struct EnemySave {
        int16 vSpeed;
        int16 hSpeed;
        int16 health;
        uint8 mood;
        uint8 waterState;
    };

    virtual uint8* save(uint8* data)
    {
        data = ItemObj::save(data);
        
        EnemySave* sg = (EnemySave*)data;

        sg->vSpeed = vSpeed;
        sg->hSpeed = hSpeed;
        sg->health = health;
        sg->mood = uint8(mood);
        sg->waterState = waterState;

        return data + sizeof(EnemySave);
    }

    virtual uint8* load(uint8* data)
    {
        data = ItemObj::load(data);

        EnemySave* sg = (EnemySave*)data;

        vSpeed = sg->vSpeed;
        hSpeed = sg->hSpeed;
        health = sg->health;
        mood = sg->mood;
        waterState = sg->waterState;

        return data + sizeof(EnemySave);
    }
};


struct Doppelganger : Enemy
{
    enum { ANIM_FALL = 34 };

    Doppelganger(Room* room) : Enemy(room, LARA_MAX_HEALTH, 341, 250, 0) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Lara* lara = getLara(pos);
        if (lara)
            lara->hit(damage * 10, point, 0);
    }

    virtual void update()
    {
        Lara* lara = getLara(pos);
        if (!lara)
            return;

        if (!enable(false))
            return;

        if (!(flags & ITEM_FLAG_GRAVITY))
        {
            static const vec3i center = _vec3i(36864, 0, 61440);
            pos.x = center.x * 2 - lara->pos.x;
            pos.y = lara->pos.y;
            pos.z = center.z * 2 - lara->pos.z;
            angle = lara->angle;
            angle.y -= ANGLE_180;

            animIndex = lara->animIndex;
            frameIndex = lara->frameIndex;

            int32 laraH = lara->pos.y - lara->roomFloor;
            int32 selfFloor = room->getSector(pos.x, pos.z)->getFloor(pos.x, pos.y, pos.z);
            int32 selfH = selfFloor - pos.y;

            if (lara->waterState == WATER_STATE_ABOVE && selfH > 1024 && laraH < 256)
            {
                animSet(ANIM_FALL, true);
                flags |= ITEM_FLAG_GRAVITY;
                vSpeed = 0;
            }
            else
            {
                updateRoom();
                return;
            }
        }

        vSpeed += GRAVITY;
        pos.y += vSpeed;
        animProcess();
        updateRoom();

        int32 floor = room->getSector(pos.x, pos.z)->getFloor(pos.x, pos.y, pos.z);
        if (floor != WALL && pos.y >= floor - 128)
        {
            flags &= ~ITEM_FLAG_GRAVITY;
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
            deactivate();
        }
    }
};


struct Wolf : Enemy
{
    enum {
        HIT_MASK = 0x774F,  // body, head, front legs

        DIST_STALK = 1023 * 3,
        DIST_BITE = 345,
        DIST_ATTACK = 1024 + 512,

        DAMAGE_BITE = 100,
        DAMAGE_ATTACK = 50,

        ANIM_DEATH = 20,
        ANIM_DEATH_RUN = 21,
        ANIM_DEATH_JUMP = 22
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_JUMP, // unused
        STATE_STALK,
        STATE_ATTACK,
        STATE_HOWL,
        STATE_SLEEP,
        STATE_GROWL,
        STATE_TURN, // unused
        STATE_DEATH,
        STATE_BITE
    };

    Wolf(Room* room) : Enemy(room, 6, 341, 375, AGGRESSION_LVL_2)
    {
        frameIndex = level.anims[animIndex].frameEnd - 1;
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, SND_HIT_WOLF);

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH + RAND_LOGIC(3), true);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                return STATE_WALK;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                tinfo.tilt = tinfo.turn >> 1;

                if (mood != MOOD_SLEEP) {
                    nextState = STATE_NONE;
                    return STATE_STALK;
                }
                if (rand_logic() < 0x20) {
                    nextState = STATE_SLEEP;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                tinfo.tilt = tinfo.turn;

                if (tinfo.front && tinfo.dist < DIST_ATTACK)
                {
                    if (tinfo.dist <= (DIST_ATTACK >> 1) && !tinfo.behind)
                    {
                        nextState = STATE_NONE;
                        return STATE_ATTACK;
                    }
                    nextState = STATE_STALK;
                    return STATE_GROWL;
                }
                if (mood == MOOD_STALK && tinfo.dist < DIST_STALK)
                {
                    nextState = STATE_STALK;
                    return STATE_GROWL;
                }
                if (mood == MOOD_SLEEP)
                    return STATE_GROWL;
                break;
            }

            case STATE_STALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;

                if (mood == MOOD_ESCAPE)
                    return STATE_RUN;
                if ((tinfo.dist < DIST_BITE) && tinfo.canAttack && (tinfo.target->health > 0))
                    return STATE_BITE;
                if (tinfo.dist > DIST_STALK)
                    return STATE_RUN;
                if (mood == MOOD_ATTACK)
                {
                    if (!tinfo.front || (tinfo.dist > DIST_ATTACK) || tinfo.behind)
                        return STATE_RUN;
                    break;
                }
                if (rand_logic() < 0x180)
                {
                    nextState = STATE_HOWL;
                    return STATE_GROWL;
                }
                if (mood == MOOD_SLEEP)
                    return STATE_GROWL;
                break;
            }

            case STATE_SLEEP:
            {
                if ((mood == MOOD_ESCAPE) || checkZone())
                    nextState = STATE_GROWL;
                else if (rand_logic() < 0x20)
                    nextState = STATE_WALK;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_GROWL:
            {
                if (nextState)
                    return nextState;
                if (mood == MOOD_ESCAPE)
                    return STATE_RUN;
                if (tinfo.dist < DIST_BITE && tinfo.canAttack && (tinfo.target->health > 0))
                    return STATE_BITE;
                if (mood == MOOD_STALK)
                    return STATE_STALK;
                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                return STATE_RUN;
            }

            case STATE_ATTACK:
            {
                tinfo.tilt = tinfo.turn;

                if (!nextState && (hitMask & HIT_MASK)) {
                    bite(DAMAGE_ATTACK, _vec3i(0, -14, 174), 6);
                    nextState = STATE_RUN;
                }
                return STATE_RUN;
            }

            case STATE_BITE:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    bite(DAMAGE_BITE, _vec3i(0, -14, 174), 6);
                    nextState = STATE_GROWL;
                }
                return STATE_RUN;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -1024;
    }
};


struct Bear : Enemy
{
    enum {
        HIT_MASK = 0x2406C, // front legs and head

        DAMAGE_FALL = 200,
        DAMAGE_BITE = 200,
        DAMAGE_ATTACK = 400
    };

    enum {
        STATE_NONE   = 0, // WTF?
        STATE_WALK   = 0,
        STATE_STOP   ,
        STATE_HIND   ,
        STATE_RUN    ,
        STATE_HOWL   ,
        STATE_GROWL  ,
        STATE_BITE   ,
        STATE_ATTACK ,
        STATE_EAT    ,
        STATE_DEATH
    };

    Bear(Room* room) : Enemy(room, 20, 341, 500, AGGRESSION_LVL_3)
    {
        flags |= ITEM_FLAG_ANIMATED; // TODO WILD flag
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, SND_HIT_BEAR);
    }

    virtual int32 updateState()
    {
        if (health <= 0)
        {
            switch (state)
            {
                case STATE_HIND:
                    return STATE_HOWL;
                case STATE_WALK:
                case STATE_RUN:
                    return STATE_STOP;
                case STATE_STOP:
                    flags &= ~ITEM_FLAG_REVERSE; // TODO special flag
                    return STATE_DEATH;
                case STATE_HOWL:
                    flags |= ITEM_FLAG_REVERSE;
                    return STATE_DEATH;
                case STATE_DEATH:
                    if ((flags & ITEM_FLAG_REVERSE) && (hitMask & HIT_MASK) && tinfo.target) // fall on Lara 
                    {
                        tinfo.target->hit(DAMAGE_FALL, _vec3i(0, 0, 0), 0);
                        flags &= ~ITEM_FLAG_REVERSE;
                    }
                    return STATE_DEATH;
                default:
                    return goalState;
            }
        }

        // hold the injured flag until death
        if (flags & ITEM_FLAG_INJURED) {
            flags |= ITEM_FLAG_REVERSE;
        } else {
            if (flags & ITEM_FLAG_REVERSE) {
                flags |= ITEM_FLAG_INJURED;
            }
        }

        switch (state)
        {
            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;

                if (tinfo.target->health <= 0 && tinfo.front && (hitMask & HIT_MASK))
                    return nextState = STATE_STOP; // eat lara! >:E

                if (mood != MOOD_SLEEP)
                {
                    if (mood == MOOD_ESCAPE) {
                        nextState = STATE_NONE;
                    }
                    return STATE_STOP;
                }
                
                if (rand_logic() < 0x50)
                {
                    nextState = STATE_GROWL;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_STOP:
            {
                if (tinfo.target->health <= 0)
                    return (tinfo.canAttack && tinfo.dist < 768) ? STATE_EAT : STATE_WALK;
                if (nextState)
                    return nextState;
                return (mood == MOOD_SLEEP) ? STATE_WALK : STATE_RUN;
            }

            case STATE_HIND:
            {
                if (flags & ITEM_FLAG_INJURED) {
                    nextState = STATE_NONE;
                    return STATE_HOWL;
                }
                if (tinfo.front && (hitMask & HIT_MASK))
                    return STATE_HOWL;
                if (mood == MOOD_ESCAPE) {
                    nextState = STATE_NONE;
                    return STATE_HOWL;
                }
                if (mood == MOOD_SLEEP || rand_logic() < 0x50) {
                    nextState = STATE_GROWL;
                    return STATE_HOWL;
                }
                if (tinfo.dist > 2048 || rand_logic() < 0x600) {
                    nextState = STATE_STOP;
                    return STATE_HOWL;
                }
                return STATE_HOWL;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;

                if (hitMask & HIT_MASK) {
                    tinfo.target->hit(3, pos, 0);
                    if (health >= 0) {
                        nextState = STATE_NONE;
                    }
                }

                if (tinfo.target->health <= 0 || mood == MOOD_SLEEP)
                    return STATE_STOP;

                if (!nextState && tinfo.front)
                {
                    if (tinfo.dist < 2048)
                    {
                        if (!(flags & ITEM_FLAG_INJURED) && (rand_logic() < 0x300))
                        {
                            nextState = STATE_HOWL;
                            return STATE_STOP;
                        }
                        if (tinfo.dist < 1024)
                            return STATE_BITE;
                    }
                }
                break;
            }

            case STATE_HOWL:
            {
                if (flags & ITEM_FLAG_INJURED)
                {
                    nextState = STATE_NONE;
                    return STATE_STOP;
                }

                if (nextState)
                    return nextState;

                if (mood == MOOD_SLEEP || mood == MOOD_ESCAPE)
                    return STATE_STOP;

                if (tinfo.canAttack && tinfo.dist < 600)
                    return STATE_ATTACK;

                return STATE_HIND;
            }

            case STATE_BITE:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    bite(DAMAGE_BITE, _vec3i(0, 96, 335), 14);
                    nextState = STATE_STOP;
                }
                break;
            }

            case STATE_ATTACK:
            {
                if (!nextState && (hitMask & HIT_MASK) && tinfo.target) {
                    tinfo.target->hit(DAMAGE_ATTACK, _vec3i(0, 0, 0), 0);
                    nextState = STATE_HOWL;
                }
                break;
            }
        }

        return goalState;
    }
};


struct Bat : Enemy
{
    enum {
        DAMAGE_ATTACK = 2
    };

    enum {
        STATE_NONE,
        STATE_AWAKE,
        STATE_FLY,
        STATE_ATTACK,
        STATE_CIRCLING,
        STATE_DEATH
    };

    Bat(Room* room) : Enemy(room, 1, 102, 0, AGGRESSION_LVL_1) {}

    virtual int32 updateState()
    {
        if (health <= 0)
        {
            hSpeed = 0;
            if (pos.y < roomFloor) {
                flags |= ITEM_FLAG_GRAVITY;
            } else {
                flags &= ~ITEM_FLAG_GRAVITY;
            }

            if (flags & ITEM_FLAG_GRAVITY)
                return STATE_CIRCLING;

            pos.y = roomFloor;
            return STATE_DEATH;
        }

        switch (state)
        {
            case STATE_AWAKE:
            {
                return STATE_FLY;
            }

            case STATE_FLY:
            {
                if (hitMask)
                    return STATE_ATTACK;
                break;
            }

            case STATE_ATTACK:
            {
                if (!hitMask) {
                    mood = MOOD_SLEEP;
                    return STATE_FLY;
                }
                bite(DAMAGE_ATTACK, _vec3i(0, 16, 45), 4);
                break;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 20 * 1024;
        extraE->nav.dropHeight = -20 * 1024;
        extraE->nav.vSpeed = 16;
        extraE->maxTurn = ANGLE(20);
    }
};


struct Crocodile : Enemy
{
    enum {
        HIT_MASK = 0x000003FC,

        DIST_BITE = 435,
        DIST_TURN = 1024 * 3,
        DAMAGE = 25,

        ANIM_DEATH_LAND = 11,
        ANIM_DEATH_WATER = 4
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_RUN,
        STATE_WALK,
        STATE_TURN,
        STATE_BITE,
        STATE_UNUSED,
        STATE_DEATH
    };

    enum {
        STATE_WATER_SWIM = 1,
        STATE_WATER_BITE,
        STATE_WATER_DEATH
    };

    Crocodile(Room* room) : Enemy(room, 20, 341, 600, AGGRESSION_LVL_2) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, 0);

        if (health <= 0) {
            int32 deathAnim = (type == ITEM_CROCODILE_WATER) ? ANIM_DEATH_WATER : ANIM_DEATH_LAND;
            animSet(level.models[type].animIndex + deathAnim, true);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (type == ITEM_CROCODILE_WATER)
        {
            switch (state)
            {
                case STATE_WATER_SWIM:
                {
                    extraE->maxTurn = ENEMY_TURN_5;
                    if (tinfo.front && hitMask)
                        return STATE_WATER_BITE;
                    break;
                }

                case STATE_WATER_BITE:
                {
                    if (hitMask) {
                        if (!nextState) {
                            bite(DAMAGE, _vec3i(5, -21, 467), 9);
                            nextState = STATE_WATER_SWIM;
                        }
                        return goalState;
                    }
                    return STATE_WATER_SWIM;
                }
            }
            return goalState;
        }

        switch (state)
        {
            case STATE_STOP:
            {
                if (tinfo.canAttack && tinfo.dist < DIST_BITE)
                    return STATE_BITE;
                switch (mood)
                {
                    case MOOD_ESCAPE: return STATE_RUN;
                    case MOOD_ATTACK: return (tinfo.front || tinfo.dist < DIST_TURN) ? STATE_RUN : STATE_TURN;
                    case MOOD_STALK:  return STATE_WALK;
                    default: break;
                }
                break;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.front && (hitMask & HIT_MASK))
                    return STATE_STOP;
                switch (mood)
                {
                    case MOOD_SLEEP: return STATE_STOP;
                    case MOOD_STALK: return STATE_WALK;
                    case MOOD_ATTACK:
                        if (tinfo.dist > DIST_TURN && !tinfo.front)
                            return STATE_STOP;
                        break;
                    default: break;
                }
                break;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (tinfo.front && (hitMask & HIT_MASK))
                    return STATE_STOP;
                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                if (mood == MOOD_ATTACK || mood == MOOD_ESCAPE)
                    return STATE_RUN;
                break;
            }

            case STATE_TURN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.front)
                    return STATE_WALK;
                break;
            }

            case STATE_BITE:
            {
                if (!nextState) {
                    bite(DAMAGE, _vec3i(5, -21, 467), 9);
                    nextState = STATE_STOP;
                }
                break;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        if (type == ITEM_CROCODILE_LAND) {
            extraE->nav.stepHeight = 256;
            extraE->nav.dropHeight = -256;
        } else {
            extraE->nav.stepHeight = 20 * 1024;
            extraE->nav.dropHeight = -20 * 1024;
            extraE->nav.vSpeed = 16;
        }
    }
};


struct Lion : Enemy
{
    enum {
        HIT_MASK = 0x380066,

        DIST_ATTACK = 1024,
        DAMAGE_ATTACK = 150,
        DAMAGE_BITE = 250,

        ANIM_DEATH_LION = 7,
        ANIM_DEATH_PUMA = 4
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_ATTACK,
        STATE_DEATH,
        STATE_ROAR,
        STATE_BITE
    };

    Lion(Room* room) : Enemy(room, 1, 341, 400, AGGRESSION_LVL_2)
    {
        switch (type)
        {
            case ITEM_LION_MALE   : health = 30; aggression = AGGRESSION_LVL_MAX; break;
            case ITEM_LION_FEMALE : health = 25; break;
            case ITEM_PUMA        : health = 40; break;
        }
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, (type == ITEM_PUMA) ? 0 : SND_HIT_LION);

        if (health <= 0) {
            int32 deathAnim = (type == ITEM_PUMA) ? ANIM_DEATH_PUMA : ANIM_DEATH_LION;
            animSet(level.models[type].animIndex + deathAnim + RAND_LOGIC(2), true);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (mood == MOOD_SLEEP)
                    return STATE_WALK;
                if (tinfo.front && (hitMask & HIT_MASK))
                    return STATE_BITE;
                if (tinfo.front && tinfo.dist < DIST_ATTACK)
                    return STATE_ATTACK;
                return STATE_RUN;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (mood != MOOD_SLEEP)
                    return STATE_STOP;
                if (rand_logic() < 0x20) {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if ((mood == MOOD_SLEEP) ||
                    (tinfo.front && tinfo.dist < DIST_ATTACK) ||
                    (tinfo.front && (hitMask & HIT_MASK)))
                    return STATE_STOP;
                if (mood == MOOD_ESCAPE && rand_logic() < 0x20) {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_ATTACK:
            case STATE_BITE:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    bite((state == STATE_ATTACK) ? DAMAGE_ATTACK : DAMAGE_BITE,
                         _vec3i(-2, -10, 132), 21);
                    nextState = STATE_STOP;
                }
                break;
            }

            case STATE_ROAR:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                break;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -1024;
    }
};


struct Gorilla : Enemy
{
    enum {
        HIT_MASK = 0x00FF00,

        DIST_ATTACK = 430,
        DIST_AGGRESSION = 2048,
        DAMAGE = 15,

        ANIM_DEATH = 7,

        FLAG_ATTACK = 1,
        FLAG_LEFT = 2,
        FLAG_RIGHT = 4
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_UNUSED,
        STATE_RUN,
        STATE_ATTACK,
        STATE_DEATH,
        STATE_IDLE1,
        STATE_IDLE2,
        STATE_LEFT,
        STATE_RIGHT,
        STATE_JUMP,
        STATE_CLIMB
    };

    Gorilla(Room* room) : Enemy(room, 22, 341, 250, AGGRESSION_LVL_MAX) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, soundId);
        extraE->_reserved |= FLAG_ATTACK;

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH + RAND_LOGIC(2), true);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        if (tinfo.dist < DIST_AGGRESSION)
            extraE->_reserved |= FLAG_ATTACK;

        /* PC gorilla strafe: apply yaw when leaving LEFT/RIGHT poses. */
        if (state == STATE_STOP)
        {
            if (extraE->_reserved & FLAG_LEFT)
                angle.y += ANGLE_90;
            if (extraE->_reserved & FLAG_RIGHT)
                angle.y -= ANGLE_90;
            extraE->_reserved &= ~(FLAG_LEFT | FLAG_RIGHT);
        }
        else if (state == STATE_LEFT && !(extraE->_reserved & FLAG_LEFT))
        {
            extraE->_reserved |= FLAG_LEFT;
            angle.y -= ANGLE_90;
        }
        else if (state == STATE_RIGHT && !(extraE->_reserved & FLAG_RIGHT))
        {
            extraE->_reserved |= FLAG_RIGHT;
            angle.y += ANGLE_90;
        }

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK)
                    return STATE_ATTACK;
                if (!(extraE->_reserved & FLAG_ATTACK) &&
                    (tinfo.zoneIndex == tinfo.zoneIndexTarget) && tinfo.front)
                {
                    int32 r = RAND_LOGIC(512);
                    if (r < 120) return STATE_JUMP;
                    if (r < 240) return STATE_IDLE1;
                    if (r < 360) return STATE_IDLE2;
                    if (r < 480) return STATE_RUN;
                    return (r & 1) ? STATE_LEFT : STATE_RIGHT;
                }
                return STATE_RUN;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (!(extraE->_reserved & FLAG_ATTACK) && tinfo.front)
                    return STATE_STOP;
                if (tinfo.front && (hitMask & HIT_MASK)) {
                    nextState = STATE_ATTACK;
                    return STATE_STOP;
                }
                if (mood != MOOD_ESCAPE)
                {
                    int32 r = RAND_LOGIC(512);
                    if (r < 160)
                        nextState = STATE_JUMP;
                    else if (r < 320)
                        nextState = STATE_IDLE1;
                    else if (r < 480)
                        nextState = STATE_IDLE2;
                    else
                        break;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_ATTACK:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    bite(DAMAGE, _vec3i(0, -19, 75), 15);
                    nextState = STATE_STOP;
                }
                break;
            }

            case STATE_LEFT:
            case STATE_RIGHT:
                return STATE_STOP;
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 1024;
        extraE->nav.dropHeight = -1024;
        extraE->_reserved = 0;
    }
};


struct Rat : Enemy
{
    enum {
        HIT_MASK = 0x0300018F,

        DIST_BITE = 341,
        DIST_ATTACK = 1536,
        DAMAGE = 20,

        ANIM_DEATH_LAND = 8,
        SWIM_SPEED = 32,

        ANIM_DEATH_WATER = 2
    };

    enum {
        /* Land (ITEM_RAT_LAND) */
        STATE_NONE,
        STATE_STOP,
        STATE_ATTACK,
        STATE_RUN,
        STATE_BITE,
        STATE_DEATH,
        STATE_WAIT
    };

    enum {
        /* Water (ITEM_RAT_WATER) — same numeric IDs as TR anim set */
        STATE_WATER_SWIM = 1,
        STATE_WATER_BITE,
        STATE_WATER_DEATH
    };

    Rat(Room* room) : Enemy(room, 5, 204, 200, AGGRESSION_LVL_2) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, SND_HIT_RAT);

        if (health <= 0) {
            int32 deathAnim = (type == ITEM_RAT_WATER) ? ANIM_DEATH_WATER : ANIM_DEATH_LAND;
            animSet(level.models[type].animIndex + deathAnim, true);
        }
    }

    // same rat, land and water models are replaced on the go like in the original game
    void setModel(ItemType newType)
    {
        if (level.models[newType].count <= 0)
            return;

        type = newType;
        animSet(level.models[type].animIndex, true);
        goalState = state;
        nextState = 0;

        if (health <= 0) { // already dead
            animSet(level.models[type].animIndex + ((type == ITEM_RAT_WATER) ? ANIM_DEATH_WATER : ANIM_DEATH_LAND), true);
            goalState = state;
        }
    }

    virtual void update()
    {
        int32 waterLevel = getWaterLevel();

        if (extraE)
        {
            if ((type == ITEM_RAT_WATER) && (waterLevel == WALL)) {
                setModel(ITEM_RAT_LAND);
            } else if ((type == ITEM_RAT_LAND) && (waterLevel != WALL) && (pos.y > waterLevel)) {
                setModel(ITEM_RAT_WATER);
            }
        }

        if ((type != ITEM_RAT_WATER) || (waterLevel == WALL))
        {
            Enemy::update();
            return;
        }

        // navigate along the bottom, but stay on the water surface
        int32 y = pos.y;
        pos.y = room->getSector(pos.x, pos.z)->getFloor(pos.x, pos.y, pos.z);

        Enemy::update();

        waterLevel = getWaterLevel();
        if (waterLevel == WALL) {
            waterLevel = pos.y;
        }
        pos.y = y + X_CLAMP(waterLevel - y, -SWIM_SPEED, SWIM_SPEED);
        updateRoom();
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (type == ITEM_RAT_WATER)
        {
            switch (state)
            {
                case STATE_WATER_SWIM:
                {
                    extraE->maxTurn = ENEMY_TURN_5;
                    if (tinfo.front && (hitMask & HIT_MASK))
                        return STATE_WATER_BITE;
                    break;
                }

                case STATE_WATER_BITE:
                {
                    if (!nextState && tinfo.front && (hitMask & HIT_MASK)) {
                        bite(DAMAGE, _vec3i(0, -11, 108), 3);
                        nextState = STATE_WATER_SWIM;
                    }
                    return STATE_NONE;
                }
            }
            return goalState;
        }

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (tinfo.canAttack && tinfo.dist < DIST_BITE)
                    return STATE_BITE;
                return STATE_RUN;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.front && (hitMask & HIT_MASK))
                    return STATE_STOP;
                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK)
                    return STATE_ATTACK;
                if (tinfo.front && rand_logic() < 0x180) {
                    nextState = STATE_WAIT;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_ATTACK:
            case STATE_BITE:
            {
                if (!nextState && tinfo.front && (hitMask & HIT_MASK)) {
                    bite(DAMAGE, _vec3i(0, -11, 108), 3);
                    nextState = (state == STATE_ATTACK) ? STATE_RUN : STATE_STOP;
                }
                break;
            }

            case STATE_WAIT:
            {
                if (mood == MOOD_SLEEP || rand_logic() < 0x180)
                    return STATE_STOP;
                break;
            }
        }

        return goalState;
    }
};


struct Rex : Enemy
{
    enum {
        HIT_MASK = 0x00003000,  // head
        DIST_BITE = 1500,
        DIST_WALK = 4096,
        DIST_RUN = 5120,
        DAMAGE_RUN = 10,
        DAMAGE_WALK = 1,
        DAMAGE_FATAL = 1000
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_UNUSED,
        STATE_DEATH,
        STATE_ROAR,
        STATE_BITE,
        STATE_FATAL
    };

    Rex(Room* room) : Enemy(room, 100, 341, 2000, AGGRESSION_LVL_MAX) {}

    virtual int32 updateState()
    {
        if (health <= 0) {
            return (state == STATE_STOP) ? STATE_DEATH : STATE_STOP;
        }

        extraE->rotNeck = (extraE->rotHead >>= 1);

        if (hitMask)
        {
            tinfo.target->hit((state == STATE_RUN) ? DAMAGE_RUN : DAMAGE_WALK, _vec3i(0, 0, 0), 0);
        }

        bool walk = (tinfo.canAttack && (tinfo.dist > DIST_BITE) && (tinfo.dist < DIST_WALK)) ||
                    (tinfo.behind && !tinfo.front && (mood != MOOD_ESCAPE));

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (tinfo.canAttack && (tinfo.dist < DIST_BITE))
                    return STATE_BITE;
                if ((mood == MOOD_SLEEP) || walk)
                    return STATE_WALK;
                return STATE_RUN;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if ((mood != MOOD_SLEEP) && !walk)
                    return STATE_STOP;
                if (tinfo.front && (rand_logic() < 0x200))
                {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_4;
                if (((tinfo.dist < DIST_RUN) && tinfo.canAttack) || walk)
                    return STATE_STOP;
                if ((mood != MOOD_ESCAPE) && tinfo.front && (rand_logic() < 0x200))
                {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }
                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                break;
            }

            case STATE_BITE:
            {
                nextState = STATE_WALK;
                if (hitMask & HIT_MASK)
                {
                    angle.x = 0;
                    angle.z = 0;

                    tinfo.target->pos = pos;
                    tinfo.target->angle = angle;
                    tinfo.target->flags &= ~ITEM_FLAG_GRAVITY;
                    tinfo.target->hit(DAMAGE_FATAL, _vec3i(0, 0, 0), 0);
                    tinfo.target->meshSwap(ITEM_LARA_SPEC, 0xFFFFFFFF);
                    tinfo.target->animSet(level.models[ITEM_LARA_SPEC].animIndex + 1, true);

                    if (tinfo.target->room != room)
                    {
                        tinfo.target->room->remove(tinfo.target);
                        room->add(tinfo.target);
                    }

                    return STATE_FATAL;
                }
                break;
            }
        }

        return goalState;
    }
};


struct Raptor : Enemy
{
    enum {
        HIT_MASK = 0xFF7C00,  // hands and head

        DIST_BITE = 680,
        DIST_ATTACK = 1536,

        DAMAGE_ATTACK = 100,

        ANIM_DEATH_1 = 9,
        ANIM_DEATH_2 = 10
    };

    enum {
        STATE_NONE = 0,
        STATE_DEATH = 0,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_ATTACK_1,
        STATE_UNUSED,
        STATE_ROAR,
        STATE_ATTACK_2,
        STATE_BITE
    };

    Raptor(Room* room) : Enemy(room, 20, 341, 400, AGGRESSION_LVL_3) {}

    virtual void hit(int32 damage, const vec3i& point, int32 soundId)
    {
        Enemy::hit(damage, point, 0);

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH_1 + RAND_LOGIC(2), true);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        switch (state)
        {
            case STATE_STOP: {
                if (nextState)
                    return nextState;
                if ((hitMask & HIT_MASK) || (tinfo.canAttack && tinfo.dist < DIST_BITE))
                    return STATE_BITE;
                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK)
                    return STATE_ATTACK_1;
                if (mood == MOOD_SLEEP)
                    return STATE_WALK;
                return STATE_RUN;
            }

            case STATE_WALK: {
                extraE->maxTurn = ENEMY_TURN_1;
                tinfo.tilt = tinfo.turn >> 1;

                if (mood != MOOD_SLEEP)
                    return STATE_STOP;

                if (rand_logic() < 0x100) {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_RUN: {
                extraE->maxTurn = ENEMY_TURN_4;
                tinfo.tilt = tinfo.turn;

                if (hitMask & HIT_MASK)
                    return STATE_STOP;

                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK)
                {
                    if (goalState != STATE_RUN)
                        break;
                    return (rand_logic() < 0x2000) ? STATE_STOP : STATE_ATTACK_2;
                }

                if (tinfo.front && (mood != MOOD_ESCAPE) && (rand_logic() < 0x100))
                {
                    nextState = STATE_ROAR;
                    return STATE_STOP;
                }

                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                break;
            }

            case STATE_ATTACK_1:
            case STATE_ATTACK_2:
            case STATE_BITE:
            {
                tinfo.tilt = tinfo.turn;
                if (!nextState && tinfo.front && (hitMask & HIT_MASK)) {
                    bite(DAMAGE_ATTACK, _vec3i(0, 66, 318), 22);
                    nextState = (state == STATE_ATTACK_2) ? STATE_RUN : STATE_STOP;
                }
                break;
            }
        }

        return goalState;
    }
};


struct Human : Enemy
{
    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_AIM,
        STATE_DEATH,
        STATE_WAIT,
        STATE_FIRE
    };

    // items live in a fixed size array, so subclasses must not add any fields
    Human(Room* room, int32 hp) : Enemy(room, hp, 100, 0, AGGRESSION_LVL_MAX) {}

    int32 getDeathAnim() const
    {
        switch (type)
        {
            case ITEM_LARSON : return 15;
            case ITEM_PIERRE : return 12;
            case ITEM_SKATER : return 13;
            case ITEM_COWBOY : return 7;
            case ITEM_MR_T   : return 14;
        }
        return -1;
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, soundId);

        int32 animDeath = getDeathAnim();

        if (health <= 0)
        {
            if (animDeath >= 0) {
                animSet(level.models[type].animIndex + animDeath, true);
            }
            onDead(); // drop the items
        }
    }

    virtual void onDead() {}

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (mood == MOOD_SLEEP)
                    return (rand_logic() < 0x0147) ? STATE_WAIT : STATE_WALK;
                if (mood == MOOD_ESCAPE)
                    return STATE_RUN;
                return STATE_WALK;
            }

            case STATE_WAIT:
            {
                if (mood != MOOD_SLEEP)
                    return STATE_STOP;
                if (rand_logic() < 0x0147) {
                    nextState = STATE_WALK;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (mood == MOOD_SLEEP && rand_logic() < 0x0147)
                    nextState = STATE_WAIT;
                else if (mood == MOOD_ESCAPE)
                    nextState = STATE_RUN;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (!tinfo.front || tinfo.dist > HUMAN_DIST_WALK)
                    nextState = STATE_RUN;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (mood == MOOD_SLEEP && rand_logic() < 0x0147)
                    nextState = STATE_WAIT;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.front && tinfo.dist < HUMAN_DIST_WALK)
                    nextState = STATE_WALK;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_AIM:
            {
                if (nextState)
                    return nextState;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_FIRE;
                return STATE_STOP;
            }

            case STATE_FIRE:
            {
                if (!nextState) {
                    humanShot(50);
                    nextState = STATE_AIM;
                }
                if (mood == MOOD_ESCAPE || !tinfo.target || tinfo.target->health <= 0)
                    nextState = STATE_STOP;
                break;
            }
        }

        return goalState;
    }
};


struct Mutant : Enemy
{
    enum {
        HIT_MASK = 0x0678,

        DIST_ATTACK_1 = 512,
        DIST_ATTACK_2 = 1536,
        DIST_ATTACK_3 = 512,
        DIST_STALK = (4096 + 512),

        FLAG_FLY      = 1,
        FLAG_BULLET_1 = 2,
        FLAG_BULLET_2 = 4,

        WINGS_MASK = 0x001F8000, // meshes 15..20
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_ATTACK_1,
        STATE_DEATH,
        STATE_LOOKING,
        STATE_ATTACK_2,
        STATE_ATTACK_3,
        STATE_AIM_1,
        STATE_AIM_2,
        STATE_FIRE,
        STATE_IDLE,
        STATE_FLY
    };

    Mutant(Room* room) : Enemy(room, 50, 341, 250, AGGRESSION_LVL_MAX)
    {
        if (type != ITEM_MUTANT_1)
        {
            visibleMask = ~WINGS_MASK;
            aggression = AGGRESSION_LVL_2;
        }
    }

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, 0);
    }

    virtual void update()
    {
        if (health <= 0 && health != NOT_ENEMY)
        {
            // there is no death animation
            soundPlay(SND_MUTANT_DEATH, &pos);

            for (int32 i = 1; i < 15; i += 3) {
                fxBlood(pos + getJoint(i, _vec3i(0, 0, 0)), int16(rand_draw() - ANGLE_90) << 1, 32);
            }
            fxSmoke(pos + getJoint(1, _vec3i(0, 0, 0)));
            explode(100);

            if (extraE) {
                disable();
            }
            deactivate();
            flags |= ITEM_FLAG_STATUS_INVISIBLE;
            flags &= ~ITEM_FLAG_COLLISION;
            health = NOT_ENEMY;
            return;
        }

        Enemy::update();
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        if (type == ITEM_MUTANT_1) // flying mutant
        {
            if (state == STATE_FLY)
            {
                if (mood != MOOD_ESCAPE && checkZoneGround())
                    extraE->_reserved &= ~FLAG_FLY;

                bool fly = (extraE->_reserved & FLAG_FLY) != 0;

                setFly(fly, true);
                extraE->maxTurn = ENEMY_TURN_5;

                // roomFloor can be the one of a wall that stopped it
                if (!fly && pos.y >= roomFloor - 128 && pos.y <= roomFloor + 256)
                    return STATE_STOP;
                return STATE_FLY;
            }

            setFly(false, false);

            if (mood == MOOD_ESCAPE || (!checkZone() && !(extraE->_reserved & (FLAG_BULLET_1 | FLAG_BULLET_2))))
                extraE->_reserved |= FLAG_FLY;
        }

        if (type != ITEM_MUTANT_3)
        {
            if (extraE->_reserved & (FLAG_BULLET_1 | FLAG_BULLET_2))
            {
                if (tinfo.angle > ANGLE(45))
                    extraE->_reserved &= ~(FLAG_BULLET_1 | FLAG_BULLET_2);
            }
            else if (tinfo.angle < ANGLE(45) && state != STATE_FIRE &&
                     (tinfo.dist > HUMAN_DIST_SHOT || !checkZone()) &&
                     targetIsVisible(MAX_SHOT_DIST))
            {
                extraE->_reserved |= (rand_logic() & 1) ? FLAG_BULLET_1 : FLAG_BULLET_2;
            }
        }

        switch (state)
        {
            case STATE_STOP:
            {
                if (extraE->_reserved & FLAG_FLY)
                    return STATE_FLY;
                if ((tinfo.canAttack && tinfo.dist < DIST_ATTACK_3) || (hitMask & HIT_MASK))
                    return STATE_ATTACK_3;
                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK_1)
                    return STATE_ATTACK_1;
                if (extraE->_reserved & FLAG_BULLET_1)
                    return STATE_AIM_1;
                if (extraE->_reserved & FLAG_BULLET_2)
                    return STATE_AIM_2;
                if (mood == MOOD_SLEEP || (mood == MOOD_STALK && tinfo.dist < DIST_STALK))
                    return STATE_LOOKING;
                return STATE_RUN;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (extraE->_reserved)
                    return STATE_STOP;
                if (mood == MOOD_ATTACK || mood == MOOD_ESCAPE)
                    return STATE_STOP;
                if (mood == MOOD_SLEEP || (mood == MOOD_STALK && !checkZone())) {
                    if (rand_logic() < 50)
                        return STATE_LOOKING;
                } else if (mood == MOOD_STALK && tinfo.dist > DIST_STALK) {
                    return STATE_STOP;
                }
                break;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (extraE->_reserved & FLAG_FLY)
                    return STATE_STOP;
                if (hitMask & HIT_MASK)
                    return STATE_STOP;
                if (tinfo.canAttack && tinfo.dist < DIST_ATTACK_1)
                    return STATE_STOP;
                if (tinfo.front && tinfo.dist < DIST_ATTACK_2)
                    return STATE_ATTACK_2;
                if (extraE->_reserved & (FLAG_BULLET_1 | FLAG_BULLET_2))
                    return STATE_STOP;
                if (mood == MOOD_SLEEP || (mood == MOOD_STALK && tinfo.dist < DIST_STALK))
                    return STATE_STOP;
                break;
            }

            case STATE_LOOKING:
            {
                if (extraE->_reserved)
                    return STATE_STOP;
                if (mood == MOOD_SLEEP) {
                    if (rand_logic() < 256)
                        return STATE_WALK;
                } else if (mood == MOOD_STALK) {
                    if (tinfo.dist < DIST_STALK) {
                        if (checkZone() && rand_logic() < 256)
                            return STATE_WALK;
                    } else {
                        return STATE_STOP;
                    }
                } else {
                    return STATE_STOP;
                }
                break;
            }

            case STATE_ATTACK_1:
            case STATE_ATTACK_2:
            case STATE_ATTACK_3:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    int32 damage = (state == STATE_ATTACK_1) ? 150 :
                                   (state == STATE_ATTACK_2) ? 100 : 200;
                    bite(damage, _vec3i(-27, 98, 0), 10);
                    nextState = STATE_STOP;
                }
                break;
            }

            case STATE_AIM_1:
                return (extraE->_reserved & FLAG_BULLET_1) ? STATE_FIRE : STATE_STOP;
            case STATE_AIM_2:
                return (extraE->_reserved & FLAG_BULLET_2) ? STATE_FIRE : STATE_STOP;

            case STATE_FIRE:
            {
                // one shot per attack, this state lasts for several ticks
                if (extraE->_reserved & FLAG_BULLET_1)
                    bulletShot(ITEM_MUTANT_BULLET, 9, _vec3i(-35, 269, 0), 0);
                if (extraE->_reserved & FLAG_BULLET_2)
                    bulletShot(ITEM_CENTAUR_BULLET, 14, _vec3i(51, 213, 0), 0);
                extraE->_reserved &= ~(FLAG_BULLET_1 | FLAG_BULLET_2);
                return STATE_STOP;
            }

            case STATE_IDLE:
                return STATE_STOP;
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->_reserved = 0;
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -256;
    }
};


struct Centaur : Enemy
{
    enum {
        HIT_MASK = 0x030199,
        DIST_RUN = (1024 + 512),
        DAMAGE_BITE = 200,
        ANIM_DEATH = 8
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_FIRE,
        STATE_RUN,
        STATE_AIM,
        STATE_DEATH,
        STATE_IDLE
    };

    Centaur(Room* room) : Enemy(room, 120, 341, 400, AGGRESSION_LVL_MAX) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, soundId);

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH, true);
        }
    }

    virtual void update()
    {
        bool dead = (health <= 0) && (health != NOT_ENEMY);

        Enemy::update();

        if (!dead || health != NOT_ENEMY)
            return;

        // end of the death animation
        soundPlay(SND_MUTANT_DEATH, &pos);
        explode(100);

        flags &= ~ITEM_FLAG_STATUS;
        flags |= ITEM_FLAG_STATUS_INVISIBLE;
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (tinfo.canAttack && tinfo.dist < DIST_RUN)
                    return STATE_RUN;
                if (targetIsVisible(MAX_SHOT_DIST))
                    return STATE_AIM;
                return STATE_RUN;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.canAttack && tinfo.dist < DIST_RUN) {
                    nextState = STATE_IDLE;
                    return STATE_STOP;
                }
                if (targetIsVisible(MAX_SHOT_DIST)) {
                    nextState = STATE_AIM;
                    return STATE_STOP;
                }
                if (rand_logic() < 96) {
                    nextState = STATE_IDLE;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_AIM:
            {
                if (nextState)
                    return nextState;
                if (targetIsVisible(MAX_SHOT_DIST))
                    return STATE_FIRE;
                return STATE_STOP;
            }

            case STATE_FIRE:
            {
                if (!nextState) {
                    bulletShot(ITEM_CENTAUR_BULLET, 13, _vec3i(11, 415, 41), 0);
                    nextState = STATE_AIM;
                }
                break;
            }

            case STATE_IDLE:
            {
                if (!nextState && (hitMask & HIT_MASK)) {
                    bite(DAMAGE_BITE, _vec3i(50, 30, 0), 5);
                    nextState = STATE_STOP;
                }
                break;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -256;
    }
};


struct Mummy : Enemy
{
    enum {
        STATE_NONE,
        STATE_IDLE,
        STATE_FALL
    };

    Mummy(Room* room) : Enemy(room, 18, 341, 250, AGGRESSION_LVL_MAX) {}

    virtual int32 updateState()
    {
        if (state == STATE_IDLE && (health <= 0 || (hitMask && tinfo.target)))
            return STATE_FALL;
        return goalState;
    }

    virtual void initExtra()
    {
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -256;
    }
};


struct Larson : Human
{
    enum { DAMAGE = 50 };

    Larson(Room* room) : Human(room, 50) {}

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (mood == MOOD_SLEEP)
                    return (rand_logic() < 0x0147) ? STATE_WAIT : STATE_WALK;
                if (mood == MOOD_ESCAPE)
                    return STATE_RUN;
                return STATE_WALK;
            }

            case STATE_WAIT:
            {
                if (mood != MOOD_SLEEP)
                    return STATE_STOP;
                if (rand_logic() < 0x0147) {
                    nextState = STATE_WALK;
                    return STATE_STOP;
                }
                break;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (mood == MOOD_SLEEP && rand_logic() < 0x0147)
                    nextState = STATE_WAIT;
                else if (mood == MOOD_ESCAPE)
                    nextState = STATE_RUN;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (!tinfo.front || tinfo.dist > HUMAN_DIST_WALK)
                    nextState = STATE_RUN;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (mood == MOOD_SLEEP && rand_logic() < 0x0147)
                    nextState = STATE_WAIT;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.front && tinfo.dist < HUMAN_DIST_WALK)
                    nextState = STATE_WALK;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_AIM:
            {
                if (nextState)
                    return nextState;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_FIRE;
                return STATE_STOP;
            }

            case STATE_FIRE:
            {
                if (!nextState) {
                    humanShot(DAMAGE);
                    nextState = STATE_AIM;
                }
                if (mood == MOOD_ESCAPE || !tinfo.target || tinfo.target->health <= 0)
                    nextState = STATE_STOP;
                break;
            }
        }

        return goalState;
    }
};


struct Pierre : Human
{
    enum {
        MIN_HEALTH = 40,
        DAMAGE = 25
    };

    Pierre(Room* room) : Human(room, 70) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        if (!(flags & ITEM_FLAG_ONCE) && health - damage <= MIN_HEALTH) { // he runs away until the last meeting
            health = MIN_HEALTH;
            timer++;
            return;
        }

        Human::hit(damage, point, soundId);
    }

    virtual void onDead()
    {
        ItemObj* item;
        item = ItemObj::add(ITEM_MAGNUMS, room, pos, 0);
        if (item) item->activate();
        item = ItemObj::add(ITEM_SCION_PICKUP_DROP, room, pos, 0);
        if (item) item->activate();
        item = ItemObj::add(ITEM_KEY_ITEM_1, room, pos, 0);
        if (item) item->activate();
    }

    virtual void update()
    {
        if (ROOM_FLAG_WATER(room->info->flags))
            timer = 12;

        if (timer > 0)
        {
            timer--;
            if (timer == 0) {
                flags |= ITEM_FLAG_STATUS_INVISIBLE;
                deactivate();
                return;
            }
        }

        Enemy::update();
    }

    virtual int32 updateState()
    {
        if (timer > 0)
            return goalState;

        return Human::updateState();
    }
};


struct Skater : Human
{
    enum {
        DIST_MIN = (1024 + 512),
        DIST_MAX = (1024 * 6),
        DAMAGE_STAND = 50,
        DAMAGE_MOVE = 40,

        STATE_STOP = 0,
        STATE_STAND_FIRE = 1,
        STATE_MOVE = 2,
        STATE_STEP = 3,
        STATE_MOVE_FIRE = 4,
        STATE_DEATH = 5
    };

    Skater(Room* room) : Human(room, 125) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        bool wasStrong = health >= 120;
        Human::hit(damage, point, SND_HIT_SKATER);
        if (wasStrong && health < 120) {
            sndPlayTrack(56);
        }
    }

    virtual void onDead()
    {
        ItemObj* item = ItemObj::add(ITEM_UZIS, room, pos, 0);
        if (item) item->activate();
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        switch (state)
        {
            case STATE_STOP:
            {
                extraE->_reserved = 0;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_STAND_FIRE;
                return STATE_MOVE;
            }

            case STATE_MOVE:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                extraE->_reserved = 0;
                if (rand_logic() < 512)
                    return STATE_STEP;
                if (targetIsVisible(HUMAN_DIST_SHOT)) {
                    if (mood != MOOD_ESCAPE && tinfo.dist > DIST_MIN && tinfo.dist < DIST_MAX)
                        return STATE_STOP;
                    return STATE_MOVE_FIRE;
                }
                break;
            }

            case STATE_STEP:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (rand_logic() < 1024)
                    return STATE_MOVE;
                break;
            }

            case STATE_STAND_FIRE:
            case STATE_MOVE_FIRE:
            {
                if (!extraE->_reserved && targetIsVisible(HUMAN_DIST_SHOT)) {
                    int32 damage = (state == STATE_STAND_FIRE) ? DAMAGE_STAND : DAMAGE_MOVE;
                    humanShot(damage);
                    extraE->_reserved = 1;
                }
                if (mood == MOOD_ESCAPE || tinfo.dist < 1024)
                    return STATE_MOVE;
                break;
            }
        }

        return goalState;
    }
};


struct Cowboy : Human
{
    enum {
        DIST_WALK = (3 * 1024),
        DAMAGE = 70
    };

    Cowboy(Room* room) : Human(room, 150) {}

    virtual void onDead()
    {
        ItemObj* item = ItemObj::add(ITEM_MAGNUMS, room, pos, 0);
        if (item) item->activate();
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_AIM;
                if (mood == MOOD_SLEEP)
                    return STATE_WALK;
                return STATE_RUN;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (mood == MOOD_ESCAPE || !tinfo.front)
                    nextState = STATE_RUN;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.dist > DIST_WALK)
                    nextState = STATE_RUN;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (mood == MOOD_ESCAPE || !tinfo.front)
                    break;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.dist < DIST_WALK && tinfo.front)
                    nextState = STATE_WALK;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_AIM:
            {
                extraE->_reserved = 7;
                if (nextState)
                    return STATE_STOP;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_WAIT;
                return STATE_STOP;
            }

            case STATE_WAIT:
            {
                if (frameIndex != extraE->_reserved && (frameIndex == 0 || frameIndex == 4)) {
                    humanShot(DAMAGE);
                    extraE->_reserved = frameIndex;
                }
                if (mood == MOOD_ESCAPE)
                    nextState = STATE_RUN;
                break;
            }
        }

        return goalState;
    }
};


struct MrT : Human
{
    enum {
        DIST_WALK = (4 * 1024),
        DAMAGE = 150
    };

    MrT(Room* room) : Human(room, 200)
    {
        state = STATE_RUN;
    }

    virtual void onDead()
    {
        ItemObj* item = ItemObj::add(ITEM_SHOTGUN, room, pos, 0);
        if (item) item->activate();
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (nextState == state)
            nextState = STATE_NONE;

        switch (state)
        {
            case STATE_STOP:
            {
                if (nextState)
                    return nextState;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_AIM;
                if (mood == MOOD_SLEEP)
                    return STATE_WALK;
                return STATE_RUN;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (mood == MOOD_ESCAPE || !tinfo.front)
                    nextState = STATE_RUN;
                else if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.dist > DIST_WALK)
                    nextState = STATE_RUN;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_RUN:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (mood == MOOD_ESCAPE || !tinfo.front)
                    break;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    nextState = STATE_AIM;
                else if (tinfo.dist < DIST_WALK && tinfo.front)
                    nextState = STATE_WALK;
                else
                    break;
                return STATE_STOP;
            }

            case STATE_AIM:
            {
                extraE->_reserved = 0;
                if (nextState)
                    return STATE_STOP;
                if (targetIsVisible(HUMAN_DIST_SHOT))
                    return STATE_WAIT;
                return STATE_STOP;
            }

            case STATE_WAIT:
            {
                if (!extraE->_reserved) {
                    humanShot(DAMAGE);
                    extraE->_reserved = 1;
                }
                if (mood == MOOD_ESCAPE)
                    nextState = STATE_RUN;
                break;
            }
        }

        return goalState;
    }
};


struct Natla : Human
{
    enum {
        HEALTH       = 400,
        HEALTH_HALF  = HEALTH / 2,
        HEALTH_FAINT = -8192, // she can not be hit
        TIME_FAINT   = 16 * 30,
        TIME_SHOT_1  = 30,
        TIME_SHOT_2  = 20,
        ANIM_DEATH   = 13,
        TRACK_RISE   = 54
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_FLY,
        STATE_RUN,
        STATE_AIM,
        STATE_FAINT,
        STATE_FIRE,
        STATE_FALL,
        STATE_STAND,
        STATE_DEATH
    };

    enum {
        FLAG_FLY = 1
    };

    Natla(Room* room) : Human(room, HEALTH) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        // she always faints before the second part of the fight
        if (!isSecond() && damage >= health) {
            damage = health - 1;
        }

        Enemy::hit(damage, point, soundId);

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH, true);
            goalState = STATE_DEATH;
        }
    }

    bool isSecond() const
    {
        return state == STATE_FAINT || state == STATE_RUN || state == STATE_STAND || state == STATE_DEATH;
    }

    int32 updateFirst()
    {
        bool canShot = targetIsVisible(HUMAN_DIST_SHOT) && tinfo.target->health > 0;

        timer++;

        if (!canShot) {
            extraE->_reserved |= FLAG_FLY;
        } else if (state == STATE_FLY && rand_logic() < 256) {
            extraE->_reserved &= ~FLAG_FLY;
        }

        bool fly = (extraE->_reserved & FLAG_FLY) != 0;

        switch (state)
        {
            case STATE_STOP:
            {
                setFly(false, false);
                timer = 0;
                return fly ? STATE_FLY : STATE_AIM;
            }

            case STATE_FLY:
            {
                setFly(fly, true);
                extraE->maxTurn = ANGLE(3);

                if (timer >= TIME_SHOT_1)
                {
                    timer = 0;
                    if (tinfo.target->health > 0) {
                        soundPlay(SND_NATLA_SHOT, &pos);
                        bulletShot(ITEM_CENTAUR_BULLET, 4, _vec3i(5, 220, 7), 0);
                    }
                }

                // roomFloor can be the one of a wall that stopped her
                if (!fly && pos.y >= roomFloor - 128 && pos.y <= roomFloor + 256)
                    return STATE_STOP;
                break;
            }

            case STATE_AIM:
            {
                if (nextState)
                    return nextState;
                return canShot ? STATE_FIRE : STATE_STOP;
            }

            case STATE_FIRE:
            {
                if (!nextState)
                {
                    soundPlay(SND_NATLA_SHOT, &pos);
                    bulletShot(ITEM_CENTAUR_BULLET, 4, _vec3i(5, 220, 7), 0);
                    bulletShot(ITEM_CENTAUR_BULLET, 4, _vec3i(5, 220, 7), ANGLE(25));
                    bulletShot(ITEM_CENTAUR_BULLET, 4, _vec3i(5, 220, 7), ANGLE(25));
                    nextState = STATE_STOP;
                }
                break;
            }
        }

        return goalState;
    }

    int32 updateSecond()
    {
        switch (state)
        {
            case STATE_RUN:
            case STATE_STAND:
            {
                setFly(false, false);
                extraE->maxTurn = (state == STATE_RUN) ? ANGLE(6) : ANGLE(3);

                if (++timer >= TIME_SHOT_2)
                {
                    timer = 0;
                    if (tinfo.target->health > 0) {
                        soundPlay(SND_NATLA_SHOT, &pos);
                        bulletShot(ITEM_MUTANT_BULLET, 4, _vec3i(5, 220, 7), 0);
                    }
                }

                if (targetIsVisible(HUMAN_DIST_SHOT) && tinfo.target->health > 0 && abs(tinfo.angle) < ANGLE(30))
                    return STATE_STAND;
                return STATE_RUN;
            }

            case STATE_FLY:
            {
                health = HEALTH_FAINT;
                setFly(false, true);
                return STATE_FALL;
            }

            case STATE_FAINT: // she is getting up
                return STATE_STAND;
        }

        health = HEALTH_FAINT;
        timer = 0;
        return STATE_FAINT;
    }

    virtual int32 updateState()
    {
        if (health > 0)
        {
            if (nextState == state)
                nextState = STATE_NONE;

            int32 next = (health > HEALTH_HALF) ? updateFirst() : updateSecond();

            // she looks at Lara, even when she does not move
            if (state != STATE_RUN && health > 0 && tinfo.target->health > 0) {
                tinfo.turn = X_CLAMP(tinfo.angle, -ANGLE(3), ANGLE(3));
            }

            return next;
        }

        if (health != HEALTH_FAINT)
            return STATE_DEATH;

        if (state == STATE_FAINT)
        {
            setFly(false, false);

            if (++timer >= TIME_FAINT)
            {
                health = HEALTH_HALF;
                timer = 0;
                nextState = STATE_NONE;
                extraE->_reserved = 0;
                sndPlayTrack(TRACK_RISE);
                return STATE_STAND;
            }
        }
        else if (state == STATE_FALL)
        {
            setFly(false, true);

            if (pos.y >= roomFloor && pos.y <= roomFloor + 256) {
                timer = 0;
                return STATE_FAINT;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->_reserved = 0;
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -256;
    }
};


struct Adam : Enemy
{
    enum {
        HIT_MASK_HAND  = 0x3FF8000,
        HIT_MASK_HANDS = 0x3FFFFF0,

        MIN_ANGLE = ANGLE(10),
        MAX_ANGLE = ANGLE(45),
        DIST_ATTACK = 2600,
        DIST_FATAL = 2250,
        DAMAGE_WALK = 5,
        DAMAGE = 500,
        DAMAGE_FATAL = 1000,
        ANIM_DEATH = 13
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_TURN_LEFT,
        STATE_TURN_RIGHT,
        STATE_ATTACK_1,
        STATE_ATTACK_2,
        STATE_ATTACK_3,
        STATE_WALK,
        STATE_BORN,
        STATE_FALL,
        STATE_FATAL
    };

    Adam(Room* room) : Enemy(room, 500, 341, 375, AGGRESSION_LVL_MAX) {}

    virtual void hit(int32 damage, const vec3i &point, int32 soundId)
    {
        Enemy::hit(damage, point, SND_HIT_ADAM);

        if (health <= 0) {
            animSet(level.models[type].animIndex + ANIM_DEATH, true);
        }
    }

    virtual void update()
    {
        if (extraE && health > 0 && (state == STATE_BORN || state == STATE_FALL))
        {
            updateFall();
            return;
        }

        bool dead = (health <= 0) && (health != NOT_ENEMY);

        Enemy::update();

        if (!dead || health != NOT_ENEMY)
            return;

        // end of the death animation, it explodes and opens the way
        soundPlay(SND_MUTANT_DEATH, &pos);

        for (int32 i = 1; i < level.models[type].count; i += 5) {
            fxBlood(pos + getJoint(i, _vec3i(0, 0, 0)), int16(rand_draw() - ANGLE_90) << 1, 64);
        }
        fxExplosion(pos + getJoint(1, _vec3i(0, 0, 0)));
        explode(150);

        flags &= ~ITEM_FLAG_STATUS;
        flags |= ITEM_FLAG_STATUS_INVISIBLE;

        checkHeavyTriggers(pos, room);
    }

    void updateFall() // out of the egg
    {
        if (state == STATE_BORN)
        {
            goalState = STATE_FALL;
            flags |= ITEM_FLAG_GRAVITY;
        }

        animProcess();
        updateRoom();

        if (pos.y < roomFloor)
            return;

        pos.y = roomFloor;
        vSpeed = 0;
        hSpeed = 0;
        flags &= ~ITEM_FLAG_GRAVITY;

        if (state == STATE_FALL)
        {
            goalState = STATE_STOP;
            shakeCameras(500);
        }
    }

    virtual int32 updateState()
    {
        if (health <= 0)
            return goalState;

        if (!tinfo.target || tinfo.target->health <= 0)
            return STATE_STOP;

        // it turns to Lara by itself, even when it does not walk
        tinfo.turn = 0;
        if (state == STATE_STOP || state == STATE_WALK || state == STATE_TURN_LEFT || state == STATE_TURN_RIGHT)
        {
            if (abs(tinfo.angle) > MIN_ANGLE) {
                tinfo.turn = X_CLAMP(tinfo.angle, -ANGLE(3), ANGLE(3));
            }
        }

        if (hitMask)
            tinfo.target->hit(DAMAGE_WALK, _vec3i(0, 0, 0), 0);

        switch (state)
        {
            case STATE_FALL:
                return STATE_STOP;

            case STATE_STOP:
            {
                extraE->_reserved = 0;
                if (tinfo.angle > MAX_ANGLE)
                    return STATE_TURN_RIGHT;
                if (tinfo.angle < -MAX_ANGLE)
                    return STATE_TURN_LEFT;
                if (tinfo.dist < DIST_ATTACK) {
                    if (tinfo.target->health <= DAMAGE) {
                        if (tinfo.dist < DIST_FATAL)
                            return STATE_ATTACK_3;
                    } else {
                        return (rand_logic() & 1) ? STATE_ATTACK_1 : STATE_ATTACK_2;
                    }
                }
                return STATE_WALK;
            }

            case STATE_WALK:
            {
                extraE->maxTurn = ENEMY_TURN_2;
                if (tinfo.dist < DIST_ATTACK ||
                    tinfo.angle > MAX_ANGLE ||
                    tinfo.angle < -MAX_ANGLE)
                    return STATE_STOP;
                break;
            }

            case STATE_TURN_RIGHT:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.angle < MAX_ANGLE)
                    return STATE_STOP;
                break;
            }

            case STATE_TURN_LEFT:
            {
                extraE->maxTurn = ENEMY_TURN_5;
                if (tinfo.angle > -MAX_ANGLE)
                    return STATE_STOP;
                break;
            }

            case STATE_ATTACK_1:
            case STATE_ATTACK_2:
            {
                if (!extraE->_reserved &&
                    ((state == STATE_ATTACK_1 && (hitMask & HIT_MASK_HAND)) ||
                     (state == STATE_ATTACK_2 && (hitMask & HIT_MASK_HANDS))))
                {
                    tinfo.target->hit(DAMAGE, _vec3i(0, 0, 0), 0);
                    extraE->_reserved = 1;
                }
                break;
            }

            case STATE_ATTACK_3:
            {
                if ((hitMask & HIT_MASK_HAND) && tinfo.target->state != Lara::STATE_HANG) {
                    tinfo.target->hit(DAMAGE_FATAL, _vec3i(0, 0, 0), 0);
                    return STATE_FATAL;
                }
                break;
            }
        }

        return goalState;
    }

    virtual void initExtra()
    {
        extraE->_reserved = 0;
        extraE->nav.stepHeight = 256;
        extraE->nav.dropHeight = -256;
    }
};

#endif
