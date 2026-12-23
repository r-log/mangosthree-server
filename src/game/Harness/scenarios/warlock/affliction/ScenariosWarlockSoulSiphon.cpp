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
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulSiphon.cpp
 * @brief Soul Siphon's scenario: its second rank (17805) raising a Drain Life by the warlock's own effects on the
 * target. Order 1337.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1337 `warlock-soul-siphon`: Soul Siphon rank 2 (17805: 6% more for each of his Affliction effects on the target,
         * up to 18%) and Drain Life (689) cast at a Camel that holds some of his effects, put on it by call (PutAura, the
         * effect's holder with its caster, no cast): the first tick of each Drain Life compared with the first tick of the one
         * at the clean Camel. The channel's done step is taken once, when its aura is applied, so every tick of one drain is the
         * same amount. Camel A is the target of the first four, B, a clean Camel to its side, of the fifth, and C, to the other
         * side, is another caster. Steps, each a wait whose act is named, where the Camel's health is set to its maximum, his
         * holders on the Camels taken off, the step's effects put on and Drain Life cast at the step's Camel; each step lasts
         * 4 s, a channel of 3 s with a tick every second:
         *  1. at 0.3 s: none, Drain Life at A;
         *  2. at 4.3 s: his Corruption (172) and Unstable Affliction (30108) on A;
         *  3. at 8.3 s: his Corruption, Unstable Affliction, Bane of Agony (980) and Curse of Exhaustion (18223) on A, four
         *     effects, one beyond the cap (Haunt, a fifth kind of the list, raises the drain's damage taken by 20% itself
         *     and is a unit test's);
         *  4. at 12.3 s: his Corruption on A and Curse of Weakness (702) of Camel C: another caster's effect beside his own;
         *  5. at 16.3 s: his Fear (5782) on B, which stands in place with Glyph of Fear (56244) put on him by call, Drain Life
         *     at B;
         *  6. at 20.3 s: nothing done; the step marks the end.
         *
         * `soulsiphon=clean=<the first tick at the clean Camel>,own2=<the ratio to it, in hundredths>,own4=<ratio>,other=<ratio>,
         * fear=<ratio>`. OK at `own2=112,own4=118,other=106,fear=106` with every drain's ticks equal (the text: "an
         * additional 6% for each of your Affliction effects on the target, up to a maximum of 18%"; each of his own, one
         * for each spell, Fear among them; another caster's not counted): the head's `other` is his Corruption alone, 106.
         * The master counts every holder of a warlock spell in its 3.3.5 mask whoever cast it, so Camel C's Curse of Weakness
         * counts beside his Corruption, and reckons the step through UnitCombat::CalculateSpellDamage, which gives 7 at level 85
         * where the client's value is 6: `own2=114,own4=118,other=114,fear=107` (BUG; the box's master run).
         */
        class WarlockSoulSiphon : public WarlockDrainTalentsScenario
        {
        public:
            WarlockSoulSiphon() : WarlockDrainTalentsScenario("warlock-soul-siphon", 1337, "soulsiphon") {}

        protected:
            uint32 PassiveTalent() const override { return kSoulSiphon; }
            std::vector<uint32> Spells() const override { return { kDrainLife, kSoulSiphon }; }
            bool Heals() const override { return true; }

            /// B and C: eight yards to either side of A, the same distance ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, -kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kDrainMs), Wait(kDrainMs), Wait(kDrainMs), Wait(kDrainMs), WaitAt(kDrainMs, kCamelB), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return DrainTalentsPrints(); }

            void AfterStage(Player& p) override
            {
                WarlockDrainTalentsScenario::AfterStage(p);
                PutAura(&p, kGlyphOfFear);
                m_rec.Note("Glyph of Fear (" + U(kGlyphOfFear) + ") put on him by call: " + (p.Auras().HasAura(kGlyphOfFear) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == kEnd)
                {
                    return;
                }
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                Creature* const c = Get(st.targets[kCamelC]);

                // Every Camel clean and at full health, then the step's effects.
                for (Creature* unit : { a, b, c })
                {
                    if (unit)
                    {
                        for (uint32 spell : { kCorruption, kUnstableAffliction, kBaneOfAgony, kCurseOfExhaustion, kFear })
                        {
                            unit->Auras().RemoveAurasByCasterSpell(spell, own);
                        }
                        if (c)
                        {
                            unit->Auras().RemoveAurasByCasterSpell(kCurseOfWeakness, c->GetObjectGuid());
                        }
                        unit->SetHealth(unit->GetMaxHealth());
                    }
                }
                p->SetHealth(p->GetMaxHealth() / 2);
                int64 staged = 0;
                if (k == kTwo || k == kFour)
                {
                    PutAura(camel, kCorruption, p);
                    PutAura(camel, kUnstableAffliction, p);
                    staged += HoldsOwn(camel, kCorruption, own) + HoldsOwn(camel, kUnstableAffliction, own);
                }
                if (k == kFour)
                {
                    PutAura(camel, kBaneOfAgony, p);
                    PutAura(camel, kCurseOfExhaustion, p);
                    staged += HoldsOwn(camel, kBaneOfAgony, own) + HoldsOwn(camel, kCurseOfExhaustion, own);
                }
                if (k == kOther)
                {
                    PutAura(camel, kCorruption, p);
                    PutAura(camel, kCurseOfWeakness, c);
                    staged += HoldsOwn(camel, kCorruption, own) + HoldsOwn(camel, kCurseOfWeakness, c ? c->GetObjectGuid() : ObjectGuid());
                }
                if (k == kFearStep)
                {
                    PutAura(camel, kFear, p);
                    staged += HoldsOwn(camel, kFear, own);
                }
                reads["staged"] = staged;
                reads["talent"] = p->Auras().HasAura(kSoulSiphon) ? 1 : 0;
                reads["cast"] = Cast(p, kDrainLife, camel, k);
                m_rec.Note("the Camel's effects put on by call and held: " + std::to_string(staged) + "; he holds Soul Siphon (" + U(kSoulSiphon) + "): " +
                           (reads["talent"] ? "yes" : "no") + "; he casts Drain Life at the Camel: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                for (uint32 k = 0; k < kEnd; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kDrainLife) && Kept(st, k, "talent") == 1;
                }

                // The effects were on the Camels as each Drain Life began: none, two, four, two (one of them another caster's), one.
                bool const staged = Kept(st, kClean, "staged") == 0 && Kept(st, kTwo, "staged") == 2 && Kept(st, kFour, "staged") == 4 &&
                                    Kept(st, kOther, "staged") == 2 && Kept(st, kFearStep, "staged") == 1;

                // Each Drain Life's ticks: at least two that dealt damage (a channel of 3 s ticks every second), all the same.
                // A tick an absorb on the Camel took whole deals 0 and is left out (the box's runs: the Feared Camel's second
                // tick, on both builds).
                int64 first[kEnd] = { 0 };
                bool ticks = true;
                for (uint32 k = 0; k < kEnd; ++k)
                {
                    std::vector<uint32> amounts;
                    for (uint32 amount : TickAmounts(k, kDrainLife))
                    {
                        if (amount > 0)
                        {
                            amounts.push_back(amount);
                        }
                    }
                    first[k] = amounts.empty() ? int64(-1) : int64(amounts[0]);
                    ticks = ticks && amounts.size() >= 2 && amounts[0] > 0;
                    for (size_t i = 1; i < amounts.size(); ++i)
                    {
                        ticks = ticks && amounts[i] == amounts[0];
                    }
                }
                auto ratio = [&](uint32 k)
                {
                    return first[kClean] > 0 ? (first[k] * 100 + first[kClean] / 2) / first[kClean] : int64(-1);
                };
                int64 const step = DataPercent(kSoulSiphon, EFFECT_INDEX_0);
                int64 const cap = DataPercent(kSoulSiphon, EFFECT_INDEX_1);
                auto wanted = [&](int64 effects) { return 100 + (effects * step < cap ? effects * step : cap); };
                bool const ok = ran && staged && ticks && step > 0 && cap > 0 && Near(ratio(kClean), 100) && Near(first[kTwo], first[kClean] * wanted(2) / 100) &&
                                Near(first[kFour], first[kClean] * wanted(4) / 100) && Near(first[kOther], first[kClean] * wanted(1) / 100) &&
                                Near(first[kFearStep], first[kClean] * wanted(1) / 100);

                std::string const value = "soulsiphon=clean=" + std::to_string(first[kClean]) + ",own2=" + std::to_string(ratio(kTwo)) + ",own4=" + std::to_string(ratio(kFour)) +
                                          ",other=" + std::to_string(ratio(kOther)) + ",fear=" + std::to_string(ratio(kFearStep));
                std::string const detail =
                    "with Soul Siphon rank 2 (" + U(kSoulSiphon) + ") a Drain Life (" + U(kDrainLife) + ") begun at a Camel holding two of his effects (Corruption " + U(kCorruption) +
                    ", Unstable Affliction " + U(kUnstableAffliction) + ") deals 12% more per tick than at a clean one, four of them (Bane of Agony " + U(kBaneOfAgony) +
                    ", Curse of Exhaustion " + U(kCurseOfExhaustion) + " beside them) 18%, the cap, his Corruption beside another caster's Curse of Weakness (" +
                    U(kCurseOfWeakness) + ") 6%, only his own counting, and his Fear (" + U(kFear) + ") 6%; the 3.3.5 code counts the other caster's too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainMs = 4000;           ///< a channel of 3 s and its ticks at 1 s, 2 s and 3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kClean = 0;
            static constexpr uint32 kTwo = 1;
            static constexpr uint32 kFour = 2;
            static constexpr uint32 kOther = 3;
            static constexpr uint32 kFearStep = 4;
            static constexpr uint32 kEnd = 5;

            /// The percent effect `index` of `spell` holds in the client's data; 0 when the data lacks it.
            static int32 DataPercent(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? info->CalculateSimpleValue(index) : 0;
            }
        };
    }

    void RegisterWarlockSoulSiphonScenarios(Runner& r)
    {
        r.Register(new WarlockSoulSiphon());
    }
}
