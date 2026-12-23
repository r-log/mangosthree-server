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
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockNetherWard.cpp
 * @brief Nether Ward's scenario: Nether Ward (91713) and Nether Protection's second rank (30301) with Fel Armor and
 * Shadow Ward taught too. Order 1367.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1367 `warlock-nether-ward-protection`: Nether Ward (91713) and Nether Protection's second rank (30301), taught as
         * spells with their auras put on him by call when learning left him without them, with Fel Armor (28176) and Shadow
         * Ward (6229) taught too, on the same warlock; Camel A six yards ahead, Precision put on it by call so that its
         * Frostbolt cannot miss. His mana is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Fel Armor at himself (CastAsHandler, an instant cast); the step's read finds its third effect, the
         *     override of Shadow Ward, and its amount; the step lasts 2.2 s;
         *  2. at 2.5 s: Shadow Ward cast as the client casts it (CastAsClient: CMSG_CAST_SPELL of 6229, which the cast handler
         *     swaps for the spell the armor's override names); the cast's SMSG_SPELL_GO names the spell cast; the step's read
         *     finds the holders of 91711 and 6229 on him and the absorb Nether Ward holds; the step lasts 2.0 s;
         *  3. to 8. at 4.5 s and every 1.5 s: the Camel casts Frostbolt (116) at him, triggered, six times: its hit is the
         *     engine's, so its absorb and its procs are too; the step's read finds Nether Protection's buff (54372);
         *  9. at 13.5 s: the buff's amount and time left are read, and the ward's absorb left; the step lasts 0.8 s;
         * 10. at 14.3 s: his 91713 taken off by call, which the armor's amount follows (read at the step's read); the step
         *     lasts 0.8 s;
         * 11. at 15.1 s: his 91713 put on him again by call, the armor's amount read again at the read; the step lasts 0.8 s;
         * 12. at 15.9 s: the step marks the end.
         *
         * `netherWard`: `netherWard=override=<the amount of Fel Armor's third effect>,cast=<the spell of the cast of the
         * client's 6229>,absorbed=<the part of the first Frostbolt the ward took>,follows=<the amount after the talent was
         * taken off>/<the amount after it was put on again>;protection=<the casts of 54372 over the six Frostbolts>/6,amount=<the
         * buff's amount at the end, 0 for none>`. OK at `netherWard=override=91711,cast=91711,absorbed=<n>,follows=6229/
         * 91711;protection=<count>/6,amount=-30`: with Nether Ward the armor's override names Nether Ward's absorb (the data's
         * own 6112 names no spell, the retail sniff shows 6229 for a warlock without the talent), the client's cast of Shadow
         * Ward is swapped for it, the Camel's Frostbolt (Frost: the Shadow Ward absorbs none of it, Nether Ward every magic
         * school) is absorbed in full by it, and each hit it absorbs gives Nether Protection a chance (50 percent, counted and
         * not judged) to put 54372 on him for 12000 ms at the second rank's 30; the armor follows the talent when it is taken
         * off and put on with the armor up. The master, at world 22.16.028, keeps the data's 6112, casts the Shadow Ward
         * itself, which takes none of the Frost hit, and reaches its legacy handler for Nether Protection's dummy aura, which
         * casts nothing: `netherWard=override=6112,cast=6229,absorbed=0,follows=6112/6112;protection=0/6,amount=0` (BUG).
         */
        class WarlockNetherWardProtection : public WarlockHavocWardsScenario
        {
        public:
            WarlockNetherWardProtection() : WarlockHavocWardsScenario("warlock-nether-ward-protection", 1367, "wards") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFelArmor, kShadowWard, kNetherWardTalent, kNetherProtection }; }
            std::vector<uint32> PassiveTalents() const override { return { kNetherWardTalent, kNetherProtection }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(kArmorMs), Wait(kWardMs) };
                for (uint32 i = 0; i < kFrostbolts; ++i)
                {
                    steps.push_back(Wait(kBoltMs));
                }
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kReadsMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kFelArmor, kNetherWardTalent, kNetherWard, kShadowWard, kNetherProtection, kProtectionFrost, kFrostbolt });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kArmorStep)
                    {
                        reads["override"] = AmountAt(p, kFelArmor, EFFECT_INDEX_2);
                        m_rec.Note("after Fel Armor: his " + U(kFelArmor) + " " + HolderOf(p, kFelArmor) + ", its override amount " + std::to_string(reads["override"]));
                    }
                    else if (k == kWardStep)
                    {
                        ReadHolder(reads, p, kNetherWard, own, "nw");
                        ReadHolder(reads, p, kShadowWard, own, "sw");
                        m_rec.Note("after the client's Shadow Ward: his " + U(kNetherWard) + " " + HolderOf(p, kNetherWard) + ", absorbing " + std::to_string(reads["nw.amount"]) +
                                   "; his " + U(kShadowWard) + " " + HolderOf(p, kShadowWard));
                    }
                    else if (k >= kFirstBoltStep && k < kFirstBoltStep + kFrostbolts)
                    {
                        ReadHolder(reads, p, kProtectionFrost, own, "pb");
                        m_rec.Note("after Frostbolt " + std::to_string(k - kFirstBoltStep + 1) + ": his " + U(kProtectionFrost) + " " + HolderOf(p, kProtectionFrost) + ", time left " +
                                   std::to_string(reads["pb.left"]) + " ms");
                    }
                    else if (k == kLoseStep || k == kRelearnStep)
                    {
                        reads["follow"] = AmountAt(p, kFelArmor, EFFECT_INDEX_2);
                        m_rec.Note(std::string(k == kLoseStep ? "after his 91713 was taken off" : "after his 91713 was put on again") + ": Fel Armor's override amount " +
                                   std::to_string(reads["follow"]));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!camel)
                {
                    m_rec.Note("the Camel did not spawn");
                    return;
                }
                if (k == kArmorStep)
                {
                    // the world's row of the second rank, which is a copy of the first rank's (the talent's ranks make the chain)
                    SpellProcEventEntry const* row = sSpellMgr.GetSpellProcEvent(kNetherProtection);
                    reads["row.flags"] = row ? int64(row->procFlags) : int64(-1);
                    reads["row.ex"] = row ? int64(row->procEx) : int64(-1);
                    reads["row.chance"] = row ? int64(row->customChance) : int64(-1);
                    m_rec.Note("the proc row of " + U(kNetherProtection) + ": flags " + std::to_string(reads["row.flags"]) + ", extra " + std::to_string(reads["row.ex"]) +
                               ", chance " + std::to_string(reads["row.chance"]));
                    PutAura(camel, kPrecision);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kFelArmor, p, uint8(k + 1)));
                    m_rec.Note("Precision put on the Camel by call; he casts Fel Armor at himself: cast " + U(uint32(reads["cast"])) + "; his " + U(kNetherWardTalent) + " " +
                               HolderOf(p, kNetherWardTalent) + ", his " + U(kNetherProtection) + " " + HolderOf(p, kNetherProtection));
                }
                else if (k == kWardStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsClient(p, kShadowWard, p, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Ward as the client casts it: sent " + U(uint32(reads["cast"])));
                }
                else if (k >= kFirstBoltStep && k < kFirstBoltStep + kFrostbolts)
                {
                    camel->CastSpell(p, kFrostbolt, true);
                    m_rec.Note("the Camel casts Frostbolt at him, triggered; his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()));
                }
                else if (k == kEndStep)
                {
                    ReadHolder(reads, p, kProtectionFrost, own, "end");
                    ReadHolder(reads, p, kNetherWard, own, "ward");
                    m_rec.Note("at the end: his " + U(kProtectionFrost) + " " + HolderOf(p, kProtectionFrost) + ", amount " + std::to_string(reads["end.amount"]) + ", whole " +
                               std::to_string(reads["end.whole"]) + " ms; his " + U(kNetherWard) + " " + HolderOf(p, kNetherWard) + ", absorbing " + std::to_string(reads["ward.amount"]));
                }
                else if (k == kLoseStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kNetherWardTalent);
                    m_rec.Note("his " + U(kNetherWardTalent) + " taken off by call: " + HolderOf(p, kNetherWardTalent));
                }
                else if (k == kRelearnStep)
                {
                    PutAura(p, kNetherWardTalent);
                    m_rec.Note("his " + U(kNetherWardTalent) + " put on him again by call: " + HolderOf(p, kNetherWardTalent));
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kArmorStep, "cast") == int64(kFelArmor) && Kept(st, kWardStep, "cast") == int64(kShadowWard);

                // the armor's override, and the spell the client's cast of Shadow Ward comes to
                int64 const armor = Kept(st, kArmorStep, "override");
                CastPath const path = CastPathOf(kWardStep);
                uint32 const cast = path.go ? path.go : path.start;
                bool const ward = Kept(st, kWardStep, "nw.held") == 1 && Kept(st, kWardStep, "sw.held") == 0;

                // the first Frostbolt of the six: absorbed in full by the ward
                std::vector<Log> const first = LogsOf(kFirstBoltStep, kFrostbolt);
                bool const logged = first.size() == 1;
                uint32 const absorbed = logged ? first[0].absorb : 0;
                bool const full = logged && first[0].damage == 0 && first[0].absorb > 0;

                // the armor follows the talent
                int64 const lost = Kept(st, kLoseStep, "follow");
                int64 const relearned = Kept(st, kRelearnStep, "follow");

                // Nether Protection: the casts of the buff, counted over the six Frostbolts, and its amount at the end
                uint32 casts = 0;
                for (uint32 k = kFirstBoltStep; k < kFirstBoltStep + kFrostbolts; ++k)
                {
                    casts += uint32(std::count(st.seen[k].triggered.begin(), st.seen[k].triggered.end(), kProtectionFrost));
                }
                int64 const amount = Kept(st, kEndStep, "end.amount");
                int64 const shown = Kept(st, kEndStep, "end.held") == 1 ? amount : 0;
                bool const buffRight = casts == 0 ? shown == 0 : shown == -kProtectionPercent && Kept(st, kEndStep, "end.whole") == kProtectionMs;

                // the second rank reads the first rank's row of the world (flags 664232: every damage taken; extra 16387: a normal
                // or critical hit, a hit that dealt no damage too; chance 50)
                bool const row = Kept(st, kArmorStep, "row.flags") == 664232 && Kept(st, kArmorStep, "row.ex") == 16387 && Kept(st, kArmorStep, "row.chance") == 50;

                bool const ok = ran && row && armor == int64(kNetherWard) && cast == kNetherWard && ward && full &&
                                lost == int64(kShadowWard) && relearned == int64(kNetherWard) && buffRight;
                std::string const value = std::string("netherWard=override=") + std::to_string(armor) + ",cast=" + std::to_string(cast) + ",absorbed=" + std::to_string(absorbed) +
                                          ",follows=" + std::to_string(lost) + "/" + std::to_string(relearned) + ";protection=" + std::to_string(casts) + "/" + std::to_string(kFrostbolts) +
                                          ",amount=" + std::to_string(shown);
                std::string const detail =
                    "with Nether Ward (" + U(kNetherWardTalent) + ") Fel Armor's override (" + U(kFelArmor) + ", its third effect) names Nether Ward's absorb (" + U(kNetherWard) + "; the data's own " +
                    U(uint32(kDataOverride)) + " names no spell, the retail sniff shows " + U(kShadowWard) + " without the talent), the client's cast of Shadow Ward is swapped for it, it absorbs the "
                    "Camel's Frostbolt (" + U(kFrostbolt) + ", Frost) in full, and Nether Protection's second rank (" + U(kNetherProtection) + ") puts the Frost buff (" + U(kProtectionFrost) +
                    ") on him at its 30 percent for 12000 ms, at its chance of 50 percent (counted over six hits, not judged); the armor follows the talent taken off and put on; the master "
                    "keeps the data's amount, casts Shadow Ward, which takes none of a Frost hit, and its legacy handler casts no buff for the talent's dummy aura";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kArmorMs = 2200;            ///< an instant cast and its global cooldown of 1.5 s, then the margin
            static constexpr uint32 kWardMs = 2000;
            static constexpr uint32 kBoltMs = 1500;             ///< the flight of the Frostbolt (28 yards a second over 6 yards) and its procs, then the margin
            static constexpr uint32 kReadsMs = 800;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kFrostbolts = 6;
            static constexpr size_t kSteps = 12;
            static constexpr uint32 kArmorStep = 0;
            static constexpr uint32 kWardStep = 1;
            static constexpr uint32 kFirstBoltStep = 2;
            static constexpr uint32 kEndStep = 8;
            static constexpr uint32 kLoseStep = 9;
            static constexpr uint32 kRelearnStep = 10;
        };
    }

    void RegisterWarlockNetherWardScenarios(Runner& r)
    {
        r.Register(new WarlockNetherWardProtection());
    }
}
