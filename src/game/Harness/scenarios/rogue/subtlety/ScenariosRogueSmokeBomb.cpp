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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/GridMap.h"
#include "maps/Map.h"

#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueSmokeBomb.cpp
 * @brief The scenarios of Smoke Bomb's cloud (2884), and of its pulse and two rogues' clouds (3067).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSmokeBomb = 76577;
        constexpr uint32 kCloud = 88611;
        constexpr uint32 kIceLance = 30455;             ///< the instant ranged spell the casters ask about
        constexpr uint32 kFlashHeal = 2061;             ///< the heal O asks about at F, a friend of his side

        /**
         * S2884 `rogue-smoke-bomb`: Smoke Bomb over the rogue, a friend beside him and a hostile player F 6 yards
         * behind him; a hostile player O and a friend of O's side stand 25 yards away. F is of O's side. Under the
         * cloud, what Spell::CheckCast answers O at the rogue and at the friend, O's heal at F, F at the rogue and at
         * the far unit, and the friend at O; he then walks 12 yards out of the cloud, which stays where it fell; after
         * it, O at the rogue again.
         *
         * `clouds=<aura updates of 88611 on F>,into=<O at rogue>/<O at friend>,heal=<O at F>,within=..,out=..,
         * friend=..,after=..,left=<rogue still holds>/<F still holds>,fight=<a hostile player in combat>`. BUG on the
         * base: `clouds=0,into=ok/ok,heal=ok,within=ok,out=ok,friend=ok,after=ok,left=no/no,fight=0`. OK:
         * `clouds=10,into=no/no,heal=no,within=ok,out=no,friend=ok,after=ok,left=no/yes,fight=0`.
         */
        class RogueSmokeBomb : public RogueProofScenario
        {
        public:
            RogueSmokeBomb() : RogueProofScenario("rogue-smoke-bomb", 2884, "rogueSmokeBomb") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSmokeBomb }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(1500, kReadMs), WaitRead(1000, kReadMs), WaitRead(1500, kReadMs),
                         WaitRead(3000, kReadMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 2061: 26 fields, fnv b42e3764
{ 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76577: 49 fields, fnv 88b56b51
{ 76577, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 88611: 26 fields, fnv 0bc4a503
{ 88611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 322 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 8 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                m_friend = Other(p, RACE_ORC, 0.0f, 4.0f, 25.0f, -3.0f);
                m_inside = Other(p, RACE_HUMAN, -6.0f, 0.0f, 0.0f, 0.0f);
                m_outside = Other(p, RACE_HUMAN, 25.0f, -3.0f, 0.0f, 0.0f);
                m_far = Other(p, RACE_ORC, 25.0f, 5.0f, 0.0f, 0.0f);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead) || atRead)
                {
                    return;
                }
                Player* mate = sPlayerRegistry.Find(m_friend);
                Player* inside = sPlayerRegistry.Find(m_inside);
                Player* outside = sPlayerRegistry.Find(m_outside);
                Player* distant = sPlayerRegistry.Find(m_far);
                if (!mate || !inside || !outside || !distant)
                {
                    m_missing = true;
                    return;
                }
                if (k == 0)
                {
                    m_from = m_rec.Packets().size();
                    ReadyAgain(*p, kSmokeBomb);
                    SpellCastResult const result = Strike(*p, *p, kSmokeBomb);
                    m_rec.Note("Smoke Bomb: " + RefusalName(int32(result)));
                }
                else if (k == 1)
                {
                    m_into = Answer(*outside, *p) + "/" + Answer(*outside, *mate);
                    m_heal = Answer(*outside, *inside, kFlashHeal);
                    m_within = Answer(*inside, *p);
                    m_out = Answer(*inside, *distant);
                    m_friendly = Answer(*mate, *outside);
                }
                else if (k == 2)
                {
                    float const facing = p->Where().Facing();
                    float const x = p->Where().X() + 12.0f * std::cos(facing);
                    float const y = p->Where().Y() + 12.0f * std::sin(facing);
                    p->GetMap()->PlayerRelocation(p, x, y, Ground(x, y, p->Where().Z()), facing);
                    uint32 const area = p->GetMap()->GetTerrain()->GetAreaId(x, y, p->Where().Z());
                    if (area)
                    {
                        st.plan.exploredAreas.insert(area);
                    }
                }
                else if (k == 3)
                {
                    m_left = std::string(Word(Holds(p, kCloud) != 0)) + "/" + Word(Holds(inside, kCloud) != 0);
                }
                else
                {
                    m_after = Answer(*outside, *p);
                    m_clouds = CloudsOn(m_rec, m_from, *inside);
                    m_fight = inside->IsInCombat() || outside->IsInCombat() ? 1 : 0;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_missing)
                {
                    return "INVALID(a player is missing)";
                }
                std::string const value = "clouds=" + std::to_string(m_clouds) + ",into=" + m_into +
                                          ",heal=" + m_heal + ",within=" + m_within + ",out=" + m_out +
                                          ",friend=" + m_friendly +
                                          ",after=" + m_after + ",left=" + m_left +
                                          ",fight=" + std::to_string(m_fight);
                bool const ok = value ==
                    "clouds=10,into=no/no,heal=no,within=ok,out=no,friend=ok,after=ok,left=no/yes,fight=0";
                std::string const detail = "no enemy aims into or out of the cloud, which stays where the bomb fell";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A level 85 mage of `race`'s side `ahead` yards ahead of him and `side` to his left, facing the point
            /// (`atAhead`, `atSide`) of the same frame, with full mana.
            ObjectGuid Other(Player& p, uint8 race, float ahead, float side, float atAhead, float atSide)
            {
                float const facing = p.Where().Facing();
                float const x = p.Where().X() + ahead * std::cos(facing) - side * std::sin(facing);
                float const y = p.Where().Y() + ahead * std::sin(facing) + side * std::cos(facing);
                float const towards = Geometry::Placement::NormalizeOrientation(
                    facing + std::atan2(atSide - side, atAhead - ahead));
                Player* other = SpawnPlayer(x, y, Ground(x, y, p.Where().Z()), towards, CLASS_MAGE);
                if (!other)
                {
                    return ObjectGuid();
                }
                other->setFactionForRace(race);
                other->SetLevel(85);
                other->InitStatsForLevel(true);
                other->SetPower(POWER_MANA, other->GetMaxPower(POWER_MANA));
                return other->GetObjectGuid();
            }

            /// What Spell::CheckCast answers `caster` for `spell` at `target`: `ok`, `no` for a refused target, else
            /// the refusal's name. Nothing is cast.
            static std::string Answer(Unit& caster, Unit& target, uint32 spell = kIceLance)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return "no-spell";
                }
                std::unique_ptr<Spell> probe(new Spell(&caster, info, false));
                probe->m_targets.setUnitTarget(&target);
                SpellCastResult const result = probe->CheckCast(true);
                return result == SPELL_FAILED_BAD_TARGETS ? "no" : RefusalName(int32(result));
            }

            /// The aura updates since `from` that put the cloud's aura on `unit` or renewed it there.
            static uint32 CloudsOn(Recorder const& log, size_t from, Unit const& unit)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                std::string const spell = " spell=" + std::to_string(kCloud) + " ";
                uint32 found = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& payload = packets[i].payload;
                    std::string fields;
                    if (packets[i].opcode != SMSG_AURA_UPDATE || payload.empty() ||
                        !Trace::DecodeAuraUpdate(&payload[0], payload.size(), log.Roles(), fields) ||
                        fields.find(spell) == std::string::npos)
                    {
                        continue;
                    }
                    // the packet opens with the unit's packed guid: a mask byte, then a byte for each bit set
                    uint64 guid = 0;
                    size_t pos = 1;
                    for (uint32 bit = 0; bit < 8; ++bit)
                    {
                        if (((payload[0] >> bit) & 1u) && pos < payload.size())
                        {
                            guid |= uint64(payload[pos++]) << (bit * 8);
                        }
                    }
                    found += guid == unit.GetObjectGuid().GetRawValue() ? 1u : 0u;
                }
                return found;
            }

            static constexpr uint32 kReadMs = 300;
            static constexpr size_t kSteps = 5;

            ObjectGuid m_friend, m_inside, m_outside, m_far;
            std::string m_into, m_heal, m_within, m_out, m_friendly, m_after, m_left;
            size_t m_from = 0;
            uint32 m_clouds = 0;
            int64 m_fight = 0;
            bool m_missing = false;
        };
    }

    namespace
    {
        /**
         * S3067 `rogue-smoke-clouds`: the rogue drops Smoke Bomb 3 yards to one side of a pole, over a human M there;
         * he then steps 3 yards to the other side, where the pole takes M out of his sight (`sight`), and `behind`
         * says whether M still holds 88611. A second rogue then drops his own cloud over M: `clouds` counts M's
         * holders of 88611, `second` whether one is the second rogue's.
         *
         * BUG on the base: `start=yes,sight=blocked,behind=no,clouds=1,second=yes`. OK
         * `start=yes,sight=blocked,behind=yes,clouds=2,second=yes`.
         */
        class RogueSmokeClouds : public RogueProofScenario
        {
        public:
            RogueSmokeClouds() : RogueProofScenario("rogue-smoke-clouds", 3067, "rogueSmokeClouds") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSmokeBomb }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(1200), Wait(1200), Wait(1200), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 76577: 49 fields, fnv 88b56b51
{ 76577, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 88611: 26 fields, fnv 0bc4a503
{ 88611, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 322 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 8 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (mate)
                {
                    mate->learnSpell(kSmokeBomb, false);
                }
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
                float x = 0.0f, y = 0.0f;
                Beside(kGap + 1.0f, x, y);
                Player* under = SpawnPlayer(x, y, Ground(x, y, P0.z), p.Where().Facing(), CLASS_MAGE);
                if (under)
                {
                    under->setFactionForRace(RACE_HUMAN);
                    under->SetLevel(85);
                    under->InitStatsForLevel(true);
                }
                m_under = under ? under->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                Player* mate = sPlayerRegistry.Find(m_mate);
                Player* under = sPlayerRegistry.Find(m_under);
                if (atRead)
                {
                    if (k == 3)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!mate || !under)
                {
                    m_missing = true;
                    return;
                }
                if (k == 0)
                {
                    Stand(st, *p, kGap);
                    ReadyAgain(*p, kSmokeBomb);
                    m_rec.Note("Smoke Bomb: " + RefusalName(int32(Strike(*p, *p, kSmokeBomb))));
                }
                else if (k == 1)
                {
                    m_value = std::string("start=") + Word(HoldsOf(*under, *p));
                    Stand(st, *p, -kGap);
                    bool const seen = p->GetMap()->IsInLineOfSight(
                        under->Where().X(), under->Where().Y(), under->Where().Z() + 2.0f,
                        p->Where().X(), p->Where().Y(), p->Where().Z() + 2.0f, p->GetPhaseMask());
                    m_value += std::string(",sight=") + (seen ? "clear" : "blocked");
                }
                else if (k == 2)
                {
                    m_value += std::string(",behind=") + Word(HoldsOf(*under, *p));
                    Stand(st, *mate, kGap);
                    ReadyAgain(*mate, kSmokeBomb);
                    m_rec.Note("second Smoke Bomb: " + RefusalName(int32(Strike(*mate, *mate, kSmokeBomb))));
                }
                else
                {
                    UnitAuras::SpellAuraHolderBounds const bounds =
                        under->Auras().GetSpellAuraHolderBounds(kCloud);
                    m_value += ",clouds=" + std::to_string(std::distance(bounds.first, bounds.second)) +
                               ",second=" + Word(HoldsOf(*under, *mate));
                    m_rec.Note(m_value);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (m_missing)
                {
                    return "INVALID(a player is missing)";
                }
                bool const ok = m_value == "start=yes,sight=blocked,behind=yes,clouds=2,second=yes";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "the pulse sees from where the bomb fell, and whoever stands in two clouds holds both)";
            }

        private:
            /// The point `along` yards from the pole's axis toward the plain's start point, negative for its far side.
            static void Beside(float along, float& x, float& y)
            {
                float const dx = P0.x - kPoleX;
                float const dy = P0.y - kPoleY;
                float const length = std::sqrt(dx * dx + dy * dy);
                x = kPoleX + along * dx / length;
                y = kPoleY + along * dy / length;
            }

            /// `who` moved to that point.
            void Stand(St& st, Player& who, float along)
            {
                float x = 0.0f, y = 0.0f;
                Beside(along, x, y);
                who.GetMap()->PlayerRelocation(&who, x, y, Ground(x, y, P0.z), who.Where().Facing());
                PlanExploration(st, who);
            }

            static bool HoldsOf(Unit const& unit, Unit const& caster)
            {
                return unit.Auras().GetSpellAuraHolder(kCloud, caster.GetObjectGuid()) != NULL;
            }

            static constexpr float kPoleX = -3112.07f;     ///< the axis of a pole on the plain
            static constexpr float kPoleY = -234.49f;
            static constexpr float kGap = 3.0f;
            static constexpr uint32 kReadMs = 300;

            ObjectGuid m_mate, m_under;
            std::string m_value;
            bool m_missing = false;
        };
    }

    void RegisterRogueSmokeBombScenarios(Runner& r)
    {
        r.Register(new RogueSmokeClouds());
        r.Register(new RogueSmokeBomb());
    }
}
