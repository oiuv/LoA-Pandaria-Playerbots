/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#pragma once

// Adapted from AC mod-playerbots, Ai/Raid at 43b4ac64.
// Each rule runs only on its own map. Recheck the mechanic when the queued
// action executes: a cast can end or a minion can lose its aura in the meantime.
#include "AttackActions.h"
#include "EncounterHelpers.h"
#include "GameObject.h"
#include "GenericActions.h"
#include "Group.h"
#include "LastMovementValue.h"
#include "MotionMaster.h"
#include "ReachTargetActions.h"
#include "MovementActions.h"
#include "PlayerbotSpec.h"
#include "Playerbots.h"
#include "Spell.h"
#include "RaidContexts.h"
#include "PlayerbotAI.h"
#include "Strategy.h"
#include "Trigger.h"
#include "SpellAuras.h"
#include "ThreatManager.h"
#include "Value.h"
#include "Vehicle.h"

namespace LegacyRaids
{
constexpr uint32 FlameWreath = 29946;
class RaidMovement : public MovementAction
{
public:
    using MovementAction::MovementAction;
    using MovementAction::FleePosition;
    using MovementAction::Move;
    using MovementAction::MoveAway;
    using MovementAction::MoveFromGroup;
    using MovementAction::MoveTo;

    void StopRaidMovement()
    {
        AI_VALUE(LastMovement&, "last movement").Set(nullptr);
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }
};

// Keep the module's ordinary target validation, pet handling and selection.
class MalygosAttack : public AttackAction
{
public:
    MalygosAttack(PlayerbotAI* ai) : AttackAction(ai, "eoe malygos target") {}
    using AttackAction::Attack;
};

using Reaction = bool (*)(Player*, PlayerbotAI*, RaidMovement*);

struct RaidRule
{
    char const* name;
    uint32 map;
    float priority;
    Reaction react;
};

bool BackOff(Player* bot, RaidMovement* movement, Unit* source, float distance)
{
    float const step = distance - bot->GetDistance2d(source);
    return step > 0.0f && (!movement || movement->MoveAway(source, step));
}

bool Scatter(Player* bot, RaidMovement* movement, float distance, uint32 aura)
{
    if (!bot->HasAura(aura) || !EncounterHelpers::GetNearestPlayerInRadius(bot, distance))
        return false;

    if (!movement)
        return true;

    bot->CastStop();
    return movement->MoveFromGroup(distance);
}

bool LivingBomb(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    return Scatter(bot, movement, 20.0f, 20475);
}

bool Inferno(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Unit* baron = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 12056);
    if (!baron || !baron->IsInCombat() || !baron->HasAura(19695) || bot->GetDistance2d(baron) >= 20.0f)
        return false;

    if (movement)
        bot->CastStop();
    return BackOff(bot, movement, baron, 20.0f);
}

bool HighMagmaSplash(Player* bot)
{
    Aura const* splash = bot->GetAura(13880);
    return splash && splash->GetStackAmount() >= 20 && !PlayerBotSpec::IsTank(bot);
}

Unit* GolemaggBeforeBurn(PlayerbotAI* ai)
{
    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 11988);
    return boss && boss->IsInCombat() && boss->GetHealthPct() > 10.0f ? boss : nullptr;
}

bool GolemaggBackOff(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!HighMagmaSplash(bot))
        return false;

    Unit* boss = GolemaggBeforeBurn(ai);
    // A non-tank can have aggro while the tanks pick up the adds.
    // Repeated retreats would drag the boss along until the aura expires.
    if (!boss || boss->GetVictim() == bot || bot->GetDistance2d(boss) >= 12.0f)
        return false;

    if (movement)
        bot->CastStop();
    return BackOff(bot, movement, boss, 12.0f);
}

// In MoP these two target-directed gap closers are plain CastSpellActions.
bool ClosesOnTarget(Player* bot, Action* action)
{
    return dynamic_cast<CastReachTargetSpellAction*>(action) ||
        (bot->GetClass() == CLASS_WARRIOR && action->getName() == "heroic leap") ||
        (bot->GetClass() == CLASS_ROGUE && action->getName() == "shadowstep");
}

class MagmaSplashMultiplier : public Multiplier
{
public:
    MagmaSplashMultiplier(PlayerbotAI* ai) : Multiplier(ai, "mc magma splash") {}

    float GetValue(Action* action) override
    {
        if (bot->GetMapId() != 409 || !bot->IsInCombat())
            return 1.0f;

        // AC blocks the out-of-mana melee fallback even before ranged bots
        // acquire stacks. This core can also queue reach/behind independently.
        bool const meleeFallback = dynamic_cast<MeleeAction*>(action) && PlayerBotSpec::IsRanged(bot);
        bool const engage = dynamic_cast<AttackAction*>(action) || ClosesOnTarget(bot, action) ||
            dynamic_cast<ReachMeleeAction*>(action) || dynamic_cast<SetBehindTargetAction*>(action);
        if ((meleeFallback || (engage && HighMagmaSplash(bot))) && GolemaggBeforeBurn(botAI))
            return 0.0f;
        return 1.0f;
    }
};

