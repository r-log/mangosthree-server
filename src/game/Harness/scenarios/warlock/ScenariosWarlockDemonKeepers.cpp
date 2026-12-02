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

#include "StagedWarlockScenario.h"
#include "Creature.h"
#include "Group.h"
#include "Pet.h"
#include "Player.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <cstdio>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDemonKeepers.cpp
 * @brief The warlock's demon keepers, orders 1349 to 1352: Improved Health Funnel's cut of the cost and its damage cut on
 * the funnelled demon, Glyph of Soul Link's 25 percent, the end of Demon Soul: Voidwalker's threat redirection, and the
 * Demonic Pact aura the Voidwalker gives the group. The file includes no class header and calls no leaf of the class
 * files, so it builds on master too: the cost product, the 25 percent and the 15 s are typed below, each with its source.
 * No scenario here judges a number that follows a demon's damage multiplier (the funnel's heal and cost are health, Soul
 * Link's split is damage the demon takes, the redirection is threat), so Master Demonologist's mastery (86478) is not
 * taught.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the four scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which
         * names the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and
         * Summon Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss) and the reads
         * of what a step's act kept. The talents beyond the first tier the staging reaches are put on him by call as the
         * passive auras of their rank spells. Each scenario's steps are waits whose acts are in ReadOwn.
         */
        class WarlockKeeperScenario : public StagedWarlockScenario
        {
        public:
            WarlockKeeperScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
            }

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

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// The amount of `unit`'s aura of `spell` at effect `eff`; 0 when it holds none.
            static int64 AmountOf(Unit* unit, uint32 spell, SpellEffectIndex eff)
            {
                Aura const* aura = unit ? unit->GetAura(spell, eff) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : 0;
            }

            /// `amount` in thousandths of `whole`, to the nearest; -1 for no whole.
            static int64 Permille(int64 amount, int64 whole)
            {
                return whole > 0 ? (amount * 1000 + whole / 2) / whole : -1;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// One line of a damage log: its amount (after the absorb and the resist) and whether it was a critical hit.
            struct DamageLine
            {
                uint32 damage;
                bool crit;
            };

            /// The damage logs of `spell`, by whoever dealt it, in step k's windows, in order.
            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.damage, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// The fingerprints of the ids `ids`, in the table's own order.
            static std::vector<SpellPrint> Pick(std::initializer_list<uint32> ids)
            {
                std::vector<SpellPrint> picked;
                for (SpellPrint const& print : AllPrints())
                {
                    if (std::find(ids.begin(), ids.end(), print.spell) != ids.end())
                    {
                        picked.push_back(print);
                    }
                }
                return picked;
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
            static std::vector<SpellPrint> StagingPrints()
            {
                return Pick({ 18697, 77219, 84740, 30146, kPrecision });
            }

        private:
            /// The fingerprints this file's scenarios print, each as prints.py writes it from the client data (the demons'
            /// are the fixture's).
            static std::vector<SpellPrint> const& AllPrints()
            {
                static std::vector<SpellPrint> const prints =
                {
                // 18697: 26 fields, fnv 0281c27e
                { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77219: 72 fields, fnv 92134683
                { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 84740: 26 fields, fnv d34ef956
                { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30146: 26 fields, fnv 3fecf82e
                { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 755: 72 fields, fnv f2adae12
                { 755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1074580685 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 88 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 18704: 49 fields, fnv 9feebd51
                { 18704, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 16777216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 60956: 26 fields, fnv 035713aa
                { 60956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19028: 26 fields, fnv 5556dbef
                { 19028, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 25228: 26 fields, fnv a08b79c8
                { 25228, { { "eff0.present", 1 }, { "eff0.Effect", 143 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 81 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63312: 26 fields, fnv 656a9b9c
                { 63312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77801: 26 fields, fnv 4811224d
                { 77801, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79464: 49 fields, fnv e032c84f
                { 79464, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 47236: 49 fields, fnv 26b1598b
                { 47236, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2251799813685248 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 36 }, { "eff2.EffectSpellClassMask.Flags", 38168249078646247 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 53646: 49 fields, fnv fbce7724
                { 53646, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                return prints;
            }
        };

        /**
         * S1349 `warlock-health-funnel-talent`: Health Funnel (755) cast at his Voidwalker (a third of its health, by call)
         * by a level 85 human warlock whose first talent is Demonic Embrace, with Improved Health Funnel's second rank
         * (18704, put on him by call as a passive aura), Precision (13843, by call) and his spell crit taken to none by
         * Increased Critical Spell (23434, at -100, by call), so that no tick crits. His mana is set to its maximum before
         * the cast, which is the cast handler's (CastAsHandler). A channel is cast at the next update, so its ticks are
         * judged at their reads. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker's health set to a third of its maximum and his own to his maximum, Health Funnel
         *     cast at the Voidwalker, a channel of 3 s with a tick every second; the step lasts 1.5 s;
         *  2. at 1.8 s, after the first tick and before the second: the health he lost, which damage cut the Voidwalker
         *     holds (60955 and 60956), which funnel auras stand; the step lasts 1.0 s;
         *  3. at 2.8 s, after the second tick and before the third: the same reads; the step lasts 2.0 s;
         *  4. at 4.8 s, after the channel has ended: the same reads; the step lasts 1.0 s.
         *
         * `funnel`: `funnel=ticks=<the funnel's heal ticks on the Voidwalker, over the four steps>,paid=<the health he had lost
         * at the first read>/<at the second>/<the cost of one tick the data gives, below>,perTick=<the thousandths of his
         * maximum health the first tick cost>/<the second>,cut=<1 when the Voidwalker held 60956 at the first read>/<at the
         * second>/<1 when he held 60955 or 60956 himself at the first>/<1 when the Voidwalker held 60955 or 60956 after the
         * channel>,gone=<1 when the Voidwalker still held the funnel after the channel>/<1 when he did>,heal=<each tick's
         * amount joined by +>/<the Voidwalker's maximum health>`. The cost of a tick is the third effect's 1 percent of his
         * maximum health (the client's text, "Sacrifices $s3% of your total health") cut by the talent's second effect, -20
         * (op 14, "reduces the health cost by $s2%"): maximum health x 1 x 80 / 10000, the fraction cut off. OK when the
         * funnel ticked twice or more (the cut did not end it: the damage cut and the funnel share an icon), he had lost one
         * cost at the first read and two at the second, the Voidwalker held 60956 at both reads (the text: "your summoned
         * demon takes $60956s1% less damage while under the effect of your Health Funnel", -30), he held neither cut, and
         * after the channel the Voidwalker held neither cut nor the funnel and he held no funnel. The heal per tick is the
         * engine's and is no judged number (the talent's first effect raises it). The master pays 1 percent a tick, with
         * no talent cut, and casts no damage cut: BUG.
         */
        class WarlockHealthFunnelTalent : public WarlockKeeperScenario
        {
        public:
            WarlockHealthFunnelTalent() : WarlockKeeperScenario("warlock-health-funnel-talent", 1349, "funnel") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealthFunnel }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kFirstMs), Wait(kSecondMs), Wait(kAfterMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kCritAura, kHealthFunnel, kImprovedHealthFunnel2, kFunnelCut2 });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockKeeperScenario::AfterStage(p);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                PutAura(&p, kImprovedHealthFunnel2);
                m_rec.Note("his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held") +
                           "; Improved Health Funnel (" + U(kImprovedHealthFunnel2) + ") put on him by call: " +
                           (p.HasAura(kImprovedHealthFunnel2) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                Pet* demon = p->GetPet();
                if (k == kCast)
                {
                    reads["demon"] = demon ? 1 : 0;
                    reads["talent"] = Holds(p, kImprovedHealthFunnel2);
                    if (!demon)
                    {
                        m_rec.Note("he has no Voidwalker; nothing is cast");
                        return;
                    }
                    demon->SetHealth(demon->GetMaxHealth() / 3);
                    p->SetHealth(p->GetMaxHealth());
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["full"] = int64(p->GetMaxHealth());
                    reads["demonMax"] = int64(demon->GetMaxHealth());
                    reads["cast"] = int64(CastAsHandler(p, kHealthFunnel, demon, uint8(k + 1)));
                    m_rec.Note("the Voidwalker's health set to a third of " + std::to_string(reads["demonMax"]) + ", his own to " +
                               std::to_string(reads["full"]) + "; his Health Funnel at the Voidwalker: cast " + U(uint32(reads["cast"])));
                    return;
                }
                int64 const full = Kept(st, kCast, "full");
                reads["lost"] = full > 0 ? full - int64(p->GetHealth()) : -1;
                reads["cut2"] = Holds(demon, kFunnelCut2);
                reads["cutAny"] = Holds(demon, kFunnelCut1) + Holds(demon, kFunnelCut2);
                reads["cutOnHim"] = Holds(p, kFunnelCut1) + Holds(p, kFunnelCut2);
                reads["funnelOnDemon"] = Holds(demon, kHealthFunnel);
                reads["funnelOnHim"] = Holds(p, kHealthFunnel);
                m_rec.Note("the health he has lost " + std::to_string(reads["lost"]) + " of " + std::to_string(full) + "; the Voidwalker holds the funnel " +
                           std::to_string(reads["funnelOnDemon"]) + ", 60955 and 60956 " + std::to_string(reads["cutAny"]) + " of them, he holds the funnel " +
                           std::to_string(reads["funnelOnHim"]) + " and the cuts " + std::to_string(reads["cutOnHim"]));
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
                ran = ran && Kept(st, kCast, "demon") == 1 && Kept(st, kCast, "talent") == 1 && Kept(st, kCast, "cast") == int64(kHealthFunnel);
                int64 const full = Kept(st, kCast, "full");
                int64 const demonMax = Kept(st, kCast, "demonMax");
                int64 const cost = full > 0 ? full * kCostPercent * (100 + kCostModifier) / 10000 : 0;
                std::vector<uint32> ticks;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::vector<uint32> const part = TickAmounts(k, kHealthFunnel);
                    ticks.insert(ticks.end(), part.begin(), part.end());
                }
                int64 const first = Kept(st, kFirst, "lost");
                int64 const second = Kept(st, kSecond, "lost");
                int64 const cutFirst = Kept(st, kFirst, "cut2");
                int64 const cutSecond = Kept(st, kSecond, "cut2");
                int64 const onHim = Kept(st, kFirst, "cutOnHim");
                int64 const cutAfter = Kept(st, kAfter, "cutAny");
                int64 const funnelAfter = Kept(st, kAfter, "funnelOnDemon");
                int64 const funnelOnHimAfter = Kept(st, kAfter, "funnelOnHim");
                std::string const value = "funnel=ticks=" + U(uint32(ticks.size())) + ",paid=" + std::to_string(first) + "/" + std::to_string(second) + "/" +
                                          std::to_string(cost) + ",perTick=" + std::to_string(Permille(first, full)) + "/" +
                                          std::to_string(Permille(second - first, full)) + ",cut=" + std::to_string(cutFirst) + "/" +
                                          std::to_string(cutSecond) + "/" + std::to_string(onHim) + "/" + std::to_string(cutAfter) + ",gone=" +
                                          std::to_string(funnelAfter) + "/" + std::to_string(funnelOnHimAfter) + ",heal=" + Joined(ticks) + "/" +
                                          std::to_string(demonMax);
                bool const ok = ran && ticks.size() >= 2 && cost > 0 && first == cost && second == 2 * cost && cutFirst == 1 && cutSecond == 1 &&
                                onHim == 0 && cutAfter == 0 && funnelAfter == 0 && funnelOnHimAfter == 0;
                std::string const detail =
                    "each tick of Health Funnel (" + U(kHealthFunnel) + ") costs him the third effect's 1 percent of his maximum health cut by Improved "
                    "Health Funnel's second rank (" + U(kImprovedHealthFunnel2) + ", -20 percent of the cost), and while the funnel runs his Voidwalker "
                    "holds the damage cut " + U(kFunnelCut2) + " (-30 percent damage taken), which leaves with the funnel; the master pays 1 percent a "
                    "tick and casts no damage cut";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealthFunnel = 755;
            static constexpr uint32 kImprovedHealthFunnel2 = 18704; ///< Improved Health Funnel, rank 2: effect 1 is the cost modifier, -20 percent
            static constexpr uint32 kFunnelCut1 = 60955;            ///< the damage cut of rank 1 (-15 percent), none of this scenario's
            static constexpr uint32 kFunnelCut2 = 60956;            ///< the damage cut of rank 2: -30 percent damage taken, no duration
            static constexpr int64 kCostPercent = 1;                ///< the funnel's third effect: the share of his maximum health a tick costs him
            static constexpr int64 kCostModifier = -20;             ///< the talent's second effect, rank 2: the percent the cost is changed by
            static constexpr uint32 kCastMs = 1500;
            static constexpr uint32 kFirstMs = 1000;
            static constexpr uint32 kSecondMs = 2000;
            static constexpr uint32 kAfterMs = 1000;
            static constexpr uint32 kCast = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kAfter = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1350 `warlock-soul-link-glyph`: Soul Link (19028) cast by a level 85 human warlock who holds Glyph of Soul Link
         * (63312, staged as the glyph, GlyphProperties id 761) with his Voidwalker out, then a blow at him, the Camel's
         * physical blow of 12,345, through the calls the `.damage` command makes. Soul Link gives the Voidwalker its pet aura
         * 25228 (the world's `spell_pet_auras` row of 19028), an area aura of its owner that splits damage (SPLIT_DAMAGE_PCT,
         * 20, every school) and whose amount the engine reads when the damage is dealt. His mana is set to its maximum
         * before the cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Soul Link cast at himself; the step lasts 2.5 s;
         *  2. at 2.8 s: what he and the Voidwalker hold of 25228 is read (its first effect's amount), and the Voidwalker's
         *     health; the step lasts 1.5 s;
         *  3. at 4.3 s: the blow, his health at its maximum first; the Voidwalker's health after it is read; the step lasts
         *     1.5 s;
         *  4. at 5.8 s: the end.
         *
         * `soullink`: `soullink=amount=<his holder's amount>/<the Voidwalker's>,glyph=<1 when he holds 63312>/<its first
         * effect's amount>,split=<the damage of the 25228 log in the blow's step>/<the blow>/<the thousandths of the blow it
         * is>,lost=<the health the Voidwalker lost to the blow>`. OK when both holders hold 25 (the text:
         * "$?s63312[${25}][${20}]%": 20 and the glyph's 5) and the log is that share of the blow as the engine reckons it
         * (the blow x 25 / 100, the fraction cut off: 3086 of 12,345). The master holds 20 on both and takes a fifth: 2469
         * (BUG).
         */
        class WarlockSoulLinkGlyph : public WarlockKeeperScenario
        {
        public:
            WarlockSoulLinkGlyph() : WarlockKeeperScenario("warlock-soul-link-glyph", 1350, "soullink") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulLink }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphProperties }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLinkMs), Wait(kReadMs), Blow(kBlow, SPELL_SCHOOL_MASK_NORMAL, kBlowMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kSoulLink, kSoulLinkAura, kGlyphOfSoulLink });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                Pet* demon = p->GetPet();
                if (k == kLink)
                {
                    reads["demon"] = demon ? 1 : 0;
                    reads["glyph"] = Holds(p, kGlyphOfSoulLink);
                    reads["glyphAmount"] = AmountOf(p, kGlyphOfSoulLink, EFFECT_INDEX_0);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSoulLink, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Glyph of Soul Link ") + (reads["glyph"] ? "held" : "not held") + ", its first effect " +
                               std::to_string(reads["glyphAmount"]) + "; his Soul Link: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRead)
                {
                    reads["his"] = Holds(p, kSoulLinkAura);
                    reads["hisAmount"] = AmountOf(p, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["its"] = Holds(demon, kSoulLinkAura);
                    reads["itsAmount"] = AmountOf(demon, kSoulLinkAura, EFFECT_INDEX_0);
                    reads["before"] = demon ? int64(demon->GetHealth()) : -1;
                    m_rec.Note("he holds 25228 " + std::to_string(reads["his"]) + " with " + std::to_string(reads["hisAmount"]) + ", the Voidwalker " +
                               std::to_string(reads["its"]) + " with " + std::to_string(reads["itsAmount"]) + "; its health " + std::to_string(reads["before"]));
                    return;
                }
                if (k == kStrike)
                {
                    int64 const before = Kept(st, kRead, "before");
                    reads["after"] = demon ? int64(demon->GetHealth()) : -1;
                    reads["lost"] = before >= 0 && reads["after"] >= 0 ? before - reads["after"] : -1;
                    m_rec.Note("the Voidwalker's health after the blow " + std::to_string(reads["after"]) + ", " + std::to_string(reads["lost"]) + " lost");
                }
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
                ran = ran && Kept(st, kLink, "demon") == 1 && Kept(st, kLink, "cast") == int64(kSoulLink);
                std::vector<DamageLine> const logs = DamageLogs(kStrike, kSoulLinkAura);
                int64 const split = logs.empty() ? -1 : int64(logs[0].damage);
                int64 const wanted = int64(uint32(int32(kBlow) * int32(kSplitPercent) / 100.0f));
                int64 const his = Kept(st, kRead, "hisAmount");
                int64 const its = Kept(st, kRead, "itsAmount");
                std::string const value = "soullink=amount=" + std::to_string(his) + "/" + std::to_string(its) + ",glyph=" +
                                          std::to_string(Kept(st, kLink, "glyph")) + "/" + std::to_string(Kept(st, kLink, "glyphAmount")) + ",split=" +
                                          std::to_string(split) + "/" + U(kBlow) + "/" + std::to_string(Permille(split, int64(kBlow))) +
                                          ",lost=" + std::to_string(Kept(st, kStrike, "lost"));
                bool const ok = ran && Kept(st, kRead, "his") == 1 && Kept(st, kRead, "its") == 1 && his == int64(kSplitPercent) &&
                                its == int64(kSplitPercent) && Kept(st, kLink, "glyph") == 1 && logs.size() == 1 && split == wanted;
                std::string const detail =
                    "Soul Link (" + U(kSoulLink) + ") makes the Voidwalker's pet aura " + U(kSoulLinkAura) + " hold 25 percent on both of its holders with "
                    "Glyph of Soul Link (" + U(kGlyphOfSoulLink) + ": the text \"$?s63312[${25}][${20}]%\", 20 and the glyph's 5), and the engine splits that "
                    "share of the blow (" + U(kBlow) + " x 25 / 100, the fraction cut off) to the Voidwalker; the master holds 20 and splits a fifth";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulLink = 19028;
            static constexpr uint32 kSoulLinkAura = 25228;
            static constexpr uint32 kGlyphOfSoulLink = 63312;
            static constexpr uint32 kGlyphProperties = 761;     ///< GlyphProperties id of the glyph whose spell is 63312 (a major glyph)
            static constexpr uint32 kSplitPercent = 25;         ///< the share of the damage he takes that the demon takes: 20 and the glyph's 5
            static constexpr uint32 kBlow = 12345;
            static constexpr uint32 kLinkMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kBlowMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLink = 0;
            static constexpr uint32 kRead = 1;
            static constexpr uint32 kStrike = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1351 `warlock-demon-soul-voidwalker`: Demon Soul (77801) cast by a level 85 human warlock with his Voidwalker
         * out. The Voidwalker's power (79464) redirects all his threat to the Voidwalker for 15 s: its first effect sets the
         * redirection at the cast, and its second is the aura on him that runs out. His mana is set to its maximum before
         * the cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Demon Soul cast at himself; the step lasts 3.0 s;
         *  2. at 3.3 s: whether he holds 79464, its whole duration, whether the Voidwalker holds it and where his threat is
         *     redirected to are read; the step lasts 12.5 s;
         *  3. at 15.8 s, 15.5 s after the cast and after the power's 15 s: the same reads; the step lasts 1.0 s;
         *  4. at 16.8 s: the end.
         *
         * `voidwalker`: `voidwalker=power=<1 when he held 79464 at the first read>/<its whole duration, ms>/<1 when the
         * redirection went to the Voidwalker>/<the redirected share, percent>,after=<1 when he held 79464 at the
         * second read>/<1 when the Voidwalker did>/<1 when the redirection went to the Voidwalker>/<the redirected share,
         * percent>`. OK at `power=1/15000/1/100,after=0/0/0/0` (the text: "All threat generated by you is redirected to your
         * Voidwalker for $d", 15 s: the redirection ends with the power). The master leaves the redirection standing:
         * `after=0/0/1/100` (BUG).
         */
        class WarlockDemonSoulVoidwalker : public WarlockKeeperScenario
        {
        public:
            WarlockDemonSoulVoidwalker() : WarlockKeeperScenario("warlock-demon-soul-voidwalker", 1351, "voidwalker") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDemonSoul }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kRunMs), Wait(kAfterMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kDemonSoul, kVoidwalkerPower });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                Pet* demon = p->GetPet();
                if (k == kCast)
                {
                    reads["demon"] = demon ? 1 : 0;
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kDemonSoul, p, uint8(k + 1)));
                    m_rec.Note("his Demon Soul with his Voidwalker out: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kEnd)
                {
                    return;
                }
                reads["power"] = Holds(p, kVoidwalkerPower);
                reads["whole"] = HolderDuration(p, kVoidwalkerPower);
                reads["onDemon"] = Holds(demon, kVoidwalkerPower);
                Unit* redirected = p->GetHostileRefManager().GetThreatRedirectionTarget();
                reads["toDemon"] = redirected && redirected == static_cast<Unit*>(demon) ? 1 : 0;
                reads["percent"] = int64(p->GetHostileRefManager().GetThreatRedirectionMod() * 100.0f + 0.5f);
                m_rec.Note(std::string("he holds 79464 ") + std::to_string(reads["power"]) + ", whole duration " + std::to_string(reads["whole"]) +
                           " ms, the Voidwalker " + std::to_string(reads["onDemon"]) + "; his threat redirected to a unit: " +
                           (redirected ? "yes" : "no") + ", to the Voidwalker: " + std::to_string(reads["toDemon"]) + ", " + std::to_string(reads["percent"]) +
                           " percent");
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
                ran = ran && Kept(st, kCast, "demon") == 1 && Kept(st, kCast, "cast") == int64(kDemonSoul);
                std::string const value = "voidwalker=power=" + std::to_string(Kept(st, kRun, "power")) + "/" + std::to_string(Kept(st, kRun, "whole")) + "/" +
                                          std::to_string(Kept(st, kRun, "toDemon")) + "/" + std::to_string(Kept(st, kRun, "percent")) + ",after=" +
                                          std::to_string(Kept(st, kAfter, "power")) + "/" + std::to_string(Kept(st, kAfter, "onDemon")) + "/" +
                                          std::to_string(Kept(st, kAfter, "toDemon")) + "/" + std::to_string(Kept(st, kAfter, "percent"));
                bool const ok = ran && Kept(st, kRun, "power") == 1 && Kept(st, kRun, "whole") == kPowerMs && Kept(st, kRun, "toDemon") == 1 &&
                                Kept(st, kRun, "percent") == 100 && Kept(st, kAfter, "power") == 0 && Kept(st, kAfter, "onDemon") == 0 &&
                                Kept(st, kAfter, "toDemon") == 0 && Kept(st, kAfter, "percent") == 0;
                std::string const detail =
                    "Demon Soul (" + U(kDemonSoul) + ") with a Voidwalker out gives him " + U(kVoidwalkerPower) + " for 15 s and redirects all his threat "
                    "to the Voidwalker (the text: \"All threat generated by you is redirected to your Voidwalker for $d\"), and the redirection ends "
                    "with the power; the master leaves it standing after the power has run out";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonSoul = 77801;
            static constexpr uint32 kVoidwalkerPower = 79464;
            static constexpr int64 kPowerMs = 15000;            ///< the whole duration of 79464: 15 s
            static constexpr uint32 kCastMs = 3000;
            static constexpr uint32 kRunMs = 12500;
            static constexpr uint32 kAfterMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kCast = 0;
            static constexpr uint32 kRun = 1;
            static constexpr uint32 kAfter = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1352 `warlock-demonic-pact`: Demonic Pact (47236, put on him by call as a passive aura: a dummy aura whose pet
         * aura, 53646, the world's `spell_pet_auras` row of 22.16.027 gives every demon of his) with a level 85 human mage,
         * the friend, 4 yards to his side and in his group (linked to an in-memory Group by Player::SetGroup), the Camel ten
         * yards ahead and Precision (13843, by call). The Voidwalker is made by its summon spell (the fixture's SummonDemon)
         * and given the pet aura as a demon is given it; 53646 is an area aura of its owner's raid (MOD_SPELL_POWER_PCT, 10, 100
         * yards). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker summoned; the step lasts 3.0 s;
         *  2. at 3.3 s: who holds 53646 is read, and the friend's aura (its type and amount); the Voidwalker is ended as a
         *     dismissed demon is (EndSummonedDemon); the step lasts 1.5 s;
         *  3. at 4.8 s: who holds 53646 is read; he and the friend leave the group; the step lasts 1.0 s.
         *
         * `pact`: `pact=held=<1 when the Voidwalker held 53646>/<he>/<the friend>,friend=<the aura type of the friend's
         * 53646>/<its amount>,after=<1 when the Voidwalker still held it>/<he>/<the friend>` (the demon read after it is
         * gone: 0). OK at `held=1/1/1,friend=317/10,after=0/0/0` (the text: "your summoned demon grants the Demonic Pact
         * effect to all nearby friendly party and raid members. The Demonic Pact effect increases spell power by $53646s1%",
         * 10; the area aura of a pet reads its owner's group, and the holders of the owner and the friend end with the
         * demon). The master at the same world agrees: a proof line of the world's row.
         */
        class WarlockDemonicPact : public WarlockKeeperScenario
        {
        public:
            WarlockDemonicPact() : WarlockKeeperScenario("warlock-demonic-pact", 1352, "pact") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kDismissMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kDemonicPact, kDemonicPactAura });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockKeeperScenario::AfterStage(p);
                PutAura(&p, kDemonicPact);
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                float const y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
                m_rec.Note("Demonic Pact (" + U(kDemonicPact) + ") put on him by call: " + (p.HasAura(kDemonicPact) ? "held" : "not held") +
                           "; the friend, a level " + U(kFriendLevel) + " mage, " + (m_friend ? "spawned" : "was not spawned") + " in his group");
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (k == kSummon)
                {
                    reads["friend"] = friendPlayer ? 1 : 0;
                    reads["talent"] = Holds(p, kDemonicPact);
                    Pet* demon = SummonDemon(*p, DEMON_VOIDWALKER);
                    reads["made"] = demon && demon->GetEntry() == kVoidwalkerEntry ? 1 : 0;
                    m_rec.Note(std::string("the summon made ") + (reads["made"] ? "the Voidwalker" : "no such demon"));
                    return;
                }
                Pet* demon = p->GetPet();
                reads["onDemon"] = Holds(demon, kDemonicPactAura);
                reads["onHim"] = Holds(p, kDemonicPactAura);
                reads["onFriend"] = Holds(friendPlayer, kDemonicPactAura);
                Aura const* aura = friendPlayer ? friendPlayer->GetAura(kDemonicPactAura, EFFECT_INDEX_0) : NULL;
                reads["friendType"] = aura ? int64(aura->GetModifier()->m_auraname) : 0;
                reads["friendAmount"] = aura ? int64(aura->GetModifier()->m_amount) : 0;
                m_rec.Note("53646 held by the Voidwalker " + std::to_string(reads["onDemon"]) + ", by him " + std::to_string(reads["onHim"]) +
                           ", by the friend " + std::to_string(reads["onFriend"]) + "; the friend's aura type " + std::to_string(reads["friendType"]) +
                           ", amount " + std::to_string(reads["friendAmount"]));
                if (k == kDismiss)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Voidwalker ended as a dismissed demon is");
                }
                else if (k == kEnd)
                {
                    LeaveTheGroup(p, friendPlayer);
                }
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
                ran = ran && Kept(st, kSummon, "friend") == 1 && Kept(st, kSummon, "talent") == 1 && Kept(st, kSummon, "made") == 1;
                std::string const value = "pact=held=" + std::to_string(Kept(st, kDismiss, "onDemon")) + "/" + std::to_string(Kept(st, kDismiss, "onHim")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "onFriend")) + ",friend=" + std::to_string(Kept(st, kDismiss, "friendType")) + "/" +
                                          std::to_string(Kept(st, kDismiss, "friendAmount")) + ",after=" + std::to_string(Kept(st, kEnd, "onDemon")) + "/" +
                                          std::to_string(Kept(st, kEnd, "onHim")) + "/" + std::to_string(Kept(st, kEnd, "onFriend"));
                bool const ok = ran && Kept(st, kDismiss, "onDemon") == 1 && Kept(st, kDismiss, "onHim") == 1 && Kept(st, kDismiss, "onFriend") == 1 &&
                                Kept(st, kDismiss, "friendType") == kAuraType && Kept(st, kDismiss, "friendAmount") == kPercent &&
                                Kept(st, kEnd, "onDemon") == 0 && Kept(st, kEnd, "onHim") == 0 && Kept(st, kEnd, "onFriend") == 0;
                std::string const detail =
                    "Demonic Pact (" + U(kDemonicPact) + ") gives the Voidwalker " + U(kDemonicPactAura) + " (the world's pet aura row), which the demon spreads "
                    "to his group as +10 percent spell power (aura type 317, the text \"your summoned demon grants the Demonic Pact effect to all nearby "
                    "friendly party and raid members\"), and which leaves all three with the demon";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonicPact = 47236;
            static constexpr uint32 kDemonicPactAura = 53646;
            static constexpr int64 kAuraType = 317;             ///< SPELL_AURA_MOD_SPELL_POWER_PCT: the aura of 53646's first effect
            static constexpr int64 kPercent = 10;               ///< its amount: the spell power the Demonic Pact effect gives (the text "increases spell power by $53646s1%")
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr uint32 kSummonMs = 3000;
            static constexpr uint32 kDismissMs = 1500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kDismiss = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }

            ObjectGuid m_friend;
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored
        };
    }

    void RegisterWarlockDemonKeepersScenarios(Runner& r)
    {
        r.Register(new WarlockHealthFunnelTalent());
        r.Register(new WarlockSoulLinkGlyph());
        r.Register(new WarlockDemonSoulVoidwalker());
        r.Register(new WarlockDemonicPact());
    }
}
