/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "StagedCasterScenario.h"

#include "entities/player/PlayerRegistry.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/player/talents/TalentPrerequisites.h"
#include "combat/DamageInfo.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace
    {
        /// Whether Player::LearnTalent takes `talent` once `learned` (talent id, rank index) are known: five points a
        /// row spent in its tree, the talent it depends on known at its rank, and the points of the primary tree, that
        /// of the first one learned, before a talent of another tree.
        bool TakesTalent(TalentEntry const& talent, std::vector<std::pair<uint32, uint32> > const& learned)
        {
            uint32 tree = talent.TabID;
            uint32 inTree = 0;
            uint32 spent = 0;
            for (size_t i = 0; i < learned.size(); ++i)
            {
                TalentEntry const* other = sTalentStore.LookupEntry(learned[i].first);
                uint32 const points = learned[i].second + 1;
                tree = i ? tree : other->TabID;
                inTree += other->TabID == tree ? points : 0;
                spent += other->TabID == talent.TabID ? points : 0;
            }
            bool const depends = HasTalentPrerequisites(talent, [&learned](uint32 id) -> int32
            {
                for (size_t i = 0; i < learned.size(); ++i)
                {
                    if (learned[i].first == id)
                    {
                        return int32(learned[i].second);
                    }
                }
                return -1;
            });
            return depends && spent >= talent.TierID * MAX_TALENT_RANK &&
                   (tree == talent.TabID || inTree >= REQ_PRIMARY_TREE_TALENTS);
        }
    }

    void StagedCasterScenario::Prepare()
    {
        const uint32 level = 85;
        const std::vector<Step> steps = Steps();
        const std::vector<std::pair<uint32, uint32> > talents = Talents();
        const std::vector<uint32> spells = Spells();
        const std::vector<SpellPrint> prints = Prints();

        QuestPlan plan;
        plan.quest = 0;
        plan.classId = m_classId;
        plan.level = level;
        plan.dealsDamage = true;
        plan.takesDamage = TakesDamage();
        plan.heals = Heals();
        plan.dies = Dies();
        for (size_t i = 0; i < steps.size(); ++i)
        {
            plan.takesDamage = plan.takesDamage || steps[i].swing || steps[i].blow || steps[i].swingAtMs;
            if (steps[i].kill || steps[i].killing)
            {
                ++plan.kills[TargetEntry()];
            }
            if (steps[i].item)
            {
                ++plan.items[steps[i].item];
            }
        }
        for (size_t i = 0; i < prints.size(); ++i)
        {
            if (!prints[i].fields.count("absent"))
            {
                plan.casts.insert(prints[i].spell);
            }
        }
        for (size_t i = 0; i < talents.size(); ++i)
        {
            TalentEntry const* talent = sTalentStore.LookupEntry(talents[i].first);
            if (!talent || talents[i].second >= MAX_TALENT_RANK || !talent->SpellRank[talents[i].second])
            {
                Verdict(Invalid("talent " + U(talents[i].first) + " has no rank index " + U(talents[i].second) + " in Talent.dbc"));
                return;
            }
            plan.spells.insert(talent->SpellRank[talents[i].second]);
            if (i == 0)
            {
                // the first talent names the primary tree, and LearnTalent teaches its mastery and primary spells
                if (std::vector<uint32> const* tree = GetTalentTreeMasterySpells(talent->TabID))
                {
                    plan.spells.insert(tree->begin(), tree->end());
                }
                if (std::vector<uint32> const* tree = GetTalentTreePrimarySpells(talent->TabID))
                {
                    plan.spells.insert(tree->begin(), tree->end());
                }
            }
        }
        plan.spells.insert(spells.begin(), spells.end());
        const std::vector<uint32> later = SpellsLearnedLater();
        plan.spells.insert(later.begin(), later.end());
        std::string templateOk;
        QuestPreCheck pre;
        std::vector<uint32> actors;
        if (!TargetKeepsItsAI())
        {
            actors.push_back(TargetEntry());
        }
        const std::vector<std::pair<float, float> > extra = ExtraTargets();
        for (size_t camel = 0; camel < extra.size(); ++camel)
        {
            const uint32 entry = ExtraTarget(camel).first;
            if (std::find(actors.begin(), actors.end(), entry) == actors.end())
            {
                actors.push_back(entry);
            }
        }
        if (!Qualify(prints, actors, plan, templateOk, &pre))
        {
            return;
        }

        Player* p = SpawnPlayer(P0.x, P0.y, Ground(P0.x, P0.y, P0.z) + PlayerLift(), PlayerFacing(), m_classId);
        if (!p)
        {
            Verdict(Invalid("spawn failed"));
            return;
        }
        const float tx = P0.x + TargetDistance();
        Creature* target = NULL;
        std::vector<ObjectGuid> targets;
        for (uint32 camel = 0; camel < TargetCount(); ++camel)
        {
            const float ty = P0.y + (float(camel) - float(TargetCount() - 1) / 2.0f) * kTargetSpacing;
            Creature* spawned = SpawnTarget(TargetEntry(), TargetLevel(), tx, ty, Ground(tx, ty, P0.z), 3.14159f);
            if (!spawned)
            {
                Verdict(Invalid("the target (" + U(TargetEntry()) + ") did not spawn"));
                return;
            }
            if (const uint32 targetAura = TargetAura())
            {
                spawned->CastSpell(spawned, targetAura, true);
            }
            target = target ? target : spawned;
            targets.push_back(spawned->GetObjectGuid());
        }
        const float firstY = P0.y - float(TargetCount() - 1) / 2.0f * kTargetSpacing;
        for (size_t camel = 0; camel < extra.size(); ++camel)
        {
            const float ex = tx + extra[camel].first;
            const float ey = firstY + extra[camel].second;
            const std::pair<uint32, uint32> kind = ExtraTarget(camel);
            Creature* spawned = SpawnTarget(kind.first, kind.second, ex, ey, Ground(ex, ey, P0.z), 3.14159f);
            if (!spawned)
            {
                Verdict(Invalid("the target (" + U(kind.first) + ") did not spawn"));
                return;
            }
            if (const uint32 targetAura = TargetAura())
            {
                spawned->CastSpell(spawned, targetAura, true);
            }
            targets.push_back(spawned->GetObjectGuid());
        }
        StartTimeSync(p);

        auto st = std::make_shared<St>();
        st->player = p->GetObjectGuid();
        st->target = target->GetObjectGuid();
        st->targets = targets;
        st->templateOk = templateOk;
        st->noReachLevel = pre.levelBound == pre.startLevel;
        st->achievementsAtSpawn = Achievements(p);
        st->dealsDamage = plan.dealsDamage;
        st->plan = plan;
        st->steps = steps;
        st->seen.resize(steps.size());
        st->talents = talents;
        for (size_t i = 0; i < prints.size(); ++i)
        {
            st->printed.insert(prints[i].spell);
        }

        SpellWatch watch;
        watch.target = st->target;
        watch.combatLogFields = true;
        m_rec.Begin(Name(), p, watch);
        m_rec.Open("stage", false);           // a setup window: logged, never digested
        StagePlan stage;
        stage.level = level;
        // a rank that LearnTalent would refuse is taught as its spell, which takes the rank's points all the same but
        // names no tree: the first talent's is chosen then
        for (std::pair<uint32, uint32> const& wanted : talents)
        {
            TalentEntry const* talent = sTalentStore.LookupEntry(wanted.first);
            stage.primaryTree = stage.primaryTree ? stage.primaryTree : talent->TabID;
            if (TakesTalent(*talent, stage.talents))
            {
                stage.talents.push_back(wanted);
            }
            else
            {
                stage.spells.push_back(talent->SpellRank[wanted.second]);
            }
        }
        stage.glyphs = Glyphs();
        stage.hasteRating = HasteRating();
        stage.masteryRating = MasteryRating();
        stage.spellPower = SpellPower();
        stage.spells.insert(stage.spells.end(), spells.begin(), spells.end());
        st->staged = StagePlayer(*p, stage);
        if (st->staged)
        {
            AfterStage(*p);
            if (const uint32 petEntry = PetEntry())
            {
                Pet* pet = BuildOwnedPet(p, petEntry, P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI());
                if (!pet)
                {
                    st->staged = false;
                }
                else if (PetLearnsSpells())
                {
                    pet->InitLevelupSpellsForLevel();
                }
            }
        }
        st->levelSet = p->getLevel();
        ReadStage(*st, p, target, level);
        ReadModifiers(*st, p);

        uint32 at = 300;
        for (uint32 k = 0; k < steps.size(); ++k)
        {
            At(at, [this, st, k]() { RunStep(*st, k); });
            if (steps[k].swingAtMs)
            {
                At(at + steps[k].swingAtMs, [this, st, k]() { StrikeCast(*st, k); });
            }
            uint32 const readMs = IsCast(steps[k]) ? CastReadMs() : steps[k].readMs ? steps[k].readMs : kSwingReadMs;
            At(at + readMs, [this, st, k]() { ReadStep(*st, k); });
            at += steps[k].everyMs ? steps[k].everyMs : steps[k].swing || steps[k].blow ? kSwingEveryMs : CastEveryMs();
        }
        At(at, [this, st]() { Finish(*st); });
    }

    void StagedCasterScenario::PutAura(Unit* unit, uint32 spell, Unit* caster)
    {
        SpellEntry const* info = sSpellStore.LookupEntry(spell);
        if (!info)
        {
            return;
        }
        SpellAuraHolder* holder = CreateSpellAuraHolder(info, unit, caster ? caster : unit);
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
            if (effect && effect->Effect < TOTAL_SPELL_EFFECTS &&
                (IsAreaAuraEffect(effect->Effect) || effect->Effect == SPELL_EFFECT_APPLY_AURA || effect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA))
            {
                holder->AddAura(CreateAura(info, SpellEffectIndex(i), NULL, holder, unit, caster),
                                SpellEffectIndex(i));
            }
        }
        if (unit->Auras().AddSpellAuraHolder(holder))
        {
            holder->SetState(SPELLAURAHOLDER_STATE_READY);
        }
    }

    void StagedCasterScenario::PutReadyAura(Unit* unit, uint32 spell, int32 durationMs, Unit* caster)
    {
        PutAura(unit, spell, caster);
        if (SpellAuraHolder* holder = unit->Auras().GetSpellAuraHolder(spell))
        {
            holder->SetAuraMaxDuration(durationMs);
            holder->SetAuraDuration(durationMs);
            holder->SetState(SPELLAURAHOLDER_STATE_READY);
        }
    }

    StagedCasterScenario::Step StagedCasterScenario::Cast(uint32 spell, bool crit)
    {
        Step s;
        s.spell = spell;
        s.crit = crit;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::Swing()
    {
        Step s;
        s.swing = true;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::SwingAt(uint32 healthPermille, uint32 everyMs)
    {
        Step s = Swing();
        s.healthPermille = healthPermille;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::PetCast(uint32 spell, uint32 everyMs)
    {
        Step s;
        s.spell = spell;
        s.petCast = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::AuraCast(uint32 spell, uint32 everyMs)
    {
        Step s;
        s.spell = spell;
        s.aura = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::AuraCastAt(uint32 spell, uint32 camel, uint32 everyMs)
    {
        Step s = AuraCast(spell, everyMs);
        s.target = camel;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::Removal(uint32 spell, AuraRemoveMode mode, uint32 everyMs)
    {
        Step s;
        s.spell = spell;
        s.remove = true;
        s.mode = mode;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::Blow(uint32 amount, SpellSchoolMask school, uint32 everyMs)
    {
        Step s;
        s.blow = true;
        s.amount = amount;
        s.school = school;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::FullHealth(uint32 everyMs)
    {
        Step s;
        s.fullHealth = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::MovingCast(uint32 spell)
    {
        Step s = Cast(spell, false);
        s.moving = true;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::CastStruckAt(uint32 spell, uint32 swingAtMs)
    {
        Step s = Cast(spell, false);
        s.swingAtMs = swingAtMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::SelfAura(uint32 spell, uint32 everyMs)
    {
        Step s;
        s.spell = spell;
        s.aura = true;
        s.self = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::ItemUseStep(uint32 item, uint32 spell, uint32 everyMs)
    {
        Step s = SelfAura(spell, everyMs);
        s.item = item;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::TargetHealth(uint32 pct, uint32 everyMs)
    {
        Step s;
        s.healthPct = pct;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::Wait(uint32 everyMs)
    {
        Step s;
        s.wait = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::WaitRead(uint32 everyMs, uint32 readMs)
    {
        Step s = Wait(everyMs);
        s.readMs = readMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::SelfRemoval(uint32 spell, uint32 everyMs)
    {
        Step s;
        s.spell = spell;
        s.selfRemoval = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::Kill(uint32 everyMs)
    {
        Step s;
        s.kill = true;
        s.everyMs = everyMs;
        return s;
    }

    StagedCasterScenario::Step StagedCasterScenario::KillingCast(uint32 spell, bool crit)
    {
        Step s = Cast(spell, crit);
        s.killing = true;
        return s;
    }

    bool StagedCasterScenario::IsCast(Step const& step)
    {
        return !step.swing && !step.remove && !step.blow && !step.fullHealth && !step.healthPct && !step.kill && !step.wait && !step.selfRemoval;
    }

    std::pair<uint32, uint32> StagedCasterScenario::ExtraTarget(size_t /*camel*/) const
    {
        return std::make_pair(TargetEntry(), TargetLevel());
    }

    std::vector<std::string> StagedCasterScenario::StepWindows(uint32 k)
    {
        const std::string base = "step" + U(k + 1);
        return { base, base + "+tick", base + "-read", base + "-read+tick" };
    }

    std::vector<uint32> StagedCasterScenario::CastDelays(uint32 k) const
    {
        Trace::Roles const& roles = m_rec.Roles();
        std::vector<uint32> delays;
        const std::vector<std::string> windows = StepWindows(k);
        for (size_t w = 0; w < windows.size(); ++w)
        {
            std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELL_DELAYED);
            for (size_t i = 0; i < seen.size(); ++i)
            {
                std::string text;
                uint32 delay = 0;
                if (!seen[i]->payload.empty() && Trace::DecodeSpellDelayed(&seen[i]->payload[0], seen[i]->payload.size(), roles, text) &&
                    sscanf(text.c_str(), "caster=self delay=%u", &delay) == 1)
                {
                    delays.push_back(delay);
                }
            }
        }
        return delays;
    }

    int32 StagedCasterScenario::CastFailedResult(uint32 k, uint32 spell) const
    {
        const std::vector<std::string> windows = StepWindows(k);
        for (size_t w = 0; w < windows.size(); ++w)
        {
            std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_CAST_FAILED);
            for (size_t i = 0; i < seen.size(); ++i)
            {
                std::string text;
                uint32 failed = 0, result = 0;
                if (!seen[i]->payload.empty() && Trace::DecodeCastFailed(&seen[i]->payload[0], seen[i]->payload.size(), text) &&
                    sscanf(text.c_str(), "spell=%u result=%u", &failed, &result) == 2 && failed == spell)
                {
                    return int32(result);
                }
            }
        }
        return -1;
    }

    std::string StagedCasterScenario::CastResultName(int32 result)
    {
        switch (result)
        {
            case -1:                                return "none";
            case SPELL_FAILED_CASTER_AURASTATE:     return "CASTER_AURASTATE";
            case SPELL_FAILED_INTERRUPTED:          return "INTERRUPTED";
            case SPELL_FAILED_MOVING:               return "MOVING";
            case SPELL_FAILED_NOT_READY:            return "NOT_READY";
            case SPELL_FAILED_SPELL_IN_PROGRESS:    return "SPELL_IN_PROGRESS";
            default:                                return "result" + std::to_string(result);
        }
    }

    std::vector<uint32> StagedCasterScenario::TickAmounts(uint32 k, uint32 spell) const
    {
        Trace::Roles const& roles = m_rec.Roles();
        std::vector<uint32> amounts;
        const std::string tick = "tick self.tick." + U(spell) + "=";
        const std::vector<std::string> windows = StepWindows(k);
        for (size_t w = 0; w < windows.size(); ++w)
        {
            std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
            for (size_t i = 0; i < logs.size(); ++i)
            {
                if (logs[i]->payload.empty())
                {
                    continue;
                }
                std::vector<std::string> fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0],
                                                                         logs[i]->payload.size(), roles);
                for (size_t f = 0; f < fields.size(); ++f)
                {
                    uint32 amount = 0;
                    if (fields[f].compare(0, tick.size(), tick) == 0 && sscanf(fields[f].c_str() + tick.size(), "%u", &amount) == 1)
                    {
                        amounts.push_back(amount);
                    }
                }
            }
        }
        return amounts;
    }

    std::vector<std::string> StagedCasterScenario::HitAmounts(uint32 k, uint32 spell) const
    {
        Trace::Roles const& roles = m_rec.Roles();
        std::vector<std::string> hits;
        const std::string hit = "hit self.hit." + U(spell) + "=";
        const std::vector<std::string> windows = StepWindows(k);
        for (size_t w = 0; w < windows.size(); ++w)
        {
            std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
            for (size_t i = 0; i < logs.size(); ++i)
            {
                if (logs[i]->payload.empty())
                {
                    continue;
                }
                std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &logs[i]->payload[0],
                                                                         logs[i]->payload.size(), roles);
                uint32 amount = 0, crit = 0;
                if (fields.size() == 1 && fields[0].compare(0, hit.size(), hit) == 0 &&
                    sscanf(fields[0].c_str() + hit.size(), "%u/%u", &amount, &crit) == 2)
                {
                    hits.push_back(U(amount) + (crit ? "c" : ""));
                }
            }
        }
        return hits;
    }

    int32 StagedCasterScenario::CastCountOf(std::vector<uint8> const& payload)
    {
        size_t pos = 0;
        for (int guid = 0; guid < 2; ++guid)
        {
            if (pos >= payload.size())
            {
                return -1;
            }
            const uint8 mask = payload[pos++];
            for (int bit = 0; bit < 8; ++bit)
            {
                pos += size_t((mask >> bit) & 1u);
            }
        }
        return pos < payload.size() ? int32(payload[pos]) : -1;
    }

    StagedCasterScenario::CastPath StagedCasterScenario::CastPathOf(uint32 k) const
    {
        Trace::Roles const& roles = m_rec.Roles();
        CastPath path;
        const std::vector<std::string> windows = StepWindows(k);
        const uint16 casts[] = { uint16(SMSG_SPELL_START), uint16(SMSG_SPELL_GO) };
        for (size_t w = 0; w < windows.size(); ++w)
        {
            for (const uint16 opcode : casts)
            {
                const bool go = opcode == SMSG_SPELL_GO;
                std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], opcode);
                for (size_t i = 0; i < seen.size(); ++i)
                {
                    std::string text;
                    uint32 spell = 0;
                    if (seen[i]->payload.empty() || CastCountOf(seen[i]->payload) != int32(k + 1) ||
                        !Trace::DecodeSpellCast(go, &seen[i]->payload[0], seen[i]->payload.size(), roles, text) ||
                        sscanf(text.c_str(), "spell=%u", &spell) != 1)
                    {
                        continue;
                    }
                    if (go && !path.go)
                    {
                        path.go = spell;
                        path.goWindow = int32(w);
                    }
                    else if (!go && !path.start)
                    {
                        path.start = spell;
                        path.startWindow = int32(w);
                        const size_t at = text.find(" casttime=");
                        if (at != std::string::npos)
                        {
                            sscanf(text.c_str() + at, " casttime=%u", &path.castTime);
                        }
                    }
                }
            }
            std::vector<Recorder::Seen const*> failures = m_rec.SeenIn(windows[w], SMSG_CAST_FAILED);
            for (size_t i = 0; i < failures.size() && !path.failed; ++i)
            {
                std::string text;
                uint32 spell = 0, result = 0;
                if (!failures[i]->payload.empty() && uint32(failures[i]->payload[0]) == k + 1 &&
                    Trace::DecodeCastFailed(&failures[i]->payload[0], failures[i]->payload.size(), text) &&
                    sscanf(text.c_str(), "spell=%u result=%u", &spell, &result) == 2)
                {
                    path.failed = spell;
                    path.result = int32(result);
                }
            }
        }
        return path;
    }

    uint32 StagedCasterScenario::CastSpellOf(Step const& step, Seen const& seen)
    {
        return step.asClient && seen.castSpell ? seen.castSpell : step.spell;
    }

    bool StagedCasterScenario::InBand(uint32 amount, uint32 low, uint32 high)
    {
        return amount + 1 >= low && amount <= high + 1;
    }

    int32 StagedCasterScenario::HolderDuration(Unit* unit, uint32 spell)
    {
        SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
        return holder ? holder->GetAuraMaxDuration() : -1;
    }

    bool StagedCasterScenario::Triggered(Seen const& seen, uint32 spell)
    {
        return std::find(seen.triggered.begin(), seen.triggered.end(), spell) != seen.triggered.end();
    }

    std::string StagedCasterScenario::EnergizeAmounts(uint32 k, uint32 spell) const
    {
        Trace::Roles const& roles = m_rec.Roles();
        std::string amounts;
        const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
        for (const char* suffix : suffixes)
        {
            std::vector<Recorder::Seen const*> logs = m_rec.SeenIn("step" + U(k + 1) + suffix, SMSG_SPELLENERGIZELOG);
            for (size_t i = 0; i < logs.size(); ++i)
            {
                std::string log;
                uint32 logSpell = 0, power = 0, amount = 0;
                if (!logs[i]->payload.empty() &&
                    Trace::DecodeSpellEnergizeLog(&logs[i]->payload[0], logs[i]->payload.size(), roles, log) &&
                    log.find(" spell=") != std::string::npos &&
                    sscanf(log.c_str() + log.find(" spell="), " spell=%u power=%u amount=%u", &logSpell, &power, &amount) == 3 &&
                    logSpell == spell)
                {
                    amounts += (amounts.empty() ? "" : "+") + U(amount);
                }
            }
        }
        return amounts;
    }

    ObjectGuid StagedCasterScenario::TargetOf(St const& st, uint32 k)
    {
        const uint32 camel = st.steps[k].target;
        return camel < st.targets.size() ? st.targets[camel] : st.target;
    }

    Trace::Roles StagedCasterScenario::RolesAt(St const& st, uint32 camel) const
    {
        Trace::Roles roles = m_rec.Roles();
        if (camel < st.targets.size())
        {
            roles.target = st.targets[camel].GetRawValue();
        }
        return roles;
    }

    std::string StagedCasterScenario::RemoveModeName(AuraRemoveMode mode)
    {
        switch (mode)
        {
            case AURA_REMOVE_BY_DEFAULT:        return "default";
            case AURA_REMOVE_BY_STACK:          return "stack";
            case AURA_REMOVE_BY_CANCEL:         return "cancel";
            case AURA_REMOVE_BY_DISPEL:         return "dispel";
            case AURA_REMOVE_BY_DEATH:          return "death";
            case AURA_REMOVE_BY_DELETE:         return "delete";
            case AURA_REMOVE_BY_SHIELD_BREAK:   return "shieldBreak";
            case AURA_REMOVE_BY_EXPIRE:         return "expire";
            case AURA_REMOVE_BY_TRACKING:       return "tracking";
            case AURA_REMOVE_BY_TARGET_LIMIT:   return "targetLimit";
            case AURA_REMOVE_BY_DAMAGE:         return "damage";
        }
        return "mode" + U(uint32(mode));
    }

    std::vector<std::pair<uint32, SpellAuraHolder*> > StagedCasterScenario::HoldOtherTargets(St const& st, uint32 k, Player* p) const
    {
        std::vector<std::pair<uint32, SpellAuraHolder*> > held;
        if (TargetCount() < 2)
        {
            return held;
        }
        for (uint32 camel = 0; camel < st.targets.size(); ++camel)
        {
            Creature* other = camel == st.steps[k].target ? NULL : Get(st.targets[camel]);
            if (SpellAuraHolder* holder = other ? other->Auras().GetSpellAuraHolder(st.steps[k].spell, p->GetObjectGuid()) : NULL)
            {
                holder->SetInUse(true);
                held.push_back(std::make_pair(camel, holder));
            }
        }
        return held;
    }

    std::string StagedCasterScenario::ReleaseOtherTargets(std::vector<std::pair<uint32, SpellAuraHolder*> > const& held, uint32 spell)
    {
        std::string removed, text;
        for (size_t i = 0; i < held.size(); ++i)
        {
            SpellAuraHolder* holder = held[i].second;
            const std::string camel = U(held[i].first + 1);
            if (holder->IsDeleted())
            {
                removed += (removed.empty() ? "" : ",") + camel + ":" + RemoveModeName(holder->GetRemoveMode());
                text += (text.empty() ? "" : "; ") + std::string("Camel ") + camel + " removed (" + RemoveModeName(holder->GetRemoveMode()) + ")";
            }
            else
            {
                text += (text.empty() ? "" : "; ") + std::string("Camel ") + camel + " kept";
            }
            holder->SetInUse(false);
        }
        if (!held.empty())
        {
            m_rec.Note("his " + U(spell) + " on the other Camels after the cast: " + text);
        }
        return removed;
    }

    void StagedCasterScenario::KeepSetHealth(St& st)
    {
        for (auto it = st.setHealth.begin(); it != st.setHealth.end();)
        {
            Creature* camel = Get(it->first);
            if (!camel || !camel->IsAlive() || camel->IsInCombat() || camel->GetHealth() < it->second)
            {
                it = st.setHealth.erase(it);
                continue;
            }
            if (camel->GetHealth() > it->second)
            {
                m_rec.Note("the Camel out of combat regained health to " + U(camel->GetHealth()) + "; set back to " + U(it->second));
                camel->SetHealth(it->second);
            }
            ++it;
        }
    }

    void StagedCasterScenario::RunStep(St& st, uint32 k)
    {
        Player* p = sPlayerRegistry.Find(st.player);
        Creature* target = Get(TargetOf(st, k));
        if (!p || !target || !st.staged)
        {
            return;
        }
        Step const& step = st.steps[k];
        Seen& seen = st.seen[k];
        const std::string name = "step" + U(k + 1);
        m_rec.Open(name);
        seen.ran = true;
        KeepSetHealth(st);
        m_rec.Note("holders that can proc: self [" + ProcHolders(p) + "], target [" + ProcHolders(target) + "]");
        const std::string unprintedSelf = ProcHolders(p, st.printed);
        const std::string unprintedTarget = ProcHolders(target, st.printed);
        if (!unprintedSelf.empty() || !unprintedTarget.empty())
        {
            seen.refused = true;
            m_rec.Note("holders that can proc and are not fingerprinted: self [" + unprintedSelf + "], target [" + unprintedTarget +
                       "]; the step is not run");
            m_rec.Open(name + "+tick");
            return;
        }
        seen.targetFrozen = target->Auras().IsFrozen();
        if (const uint32 watched = Watched())
        {
            seen.watchedBefore = HolderOf(WatchedOnTarget() ? static_cast<Unit*>(target) : static_cast<Unit*>(p), watched);
        }
        if (NotesBeforeStep())
        {
            m_rec.Note(std::string("before the step: the Camel ") + (seen.targetFrozen ? "frozen" : "not frozen") +
                       (Watched() ? "; " + U(Watched()) + (WatchedOnTarget() ? " on the Camel: " : " on him: ") + seen.watchedBefore
                                  : std::string()));
        }
        if (step.remove)
        {
            seen.healthBefore = target->GetHealth();
            m_rec.Note("the Camel's " + U(step.spell) + ": " + HolderOf(target, step.spell) + "; target health " +
                       U(seen.healthBefore) + (step.mode == AURA_REMOVE_BY_DISPEL ? "; dispelled" : "; removed"));
            if (step.mode == AURA_REMOVE_BY_DISPEL)
            {
                target->Auras().RemoveAuraHolderDueToSpellByDispel(step.spell, 1, p->GetObjectGuid(), target);
            }
            else
            {
                target->Auras().RemoveAurasDueToSpell(step.spell);
            }
        }
        else if (step.swing)
        {
            const uint32 permille = uint32(uint64(p->GetMaxHealth()) * step.healthPermille / 1000);
            const uint32 named = SwingHealth() ? SwingHealth() : p->GetMaxHealth();
            p->SetHealth(step.healthPermille ? std::max<uint32>(permille, 1) : named);
            seen.healthBefore = p->GetHealth();
            m_rec.Note("his health " + U(seen.healthBefore) + "; the Camel swings at him");
            target->Combat().AttackerStateUpdate(p);
        }
        else if (step.blow)
        {
            p->SetHealth(SwingHealth() ? SwingHealth() : p->GetMaxHealth());
            seen.healthBefore = p->GetHealth();
            m_rec.Note("his health " + U(seen.healthBefore) + " of " + U(p->GetMaxHealth()) + "; the Camel strikes him for " +
                       U(step.amount) + " of school mask " + U(uint32(step.school)));
            uint32 absorb = 0;
            uint32 resist = 0;
            p->Combat().CalculateDamageAbsorbAndResist(target, step.school, SPELL_DIRECT_DAMAGE, step.amount, &absorb, &resist);
            if (step.amount > absorb + resist)
            {
                uint32 left = step.amount - absorb - resist;
                target->Combat().DealDamageMods(p, left, &absorb);
                target->Combat().DealDamage(p, left, NULL, DIRECT_DAMAGE, step.school, NULL, false);
                target->Combat().SendAttackStateUpdate(HITINFO_NORMALSWING2, p, step.school, left, absorb, resist, VICTIMSTATE_NORMAL, 0);
            }
            seen.healthAfter = p->GetHealth();
            m_rec.Note("absorbed " + U(absorb) + ", resisted " + U(resist) + "; his health right after the blow " + U(seen.healthAfter) +
                       (p->IsAlive() ? "" : ", dead"));
        }
        else if (step.fullHealth)
        {
            seen.healthBefore = p->GetHealth();
            p->SetHealth(p->GetMaxHealth());
            m_rec.Note("his health " + U(seen.healthBefore) + " set to his maximum " + U(p->GetHealth()));
        }
        else if (step.kill)
        {
            seen.healthBefore = target->GetHealth();
            m_rec.Note("the Camel's health " + U(seen.healthBefore) + "; he deals it that much as plain damage");
            p->Combat().DealDamage(target, target->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            m_rec.Note("the Camel's health right after " + U(target->GetHealth()) + (target->IsAlive() ? "" : ", dead"));
        }
        else if (step.wait)
        {
            m_rec.Note("nothing done: the step marks a moment");
        }
        else if (step.selfRemoval)
        {
            m_rec.Note("his " + U(step.spell) + ": " + HolderOf(p, step.spell) + "; cancelled as the client's right-click does");
            p->Auras().RemoveAurasDueToSpellByCancel(step.spell);
        }
        else if (step.healthPct)
        {
            seen.healthBefore = target->GetHealth();
            target->SetHealth(target->GetMaxHealth() * step.healthPct / 100);
            st.setHealth[target->GetObjectGuid()] = target->GetHealth();
            m_rec.Note("the Camel's health " + U(seen.healthBefore) + " set to " + U(step.healthPct) + "% of " + U(target->GetMaxHealth()) +
                       ": " + U(target->GetHealth()) + (target->Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT) ? ", under 35%" : ""));
        }
        else if (step.petCast)
        {
            Pet* pet = p->GetPet();
            if (!pet)
            {
                seen.refused = true;
                m_rec.Note("he has no pet; the step is not run");
                m_rec.Open(name + "+tick");
                return;
            }
            if (const uint32 casterAura = CasterAura())
            {
                if (!p->Auras().HasAura(casterAura))
                {
                    PutAura(p, casterAura);
                }
            }
            pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
            seen.healthBefore = target->GetHealth();
            char buf[224];
            snprintf(buf, sizeof(buf), "his pet (level %u) casts %u at the Camel, which it reads at level %u; his spell hit %.2f%%, the pet's own %.2f%%; target health %u",
                     pet->getLevel(), step.spell, target->GetLevelForTarget(pet), p->Combat().m_modSpellHitChance, pet->Combat().m_modSpellHitChance,
                     seen.healthBefore);
            m_rec.Note(buf);
            pet->CastSpell(target, step.spell, false);
            seen.castId = step.spell;
        }
        else if (step.item)
        {
            seen.healthBefore = target->GetHealth();
            m_rec.Note("he uses his " + U(step.item) + ", whose use casts " + U(step.spell) + "; mana " + U(p->GetPower(POWER_MANA)) +
                       " of " + U(p->GetMaxPower(POWER_MANA)));
            if (step.clearCooldown)
            {
                p->Casting().RemoveSpellCooldown(step.spell, true);
                m_rec.Note("his cooldown of " + U(step.spell) + " taken off by call; stored keys [" + CooldownKeys(p) + "]");
            }
            seen.castId = UseItemAsClient(p, step.item, step.spell, uint8(k + 1));
            if (!seen.castId)
            {
                seen.refused = true;
                m_rec.Note("the step is not run");
                m_rec.Open(name + "+tick");
                return;
            }
        }
        else if (step.self)
        {
            seen.healthBefore = target->GetHealth();
            char buf[128];
            snprintf(buf, sizeof(buf), "he casts %u at himself, triggered; spell crit %.2f%% (fire)", step.spell,
                     p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE));
            m_rec.Note(buf);
            if (step.clearCooldown)
            {
                p->Casting().RemoveSpellCooldown(step.spell, true);
                m_rec.Note("his cooldown of " + U(step.spell) + " taken off by call; stored keys [" + CooldownKeys(p) + "]");
            }
            p->CastSpell(p, step.spell, true);
            seen.castId = step.spell;
        }
        else
        {
            if (const uint32 casterAura = CasterAura())
            {
                if (step.noCasterAura)
                {
                    const bool held = p->Auras().HasAura(casterAura);
                    p->Auras().RemoveAurasDueToSpell(casterAura);
                    m_rec.Note("his " + U(casterAura) + " taken off by call (" + (held ? "he held it" : "he did not hold it") + ")");
                }
                else if (!p->Auras().HasAura(casterAura))
                {
                    if (CasterAuraPut())
                    {
                        PutAura(p, casterAura);
                    }
                    else
                    {
                        p->CastSpell(p, casterAura, true);
                    }
                }
            }
            int32 points = step.crit ? kCritAuraPoints : NonCritAuraPoints();
            Aura const* critAura = p->Auras().GetAura(kCritAura, EFFECT_INDEX_0);
            const bool critAuraHolds = critAura && points && critAura->GetModifier()->m_amount == points;
            if (critAura && !critAuraHolds)
            {
                p->Auras().RemoveAurasDueToSpell(kCritAura);
            }
            if (points && !critAuraHolds)
            {
                p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
            }
            p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
            seen.healthBefore = target->GetHealth();
            SpellEntry const* info = sSpellStore.LookupEntry(step.spell);
            seen.cost = info ? Spell::CalculatePowerCost(info, p) : 0;
            char buf[192];
            snprintf(buf, sizeof(buf), "spell crit %.2f%% (fire), %.2f%% (frost); mana %u, cost %u; target health %u",
                     p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE),
                     p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST), p->GetPower(POWER_MANA), seen.cost,
                     seen.healthBefore);
            m_rec.Note(buf);
            if (step.clearCooldown)
            {
                p->Casting().RemoveSpellCooldown(step.spell, true);
                m_rec.Note("his cooldown of " + U(step.spell) + " taken off by call; stored keys [" + CooldownKeys(p) + "]");
            }
            if (step.moving)
            {
                MovementInfo moving = p->ClientStatus();
                seen.wordBefore = uint32(moving.GetMovementFlags());
                moving.SetMovementFlags(MovementFlags(seen.wordBefore | MOVEFLAG_FORWARD));
                p->AcceptClientStatus(moving);
                m_rec.Note(std::string("his client's movement word forward: ") + (p->isMoving() ? "moving" : "not moving"));
            }
            const std::vector<std::pair<uint32, SpellAuraHolder*> > held = HoldOtherTargets(st, k, p);
            seen.castId = step.asClient ? CastAsClient(p, step.spell, target, uint8(k + 1)) : CastAsHandler(p, step.spell, target, uint8(k + 1));
            seen.removed = ReleaseOtherTargets(held, step.spell);
        }
        ReadOwn(st, k, false, p, target);
        m_rec.Open(name + "+tick");
    }

    void StagedCasterScenario::StrikeCast(St& st, uint32 k)
    {
        Player* p = sPlayerRegistry.Find(st.player);
        Creature* target = Get(TargetOf(st, k));
        Seen& seen = st.seen[k];
        if (!p || !target || !seen.ran || seen.refused)
        {
            return;
        }
        p->SetHealth(SwingHealth() ? SwingHealth() : p->GetMaxHealth());
        seen.swingHealthBefore = p->GetHealth();
        m_rec.Note("his health " + U(seen.swingHealthBefore) + "; the Camel swings at him during his cast of " + U(st.steps[k].spell));
        target->Combat().AttackerStateUpdate(p);
        seen.swingHealthAfter = p->GetHealth();
        m_rec.Note("his health after the swing " + U(seen.swingHealthAfter));
    }

    void StagedCasterScenario::ReadStep(St& st, uint32 k)
    {
        Player* p = sPlayerRegistry.Find(st.player);
        Creature* target = Get(TargetOf(st, k));
        Seen& seen = st.seen[k];
        if (!p || !target || !seen.ran || seen.refused)
        {
            return;
        }
        const std::string name = "step" + U(k + 1) + "-read";
        m_rec.Open(name);
        seen.read = true;
        KeepSetHealth(st);
        Step const& step = st.steps[k];
        if (step.blow && !p->IsAlive())
        {
            p->ResurrectPlayer(1.0f);
            m_rec.Note("the blow killed him; resurrected at full health, " + U(p->GetHealth()));
        }
        if (!step.blow)
        {
            seen.healthAfter = step.swing || step.fullHealth ? p->GetHealth() : target->GetHealth();
        }
        if (step.moving)
        {
            MovementInfo before = p->ClientStatus();
            before.SetMovementFlags(MovementFlags(seen.wordBefore));
            p->AcceptClientStatus(before);
            m_rec.Note(std::string("his client's movement word put back: ") + (p->isMoving() ? "moving" : "not moving"));
        }
        seen.watchedOnCooldown = Watched() && p->HasSpellCooldown(Watched());
        seen.castSpeed = p->GetFloatValue(UNIT_MOD_CAST_SPEED);
        seen.castHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
        std::string periodic;
        if (const uint32 watched = Watched())
        {
            Unit* holderUnit = WatchedOnTarget() ? static_cast<Unit*>(target) : static_cast<Unit*>(p);
            seen.holder = HolderOf(holderUnit, watched);
            Aura const* watchedAura = holderUnit->Auras().GetAura(watched, EFFECT_INDEX_0);
            seen.watchedAmount = watchedAura ? watchedAura->GetModifier()->m_amount : 0;
            if (ReadsPeriodic())
            {
                seen.periodicRead = PeriodicOf(holderUnit, watched, seen.period, seen.timer, seen.duration, seen.maxDuration);
                periodic = seen.periodicRead ? "; its periodic effect: period " + std::to_string(seen.period) + ", next tick in " +
                                               std::to_string(seen.timer) + ", duration " + std::to_string(seen.duration) + "/" +
                                               std::to_string(seen.maxDuration)
                                             : std::string("; no periodic effect");
            }
        }
        m_rec.Note("his health " + U(p->GetHealth()) + ", mana " + U(p->GetPower(POWER_MANA)) + "; the Camel's health " +
                   U(target->GetHealth()) +
                   (Watched() ? "; " + U(Watched()) + (WatchedOnTarget() ? " on the Camel: " : " on him: ") + seen.holder : std::string()) +
                   periodic);
        if (TargetCount() > 1 && Watched())
        {
            std::string text;
            for (uint32 camel = 0; camel < st.targets.size(); ++camel)
            {
                seen.holders.push_back(HolderOf(Get(st.targets[camel]), Watched()));
                text += (camel ? "; " : "") + std::string("Camel ") + U(camel + 1) + " " + seen.holders.back();
            }
            m_rec.Note(U(Watched()) + " on each Camel: " + text);
        }
        ReadOwn(st, k, true, p, target);
        m_rec.Open(name + "+tick");
    }

    void StagedCasterScenario::ReadSeen(St& st) const
    {
        for (uint32 k = 0; k < st.steps.size(); ++k)
        {
            Step const& step = st.steps[k];
            Seen& seen = st.seen[k];
            const Trace::Roles roles = RolesAt(st, step.target);
            if (step.asClient)
            {
                const CastPath path = CastPathOf(k);
                seen.castSpell = path.start ? path.start : path.go;
            }
            const uint32 own = CastSpellOf(step, seen);
            const std::string base = "step" + U(k + 1);
            const char* suffixes[] = { "", "+tick", "-read", "-read+tick" };
            for (const char* suffix : suffixes)
            {
                const std::string window = base + suffix;
                std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(window, SMSG_SPELL_GO);
                for (size_t i = 0; i < gos.size(); ++i)
                {
                    std::string go;
                    uint32 spell = 0;
                    if (gos[i]->payload.empty() || !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), roles, go) ||
                        sscanf(go.c_str(), "spell=%u", &spell) != 1)
                    {
                        continue;
                    }
                    if (IsCast(step) && spell == own)
                    {
                        seen.goSeen = true;
                        seen.missed = seen.missed || go.find(" hit=[] miss=[target:") != std::string::npos;
                    }
                    else if (spell != kCritAura && spell != CasterAura())
                    {
                        seen.triggered.push_back(spell);
                    }
                }
                std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(window, SMSG_SPELLNONMELEEDAMAGELOG);
                for (size_t i = 0; i < logs.size() && !step.swing; ++i)
                {
                    if (logs[i]->payload.empty())
                    {
                        continue;
                    }
                    std::vector<std::string> fields = Trace::CombatLogFields(SMSG_SPELLNONMELEEDAMAGELOG, &logs[i]->payload[0],
                                                                             logs[i]->payload.size(), roles);
                    uint32 spell = 0, amount = 0, crit = 0, absorbed = 0, resisted = 0;
                    if (fields.size() == 1 &&
                        sscanf(fields[0].c_str(), "hit self.hit.%u=%u/%u/%u/%u", &spell, &amount, &crit, &absorbed, &resisted) == 5 &&
                        spell == own && !seen.logRead)
                    {
                        seen.logRead = true;
                        seen.crit = crit != 0;
                        seen.amount = amount;
                    }
                }
                std::vector<Recorder::Seen const*> updates = m_rec.SeenIn(window, SMSG_THREAT_UPDATE);
                for (size_t i = 0; i < updates.size(); ++i)
                {
                    std::string text;
                    uint32 value = 0;
                    Recorder::Seen const& update = *updates[i];
                    if (!update.payload.empty() && Trace::DecodeThreatUpdate(&update.payload[0], update.payload.size(), roles, text) &&
                        text.find(" count=1 list=[self:") != std::string::npos &&
                        sscanf(text.c_str() + text.find("list=[self:"), "list=[self:%u]", &value) == 1)
                    {
                        seen.threatUpdate = value;
                    }
                }
            }
        }
    }

    void StagedCasterScenario::ReadStage(St& st, Player* p, Creature* target, uint32 level)
    {
        const uint32 points = TalentMgr::CalculateTalentsPoints(p->getLevel(), p->getClass(), sGameConfig.getConfig(CONFIG_FLOAT_RATE_TALENT), 0);
        uint32 spent = 0;
        std::string known;
        bool allKnown = true;
        uint32 tree = 0;
        for (size_t i = 0; i < st.talents.size(); ++i)
        {
            TalentEntry const* talent = sTalentStore.LookupEntry(st.talents[i].first);
            const uint32 rankSpell = talent ? talent->SpellRank[st.talents[i].second] : 0;
            const bool has = rankSpell && p->HasSpell(rankSpell);
            allKnown = allKnown && has;
            spent += st.talents[i].second + 1;
            tree = tree ? tree : (talent ? talent->TabID : 0);
            known += (known.empty() ? "" : ", ") + U(rankSpell) + (has ? "" : " (not known)");
        }
        // a staged spell that is a talent's rank takes that rank's points when learned
        const std::vector<uint32> learned = Spells();
        for (size_t i = 0; i < learned.size(); ++i)
        {
            if (TalentSpellPos const* pos = GetTalentSpellPos(learned[i]))
            {
                spent += pos->rank + 1;
            }
        }
        char buf[512];
        snprintf(buf, sizeof(buf),
                 "level %u; free talent points %u of the level's %u, %u spent, primary tree %u; glyph slots open 0x%x; spell crit %.2f%% (fire); mana %u/%u, health %u/%u; target %u level %u, health %u/%u",
                 p->getLevel(), p->GetTalentMgr().FreePoints(), points, spent, p->GetTalentMgr().PrimaryTree(p->GetTalentMgr().ActiveSpec()),
                 p->GetUInt32Value(PLAYER_GLYPHS_ENABLED), p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE),
                 p->GetPower(POWER_MANA), p->GetMaxPower(POWER_MANA), p->GetHealth(), p->GetMaxHealth(), target->GetEntry(),
                 target->getLevel(), target->GetHealth(), target->GetMaxHealth());
        st.stagedText = std::string(buf) + "; talent ranks known: " + (known.empty() ? std::string("none") : known) +
                        "; holders that can proc: self [" + ProcHolders(p) + "] (by chance [" + LiveProcHolders(p) + "]), target [" +
                        ProcHolders(target) + "]";
        st.stagedOk = st.staged && p->getLevel() == level && p->GetTalentMgr().FreePoints() + spent == points && allKnown &&
                      p->GetTalentMgr().PrimaryTree(p->GetTalentMgr().ActiveSpec()) == tree &&
                      p->GetUInt32Value(PLAYER_GLYPHS_ENABLED) == 0x1ff && target->getLevel() == TargetLevel();
        const std::vector<uint32> glyphs = Glyphs();
        if (!glyphs.empty() || HasteRating() || MasteryRating())
        {
            std::string glyphText;
            for (size_t i = 0; i < glyphs.size(); ++i)
            {
                GlyphPropertiesEntry const* gp = sGlyphPropertiesStore.LookupEntry(glyphs[i]);
                const bool applied = gp && p->Auras().HasAura(gp->SpellID);
                st.stagedOk = st.stagedOk && applied;
                glyphText += (glyphText.empty() ? "" : ", ") + U(glyphs[i]) + " (aura " + U(gp ? gp->SpellID : 0) +
                             (applied ? " on him)" : " not on him)");
            }
            const uint32 haste = p->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + CR_HASTE_SPELL);
            const uint32 mastery = p->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + CR_MASTERY);
            st.stagedOk = st.stagedOk && haste == uint32(HasteRating()) && mastery == uint32(MasteryRating());
            snprintf(buf, sizeof(buf), "; spell haste rating %u (%.2f%%), mastery rating %u (mastery %.2f)", haste,
                     p->GetRatingBonusValue(CR_HASTE_SPELL), mastery, p->GetFloatValue(PLAYER_MASTERY));
            st.stagedText += "; glyphs " + (glyphText.empty() ? std::string("none") : glyphText) + buf;
        }
        st.stagedCastSpeed = p->GetFloatValue(UNIT_MOD_CAST_SPEED);
        st.stagedCastHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
        snprintf(buf, sizeof(buf), "; cast-speed field %.6f, cast-haste field %.6f", st.stagedCastSpeed, st.stagedCastHaste);
        st.stagedText += buf;
        st.stagedFireCrit = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
        m_rec.Note("staged: " + st.stagedText);
    }

    void StagedCasterScenario::ReadModifiers(St& st, Player* p)
    {
        const std::vector<ModifierRead> reads = Modifiers();
        if (reads.empty() || !st.staged)
        {
            return;
        }
        SpellModMgr* mods = p->GetSpellMods();
        std::string text;
        for (size_t i = 0; i < reads.size(); ++i)
        {
            float value = reads[i].base;
            if (mods)
            {
                mods->ApplySpellMod(reads[i].spell, reads[i].op, value);
            }
            st.modifiers.push_back(value);
            char buf[96];
            snprintf(buf, sizeof(buf), "(%u, op %u, %.0f) -> %.2f", reads[i].spell, uint32(reads[i].op), reads[i].base, value);
            text += (text.empty() ? "" : "; ") + std::string(buf);
        }
        m_rec.Note("spell modifiers: " + text);
    }

    void StagedCasterScenario::Finish(St& st)
    {
        m_rec.End();   // the sink comes off before the verdict
        Player* p = sPlayerRegistry.Find(st.player);
        if (!p)
        {
            Verdict(Invalid("the harness player was gone at the verdict"));
            return;
        }
        const std::string persistence = NoPersistence(p, st.achievementsAtSpawn, st.levelSet, st.noReachLevel, st.dealsDamage, &st.plan);
        if (!st.staged)
        {
            const std::string why = "INVALID(StagePlayer refused; its ERR line names the step)";
            Verdict(Compose({ st.templateOk, why, why, why, why, persistence, DigestValue("the first step") }));
            return;
        }
        ReadSeen(st);
        std::string steps, stepsText, stepsBug, triggered;
        for (uint32 k = 0; k < st.steps.size(); ++k)
        {
            Step const& step = st.steps[k];
            Seen const& seen = st.seen[k];
            const uint32 cast = CastSpellOf(step, seen);
            const std::string spellText = U(step.spell) + (cast != step.spell ? ">" + U(cast) : std::string());
            std::string value;
            if (!seen.ran || seen.refused || !seen.read)
            {
                value = seen.refused ? "refused" : "unread";
            }
            else if (step.swing)
            {
                value = seen.healthAfter < seen.healthBefore ? "hit" : "swing";
            }
            else if (step.blow)
            {
                value = "blow";
            }
            else if (step.fullHealth)
            {
                value = "full";
            }
            else if (step.remove)
            {
                value = step.mode == AURA_REMOVE_BY_DISPEL ? "dispel" : "remove";
            }
            else if (step.wait)
            {
                value = "wait";
            }
            else if (step.selfRemoval)
            {
                value = "cancel";
            }
            else if (step.healthPct)
            {
                value = "health" + U(step.healthPct);
            }
            else if (step.kill)
            {
                value = "kill";
            }
            else if (step.aura)
            {
                value = spellText + (seen.missed ? "miss" : "") + (TargetCount() > 1 ? "@" + U(step.target + 1) : std::string());
            }
            else if (seen.logRead)
            {
                value = spellText + (seen.crit ? "c" : "");
            }
            else
            {
                value = spellText + (seen.missed ? "miss" : "none");
            }
            const bool castBug = step.aura ? seen.missed && !step.refusal
                                 : (step.refusal || step.petCast) ? false
                                 : !seen.logRead || (!step.critAllowed && seen.crit != step.crit);
            const bool bug = !seen.ran || seen.refused || !seen.read || (IsCast(step) && castBug);
            if (bug && stepsBug.empty())
            {
                stepsBug = "step " + U(k + 1) + ": " + value +
                           (!IsCast(step) ? std::string() : step.aura ? ", the aura was wanted"
                                                          : step.crit ? ", a crit was wanted" : ", no crit was wanted");
            }
            steps += (k ? "," : "") + value;
            if (IsCast(step) && seen.logRead)
            {
                stepsText += (stepsText.empty() ? "" : "; ") + U(k + 1) + " " + U(seen.amount) + ", health " + U(seen.healthBefore) + "->" +
                             U(seen.healthAfter);
            }
            std::string fired;
            for (size_t i = 0; i < seen.triggered.size(); ++i)
            {
                fired += (i ? "+" : "") + U(seen.triggered[i]);
            }
            triggered += (k ? "," : "") + (fired.empty() ? std::string("-") : fired);
        }
        const std::string staged = std::string(st.stagedOk ? "OK" : "BUG") + "(" + st.stagedText + ")";
        const std::string stepsValue = stepsBug.empty() ? steps + "(the amounts: " + (stepsText.empty() ? std::string("none") : stepsText) + ")"
                                                        : "BUG(" + steps + ": " + stepsBug + ")";
        Verdict(Compose({ st.templateOk, staged, stepsValue, triggered, Own(st), persistence, DigestValue("the first step") }));
    }
}