bool ArcaneExplosion(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!PlayerBotSpec::IsRanged(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 12264);
    return boss && boss->IsInCombat() && BackOff(bot, movement, boss, 26.0f);
}

bool LightningNova(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 33993);
    return boss && boss->IsInCombat() &&
        (boss->FindCurrentSpellBySpellId(64216) || boss->FindCurrentSpellBySpellId(65279)) &&
        BackOff(bot, movement, boss, 25.0f);
}

// One tank owns the mark. Prefer the designated main tank, then the first
// available bot off-tank if a real player is tanking.
bool MarkEmalon(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Group* group = bot->GetGroup();
    if (!group || !PlayerBotSpec::IsTank(bot))
        return false;

    Player* tank = EncounterHelpers::GetGroupMainTank(bot);
    if (tank && !GET_PLAYERBOT_AI(tank))
        tank = EncounterHelpers::GetGroupAssistTank(bot, 0);
    if (bot != tank)
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 33993);
    if (!boss || !boss->IsInCombat())
        return false;

    Unit* focus = nullptr;
    ObjectGuid const skull = group->GetTargetIcon(7);
    for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("nearest hostile npcs")->RefGet())
    {
        Unit* add = ai->GetUnit(guid);
        if (add && add->GetEntry() == 33998 && add->IsAlive() && add->IsInCombat() && add->HasAura(64217))
        {
            if (add->GetGUID() == skull)
                return false;
            focus = add;
        }
    }

    if (!focus || focus->GetGUID() == skull)
        return false;
    return !movement || EncounterHelpers::MarkTargetWithSkull(bot, focus);
}

bool TwilightFissure(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 28860);
    if (!boss || !boss->IsInCombat())
        return false;

    // The fissure is unselectable, so it may never enter the attack target list.
    Creature* fissure = bot->FindNearestCreature(30641, 5.0f);
    return fissure && BackOff(bot, movement, fissure, 5.0f);
}

bool UseCrystal(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!EncounterHelpers::IsMechanicTrackerBot(bot, 509))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 15339);
    if (!boss || !boss->IsInCombat())
        return false;

    // In MoP the gameobject script chooses the current crystal and summons
    // its successor. Ignore old crystals and recheck reach before Use().
    int32 remaining = 0;
    for (uint32 school : {25177u, 25178u, 25180u, 25181u, 25183u})
        if (Aura* weakness = boss->GetAura(school))
            remaining = std::max(remaining, weakness->GetDuration());

    if (!boss->HasAura(25176) && (remaining <= 0 || remaining >= 30000))
        return false;

    GameObject* crystal = boss->FindNearestGameObject(180619, 200.0f);
    if (!crystal || !crystal->isSpawned() || crystal->getLootState() != GO_READY ||
        crystal->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
        return false;

    if (!boss->HasAura(25176) && remaining > 5000)
    {
        float const speed = bot->GetSpeed(MOVE_RUN);
        if (speed <= 0.0f || remaining - 5000 >= 1000.0f * bot->GetDistance(crystal) / speed)
            return false;
    }

    if (!crystal->IsAtInteractDistance(bot))
        return !movement || movement->MoveTo(crystal, INTERACTION_DISTANCE * 0.5f, MovementPriority::MOVEMENT_COMBAT);

    if (boss->GetDistance(crystal) > 25.0f || !bot->IsWithinLOSInMap(crystal))
        return false;

    if (movement)
        crystal->Use(bot);
    return true;
}

bool OnyxiaFlank(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 10184);
    if (!boss || !boss->IsInCombat() || !boss->GetVictim() || boss->GetVictim() == bot ||
        boss->HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY) || bot->GetDistance(boss) > 30.0f)
        return false;

    float const angle = boss->GetAngle(bot) - boss->GetOrientation();
    if (std::abs(std::cos(angle)) <= std::cos(float(M_PI) / 4.0f))
        return false;

    float const side = boss->GetOrientation() + (std::sin(angle) >= 0 ? 1.0f : -1.0f) * float(M_PI_2);
    return !movement || movement->MoveTo(bot->GetMapId(), boss->GetPositionX() + 15.0f * std::cos(side),
        boss->GetPositionY() + 15.0f * std::sin(side), boss->GetPositionZ(), false, false, false, false,
        MovementPriority::MOVEMENT_COMBAT);
}

template <uint32 Entry, unsigned Distance>
bool RangedClearance(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!PlayerBotSpec::IsRanged(bot))
        return false;

    Unit* closest = nullptr;
    float range = float(Distance);
    for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("nearest hostile npcs")->RefGet())
    {
        Unit* target = ai->GetUnit(guid);
        if (!target || target->GetEntry() != Entry || !target->IsAlive() || !target->IsInCombat() ||
            !target->GetVictim() || target->GetVictim() == bot)
            continue;

        if (float const distance = bot->GetDistance2d(target); distance < range)
        {
            range = distance;
            closest = target;
        }
    }
    return closest && BackOff(bot, movement, closest, float(Distance));
}

