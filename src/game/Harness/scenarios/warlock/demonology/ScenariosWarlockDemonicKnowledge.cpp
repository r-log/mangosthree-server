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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonicKnowledge.cpp
 * @brief Demonic Knowledge's scenario, order 1501: the Demonology passive's +15 percent to Fire and Shadow damage.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1501 `warlock-demonic-knowledge`: Demonic Knowledge (84740: a passive of the Demonology skill line,
         * MOD_DAMAGE_PERCENT_DONE of 15 on the school mask 36, Fire and Shadow; `spell_info.py 84740`), learned by call (the stage
         * holds no passive), by a level 85 human warlock (3000 spell power, Precision, no crit, no talent) who casts Corruption
         * (172) at the Camel six yards ahead twice. His mana is set to its maximum and the Camel's health to its maximum before
         * each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the plain read (the done step of Shadow Bolt 686, of Incinerate 29722 and of Frostbolt 116, the control,
         *     each for 1000: `UnitCombat::SpellDamageBonusDone`, the call the damage path makes), then Corruption; 4 s, which holds its
         *     first tick (3 s);
         *  2. at 4.3 s: the Corruption taken off the Camel, Demonic Knowledge learned, the read again, Corruption again; 4 s;
         *  3. at 8.3 s: the step marks the end.
         *
         * `demonicknowledge`: `demonicknowledge=done=<686 with it>/<29722 with it>/<116 with it>,plain=<686>/<29722>/<116>,tick=<first>/
         * <second>,ratio=<the second over the first, in thousandths>`, with `doneratio=<with over plain of 686>/<of 29722>/<of 116>`
         * between the plain and the tick. OK at `doneratio=1150/1150/1000` (the first two within 1 of it) and a tick ratio of
         * 1146 to 1154 (issue #932, To prove 2, "Demonic Knowledge (+15 percent Fire and Shadow)"): the passive multiplies the Shadow
         * and the Fire spells and the periodic Shadow tick and leaves Frost alone; the ratio's band is the rounding of two whole
         * ticks. The done reads are judged as ratios, never as absolutes, because the player's done includes his 3000 spell power
         * times the spell's coefficient before the percent mods (`UnitCombatBonus.cpp`): about 3751/2617/3829 with it,
         * 3262/2617/3829 plain. Units: the done step for 1000 points (printed raw), the done ratios and the tick ratio in
         * thousandths, the tick in points of damage. A step that holds no
         * single tick or a cast the handler refused is a BUG. The master reads the same passive: the line is the same on both trees.
         */
        class WarlockDemonicKnowledge : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonicKnowledge() : WarlockSpecProofScenario("warlock-demonic-knowledge", 1501, "demonicknowledge") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84740: 26 fields, fnv d34ef956
{ 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// The done step of `spell` for 1000 points at the Camel: UnitCombat::SpellDamageBonusDone.
            static int64 DoneOf(Player* p, Creature* camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(p->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                if (k == kWith)
                {
                    camel->Auras().RemoveAurasDueToSpell(kCorruption);
                    p->learnSpell(kDemonicKnowledge, false);
                    m_rec.Note("Corruption taken off the Camel; Demonic Knowledge (" + U(kDemonicKnowledge) + ") learned by call: " +
                               (p->HasSpell(kDemonicKnowledge) ? "known" : "unknown") + ", its aura on him: " + HolderOf(p, kDemonicKnowledge));
                }
                reads["bolt"] = DoneOf(p, camel, kShadowBolt);
                reads["incinerate"] = DoneOf(p, camel, kIncinerate);
                reads["frostbolt"] = DoneOf(p, camel, kFrostbolt);
                m_rec.Note("the done step for 1000: Shadow Bolt " + std::to_string(reads["bolt"]) + ", Incinerate " + std::to_string(reads["incinerate"]) + ", Frostbolt " +
                           std::to_string(reads["frostbolt"]));
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kCorruption, camel, k);
                m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<uint32> const plain = TickAmounts(kPlain, kCorruption);
                std::vector<uint32> const with = TickAmounts(kWith, kCorruption);
                int64 const first = plain.empty() ? 0 : int64(plain[0]);
                int64 const second = with.empty() ? 0 : int64(with[0]);
                int64 const ratio = Permille(second, first);
                int64 const boltRatio = Permille(Kept(st, kWith, "bolt"), Kept(st, kPlain, "bolt"));
                int64 const incinerateRatio = Permille(Kept(st, kWith, "incinerate"), Kept(st, kPlain, "incinerate"));
                int64 const frostRatio = Permille(Kept(st, kWith, "frostbolt"), Kept(st, kPlain, "frostbolt"));
                bool const ok = Kept(st, kPlain, "cast") == int64(kCorruption) && Kept(st, kWith, "cast") == int64(kCorruption) &&
                                plain.size() == 1 && with.size() == 1 && first > 0 && ratio >= 1146 && ratio <= 1154 &&
                                Kept(st, kPlain, "bolt") > 0 && Kept(st, kPlain, "incinerate") > 0 && Kept(st, kPlain, "frostbolt") > 0 &&
                                boltRatio >= 1149 && boltRatio <= 1151 && incinerateRatio >= 1149 && incinerateRatio <= 1151 && frostRatio == 1000;
                std::string const value = "demonicknowledge=done=" + std::to_string(Kept(st, kWith, "bolt")) + "/" + std::to_string(Kept(st, kWith, "incinerate")) + "/" +
                                          std::to_string(Kept(st, kWith, "frostbolt")) + ",plain=" + std::to_string(Kept(st, kPlain, "bolt")) + "/" +
                                          std::to_string(Kept(st, kPlain, "incinerate")) + "/" + std::to_string(Kept(st, kPlain, "frostbolt")) +
                                          ",doneratio=" + std::to_string(boltRatio) + "/" + std::to_string(incinerateRatio) + "/" + std::to_string(frostRatio) +
                                          ",tick=" + std::to_string(first) + "/" + std::to_string(second) + ",ratio=" + std::to_string(ratio);
                std::string const detail =
                    "Demonic Knowledge (" + U(kDemonicKnowledge) + ") adds 15 percent to Shadow Bolt, Incinerate and Corruption's tick and nothing to Frost";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kFrostbolt = 116;           ///< the control: a Frost spell
            static constexpr uint32 kDemonicKnowledge = 84740;  ///< Demonology passive: +15 percent Fire and Shadow damage done
            static constexpr uint32 kRunMs = 4000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPlain = 0;
            static constexpr uint32 kWith = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockDemonicKnowledgeScenarios(Runner& r)
    {
        r.Register(new WarlockDemonicKnowledge());
    }
}
