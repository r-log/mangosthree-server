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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/hooks/AuraHandle.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinBlessedLife.cpp
 * @brief The scenario of Blessed Life (2140): the Holy Power a hit he takes gives, from a class spell of an enemy
 * player as from a white swing, and none from a tick.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2140 puts on him, casts at him or reaches beyond the Holy prints: Blessed
        /// Life's second rank (31829) and the Holy Power it energizes (89023), the enemy mage's Fire Blast (2136), the
        /// Camel's damage over time (Serpent Strike 54593) and the creature absorb (Shield of Bones 91629), as
        /// prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& BlessedLifePrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 31829: 49 fields, fnv f5db370d
{ 31829, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4128 }, { "eff0.EffectTriggerSpell", 89023 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 89023: 49 fields, fnv 4975eda6
{ 89023, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32733: the limiter aura is a server spell (a spell_template row), which the client data lacks, so prints.py writes no
// effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target kind 1 (the caster), as the row's
// columns hold it. The entry is on several lines: reach_check.py compares only a one-line entry.
{ 32733,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 1 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2136: 26 fields, fnv 30ec504c
{ 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54593: 26 fields, fnv 7299980c
{ 54593, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 212 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 35 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91629: 26 fields, fnv a88e95e3
{ 91629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2140 `paladin-blessed-life`: a level 85 human paladin with the Holy path (HolyPath), Blessed Life's second
         * rank (31829: 100 percent, so the proc's own roll is never asked) put on him by call, the Camel three yards
         * ahead and a mage in no group beside him, which is hostile for each cast alone (EnemyCastsAt). Five steps,
         * 9.5 s apart (the aura's own 8 s between two gains, the server's 32733, has run out by each act), each acting
         * at its start with his Holy Power 0 and his health full, and holding him in combat so that the power does not
         * decay:
         *  - 0: the mage's Fire Blast (2136, a Fire spell of its own class that deals damage) at him;
         *  - 1: a white swing of the Camel at him, forced to a plain hit;
         *  - 2: the Camel's Serpent Strike (54593, a damage over time of 8 s with a tick each 2 s), read after its
         *    ticks: a tick is no direct damage;
         *  - 3: the absorb of 91629 on him (100000 points), then the mage's Fire Blast: the hit deals him no damage,
         *    an absorb takes it whole;
         *  - 4: two white swings of the Camel at once: the second falls inside the 8 s of the first one's gain.
         * Each of steps 0 to 3 reads his Holy Power 1.8 s after its act (step 2 after the three ticks), step 4 at its
         * act after each swing.
         *
         * `blessedLife`: `holy power: spell <n>, swing <n>, tick <n>, absorbed <n>, second <n>` (one line), each the
         * Holy Power he holds after the event (`second`: what the second swing of step 4 added to the first's). OK at
         * `holy power: spell 1, swing 1, tick 0, absorbed 1, second 0`: the talent's chance (100) lands for a hit of a
         * class spell as for a swing, for a hit an absorb took whole, never for a tick, and not twice inside 8 s
         * (the spell's own refusal while 32733 stands: the talent adds no cooldown). On a tree without this change the
         * aura's
         * class mask refuses every class spell: `spell 0` and, the same refusal, the absorbed hit (BUG; the swing has
         * no spell and the second hit is refused by 32733 on both). INVALID when the aura is not on him, the mage or
         * the Camel was not staged, or a step did not run.
         */
        class PaladinBlessedLife : public PaladinHolyScenario
        {
        public:
            PaladinBlessedLife() : PaladinHolyScenario("paladin-blessed-life", 2140, "blessedLife") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(HolyPath()); }

            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kBlessedLife, &p);
                m_rec.Note(std::string("Blessed Life (rank 2) on him by call: ") +
                           (Holds(&p, kBlessedLife) ? "held" : "NOT held"));
                m_enemy = ObjectGuid();
                if (Player* enemy = EnemyPlayer(CLASS_MAGE, kEnemyYards, kEnemyDegrees))
                {
                    m_enemy = enemy->GetObjectGuid();
                }
                m_rec.Note(std::string("the mage ") + (m_enemy ? "spawned" : "NOT spawned"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, k == kTickStep ? kTickReadMs : kReadMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BlessedLifePrints(); }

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
                if (atRead)
                {
                    if (k != kSecondStep)
                    {
                        reads["power"] = int64(HolyPower(*p));
                        reads["lost"] = Kept(st, k, "health") - int64(p->GetHealth());
                    }
                    if (k == kTickStep)
                    {
                        reads["ticking"] = Holds(p, kSerpentStrike);
                    }
                    if (k == kAbsorbStep)
                    {
                        reads["shieldAfter"] = ShieldLeft(*p);
                        p->Auras().RemoveAurasDueToSpell(kAbsorbSpell);
                    }
                    DropForced();
                    return;
                }
                Player* enemy = sPlayerRegistry.Find(m_enemy);
                reads["enemy"] = enemy ? 1 : 0;
                reads["held"] = Holds(p, kBlessedLife);
                if (!enemy)
                {
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kAbsorbSpell);
                p->SetHealth(p->GetMaxHealth());
                reads["health"] = int64(p->GetHealth());
                SetHolyPower(*p, 0);
                HoldInCombat(*p, *camel);
                NoArmor(*p);
                DropForced();
                switch (k)
                {
                    case kSpellStep:
                        EnemyCastsAt(*enemy, *p, kFireBlast);
                        break;
                    case kSwingStep:
                        CamelSwings(*camel, *p);
                        break;
                    case kTickStep:
                        EnemyCastsAt(*camel, *p, kSerpentStrike);
                        break;
                    case kAbsorbStep:
                        p->CastSpell(p, kAbsorbSpell, true);
                        reads["absorb"] = Holds(p, kAbsorbSpell);
                        reads["shield"] = ShieldLeft(*p);
                        EnemyCastsAt(*enemy, *p, kFireBlast);
                        break;
                    case kSecondStep:
                    {
                        CamelSwings(*camel, *p);
                        int64 const first = int64(HolyPower(*p));
                        reads["first"] = first;
                        CamelSwings(*camel, *p);
                        reads["power"] = int64(HolyPower(*p)) - first;
                        break;
                    }
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": " + StepWord(k) + ", his Holy Power right after: " +
                           U(HolyPower(*p)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "INVALID(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "enemy") != 1 || Kept(st, k, "held") != 1)
                    {
                        return "INVALID(the mage was not staged or Blessed Life was not on him at step " + U(k + 1) + ")";
                    }
                }
                if (Kept(st, kAbsorbStep, "absorb") != 1)
                {
                    return "INVALID(the absorb of 91629 did not stand on him)";
                }
                // each event must have happened as staged, or its Holy Power says nothing
                if (Kept(st, kSpellStep, "lost") <= 0 || Kept(st, kSwingStep, "lost") <= 0)
                {
                    return "INVALID(the mage's bolt or the Camel's swing took no health off him)";
                }
                if (Kept(st, kTickStep, "ticking") != 1 || Kept(st, kTickStep, "lost") <= 0)
                {
                    return "INVALID(Serpent Strike did not stand on him or did not tick: no health lost over its step)";
                }
                if (Kept(st, kAbsorbStep, "lost") != 0 || Kept(st, kAbsorbStep, "shieldAfter") >= Kept(st, kAbsorbStep, "shield"))
                {
                    return "INVALID(the bolt of the absorb step did not land on the shield: his health moved or the "
                           "shield held its points)";
                }
                if (Kept(st, kSecondStep, "first") != 1)
                {
                    return "INVALID(the first swing of the last step did not give the Holy Power it is judged by)";
                }
                int64 const spell = Kept(st, kSpellStep, "power");
                int64 const swing = Kept(st, kSwingStep, "power");
                int64 const tick = Kept(st, kTickStep, "power");
                int64 const absorbed = Kept(st, kAbsorbStep, "power");
                int64 const second = Kept(st, kSecondStep, "power");
                std::string const value = "holy power: spell " + std::to_string(spell) + ", swing " +
                                          std::to_string(swing) + ", tick " + std::to_string(tick) + ", absorbed " +
                                          std::to_string(absorbed) + ", second " + std::to_string(second);
                bool const ok = spell == 1 && swing == 1 && tick == 0 && absorbed == 1 && second == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a hit he takes gives one Holy Power at the second rank's 100 percent, from a class spell of an "
                       "enemy as from a white swing and from a hit an absorb took whole, a tick gives none, and a "
                       "second hit inside the 8 s of the first gain gives none)";
            }

        private:
            /// What step `k` does, for its note.
            static char const* StepWord(uint32 k)
            {
                switch (k)
                {
                    case kSpellStep:    return "the mage's Fire Blast at him";
                    case kSwingStep:    return "a white swing of the Camel";
                    case kTickStep:     return "the Camel's Serpent Strike";
                    case kAbsorbStep:   return "the absorb, then the mage's Fire Blast";
                    default:            return "two white swings of the Camel";
                }
            }

            /// The points the absorb of 91629 on `p` has left; 0 when it does not stand.
            static int64 ShieldLeft(Player& p)
            {
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kAbsorbSpell);
                return holder ? int64(AuraHandle(*holder).Amount(EFFECT_INDEX_0)) : 0;
            }

            /// A white swing of `camel` at `p` that lands as a plain hit of a known size.
            static void CamelSwings(Creature& camel, Player& p)
            {
                CamelDamage(camel, kSwingDamage);
                NoArmor(p);
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
                DropForced();
            }

            ObjectGuid m_enemy;

            static constexpr uint32 kBlessedLife = 31829;
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kSerpentStrike = 54593;
            static constexpr uint32 kAbsorbSpell = kAbsorbOnCamelSpell;
            static constexpr uint32 kSwingDamage = 2000;
            static constexpr float kEnemyYards = 6.0f;
            static constexpr float kEnemyDegrees = 90.0f;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kSpellStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kTickStep = 2;
            static constexpr uint32 kAbsorbStep = 3;
            static constexpr uint32 kSecondStep = 4;
            /// Past the 8 s of 32733, which the gain before each act started.
            static constexpr uint32 kStepMs = 9500;
            static constexpr uint32 kReadMs = 1800;
            /// The damage over time's three ticks (2 s apart) and a margin.
            static constexpr uint32 kTickReadMs = 7000;
        };
    }

    void RegisterPaladinBlessedLifeScenarios(Runner& r)
    {
        r.Register(new PaladinBlessedLife());
    }
}