// Only split a pair when this tank actually holds one of them. Use the
// same threat references as AC, not every idle guard in the room.
bool SplitWyrmguards(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    if (!PlayerBotSpec::IsTank(bot))
        return false;

    bool tanking = false;
    Unit* other = nullptr;
    for (auto const& [guid, ref] : bot->GetThreatManager().GetThreatenedByMeList())
    {
        Unit* guard = ref->GetOwner();
        if (!guard || guard->GetEntry() != 12460 || !guard->IsAlive())
            continue;

        Unit* victim = guard->GetVictim();
        if (victim == bot)
            tanking = true;
        else if (victim && victim->IsPlayer() && PlayerBotSpec::IsTank(victim->ToPlayer()) &&
            bot->GetDistance2d(guard) < 16.0f)
            other = guard;

        if (tanking && other)
            return BackOff(bot, movement, other, 16.0f);
    }
    return false;
}

bool SarturaWhirlwind(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("nearest hostile npcs")->RefGet())
    {
        Unit* unit = ai->GetUnit(guid);
        if (!unit || !unit->IsAlive() || !unit->IsInCombat() || bot->GetDistance2d(unit) >= 18.0f)
            continue;

        if ((unit->GetEntry() == 15516 && unit->HasAura(26083)) ||
            (unit->GetEntry() == 15984 && unit->HasAura(26038)))
        {
            if (!movement)
                return true;
            bot->CastStop();
            return movement->MoveAway(unit, 5.0f);
        }
    }
    return false;
}

// AC BwlBlackDrakeAvoidBreathAction. The drake may not be the bot's
// selected target. Move to the closer side of its actual facing and keep
// ranged players at range. There is no rear exclusion for these breaths.
bool BlackDrakeBreath(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("possible targets no los")->RefGet())
    {
        Unit* drake = ai->GetUnit(guid);
        if (!drake || (drake->GetEntry() != 11983 && drake->GetEntry() != 14601 && drake->GetEntry() != 11981))
            continue;

        if (!drake->IsAlive() || !drake->IsInCombat() || !drake->GetVictim() || drake->GetVictim() == bot ||
            drake->GetDistance2d(bot) > 45.0f || !drake->HasInArc(float(M_PI_2), bot))
            continue;

        if (!movement)
            return true;

        float const facing = drake->GetOrientation();
        float const side = facing + (std::sin(drake->GetAngle(bot) - facing) >= 0.0f ? float(M_PI_2) : -float(M_PI_2));
        float const radius = std::max(bot->GetMeleeRange(drake) * 0.5f, bot->GetExactDist2d(drake));
        return movement->MoveTo(469, drake->GetPositionX() + radius * std::cos(side),
            drake->GetPositionY() + radius * std::sin(side), bot->GetPositionZ(), false, false, false, true,
            MovementPriority::MOVEMENT_COMBAT);
    }
    return false;
}

bool BurningAdrenaline(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    // boss_vaelastrasz.cpp applies 23620 in this core, including to the tank.
    if (!bot->HasAura(23620))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 13020);
    return boss && boss->IsInCombat() && boss->GetVictim() != bot && Scatter(bot, movement, 20.0f, 23620);
}

bool MaulgarSpin(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 18831);
    if (!boss || !boss->HasAura(33238) || PlayerBotSpec::IsTank(bot))
        return false;

    float const step = 12.0f - bot->GetExactDist2d(boss);
    if (step <= 0.0f || !movement)
        return step > 0.0f;

    bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
    return movement->MoveAway(boss, step);
}

bool AvoidKrosh(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* krosh = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 18832);
    return krosh && krosh->IsInCombat() && krosh->GetVictim() && krosh->GetVictim() != bot &&
        BackOff(bot, movement, krosh, 17.0f);
}

// Both the trigger and movement multiplier consult the same short-lived
// snapshot. Never visit the grid for other pulls in Gruul's Lair.
class CaveInPositions : public CalculatedValue<std::vector<Position>>
{
public:
    CaveInPositions(PlayerbotAI* ai) : CalculatedValue(ai, "gruul cave in positions", 100) {}

    std::vector<Position> Calculate() override
    {
        return EncounterHelpers::GetDynamicObjectPositions(bot, 17.0f, 36240);
    }
};

class GruulValueContext : public NamedObjectContext<UntypedValue>
{
public:
    GruulValueContext()
    {
        creators["gruul cave in positions"] = [](PlayerbotAI* ai) -> UntypedValue* { return new CaveInPositions(ai); };
    }
};

bool GroundSlam(Player* bot)
{
    return bot->HasAura(33525) || bot->HasAura(39187);
}

