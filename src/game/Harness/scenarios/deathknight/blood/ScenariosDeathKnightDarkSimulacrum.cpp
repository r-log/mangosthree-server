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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDarkSimulacrum.cpp
 * @brief The scenario of Dark Simulacrum (2278): the ward on an enemy, the spell it copies and the knight's cast of it.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& DarkSimulacrumPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 77606: 26 fields, fnv 49f88bfc
{ 77606, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77616: 26 fields, fnv f432bfcd
{ 77616, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 11958: 26 fields, fnv 1b2f1172
{ 11958, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2278 `deathknight-dark-simulacrum`: a level 85 human death knight who knows Dark Simulacrum (77606), a Camel
         * three yards ahead and a second player, a mage made hostile.
         * Steps:
         *  1. Dark Simulacrum on the mage, triggered; then the mage casts Cold Snap (11958, no mana cost): whether his
         *     ward is still held;
         *  2. the mage casts Frostbolt (116) at the Camel: the amount of the copy buff 77616 on the knight;
         *  3. the knight casts Dark Simulacrum at the Camel as his client sends it (CMSG_CAST_SPELL): the spell that
         *     went out and whether 77616 is left.
         *
         * `free=<held|gone>,copy=<77616's amount, -1 for none>,cast=<spell>,left=<yes|no>`. OK at
         * `free=held,copy=116,cast=116,left=no`; on master `free=held,copy=-1,cast=77606,left=no`.
         */
        class DeathKnightDarkSimulacrum : public DeathKnightProofScenario
        {
        public:
            DeathKnightDarkSimulacrum()
                : DeathKnightProofScenario("deathknight-dark-simulacrum", 2278, "darkSimulacrum") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWard }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kMarkMs), WaitRead(kCastMs, kReadMs), WaitRead(kCastMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DarkSimulacrumPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mage = m_mage.IsEmpty() ? NULL : FindSpawned(m_mage);
                if (k == kMark && !atRead)
                {
                    mage = SpawnMage();
                    if (!mage)
                    {
                        return;
                    }
                    p->CastSpell(mage, kWard, true);
                    reads["marked"] = mage->Auras().GetSpellAuraHolder(kWard, p->GetObjectGuid()) ? 1 : 0;
                    mage->CastSpell(mage, kColdSnap, false);
                    reads["freeCast"] =
                        mage->Casting().GetSpellCooldownMgr().HasSpellCooldown(kColdSnap, time(NULL)) ? 1 : 0;
                }
                else if (k == kMark)
                {
                    reads["held"] = mage && mage->Auras().GetSpellAuraHolder(kWard, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note(std::string("after the mage's free spell the ward is ") +
                               (reads["held"] ? "held" : "gone"));
                }
                else if (k == kBolt && !atRead)
                {
                    if (!mage)
                    {
                        return;
                    }
                    DropForced();
                    Force(*mage, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    mage->SetPower(POWER_MANA, mage->GetMaxPower(POWER_MANA));
                    mage->SetInFront(camel);
                    reads["casting"] = EnemyStartsCast(*mage, *camel, kFrostbolt) ? 1 : 0;
                }
                else if (k == kBolt)
                {
                    reads["copy"] = AmountOf(*p, kCopy, EFFECT_INDEX_0);
                    if (mage)
                    {
                        EnemyCastDone(*mage);
                    }
                    DropForced();
                    m_rec.Note("the copy buff's amount after the mage's Frostbolt: " + std::to_string(reads["copy"]));
                }
                else if (k == kCopyCast && !atRead)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    ReadyAgain(*p, kWard);
                    SetRunicPower(*p, 1000);
                    p->SetInFront(camel);
                    m_from = m_rec.Packets().size();
                    CastAsClient(p, kWard, camel, uint8(k + 1));
                    p->Combat().AttackStop();
                }
                else if (k == kCopyCast)
                {
                    reads["cast"] = CastsSince(m_rec, m_from, *p, kFrostbolt) ? int64(kFrostbolt)
                        : (CastsSince(m_rec, m_from, *p, kWard) ? int64(kWard) : 0);
                    reads["left"] = Holds(p, kCopy);
                    DropForced();
                    m_rec.Note("the knight's cast of his ward went out as " + std::to_string(reads["cast"]));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, kMark, "marked") != 1 || Kept(st, kMark, "freeCast") != 1 ||
                    Kept(st, kBolt, "casting") != 1)
                {
                    return "INVALID(the ward was not put on the mage, or one of his casts did not start)";
                }
                std::string const value =
                    std::string("free=") + (Kept(st, kMark, "held") == 1 ? "held" : "gone") + ",copy=" +
                    std::to_string(Kept(st, kBolt, "copy")) + ",cast=" + std::to_string(Kept(st, kCopyCast, "cast")) +
                    ",left=" + Word(Kept(st, kCopyCast, "left") == 1);
                bool const ok = value == "free=held,copy=116,cast=116,left=no";
                std::string const detail = "a spell without a mana cost keeps the ward, the mage's Frostbolt "
                                           "is copied, "
                                           "the knight's cast of the ward is that Frostbolt and uses the copy up";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWard = 77606;
            static constexpr uint32 kCopy = 77616;
            static constexpr uint32 kColdSnap = 11958;
            static constexpr uint32 kFrostbolt = 116;
            static constexpr uint32 kMarkMs = 600;
            static constexpr uint32 kCastMs = 3500;
            static constexpr uint32 kReadMs = 3000;

            static constexpr uint32 kMark = 0;
            static constexpr uint32 kBolt = 1;
            static constexpr uint32 kCopyCast = 2;
            static constexpr size_t kSteps = kCopyCast + 1;

            /// A mage of level 85 a few yards to the knight's side, hostile to him, who knows Frostbolt and Cold Snap;
            /// NULL when the spawn failed.
            Player* SpawnMage()
            {
                float const x = P0.x;
                float const y = P0.y + kFriendSide;
                Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                if (mage)
                {
                    mage->SetLevel(85);
                    mage->InitStatsForLevel(true);
                    mage->learnSpell(kFrostbolt, false);
                    mage->learnSpell(kColdSnap, false);
                    mage->setFaction(kHostileCasterFaction);
                    m_mage = mage->GetObjectGuid();
                }
                return mage;
            }

            /// The spawned player of `guid`; NULL when it is not one of the scenario's.
            Player* FindSpawned(ObjectGuid const& guid)
            {
                for (OwnedPlayer const& spawned : SpawnedPlayers())
                {
                    if (spawned.guid == guid)
                    {
                        return spawned.player;
                    }
                }
                return NULL;
            }

            ObjectGuid m_mage;                              ///< the hostile mage, by guid
            size_t m_from = 0;                              ///< the packets before the knight's cast
        };
    }

    void RegisterDeathKnightDarkSimulacrumScenarios(Runner& r)
    {
        r.Register(new DeathKnightDarkSimulacrum());
    }
}
