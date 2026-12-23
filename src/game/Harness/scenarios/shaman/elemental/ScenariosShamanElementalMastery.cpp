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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalMastery.cpp
 * @brief Elemental Mastery's charge (1691): a shock cast under it keeps the charge, a Lightning Bolt spends it.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Elemental Mastery (16166) and the haste and damage buff it triggers (64701), the glyph (55452),
        /// Earth Shock (8042), Lightning Bolt (403), Lava Burst (51505), the Elemental overload (77222), the Mastery passive
        /// (86478), the Elemental tree's primary spells (60188, 62099) and Precision (13843), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& MasteryPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 16166: 49 fields, fnv c11aae5e
{ 16166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 52778975100931 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17592186044419 }, { "eff1.EffectTriggerSpell", 64701 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64701: 72 fields, fnv 604a9b35
{ 64701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 55452: 49 fields, fnv c0a99fe4
{ 55452, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8042: 49 fields, fnv f993f465
{ 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 403: 26 fields, fnv f4bb39fb
{ 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51505: 26 fields, fnv a7771e5a
{ 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77222: 49 fields, fnv ee333e33
{ 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86478: 26 fields, fnv d7de8265
{ 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60188: 49 fields, fnv 480072b3
{ 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62099: 72 fields, fnv 6ebbb652
{ 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1691 `shaman-elemental-mastery-charge`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental
         * tree, Precision (13843) and his spell crit at -100, who knows Earth Shock (8042) and Lightning Bolt (403), and a Camel
         * ten yards ahead. Elemental Mastery (16166: its next cast of a spell of its mask is instant, one charge, and its second
         * effect triggers 64701, +20 percent haste and +15 percent damage for 15 s) is cast at himself, triggered. Steps:
         *  1. a wait, whose act is the cast of Elemental Mastery; its charges and both auras are read at the step's read;
         *  2. his Earth Shock (8042) at the Camel, a cast as the cast handler takes it; the charges and both auras are read at
         *     its read, after the shock landed;
         *  3. his Lightning Bolt (403) at the Camel; its casting time is read from the SMSG_SPELL_START of the cast (a cast with
         *     no start is instant: 0) and the charges and both auras at its read;
         *  4. a short wait that closes the record.
         *
         * `mastery`: `mastery=shock=<16166's charges after the shock>/64701=<1 when the buff is held then>,bolt=instant=<1 when
         * the bolt's casting time was 0>,gone=<1 when 16166 is gone after the bolt>`. OK at `shock=1/64701=1,bolt=instant=1,
         * gone=1`: the shock, a spell of the aura's mask the talent does not make instant, leaves the charge, the bolt is cast
         * at once under it and spends it, and the buff stands through both (16166 and 64701 share an icon; the first
         * effect of 16166 is a modifier, so the same-icon rule spares them). The master's shock spends the charge: BUG at
         * `shock=0/64701=1,bolt=instant=0,gone=1` (the bolt takes its casting time).
         */
        class ShamanElementalMasteryCharge : public ElementalProofScenario
        {
        public:
            ShamanElementalMasteryCharge() : ElementalProofScenario("shaman-elemental-mastery-charge", 1691, "mastery") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEarthShock, kLightningBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Cast(kEarthShock, false), Cast(kLightningBolt, false), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(MasteryPrints());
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
                    if (k != kEndStep)
                    {
                        reads["charges"] = ElementalChargesOf(p, kElementalMastery);
                        reads["mastery"] = Holds(p, kElementalMastery);
                        reads["buff"] = Holds(p, kMasteryBuff);
                        m_rec.Note("at the read: Elemental Mastery " + std::to_string(reads["mastery"]) + " with " + std::to_string(reads["charges"]) +
                                   " charges, its buff " + std::to_string(reads["buff"]));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (camel)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                }
                if (k == kSetupStep)
                {
                    PutPrecision(*p);
                    p->CastSpell(p, kElementalMastery, true);
                    m_rec.Note("he casts " + U(kElementalMastery) + " at himself, triggered");
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                CastPath const shock = CastPathOf(kShockStep);
                CastPath const bolt = CastPathOf(kBoltStep);
                bool const cast = shock.go == kEarthShock && bolt.go == kLightningBolt;
                bool const instant = cast && bolt.castTime == 0;
                int64 const charged = Kept(st, kSetupStep, "charges");
                int64 const kept = Kept(st, kShockStep, "charges");
                int64 const buff = Kept(st, kShockStep, "buff");
                int64 const gone = Kept(st, kBoltStep, "mastery") == 0 && Kept(st, kBoltStep, "charges") == 0 ? 1 : 0;
                bool const staged = charged == 1 && Kept(st, kSetupStep, "mastery") == 1 && Kept(st, kSetupStep, "buff") == 1;
                bool const ok = staged && cast && kept == 1 && Kept(st, kShockStep, "mastery") == 1 && buff == 1 && instant && gone == 1 &&
                                Kept(st, kBoltStep, "buff") == 1;
                std::string const line = "shock=" + std::to_string(kept) + "/64701=" + std::to_string(buff) + ",bolt=instant=" + (instant ? "1" : "0") +
                                         ",gone=" + std::to_string(gone);
                std::string const detail =
                    "Elemental Mastery (" + U(kElementalMastery) + ") spends its charge at the cast end of Lightning Bolt, Chain Lightning or Lava "
                    "Burst only: an Earth Shock cast under it leaves the charge and the buff (" + U(kMasteryBuff) + "), the Lightning Bolt that follows is "
                    "instant and takes the charge; the staging held (the charge and both auras after the cast), both casts went off (shock " +
                    U(shock.go) + ", bolt " + U(bolt.go) + ") and the buff stood after the bolt as well: " +
                    (staged && cast ? "yes" : "no") + " (bolt casting time " + U(bolt.castTime) + " ms)";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kElementalMastery = 16166;
            static constexpr uint32 kMasteryBuff = 64701;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kSetupMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kShockStep = 1;
            static constexpr uint32 kBoltStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;

            /// `more` after the crit aura's fingerprint, the spells it already holds left out.
            static std::vector<SpellPrint> PrintsAnd(std::vector<SpellPrint> const& more)
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                for (SpellPrint const& print : more)
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
                return prints;
            }
        };
    }

    void RegisterShamanElementalMasteryScenarios(Runner& r)
    {
        r.Register(new ShamanElementalMasteryCharge());
    }
}