bool NearCaveIn(Player* bot, PlayerbotAI* ai, float radius, RaidMovement* movement = nullptr)
{
    Unit* gruul = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 19044);
    if (!gruul || !gruul->IsInCombat() || gruul->GetVictim() == bot)
        return false;

    auto const& pools = ai->GetAiObjectContext()->GetValue<std::vector<Position>>("gruul cave in positions")->RefGet();
    Position const* nearest = nullptr;
    float range = radius;
    for (Position const& pool : pools)
        if (float const distance = bot->GetExactDist2d(&pool); distance < range)
        {
            range = distance;
            nearest = &pool;
        }
    return nearest && (!movement || movement->FleePosition(*nearest, radius, 0));
}

bool GruulCaveIn(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    return !bot->HasAura(33652) && bot->GetSpeed(MOVE_RUN) > 0.0f &&
        NearCaveIn(bot, ai, 10.0f, movement);
}

class CaveInMultiplier : public Multiplier
{
public:
    CaveInMultiplier(PlayerbotAI* ai) : Multiplier(ai, "gruul cave in") {}

    float GetValue(Action* action) override
    {
        if (bot->GetMapId() != 565 || !bot->IsInCombat())
            return 1.0f;
        bool const moves = dynamic_cast<MovementAction*>(action);
        bool const closes = ClosesOnTarget(bot, action);
        if (!moves && !closes)
            return 1.0f;

        // Do not start a spline at zero speed. During Ground Slam let the
        // two encounter reactions run without ordinary positioning undoing them.
        if (moves && (bot->GetSpeed(MOVE_RUN) <= 0.0f || bot->HasAura(33652)))
        {
            Unit* gruul = EncounterHelpers::GetFirstAliveUnitByEntry(botAI, 19044);
            if (gruul && gruul->IsInCombat())
                return 0.0f;
        }
        if (dynamic_cast<RaidMovement*>(action))
            return 1.0f;
        if (GroundSlam(bot))
            return 0.0f;
        if (dynamic_cast<AttackAction*>(action) ||
            ((closes || dynamic_cast<ReachTargetAction*>(action)) && PlayerBotSpec::IsTank(bot)))
            return 1.0f;

        return NearCaveIn(bot, botAI, 15.0f) ? 0.0f : 1.0f;
    }
};

bool GruulShatter(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    if (bot->HasAura(33652))
        return false;
    return Scatter(bot, movement, 28.0f, bot->HasAura(33525) ? 33525 : 39187);
}

bool LeotherasSpin(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot) || bot->HasAura(37676))
        return false;

    Unit* leo = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 21215);
    if (!leo || !leo->HasAura(37640) || bot->GetExactDist2d(leo) >= 25.0f)
        return false;

    if (!movement)
        return true;
    bot->CastStop();
    return movement->MoveAway(leo, 25.0f - bot->GetExactDist2d(leo));
}

bool StaticCharge(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 21212);
    Unit* victim = boss ? boss->GetVictim() : nullptr;
    if (!victim || victim == bot)
        return false;

    if (bot->HasAura(38280))
        return Scatter(bot, movement, 11.0f, 38280);

    return victim->HasAura(38280) && bot->GetExactDist2d(victim) < 11.0f &&
        (!movement || movement->MoveAway(victim, 11.0f - bot->GetExactDist2d(victim)));
}

bool SolarianWrath(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    return Scatter(bot, movement, 15.0f, 42783);
}

bool AnetheronInferno(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 17808);
    if (!boss || !boss->IsInCombat() || boss->GetVictim() == bot)
        return false;

    // Inferno follows the player. Re-read the current cast and the player's
    // position at execution, including after a target swap or an interrupt.
    Spell* cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (!cast || cast->m_spellInfo->Id != 31299)
        return false;

    Player* target = ai->GetPlayer(cast->m_targets.GetUnitTargetGUID());
    if (!target || target == bot || !target->IsAlive() || !target->IsInMap(bot) ||
        bot->GetExactDist2d(target) >= 12.0f)
        return false;

    return !movement || movement->FleePosition(target->GetPosition(), 12.0f, 0);
}

bool KazrogalMark(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!bot->HasAura(31447) || bot->GetPowerType() != POWER_MANA || bot->GetPower(POWER_MANA) > 3200)
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 17888);
    if (!boss || boss->GetVictim() == bot || !boss->IsInCombat())
        return false;

    Player* nearest = EncounterHelpers::GetNearestPlayerInRadius(bot, 16.0f);
    if (!nearest || !bot->IsInMap(nearest))
        return false;

    Unit* source = nearest->GetExactDist2d(boss) > bot->GetExactDist2d(boss) ? boss : nearest;
    return !movement || movement->MoveAway(source, 16.0f - bot->GetExactDist2d(nearest));
}

bool BrundirOverload(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 32857);
    return boss && boss->IsInCombat() && (boss->HasAura(61869) || boss->HasAura(63481) ||
        boss->FindCurrentSpellBySpellId(61869) || boss->FindCurrentSpellBySpellId(63481)) &&
        BackOff(bot, movement, boss, 25.0f);
}

