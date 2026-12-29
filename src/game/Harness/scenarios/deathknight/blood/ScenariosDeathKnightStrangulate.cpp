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
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightStrangulate.cpp
 * @brief The scenario of Strangulate (2277): the interrupt of a casting creature and the time its glyph adds.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& StrangulatePrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 47476: 49 fields, fnv 2b135e1c
{ 47476, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 9 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 32747: 26 fields, fnv ea673d74
{ 32747, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58618: 26 fields, fnv 9d5ffc9b
{ 58618, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 116: 72 fields, fnv e7ba11a7
{ 116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectBonusCoefficient", 1064396915 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2277 `deathknight-strangulate`: a level 85 human death knight with no talents and three Camels ahead of him.
         * Each step casts Strangulate (47476), triggered, with its magic rolls landed, at a unit of its own:
         *  1. a Camel casting Spark (32110, Nature), no glyph: whether its Nature school is locked right after (the
         *     interrupt 32747 sends no packet; its lock is what a creature keeps of it) and the silence's duration;
         *  2. Glyph of Strangulate (58618) put on him, a second Camel casting Spark: the silence's duration;
         *  3. a second player (a mage, his enemy by free-for-all PvP) casting Frostbolt (116): whether Frostbolt is on
         *     cooldown (the interrupt would lock its school on a player) and the silence's duration;
         *  4. a third Camel casting nothing: the silence's duration.
         *
         * `creature=<interrupted>/<ms>,glyph=<ms>,player=<interrupted>/<ms>,idle=<ms>`. OK at
         * `creature=yes/5000,glyph=7000,player=no/7000,idle=5000`; on master `creature=no/5000,glyph=5000,
         * player=no/5000,idle=5000`.
         */
        class DeathKnightStrangulate : public DeathKnightProofScenario
        {
        public:
            DeathKnightStrangulate() : DeathKnightProofScenario("deathknight-strangulate", 2277, "strangulate") {}

        protected:
            uint32 TargetCount() const override { return kCamels; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return StrangulatePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || st.targets.size() != kCamels)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kPlayer)
                {
                    Creature* aim = Get(st.targets[kIdleCamel]);
                    Player* mage = SpawnMage();
                    if (!aim || !mage)
                    {
                        return;
                    }
                    mage->SetInFront(aim);
                    reads["casting"] = EnemyStartsCast(*mage, *aim, kFrostbolt) ? 1 : 0;
                    // two players are friends by any faction: free-for-all PvP on both makes them enemies
                    p->SetFFAPvP(true);
                    mage->SetFFAPvP(true);
                    reads["ms"] = Strangle(*p, *mage);
                    p->SetFFAPvP(false);
                    reads["interrupted"] =
                        mage->Casting().GetSpellCooldownMgr().HasSpellCooldown(kFrostbolt, WorldClock::NowUnixMs()) ? 1 : 0;
                    EnemyCastDone(*mage);
                }
                else
                {
                    Creature* camel = Get(st.targets[k == kIdle ? kIdleCamel : k]);
                    if (!camel)
                    {
                        return;
                    }
                    if (k == kGlyph)
                    {
                        PutAura(p, kGlyphOfStrangulate, p);
                    }
                    reads["casting"] = k == kIdle ? 0 : (EnemyStartsCast(*camel, *p, kSpark) ? 1 : 0);
                    reads["ms"] = Strangle(*p, *camel);
                    reads["interrupted"] = camel->IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                    EnemyCastDone(*camel);
                }
                m_rec.Note("his Strangulate: casting before " + std::to_string(reads["casting"]) + ", interrupted " +
                           std::to_string(reads["interrupted"]) + ", silenced for " + std::to_string(reads["ms"]) +
                           " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, kPlain, "casting") != 1 || Kept(st, kGlyph, "casting") != 1 ||
                    Kept(st, kPlayer, "casting") != 1)
                {
                    return "INVALID(a unit did not start its cast)";
                }
                std::string const value =
                    std::string("creature=") + Word(Kept(st, kPlain, "interrupted") == 1) + "/" +
                    std::to_string(Kept(st, kPlain, "ms")) + ",glyph=" + std::to_string(Kept(st, kGlyph, "ms")) +
                    ",player=" + Word(Kept(st, kPlayer, "interrupted") == 1) + "/" +
                    std::to_string(Kept(st, kPlayer, "ms")) + ",idle=" + std::to_string(Kept(st, kIdle, "ms"));
                bool const ok = value == "creature=yes/5000,glyph=7000,player=no/7000,idle=5000";
                std::string const detail = "a casting creature is interrupted, the glyph adds 2 s to the silence of "
                                           "a target that casts, a player is not interrupted";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStrangulate = 47476;
            static constexpr uint32 kGlyphOfStrangulate = 58618;
            static constexpr uint32 kSpark = 32110;
            static constexpr uint32 kFrostbolt = 116;
            static constexpr uint32 kStepMs = 900;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kIdleCamel = 2;

            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kGlyph = 1;
            static constexpr uint32 kPlayer = 2;
            static constexpr uint32 kIdle = 3;
            static constexpr size_t kSteps = kIdle + 1;

            /// A mage of level 85 a few yards to his side who knows Frostbolt, with full mana; NULL when the spawn
            /// failed.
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
                    mage->SetPower(POWER_MANA, mage->GetMaxPower(POWER_MANA));
                }
                return mage;
            }

            /// His Strangulate at `victim`, triggered and off cooldown, its magic rolls landed; the silence's
            /// whole duration in ms, -1 for none.
            int64 Strangle(Player& p, Unit& victim)
            {
                ReadyCast(p, kStrangulate);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                p.CastSpell(&victim, kStrangulate, true);
                DropForced();
                SpellAuraHolder const* silence = victim.Auras().GetSpellAuraHolder(kStrangulate, p.GetObjectGuid());
                return silence ? int64(silence->GetAuraMaxDuration()) : -1;
            }
        };
    }

    void RegisterDeathKnightStrangulateScenarios(Runner& r)
    {
        r.Register(new DeathKnightStrangulate());
    }
}
