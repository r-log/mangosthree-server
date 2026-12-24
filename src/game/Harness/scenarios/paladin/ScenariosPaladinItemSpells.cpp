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

#include "Harness/StagedPaladinScenario.h"
#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinItemSpells.cpp
 * @brief The scenarios of the paladin family's item auras: a trinket's charges (2210: no sooner than its cooldown, and
 * the release at the full stack), the two heal discounts (2211: any healing spell) and the melee trinkets (2212: the
 * motes on swings and strikes, their release, and the talisman's roll on a Judgement of Insight). The auras are item
 * auras any class can wear; each is put on him by call.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of the item auras, what they cast and what starts them, as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& ItemSpellPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 37657: 26 fields, fnv b81d3bb4
{ 37657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37658: 26 fields, fnv 0d0f7f9c
{ 37658, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37661: 26 fields, fnv f832d4e9
{ 37661, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 693 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 113 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25912: 49 fields, fnv 6f04107d
{ 25912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 313 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 37705: 26 fields, fnv d5aeb76d
{ 37705, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60510: 26 fields, fnv d5aeb76d
{ 60510, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37706: 26 fields, fnv 614417b8
{ 37706, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -450 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 154887528000 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60515: 26 fields, fnv b3d8b6a0
{ 60515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 448 }, { "eff0.EffectSpellClassMask.Flags2", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71406: 26 fields, fnv e7f87fce
{ 71406, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 18350 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71432: 26 fields, fnv 0d0f7f9c
{ 71432, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71433: 49 fields, fnv 99cc9299
{ 71433, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 71434: 49 fields, fnv 99cc9299
{ 71434, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40470: 26 fields, fnv 6533e3c7
{ 40470, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40471: 26 fields, fnv 99ac0a1c
{ 40471, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 40472: 26 fields, fnv 1bced33a
{ 40472, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18350: not in the client data
{ 18350, { { "absent", 1 } } },
            });
            return prints;
        }

        /// The Camel's health in these scenarios: a number nothing of his empties.
        constexpr uint32 kCamelHealth = 3000000;

        /// The Camel at its full health of kCamelHealth.
        void Restore(Creature& camel)
        {
            camel.SetMaxHealth(kCamelHealth);
            camel.SetHealth(camel.GetMaxHealth());
        }

        /**
         * S2210 `paladin-item-capacitor`: a level 85 human paladin with Lightning Capacitor (37657) on him and the
         * Camel three yards ahead. Five casts of the Holy Shock damage spell (25912), each forced to hit and crit
         * (the crits of the released bolt 37661 forced off): at 0 s, 0.4 s, 0.8 s, 3.4 s and 6 s. After each cast the
         * charges (37658) on him and the bolts (37661) sent since the first cast are read. The text: "cannot be
         * gained more often than once every 2.5 sec", released at 3.
         *
         * `itemCapacitor`: `charges=<n>/<n>/<n>/<n>/<n>,bolts=<n>/<n>/<n>/<n>/<n>`. OK at
         * `charges=1/1/1/2/0,bolts=0/0/0/0/1`: the crits inside 2.5 s give no charge, the third charge releases. At the
         * base (BUG) each crit charges: `charges=1/2/0/1/2,bolts=0/0/1/1/1`. INVALID when the trinket did not hold or a
         * cast did not crit.
         */
        class PaladinItemCapacitor : public PaladinSealScenario
        {
        public:
            PaladinItemCapacitor() : PaladinSealScenario("paladin-item-capacitor", 2210, "itemCapacitor") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kBurstMs), Wait(kBurstMs), Wait(kHeldMs), Wait(kHeldMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ItemSpellPrints(); }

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
                    reads["charges"] = StacksOf(*p, *p, kCharge);
                    reads["bolts"] = CastsSince(m_rec, m_start, *p, kBolt);
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kCapacitor, p);
                    reads["held"] = Holds(p, kCapacitor);
                    SealsOff(*p);
                    m_start = m_rec.Packets().size();
                }
                Restore(*camel);
                ArmCrit(*p);
                p->CastSpell(camel, kShock, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, 0, "held") != 1)
                {
                    return "INVALID(Lightning Capacitor (" + U(kCapacitor) + ") did not hold on him)";
                }
                std::vector<int64> charges;
                std::vector<int64> bolts;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::vector<HitLog> const hits = HitLogs(k, kShock);
                    if (hits.size() != 1 || !hits[0].crit)
                    {
                        return "INVALID(cast " + U(k + 1) + " did not land one critical strike)";
                    }
                    charges.push_back(Kept(st, k, "charges"));
                    bolts.push_back(Kept(st, k, "bolts"));
                }
                std::string const value = "charges=" + Slashed(charges) + ",bolts=" + Slashed(bolts);
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a charge no sooner than 2.5 s after the last one, the third releases)";
            }

        private:
            /// The rolls of one cast: a hit, a critical strike, and no critical strike for the bolt it may release.
            static void ArmCrit(Player& p)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                for (uint32 n = 0; n < kRollSets; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
            }

            static constexpr uint32 kCapacitor = 37657;
            static constexpr uint32 kCharge = 37658;
            static constexpr uint32 kBolt = 37661;
            static constexpr uint32 kShock = 25912;
            static constexpr uint32 kBurstMs = 400;
            static constexpr uint32 kHeldMs = 2600;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "charges=1/1/1/2/0,bolts=0/0/0/0/1";

            size_t m_start = 0;
        };

        /**
         * S2211 `paladin-item-heal-discount`: a level 85 human paladin at half health with Healing Discount (37705, Eye
         * of Gruul) and Soul Preserver (60510) on him, their chance rolls forced to land, casts one Holy Light at
         * himself. Both texts speak of any healing spell.
         *
         * `itemHealDiscount`: `discount=<37706 or none>,<60515 or none>`. OK at `discount=37706,60515`. At the base
         * (BUG) the auras' class mask refuses Holy Light: `discount=none,none`. INVALID when a trinket did not hold, or
         * the cast was refused or healed nothing.
         */
        class PaladinItemHealDiscount : public PaladinSealScenario
        {
        public:
            PaladinItemHealDiscount()
                : PaladinSealScenario("paladin-item-heal-discount", 2211, "itemHealDiscount") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHolyLight }; }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { WaitRead(kActMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return ItemSpellPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["healed"] = p->GetHealth() > m_health ? 1 : 0;
                    reads["first"] = Holds(p, kDiscountBuff);
                    reads["second"] = Holds(p, kPreserverBuff);
                    DropForcedProcs();
                    return;
                }
                SealsOff(*p);
                PutAura(p, kDiscount, p);
                PutAura(p, kPreserver, p);
                reads["held"] = Holds(p, kDiscount) && Holds(p, kPreserver) ? 1 : 0;
                m_health = p->GetMaxHealth() / 2;
                p->SetHealth(m_health);
                ForceProcs(*p, kDiscount, true, kProcRolls);
                ForceProcs(*p, kPreserver, true, kProcRolls);
                ReadyCast(*p, kHolyLight);
                reads["cast"] = int64(CastAsHandler(p, kHolyLight, p, 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, 0, "held") != 1 || Kept(st, 0, "cast") == 0 || Kept(st, 0, "healed") != 1)
                {
                    return "INVALID(a trinket did not hold, or Holy Light was refused or healed nothing)";
                }
                std::string const value = "discount=" + Buff(Kept(st, 0, "first"), kDiscountBuff) + "," +
                                          Buff(Kept(st, 0, "second"), kPreserverBuff);
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") + "any healing spell of his may start either discount)";
            }

        private:
            /// `spell`, or `none` when it is not on him.
            static std::string Buff(int64 held, uint32 spell) { return held == 1 ? U(spell) : std::string("none"); }

            static constexpr uint32 kHolyLight = 635;
            static constexpr uint32 kDiscount = 37705;
            static constexpr uint32 kDiscountBuff = 37706;
            static constexpr uint32 kPreserver = 60510;
            static constexpr uint32 kPreserverBuff = 60515;
            static constexpr uint32 kProcRolls = 12;
            static constexpr uint32 kActMs = 5000;
            static constexpr uint32 kReadMs = 4000;
            static constexpr size_t kSteps = 1;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "discount=37706,60515";

            uint32 m_health = 0;
        };

        /**
         * S2212 `paladin-item-melee`: a level 85 human paladin with a one-hander and a shield, the Camel three yards
         * ahead, in three acts:
         *  - Tiny Abomination in a Jar (71406) on him, its chance rolls forced to land: one white swing, then one
         *    Crusader Strike; the motes (71432) on him after each (`motes`);
         *  - six more white swings: the released strikes (71433, 71434) sent (`release`) and the motes left (`after`);
         *    the eighth mote releases them all, and the released strike grants none;
         *  - the trinket off him, Seal of Insight entered and Ashtongue Talisman of Zeal (40470) on him, its
         *    roll forced to land: one Judgement; its damage over time 40472 on the Camel (`judge`).
         * Anger Capacitor's text says "your melee attacks", the talisman's "your Judgements".
         *
         * `itemMelee`: `motes=<n>/<n>,release=<n>,after=<n>,judge=<40472 or none>`. OK at
         * `motes=1/2,release=1,after=0,judge=40472`. At the base (BUG) Crusader Strike grants no mote and the
         * Judgement of Insight is no Judgement to the talisman: `motes=1/1,release=0,after=7,judge=none`. INVALID when
         * an aura, the gear or the seal did not hold, a cast was refused or the Judgement did not land.
         */
        class PaladinItemMelee : public PaladinSealScenario
        {
        public:
            PaladinItemMelee() : PaladinSealScenario("paladin-item-melee", 2212, "itemMelee") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kJudgement }; }

            /// Seal of Insight's proc heals him.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "held" : "not both held"));
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ItemSpellPrints(); }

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
                    p->Combat().AttackStop();
                    if (k == 0)
                    {
                        reads["strikeMotes"] = StacksOf(*p, *p, kMote);
                    }
                    else if (k == 2)
                    {
                        reads["judged"] = camel->Auras().HasAura(kJudged) ? 1 : 0;
                        reads["judgement"] = HitsSince(m_rec, m_start, kInsightJudgement);
                    }
                    DropForcedProcs();
                    return;
                }
                Restore(*camel);
                DropForcedProcs();
                if (k == 0)
                {
                    SealsOff(*p);
                    PutAura(p, kJar, p);
                    reads["held"] = Holds(p, kJar);
                    ForceProcs(*p, kJar, true, kProcRolls);
                    WhiteHit(*p, *camel);
                    reads["swingMotes"] = StacksOf(*p, *p, kMote);
                    ReadyCast(*p, kCrusaderStrike);
                    ArmSealRolls(*p);
                    reads["cast"] = int64(CastAsHandler(p, kCrusaderStrike, camel, 1));
                    p->Combat().AttackStop();
                    return;
                }
                if (k == 1)
                {
                    size_t const from = m_rec.Packets().size();
                    ForceProcs(*p, kJar, true, kProcRolls);
                    for (uint32 swing = 0; swing < kSwings; ++swing)
                    {
                        Restore(*camel);
                        WhiteHit(*p, *camel);
                    }
                    reads["release"] = CastsSince(m_rec, from, *p, kStrikeMain) +
                                       CastsSince(m_rec, from, *p, kStrikeOff);
                    reads["after"] = StacksOf(*p, *p, kMote);
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kJar);
                p->Auras().RemoveAurasDueToSpell(kMote);
                reads["seal"] = EnterSeal(*p, kSealOfInsight) ? 1 : 0;
                PutAura(p, kTalisman, p);
                reads["held"] = Holds(p, kTalisman);
                ForceProcs(*p, kTalisman, true, kProcRolls);
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                m_start = m_rec.Packets().size();
                reads["cast"] = int64(CastAsHandler(p, kJudgement, camel, 2));
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_shield || Kept(st, 0, "held") != 1 || Kept(st, 0, "cast") == 0 || Kept(st, 2, "held") != 1 ||
                    Kept(st, 2, "seal") != 1 || Kept(st, 2, "cast") == 0 || Kept(st, 2, "judgement") != 1)
                {
                    return "INVALID(his gear, a trinket or the seal did not hold, a cast was refused, or the "
                           "Judgement did not land)";
                }
                std::string const value = "motes=" + U(uint32(Kept(st, 0, "swingMotes"))) + "/" +
                                          U(uint32(Kept(st, 0, "strikeMotes"))) + ",release=" +
                                          U(uint32(Kept(st, 1, "release"))) + ",after=" +
                                          U(uint32(Kept(st, 1, "after"))) + ",judge=" +
                                          (Kept(st, 2, "judged") == 1 ? U(kJudged) : std::string("none"));
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a swing and a strike each grant a mote, the eighth releases them, the released strike grants "
                       "none; the talisman takes a Judgement of Insight)";
            }

        private:
            static constexpr uint32 kJar = 71406;
            static constexpr uint32 kMote = 71432;
            static constexpr uint32 kStrikeMain = 71433;
            static constexpr uint32 kStrikeOff = 71434;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kInsightJudgement = 54158;
            static constexpr uint32 kTalisman = 40470;
            static constexpr uint32 kJudged = 40472;
            static constexpr uint32 kSwings = 6;
            static constexpr uint32 kProcRolls = 24;
            static constexpr uint32 kActMs = 3000;
            static constexpr uint32 kReadMs = 2000;
            static constexpr size_t kSteps = 3;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "motes=1/2,release=1,after=0,judge=40472";

            bool m_shield = false;
            size_t m_start = 0;
        };
    }

    void RegisterPaladinItemSpellsScenarios(Runner& r)
    {
        r.Register(new PaladinItemCapacitor());
        r.Register(new PaladinItemHealDiscount());
        r.Register(new PaladinItemMelee());
    }
}