bool VezaxMark(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!bot->HasAura(63276))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 33271);
    if (!boss || !boss->IsInCombat())
        return false;

    // AC's isolation point, on the same floor as the MoP spawn. Do not route
    // a player on another floor across the instance.
    constexpr float x = 1913.6501f, y = 122.93989f, z = 342.38083f;
    return std::abs(bot->GetPositionZ() - z) < 5.0f && bot->GetDistance2d(x, y) > 2.0f &&
        (!movement || movement->MoveTo(603, x, y, z, false, false, false, true, MovementPriority::MOVEMENT_FORCED));
}

bool AranWreath(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    // Shade of Aran checks only the three selected players' positions.
    if (!bot->HasAura(FlameWreath) || !bot->isMoving())
        return false;

    if (movement)
        movement->StopRaidMovement();
    return true;
}

Unit* AranCastingExplosion(PlayerbotAI* ai)
{
    Unit* aran = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 16524);
    Spell* cast = aran && aran->IsInCombat() ? aran->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
    return cast && cast->m_spellInfo->Id == 29973 ? aran : nullptr;
}

bool AranExplosion(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (bot->HasAura(FlameWreath) || bot->HasUnitState(UNIT_STATE_NOT_MOVE) ||
        bot->GetSpeed(MOVE_RUN) <= 0.0f || !ai->CanMove())
        return false;

    Unit* aran = AranCastingExplosion(ai);
    if (!aran)
        return false;

    // 29973 has a 21 yd radius. MoP's IsWithinDist3d adds the target's
    // combat reach, so aim one yard past that boundary as in AC.
    float const hitRange = 21.0f + bot->GetObjectSize();
    float const clearance = hitRange + 1.0f;
    if (bot->GetExactDist(aran) >= clearance)
        return false;

    float x, y, z;
    if (bot->GetMotionMaster()->GetDestination(x, y, z) && aran->GetExactDist2d(x, y) > hitRange)
        return false;
    if (!movement)
        return true;

    bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
    // Start radially, or split by GUID after Magnetic Pull. A successful
    // raycast may still clip the destination to a wall inside the blast.
    // Check adjacent directions before starting the run at reduced speed.
    constexpr float step = float(M_PI) / 8.0f;
    float const heading = bot->GetExactDist2d(aran) > 1.0f ? aran->GetAngle(bot)
        : step * (bot->GetGUID().GetCounter() % 16);
    for (int i = 0; i < 16; ++i)
    {
        float const angle = heading + step * (i % 2 ? (i + 1) / 2 : -i / 2);
        x = aran->GetPositionX() + clearance * std::cos(angle);
        y = aran->GetPositionY() + clearance * std::sin(angle);
        z = bot->GetPositionZ();
        if (bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(),
            bot->GetPositionY(), bot->GetPositionZ(), x, y, z) && aran->GetExactDist2d(x, y) > hitRange)
            return movement->MoveTo(532, x, y, z, false, false, true, true, MovementPriority::MOVEMENT_COMBAT);
    }
    return false;
}

class WreathMultiplier : public Multiplier
{
public:
    WreathMultiplier(PlayerbotAI* ai) : Multiplier(ai, "aran flame wreath") {}

    float GetValue(Action* action) override
    {
        if (bot->GetMapId() != 532 || dynamic_cast<RaidMovement*>(action))
            return 1.0f;

        bool const moves = dynamic_cast<MovementAction*>(action) || ClosesOnTarget(bot, action);
        if (moves && bot->HasAura(FlameWreath))
            return 0.0f;

        if ((moves || (bot->GetClass() == CLASS_ROGUE && action->getName() == "killing spree")) &&
            !dynamic_cast<AttackAction*>(action) && AranCastingExplosion(botAI))
            return 0.0f;
        return 1.0f;
    }
};

bool MagtheridonDebris(Player* bot, PlayerbotAI*, RaidMovement* movement)
{
    // boss_magtheridon.cpp uses an unselectable abyssal as the visual's caster.
    // Other abyssals on the same map cast Blaze and must not trigger this.
    Creature* debris = bot->FindNearestCreature(17454, 10.0f);
    if (!debris || !debris->HasAura(30632) || bot->GetDistance2d(debris) >= 10.0f)
        return false;

    if (!movement)
        return true;
    bot->CastStop();
    return BackOff(bot, movement, debris, 10.0f);
}

bool SentinelWhirlwind(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot) || !EncounterHelpers::GetFirstAliveUnitByEntry(ai, 33186))
        return false;

    for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("nearest hostile npcs")->RefGet())
    {
        Unit* unit = ai->GetUnit(guid);
        // boss_razorscale.cpp casts 63808 instead of AC's 63806.
        if (unit && unit->GetEntry() == 33846 && unit->IsAlive() && bot->GetDistance2d(unit) < 8.0f &&
            (unit->HasAura(63808) || unit->FindCurrentSpellBySpellId(63808)))
            return !movement || movement->MoveAway(unit, 8.0f);
    }
    return false;
}

