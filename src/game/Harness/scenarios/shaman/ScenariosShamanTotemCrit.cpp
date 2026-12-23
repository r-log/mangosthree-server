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
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTotemCrit.cpp
 * @brief The scenario of a totem's crit chance (1627): Searing Totem's bolts crit at its owner's spell crit chance.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Searing Totem's summon (3599), its bolt (3606) and Hit Me (100446), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& CritPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 3599: 26 fields, fnv 16f6ada6
{ 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3606: 26 fields, fnv 12de2463
{ 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1627 `shaman-totem-crit`: a level 85 dwarf shaman at 3000 spell power and a Camel 10 yards ahead of him with
         * Hit Me (+20 percent spell hit for whoever casts at it, so that no bolt misses). His crit aura (23434, at -100) leaves
         * his fire spell crit field close to -90; the field is set to 100 by call, read before and after. He attacks the Camel
         * (a point of damage: Searing Totem bolts only once its owner is in combat) and Searing Totem is dropped (his
         * triggered cast of 3599). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the field set to 100, his attack on the Camel, the totem dropped; the step lasts 12.0 s (a bolt every
         *     1.6 s or so: the first lands at about 2.7 s, five by about 9.1 s);
         *  2. at 12.3 s: the bolts of step 1 read, each with its crit flag, and his fire field read again; the totem ended.
         *
         * `crit`: `crit=<bolts that crit>/<bolts>,field=<his fire field at the read>`. OK at `crit=<n>/<n>,field=100` with n
         * at least 5: the totem's bolts crit at his spell crit chance for the school, which is 100 here, not at a creature's
         * own 5 percent (the totem's hits crit at a rate that rules 5 percent out: 13 crits in 81 bolts; section 7, ruling 1).
         * The master rolls the totem's own 5 percent: BUG at `crit=<m>/<n>` with m under 5 (random, but drawn from the seeded
         * map updates, so the same in every run).
         */
        class ShamanTotemCrit : public ShamanProofScenario
        {
        public:
            ShamanTotemCrit() : ShamanProofScenario("shaman-totem-crit", 1627, "crit") {}

        protected:
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), CritPrints().begin(), CritPrints().end());
                return prints;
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
                reads["camel"] = camel ? 1 : 0;
                if (!camel)
                {
                    return;
                }
                uint16 const field = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                if (k == kDropStep)
                {
                    float const before = p->GetFloatValue(field);
                    p->SetFloatValue(field, kSheet);
                    reads["field"] = Hundredths(p->GetFloatValue(field));
                    p->Combat().DealDamage(camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    reads["combat"] = p->IsInCombat() ? 1 : 0;
                    DropTotem(*p, kSearingTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                    m_rec.Note("his fire spell crit field " + std::to_string(Hundredths(before)) + " hundredths before, " + std::to_string(reads["field"]) +
                               " after it is set; he is " + (reads["combat"] ? "in" : "not in") + " combat after his attack");
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    return;
                }
                int64 bolts = 0;
                int64 crits = 0;
                for (Trace::SpellDamageLog const& log : BoltsIn(kDropStep, camel->GetObjectGuid().GetRawValue()))
                {
                    ++bolts;
                    crits += (log.hitInfo & 0x2) != 0 ? 1 : 0;
                }
                reads["bolts"] = bolts;
                reads["crits"] = crits;
                reads["field"] = Hundredths(p->GetFloatValue(field));
                m_rec.Note("the bolts of step 1: " + std::to_string(bolts) + ", " + std::to_string(crits) + " of them crits; his fire field " +
                           std::to_string(reads["field"]) + " hundredths");
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const bolts = Kept(st, kReadStep, "bolts");
                int64 const crits = Kept(st, kReadStep, "crits");
                int64 const field = Kept(st, kReadStep, "field");
                bool const staged = Kept(st, kDropStep, "camel") == 1 && Kept(st, kDropStep, "totem") == 1 && Kept(st, kDropStep, "combat") == 1 &&
                                    Kept(st, kDropStep, "field") == kSheetHundredths;
                bool const ok = staged && field == kSheetHundredths && bolts >= kMinBolts && crits == bolts;
                std::string const value = "crit=" + std::to_string(crits) + "/" + std::to_string(bolts) + ",field=" + std::to_string(field / 100);
                std::string const detail =
                    "Searing Totem's bolts (" + U(kSearingBolt) + ") crit at its owner's spell crit chance for their school, here 100 percent by call, "
                    "not at a creature's own 5 percent; the master rolls the totem's own chance";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Searing Bolts of the totem logged in step k's windows, as their logs.
            std::vector<Trace::SpellDamageLog> BoltsIn(uint32 k, uint64 target) const
            {
                std::vector<Trace::SpellDamageLog> bolts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kSearingBolt &&
                        log.target == target)
                    {
                        bolts.push_back(log);
                    }
                }
                return bolts;
            }

            /// `value` in hundredths, as a whole number a note and a read hold.
            static int64 Hundredths(float value)
            {
                return int64(std::llround(double(value) * 100.0));
            }

            static constexpr uint32 kSearingTotemSpell = 3599;
            static constexpr uint32 kSearingBolt = 3606;
            static constexpr uint32 kHitMe = 100446;
            static constexpr float kSheet = 100.0f;                  ///< his fire spell crit field, in percent
            static constexpr int64 kSheetHundredths = 10000;
            static constexpr int64 kMinBolts = 5;
            static constexpr uint32 kRunMs = 12000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanTotemCritScenarios(Runner& r)
    {
        r.Register(new ShamanTotemCrit());
    }
}
