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

#include "Harness/StagedCasterScenario.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestSmite.cpp
 * @brief The priest's Glyph of Smite scenario, order 1524: his Smite at a target that holds his Holy Fire, a fifth
 * harder with the glyph and as it was without it.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1524 `priest-holy-glyph-of-smite`: Glyph of Smite (55692) raises the damage of his Smite (585) at a target
         * that holds Holy Fire's damage over time by the glyph's effect 0 percent (20: x 1.2). Staged: a level 85 human
         * priest (StagedCasterScenario with CLASS_PRIEST) with no talents, Smite and Holy Fire learned and kSpellPower
         * spell power; the Camel ten yards ahead. Precision is put on him before each cast and his spell crit is held at
         * -kCritAuraPoints, so that nothing he casts misses or crits. Steps, each a cast at the Camel through the cast
         * handler's calls, CastEveryMs (4100 ms) apart. Holy Fire's cast takes 2 s and its damage over time lasts 7 s,
         * and its 10 s category cooldown is read on wall time, so step 3 has its cooldown taken off by call first:
         *  1. Holy Fire (acts at 300 ms, lands at 2300, its damage over time runs to 9300);
         *  2. Smite, no glyph: its damage D1 (lands at 5900, read at 8000, inside the damage over time);
         *  3. Holy Fire again, cooldown cleared, which has the damage over time again (acts at 8500, lands at 10500,
         *     runs to 17500); at its read the glyph is put on him as the GM aura command puts it, with him as its caster;
         *  4. Smite, with the glyph: its damage D2 (lands at 14100, read at 16200, inside the damage over time).
         *
         * `glyphOfSmite`: `smite=<D1>/<D2>`, the damage of each Smite before the target's absorbs and resists, or
         * `none`. With P = the glyph's effect 0 in the client's data (20): OK when P is positive, each Smite dealt one
         * damage log of the Camel's, the Camel held his Holy Fire at both Smites' reads, he held the glyph at step 4's
         * read alone, and D2 is D1 x (100 + P) / 100 within kSlackPercent percent of it (a Smite at level 85 with
         * kSpellPower spell power varies by about 0.43 percent from cast to cast) and more than D1 x (100 + P / 2) / 100.
         */
        class PriestGlyphOfSmite : public StagedCasterScenario
        {
        public:
            PriestGlyphOfSmite() : StagedCasterScenario("priest-holy-glyph-of-smite", 1524, "glyphOfSmite", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kSmite, kHolyFire }; }
            int32 SpellPower() const override { return kSpellPower; }
            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }

            std::vector<Step> Steps() const override
            {
                Step again = Cast(kHolyFire, false);
                again.clearCooldown = true;
                return { Cast(kHolyFire, false), Cast(kSmite, false), again, Cast(kSmite, false) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 585: 26 fields, fnv 47a76d3f
                    { 585, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1062937297 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 14914: 49 fields, fnv 46e27420
                    { 14914, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1066275963 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1023383332 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 55692: 26 fields, fnv a063a985
                    { 55692, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == kFirstFire)
                {
                    reads["percent"] = DataValue(kGlyph, EFFECT_INDEX_0);
                    m_rec.Note("Glyph of Smite's effect 0 in the client's data: " + std::to_string(reads["percent"]));
                    return;
                }
                if (!atRead)
                {
                    return;
                }
                if (k == kFirstSmite || k == kSecondSmite)
                {
                    reads["holyFire"] = target->Auras().GetSpellAuraHolder(kHolyFire, p->GetObjectGuid()) ? 1 : 0;
                    Aura const* glyph = p->Auras().GetAura(kGlyph, EFFECT_INDEX_0);
                    reads["glyph"] = glyph ? int64(glyph->GetModifier()->m_amount) : -1;
                    m_rec.Note("the Camel's " + U(kHolyFire) + ": " + HolderOf(target, kHolyFire) + " (his: " +
                               std::to_string(reads["holyFire"]) + "), his " + U(kGlyph) + ": " + HolderOf(p, kGlyph) +
                               ", its effect 0 amount " + std::to_string(reads["glyph"]) + " (-1 for none)");
                }
                else if (k == kSecondFire)
                {
                    PutAura(p, kGlyph, p);
                    Aura const* glyph = p->Auras().GetAura(kGlyph, EFFECT_INDEX_0);
                    reads["put"] = glyph ? int64(glyph->GetModifier()->m_amount) : -1;
                    m_rec.Note(U(kGlyph) + " put on him: " + HolderOf(p, kGlyph) + ", its effect 0 amount " +
                               std::to_string(reads["put"]) + " (-1 for none)");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const uint64 camel = st.target.GetRawValue();
                size_t first = 0, second = 0;
                const int64 d1 = SmiteOf(kFirstSmite, self, camel, first);
                const int64 d2 = SmiteOf(kSecondSmite, self, camel, second);
                const int64 percent = Kept(st, kFirstFire, "percent");
                const int64 want = d1 > 0 ? d1 * (100 + percent) / 100 : -1;
                const int64 slack = want > 0 ? want * kSlackPercent / 100 : 0;
                const int64 lowest = d1 > 0 ? d1 * (100 + percent / 2) / 100 : -1;
                const int64 gap = d2 > want ? d2 - want : want - d2;
                const bool ok = percent > 0 && first == 1 && second == 1 && d1 > 0 && d2 > 0 &&
                                Kept(st, kFirstSmite, "holyFire") == 1 && Kept(st, kSecondSmite, "holyFire") == 1 &&
                                Kept(st, kFirstSmite, "glyph") == -1 && Kept(st, kSecondSmite, "glyph") == percent &&
                                Kept(st, kSecondFire, "put") == percent && gap <= slack && d2 > lowest;

                const std::string value = "smite=" + Shown(d1) + "/" + Shown(d2);
                const std::string detail =
                    "the glyph's effect 0 " + std::to_string(percent) + "; wanted D2 within " + std::to_string(kSlackPercent) +
                    "% of D1 x " + std::to_string(100 + percent) + " / 100 = " + Shown(want) + " and above " + Shown(lowest) +
                    "; " + U(uint64(first)) + "/" + U(uint64(second)) + " damage log(s) of " + U(kSmite) + " on the Camel " +
                    "(wanted 1 and 1); the Camel held his Holy Fire at the reads " + Shown(Kept(st, kFirstSmite, "holyFire")) +
                    "/" + Shown(Kept(st, kSecondSmite, "holyFire")) + ", the glyph's amount on him at the reads " +
                    Shown(Kept(st, kFirstSmite, "glyph")) + "/" + Shown(Kept(st, kSecondSmite, "glyph"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSmite = 585;
            static constexpr uint32 kHolyFire = 14914;
            static constexpr uint32 kGlyph = 55692;
            static constexpr uint32 kPrecision = 13843;
            static constexpr int32 kSpellPower = 10000;
            static constexpr int64 kSlackPercent = 2;

            static constexpr uint32 kFirstFire = 0;
            static constexpr uint32 kFirstSmite = 1;
            static constexpr uint32 kSecondFire = 2;
            static constexpr uint32 kSecondSmite = 3;
            static constexpr size_t kSteps = kSecondSmite + 1;

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            static std::string Shown(int64 value)
            {
                return value >= 0 ? std::to_string(value) : std::string("none");
            }

            /// The value of effect `index` of `spell` in the client's data; 0 when the store lacks the spell.
            static int64 DataValue(uint32 spell, SpellEffectIndex index)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(info->CalculateSimpleValue(index)) : 0;
            }

            /// The damage of the first damage log of Smite that `self` dealt the Camel in step k's windows, before the
            /// Camel's absorbs and resists; -1 when there is none. `logs` is how many such logs came.
            int64 SmiteOf(uint32 k, uint64 self, uint64 camel, size_t& logs) const
            {
                int64 damage = -1;
                logs = 0;
                const std::vector<std::string> windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.attacker != self || log.target != camel || log.spell != kSmite)
                    {
                        continue;
                    }
                    if (!logs)
                    {
                        damage = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                    }
                    ++logs;
                }
                return damage;
            }
        };
    }

    void RegisterPriestSmiteScenarios(Runner& r)
    {
        r.Register(new PriestGlyphOfSmite());
    }
}