bool RescueImpaledPlayer(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    Group* group = bot->GetGroup();
    if (!group || bot->HasAura(71443))
        return false;

    // Svalna seats 38248 on the impaled player (ride base point 1 = seat
    // zero). Look through the raid, not every creature in ICC. A spear can
    // linger after someone else has already freed the player.
    Unit* spear = nullptr;
    float range = 100.0f;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || member == bot || !member->GetVehicleKit() || !member->IsAlive() ||
            !member->IsInMap(bot) || !member->HasAura(71443))
            continue;

        Unit* passenger = member->GetVehicleKit()->GetPassenger(0);
        if (!passenger || passenger->GetEntry() != 38248 || !passenger->IsAlive() ||
            passenger->GetVehicleBase() != member || !passenger->InSamePhase(bot))
            continue;

        if (float const distance = bot->GetExactDist(passenger); distance <= range)
        {
            range = distance;
            spear = passenger;
        }
    }

    if (!spear)
        return false;

    // 71462 takes a second to cast. The spear remains seated during the
    // cast, so two successful clicks can each produce an item for one rescue.
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* rescuer = ref->GetSource();
        if (!rescuer || !rescuer->IsInMap(bot))
            continue;

        Spell* cast = rescuer->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (cast && cast->m_spellInfo->Id == 71462 && cast->m_targets.GetUnitTargetGUID() == spear->GetGUID())
            return false;
    }

    // Match the normal spell's create-item check, including the carry limit.
    ItemPosCountVec dest;
    if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, 50307, 1) != EQUIP_ERR_OK)
        return false;
    if (!movement)
        return true;

    if (!spear->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
        return movement->MoveTo(spear, INTERACTION_DISTANCE * 0.5f, MovementPriority::MOVEMENT_COMBAT);

    if (bot->IsMounted())
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    ai->RemoveShapeshift();
    movement->StopRaidMovement();
    return spear->HandleSpellClick(bot);
}

bool BlisteringCold(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 36853);
    if (!boss || !boss->IsInCombat() || boss->GetVictim() == bot)
        return false;

    Spell* cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (!cast || !cast->m_spellInfo)
        return false;
    uint32 const spell = cast->m_spellInfo->Id;
    if (spell != 70123 && spell != 71047 && spell != 71048 && spell != 71049)
        return false;

    float const distance = bot->GetExactDist2d(boss);
    if (distance >= 33.0f || !movement)
        return distance < 33.0f;

    bot->CastStop();
    return movement->MoveAway(boss, std::min(15.0f, 33.0f - distance));
}

bool SavianaFlank(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsTank(bot))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 39747);
    if (!boss || !boss->GetVictim() || boss->GetVictim() == bot || boss->IsFlying() ||
        bot->GetExactDist2d(boss) > 30.0f || !boss->HasInArc(float(M_PI_2), bot))
        return false;

    float const angle = boss->GetAngle(bot) - boss->GetOrientation();
    float const side = boss->GetOrientation() + (std::sin(angle) >= 0 ? 1.0f : -1.0f) * float(M_PI_2);
    float const range = std::max(5.0f, bot->GetExactDist2d(boss));
    float const x = boss->GetPositionX() + range * std::cos(side);
    float const y = boss->GetPositionY() + range * std::sin(side);
    float const step = std::min(5.0f, bot->GetExactDist2d(x, y));
    return !movement || movement->Move(bot->GetAngle(x, y), step);
}

bool BloodboilFront(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsMelee(bot) || bot->HasAura(40604))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 22948);
    Aura* rage = boss ? boss->GetAura(40594) : nullptr;
    Unit* target = boss ? boss->GetVictim() : nullptr;
    if (!rage || !target || !target->IsPlayer() || !target->HasAura(40604) || bot->GetExactDist2d(target) >= 15.0f)
        return false;

    if (rage->GetMaxDuration() - rage->GetDuration() >= 5000 && !boss->HasInArc(float(M_PI), bot))
        return false;
    if (!movement)
        return true;

    // AC BTActions.cpp:1127. Step perpendicular to the boss-victim axis
    // instead of running through the smash cone to reach the far side.
    float const angle = boss->GetAngle(target);
    float const dx = bot->GetPositionX() - target->GetPositionX();
    float const dy = bot->GetPositionY() - target->GetPositionY();
    float const along = dx * std::cos(angle) + dy * std::sin(angle);
    float const across = dy * std::cos(angle) - dx * std::sin(angle);
    float const side = across < 0.0f ? -1.0f : 1.0f;
    float const step = side * std::sqrt(std::max(0.0f, 16.0f * 16.0f - along * along)) - across;
    bot->CastStop();
    return movement->MoveTo(564, bot->GetPositionX() - step * std::sin(angle),
        bot->GetPositionY() + step * std::cos(angle), bot->GetPositionZ(), false, false, false, false,
        MovementPriority::MOVEMENT_FORCED, true);
}

