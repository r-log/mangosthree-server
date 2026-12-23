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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorEnrageState.cpp
 * @brief The scenario of the Enrage state (1920): it stays while any Enrage effect stands, and each Enrage sets it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the scenario puts on him, casts or reads besides the Fury path's (FuryPathPrints,
        /// which holds Death Wish, 12292): Berserker Rage (18499), the Enrage buff (14202), Unholy Frenzy (49016) and
        /// Enraged Regeneration (55694), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& EnrageStatePrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49016: 49 fields, fnv 7bb3eb11
{ 49016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 89 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1920 `warrior-enrage-state`: a level 85 human warrior in Battle Stance with maximum health 150000, staged as
         * a Fury warrior (FuryPath()), Enraged Regeneration (55694) in his kit, a Camel three yards ahead, held in
         * combat. Every Enrage is put on him by call (EnrageBy: a triggered self-cast, its cooldown taken off first;
         * Unholy Frenzy, a death knight's spell, as the Camel's aura) and the Enrage state (AURA_STATE_ENRAGE) is read
         * in the same act, since the holder's apply sets it:
         *  1. each of Death Wish (12292), Berserker Rage (18499), the Enrage talent's buff (14202) and Unholy Frenzy
         *     (49016) alone, with every other of the four taken off first: the state is clear before, set after the
         *     Enrage is on him, and clear again once that Enrage is taken off (the last one that ends clears it);
         *  2. Death Wish and Berserker Rage together, then the clock 10500 ms on: Berserker Rage (10000 ms) is gone and
         *     Death Wish (30000 ms) stands. The state is read, and Enraged Regeneration (55694, which needs the state:
         *     its caster aura state is 17) is cast with his health at 50000 and rage 50, as the client casts it;
         *  3. Death Wish taken off by call 2.5 s into the heal: the state goes (no Enrage is left), and Enraged
         *     Regeneration goes on healing (the engine's state removal ends no aura that needs it: the continuing
         *     auras of UnitAuras::ModifyAuraState are kept for the Enrage state), its periodic heal read in the steps
         *     windows.
         * The client data: Enraged Regeneration 55694 holds caster aura state 17, 10000 ms, a periodic heal (aura 20)
         * of 3 percent a second.
         *
         * `enrageState`: `alone=<the state with each Enrage on him>,gone=<the state clear after each was taken off>,
         * after10s=<the state>/<Death Wish held>/<Berserker Rage held>,regen=<lands, or the refusal's number>,
         * afterWish=<the state>/<Enraged Regeneration held at the read>/<its heal ticks came, yes or no>`. OK at
         * `alone=1/1/1/1,gone=1/1/1/1,after10s=1/1/0,regen=lands,afterWish=0/1/yes` (head). Master clears the state
         * when Berserker Rage ends under a standing Death Wish (the first Enrage to end switches it off whatever else
         * holds the dispel type) and refuses the cast with SPELL_FAILED_CASTER_AURASTATE: `after10s=0/1/0,regen=23,
         * afterWish=0/0/no` (BUG; the other parts read the same on both trees).
         */
        class WarriorEnrageState : public WarriorEnrageScenario
        {
        public:
            WarriorEnrageState() : WarriorEnrageScenario("warrior-enrage-state", 1920, "enrageState") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kEnragedRegeneration }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                StageMaxHealth(p, kEnrageHealth);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                steps[kAlone] = Wait(kShortMs);
                steps[kBoth] = Wait(kBothMs);
                steps[kRegen] = Wait(kStepMs);
                steps[kEnd] = Wait(kEndMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return EnrageStatePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kEnd)
                    {
                        reads["regenAtRead"] = Holds(p, kEnragedRegeneration);
                        m_rec.Note("at the read: Enraged Regeneration " + HolderOf(p, kEnragedRegeneration) + ", his health " + U(p->GetHealth()));
                    }
                    return;
                }
                switch (k)
                {
                    case kStage:
                        HoldInCombat(*p, *camel);
                        reads["state"] = Enraged(*p) ? 1 : 0;
                        m_rec.Note(std::string("his Enrage state at the start: ") + (reads["state"] ? "set" : "clear") + "; his maximum health " + U(p->GetMaxHealth()));
                        break;
                    case kAlone:
                        ReadAlone(*p, *camel, reads);
                        break;
                    case kBoth:
                        HoldInCombat(*p, *camel);
                        reads["dwSet"] = EnrageBy(*p, kDeathWish) ? 1 : 0;
                        reads["brSet"] = EnrageBy(*p, kBerserkerRage) ? 1 : 0;
                        reads["dwHeld"] = Holds(p, kDeathWish);
                        reads["brHeld"] = Holds(p, kBerserkerRage);
                        reads["brMs"] = HolderMsOf(p, kBerserkerRage);
                        m_rec.Note("Death Wish by call: the state " + std::string(reads["dwSet"] ? "set" : "clear") + "; Berserker Rage by call: " +
                                   (reads["brSet"] ? "set" : "clear") + ", " + std::to_string(reads["brMs"]) + " ms");
                        break;
                    case kRegen:
                        ReadRegen(*p, *camel, k, reads);
                        break;
                    default:
                        // Death Wish, the one Enrage left, taken off: the state goes, the heal goes on
                        p->Auras().RemoveAurasDueToSpell(kDeathWish);
                        reads["state"] = Enraged(*p) ? 1 : 0;
                        reads["regen"] = Holds(p, kEnragedRegeneration);
                        m_rec.Note(std::string("Death Wish taken off by call: the state ") + (reads["state"] ? "still set" : "gone") + ", Enraged Regeneration " +
                                   HolderOf(p, kEnragedRegeneration));
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string alone;
                std::string gone;
                bool clear = true;
                for (size_t i = 0; i < kEnrages; ++i)
                {
                    std::string const n = std::to_string(i);
                    alone += (i ? "/" : "") + std::to_string(Kept(st, kAlone, ("set" + n).c_str()));
                    gone += (i ? "/" : "") + std::to_string(Kept(st, kAlone, ("gone" + n).c_str()));
                    clear = clear && Kept(st, kAlone, ("clear" + n).c_str()) == 1;
                }
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                std::string const after = read(kRegen, "state") + "/" + read(kRegen, "dw") + "/" + read(kRegen, "br");
                int32 const refusal = CastFailedResult(kRegen, kEnragedRegeneration);
                std::string const regen = EndWord(refusal, Kept(st, kRegen, "regen") == 1);
                std::vector<PeriodicTickRead> const ticks = PeriodicTicksOf(kEnd, kEnragedRegeneration);
                std::string const wish = read(kEnd, "state") + "/" + read(kEnd, "regenAtRead") + "/" + (ticks.size() >= kMinTicks ? "yes" : "no");
                std::string const value = "alone=" + alone + ",gone=" + gone + ",after10s=" + after + ",regen=" + regen + ",afterWish=" + wish;
                bool const staged = clear && Kept(st, kStage, "state") == 0 && Kept(st, kBoth, "dwSet") == 1 && Kept(st, kBoth, "brSet") == 1 &&
                                    Kept(st, kBoth, "brMs") == 10000 && Kept(st, kRegen, "dw") == 1 && Kept(st, kRegen, "br") == 0;
                if (!staged)
                {
                    return "INVALID(the state was not clear before each Enrage, Death Wish or Berserker Rage did not land by call, or Berserker Rage was "
                           "not gone and Death Wish standing when Enraged Regeneration was cast: " + value + ")";
                }
                bool const ok = alone == "1/1/1/1" && gone == "1/1/1/1" && after == "1/1/0" && regen == "lands" && wish == "0/1/yes";
                std::string const detail =
                    "each Enrage sets the state and the last one to end clears it; with Death Wish standing after Berserker Rage's 10 s the "
                    "state stays and Enraged Regeneration (caster aura state 17) can be cast, and it heals on after the state goes; master "
                    "clears the state when the first Enrage ends and refuses the cast with 23 (SPELL_FAILED_CASTER_AURASTATE)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kAlone, kBoth, kRegen, kEnd,
                kSteps
            };

            static constexpr size_t kEnrages = 4;               ///< the Enrages of the first act
            static constexpr uint32 kBothMs = 10500;            ///< Berserker Rage's 10000 ms and a margin
            static constexpr uint32 kEndMs = 3500;              ///< three ticks of Enraged Regeneration after the act
            /// His health when Enraged Regeneration is cast: it heals.
            static constexpr uint32 kHurtHealth = 50000;
            /// Ticks that show the heal went on after the state went.
            static constexpr size_t kMinTicks = 2;

            /// Each of the four Enrages alone: the other three taken off first, the state read clear, then the Enrage
            /// put on by call and the state read, then the Enrage taken off and the state read again. Unholy Frenzy,
            /// a death knight's spell, is put on him as the Camel's aura (the way another class's enrage reaches him);
            /// the other three are cast by him at himself (EnrageBy).
            void ReadAlone(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                static uint32 const enrages[kEnrages] = { kDeathWish, kBerserkerRage, kEnrageBuff, kUnholyFrenzy };
                for (size_t i = 0; i < kEnrages; ++i)
                {
                    for (uint32 spell : enrages)
                    {
                        p.Auras().RemoveAurasDueToSpell(spell);
                    }
                    std::string const n = std::to_string(i);
                    reads["clear" + n] = Enraged(p) ? 0 : 1;
                    bool state = false;
                    if (enrages[i] == kUnholyFrenzy)
                    {
                        PutAura(&p, kUnholyFrenzy, &camel);
                        state = Enraged(p);
                    }
                    else
                    {
                        state = EnrageBy(p, enrages[i]);
                    }
                    reads["set" + n] = state && Holds(&p, enrages[i]) ? 1 : 0;
                    p.Auras().RemoveAurasDueToSpell(enrages[i]);
                    reads["gone" + n] = Enraged(p) ? 0 : 1;
                    m_rec.Note("alone: " + U(enrages[i]) + " by call, the state " + (reads["set" + n] ? "set" : "clear") + "; taken off, the state " +
                               (reads["gone" + n] ? "clear" : "still set"));
                }
            }

            /// Enraged Regeneration cast as the client casts it, with the state read first: held in combat, its
            /// cooldown and the global cooldown off, rage 50, his health at 50000 so that every tick heals.
            void ReadRegen(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["state"] = Enraged(p) ? 1 : 0;
                reads["dw"] = Holds(&p, kDeathWish);
                reads["br"] = Holds(&p, kBerserkerRage);
                HoldInCombat(p, camel);
                ReadyAgain(p, kEnragedRegeneration);
                SetRage(p, kRegenRage);
                p.SetHealth(kHurtHealth);
                CastAsHandler(&p, kEnragedRegeneration, &p, uint8(k + 1));
                reads["regen"] = Holds(&p, kEnragedRegeneration);
                m_rec.Note(std::string("after Berserker Rage's 10 s: the state ") + (reads["state"] ? "set" : "clear") + ", Death Wish " +
                           HolderOf(&p, kDeathWish) + ", Berserker Rage " + HolderOf(&p, kBerserkerRage) + "; Enraged Regeneration cast: " +
                           HolderOf(&p, kEnragedRegeneration));
            }
        };
    }

    void RegisterWarriorEnrageStateScenarios(Runner& r)
    {
        r.Register(new WarriorEnrageState());
    }
}