bool FelmystGasNova(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    constexpr uint32 massDispel = 32375;
    Group* group = bot->GetGroup();
    if (!group || bot->GetClass() != CLASS_PRIEST || !bot->HasSpell(massDispel))
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 25038);
    if (!boss || !boss->IsInCombat() || boss->IsFlying())
        return false;

    Player* closest = nullptr;
    float range = std::numeric_limits<float>::max();
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || !member->IsAlive() || !member->IsInMap(bot) || !member->HasAura(45855))
            continue;
        if (float const distance = bot->GetExactDist(member); distance < range)
        {
            range = distance;
            closest = member;
        }
    }

    // The MoP CastSpell path sets the destination to the selected member.
    return closest && ai->CanCastSpell(massDispel, closest) && (!movement || ai->CastSpell(massDispel, closest));
}

bool GluthTaunt(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (!PlayerBotSpec::IsTank(bot) || EncounterHelpers::GetGroupAssistTank(bot, 0) != bot)
        return false;

    Unit* boss = EncounterHelpers::GetFirstAliveUnitByEntry(ai, 15932);
    Player* tank = EncounterHelpers::GetGroupMainTank(bot);
    if (!boss || !tank || tank == bot || boss->GetVictim() != tank ||
        ai->GetAiObjectContext()->GetValue<Unit*>("current target")->Get() != boss)
        return false;

    Aura* wound = tank->GetAura(25646);
    if (!wound)
        wound = tank->GetAura(54378);
    if (!wound || wound->GetStackAmount() < 5)
        return false;

    // AC's "taunt spell" alias is class-specific here. Resolve the actual
    // MoP taunt on Gluth rather than taunting an unrelated current target.
    char const* taunt = nullptr;
    switch (bot->GetClass())
    {
        case CLASS_WARRIOR: taunt = "taunt"; break;
        case CLASS_DRUID: taunt = "growl"; break;
        case CLASS_DEATH_KNIGHT: taunt = "dark command"; break;
        case CLASS_PALADIN: taunt = "hand of reckoning"; break;
        case CLASS_MONK: taunt = "provoke"; break;
        default: return false;
    }
    return ai->CanCastSpell(taunt, boss) && (!movement || ai->CastSpell(taunt, boss));
}

bool MalygosTarget(Player* bot, PlayerbotAI* ai, RaidMovement* movement)
{
    if (PlayerBotSpec::IsHeal(bot) || bot->GetVehicleBase())
        return false;

    // During phase two Malygos is not selectable. Do not depend on him
    // being in the possible attack target list to identify the two adds.
    Unit* boss = bot->FindNearestCreature(28859, 200.0f);
    if (!boss || !boss->IsInCombat())
        return false;

    bool const ranged = PlayerBotSpec::IsRangedDps(bot);
    Unit* target = nullptr;
    Unit* current = ai->GetAiObjectContext()->GetValue<Unit*>("current target")->Get();
    if (boss->HealthAbovePct(50))
        target = boss;
    else
    {
        for (ObjectGuid const& guid : ai->GetAiObjectContext()->GetValue<GuidVector>("possible targets no los")->RefGet())
        {
            Unit* add = ai->GetUnit(guid);
            if (!add || !add->IsAlive() || !add->IsInCombat() || !bot->IsValidAttackTarget(add))
                continue;

            if (ranged && add->GetEntry() == 30249)
            {
                target = add; // Scion of Eternity
                break;
            }
            if (add->GetEntry() == 30245) // Nexus Lord
                target = add;
        }
    }

    if (!target || (current && current->IsAlive() && current->GetEntry() == target->GetEntry()) ||
        !bot->IsValidAttackTarget(target) || !bot->IsWithinLOSInMap(target))
        return false;

    return !movement || MalygosAttack(ai).Attack(target);
}

RaidRule const LegacyRules[] =
{
    { "mc move from group", 409, ACTION_EMERGENCY + 5, LivingBomb },
    { "mc move from baron geddon", 409, ACTION_EMERGENCY + 4, Inferno },
    { "mc shazzrah move away", 409, ACTION_RAID, ArcaneExplosion },
    { "mc golemagg back off", 409, ACTION_RAID + 1, GolemaggBackOff },
    { "aq20 use crystal", 509, ACTION_RAID, UseCrystal },
    { "emalon lightning nova", 624, ACTION_EMERGENCY + 1, LightningNova },
    { "emalon mark priority", 624, ACTION_RAID, MarkEmalon },
    { "avoid twilight fissure", 615, ACTION_EMERGENCY + 1, TwilightFissure },
    { "onyxia move to side", 249, ACTION_RAID, OnyxiaFlank },
    { "bwl broodlord ranged move away", 469, ACTION_RAID, RangedClearance<12017, 18> },
    { "bwl death talon wyrmguard ranged", 469, ACTION_RAID, RangedClearance<12460, 16> },
    { "bwl death talon wyrmguard tank move away", 469, ACTION_RAID, SplitWyrmguards },
    { "sartura avoid whirlwind", 531, ACTION_EMERGENCY + 1, SarturaWhirlwind },
    { "bwl burning adrenaline", 469, ACTION_EMERGENCY + 3, BurningAdrenaline },
    { "bwl black drake avoid breath", 469, ACTION_MOVE + 4, BlackDrakeBreath },
    { "maulgar avoid whirlwind", 565, ACTION_EMERGENCY + 1, MaulgarSpin },
    { "stand back from krosh", 565, ACTION_RAID, AvoidKrosh },
    { "gruul shatter spread", 565, ACTION_EMERGENCY + 2, GruulShatter },
    { "gruul get out of cave in", 565, ACTION_EMERGENCY + 7, GruulCaveIn },
    { "leotheras avoid whirlwind", 548, ACTION_EMERGENCY + 1, LeotherasSpin },
    { "vashj static charge", 548, ACTION_EMERGENCY + 1, StaticCharge },
    { "solarian wrath", 550, ACTION_EMERGENCY + 2, SolarianWrath },
    { "kazrogal low mana", 534, ACTION_EMERGENCY + 1, KazrogalMark },
    { "anetheron move away from inferno target", 534, ACTION_EMERGENCY + 6, AnetheronInferno },
    { "brundir overload", 603, ACTION_EMERGENCY + 1, BrundirOverload },
    { "vezax mark of the faceless", 603, ACTION_EMERGENCY + 1, VezaxMark },
    { "aran flame wreath stop", 532, ACTION_EMERGENCY + 4, AranWreath },
    { "aran run away from arcane explosion", 532, ACTION_EMERGENCY + 6, AranExplosion },
    { "magtheridon debris", 544, ACTION_EMERGENCY + 1, MagtheridonDebris },
    { "razorscale sentinel whirlwind", 603, ACTION_RAID + 3, SentinelWhirlwind },
    { "sindragosa blistering cold", 631, ACTION_EMERGENCY + 2, BlisteringCold },
    { "icc valkyre spear", 631, ACTION_EMERGENCY + 5, RescueImpaledPlayer },
    { "saviana avoid front", 724, ACTION_RAID, SavianaFlank },
    { "bloodboil fel rage frontal", 564, ACTION_RAID + 2, BloodboilFront },
    { "felmyst gas nova mass dispel", 580, ACTION_RAID + 3, FelmystGasNova },
    { "gluth mortal wound swap", 533, ACTION_RAID + 1, GluthTaunt },
    { "eoe malygos target", 616, ACTION_RAID + 1, MalygosTarget }
};

class LegacyRaidStrategy : public Strategy
{
public:
    LegacyRaidStrategy(PlayerbotAI* ai, std::string const& name, uint32 map) : Strategy(ai), name(name), mapId(map) {}

    std::string const getName() override { return name; }

    void InitMultipliers(std::vector<Multiplier*>& multipliers) override
    {
        if (mapId == 409)
            multipliers.push_back(new MagmaSplashMultiplier(botAI));
        if (mapId == 532)
            multipliers.push_back(new WreathMultiplier(botAI));
        if (mapId == 565)
            multipliers.push_back(new CaveInMultiplier(botAI));
    }

    void InitTriggers(std::vector<TriggerNode*>& triggers) override
    {
        for (RaidRule const& rule : LegacyRules)
            if (rule.map == mapId)
                triggers.push_back(new TriggerNode(rule.name,
                    NextAction::array(0, new NextAction(rule.name, rule.priority), nullptr)));
    }

private:
    std::string const name;
    uint32 const mapId;
};

class LegacyRaidTrigger : public Trigger
{
public:
    LegacyRaidTrigger(PlayerbotAI* ai, RaidRule const& rule) : Trigger(ai, rule.name), rule(rule) {}

    bool IsActive() override
    {
        return bot->GetMapId() == rule.map && bot->IsAlive() && bot->IsInCombat() && rule.react(bot, botAI, nullptr);
    }

private:
    RaidRule const& rule;
};

class LegacyRaidAction : public RaidMovement
{
public:
    LegacyRaidAction(PlayerbotAI* ai, RaidRule const& rule) : RaidMovement(ai, rule.name), rule(rule) {}

    bool Execute(Event /*event*/) override
    {
        return bot->GetMapId() == rule.map && bot->IsAlive() && bot->IsInCombat() && rule.react(bot, botAI, this);
    }

private:
    RaidRule const& rule;
};

template <class T, class Handler>
class LegacyRaidContext : public NamedObjectContext<T>
{
public:
    LegacyRaidContext()
    {
        Register(std::make_index_sequence<std::size(LegacyRules)>{});
    }

private:
    template <std::size_t... I>
    void Register(std::index_sequence<I...>)
    {
        ((this->creators[LegacyRules[I].name] = [](PlayerbotAI* ai) -> T* { return new Handler(ai, LegacyRules[I]); }), ...);
    }
};
} // namespace LegacyRaids

using LegacyRaidActionContext = LegacyRaids::LegacyRaidContext<Action, LegacyRaids::LegacyRaidAction>;
using LegacyRaidTriggerContext = LegacyRaids::LegacyRaidContext<Trigger, LegacyRaids::LegacyRaidTrigger>;
