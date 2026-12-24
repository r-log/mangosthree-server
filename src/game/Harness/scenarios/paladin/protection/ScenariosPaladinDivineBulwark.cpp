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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/StagedWarriorScenario.h"
#include "combat/ThreatManager.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinDivineBulwark.cpp
 * @brief The scenarios of the Protection block: the mastery's block chance keeps its fraction (2197) and Holy Shield
 * makes no threat of its own (2198).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what the two scenarios stage beyond the base prints: Divine Bulwark (76671), the
        /// Paladin Mastery passive (86474), Holy Shield (20925) and Sanctuary rank 3 (84629) with
        /// the energize it triggers (84627, which a forced block can fire), as prints.py writes them from the client
        /// data.
        std::vector<SpellPrint> const& BulwarkPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 76671: 49 fields, fnv 0a478e2f
{ 76671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBonusCoefficient", 1074790400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 225 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20925: 26 fields, fnv a8c1dd5d
{ 20925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 150 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * What the two block scenarios share: a level 85 human paladin staged as a Protection paladin (ProtPath(): the
         * tree's first talent names Protection his primary tree), Divine Bulwark and the Mastery passive in his kit
         * (ProtMasteryKit()), Block (107: it sets the 30 percent a block takes), a one-hander and a shield in his
         * hands in the act, his armor off and the Camel's damage pinned to 100 (the swing's total is then known), and
         * every Camel swing at him forced. The act is step 0, 1.5 s long; step 1 is the read.
         */
        class BulwarkScenario : public PaladinProofScenario
        {
        public:
            BulwarkScenario(char const* name, int order, char const* category)
                : PaladinProofScenario(name, order, category) {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(ProtMasteryKit(), { kBlockSpell });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kEndMs) }; }

            std::vector<SpellPrint> Prints() const override { return BulwarkPrints(); }

            /// His gear staged in the act, his block field updated by call: true when his one-hander and shield are
            /// held and he can block.
            bool StageGear(Player& p)
            {
                bool const shield = GiveOneHandAndShield(p);
                p.UpdateBlockPercentage();
                m_rec.Note(std::string("his one-hander and shield ") + (shield ? "held" : "not both held") + ", he " +
                           (p.CanBlock() ? "can" : "cannot") + " block");
                return shield && p.CanBlock();
            }

            /// His block chance (PLAYER_BLOCK_PERCENTAGE) in hundredths.
            static int64 BlockHundredths(Player const& p)
            {
                return int64(std::llround(double(p.GetFloatValue(PLAYER_BLOCK_PERCENTAGE)) * 100.0));
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kHolyShield = 20925;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;
        };

        /**
         * S2197 `paladin-divine-bulwark`: the staging above with a mastery rating of 412 (2.298 points at 179.28 a
         * point: 10.298 points with the passive's 8), his shield held. The block field is read with Divine Bulwark
         * (76671, effect 0: aura 51, coefficient 2.25 a point) and, the holder taken off by call and the field updated,
         * without it: the difference is the mastery's part, in hundredths of a percent.
         *
         * `divineBulwark`: `gain=<hundredths>`. OK at `gain=2317`: 2.25 of 10.298 points is 23.17 percent, the
         * fraction kept (the client's rule for a mastery: 10.3 points give 23.175). On the master the amount is the
         * aura's whole number, `gain=2300` (BUG). INVALID when his gear, his mastery or the holder did not hold.
         */
        class PaladinDivineBulwark : public BulwarkScenario
        {
        public:
            PaladinDivineBulwark() : BulwarkScenario("paladin-divine-bulwark", 2197, "divineBulwark") {}

        protected:
            int32 MasteryRating() const override { return kRating; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != kActStep || atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["gear"] = StageGear(*p) ? 1 : 0;
                reads["mastery"] = int64(std::llround(double(p->GetFloatValue(PLAYER_MASTERY)) * 10000.0));
                reads["held"] = Holds(p, kBulwark);
                reads["amount"] = int64(FirstAmount(*p, kBulwark));
                reads["with"] = BlockHundredths(*p);
                p->Auras().RemoveAurasDueToSpell(kBulwark);
                p->UpdateBlockPercentage();
                reads["without"] = BlockHundredths(*p);
                reads["off"] = Holds(p, kBulwark);
                m_rec.Note("his mastery " + std::to_string(reads["mastery"]) + " ten-thousandths of a point; the aura "
                           "holds the whole " + std::to_string(reads["amount"]) + "; block chance " +
                           std::to_string(reads["with"]) + " with it, " + std::to_string(reads["without"]) +
                           " without it (hundredths of a percent)");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const gain = Kept(st, kActStep, "with") - Kept(st, kActStep, "without");
                if (Kept(st, kActStep, "gear") != 1 || Kept(st, kActStep, "held") != 1 ||
                    Kept(st, kActStep, "off") != 0 || Kept(st, kActStep, "amount") <= 0)
                {
                    return "gain=" + std::to_string(gain) + "(INVALID: his gear, Divine Bulwark or its amount did "
                           "not hold as the act needs)";
                }
                double const points = double(Kept(st, kActStep, "mastery")) / 10000.0;
                int64 const whole = int64(std::floor(double(kCoefficient) * points)) * 100;
                int64 const want = int64(std::llround(double(kCoefficient) * points * 100.0));
                std::string const value = "gain=" + std::to_string(gain);
                if (want == whole)
                {
                    return value + "(INVALID: the staged mastery " + std::to_string(points) + " gives the whole "
                           "number and the fraction the same part)";
                }
                std::string const detail =
                    "Divine Bulwark gives 2.25 of the mastery's " + std::to_string(points) + " points to his block "
                    "chance, " + std::to_string(want) + " hundredths of a percent with its fraction (the old whole "
                    "number gave " + std::to_string(whole) + ")";
                return value + (gain == want ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Divine Bulwark, effect 0 (aura 51): the coefficient of its block chance a mastery point, 2.25 (the 4.3.4
            /// client data).
            static constexpr float kCoefficient = 2.25f;
            static constexpr uint32 kBulwark = 76671;
            /// 2.298 points at 179.28 rating a point (gtCombatRatings, level 85).
            static constexpr int32 kRating = 412;
        };

        /**
         * S2198 `paladin-holy-shield`: the staging above, the Camel's damage 100 and his armor off, held in combat
         * with the Camel. The Camel's white swing forced to a block, without and with Holy Shield (20925, aura 150:
         * 20 more percent of the hit stopped, 10 s): the blocked part as a percent of the swing's total
         * (Sanctuary's damage reduction moves the total, not the percent). Then, between the two swings with none
         * made between them, the Camel's threat list value of him before and after the cast of Holy Shield.
         *
         * `holyShield`: `blocked=<percent without>/<percent with>,threat=<the cast's threat, signed>`. OK at
         * `blocked=30/50,threat=+0`: a block stops 30 percent and Holy Shield 50, and its cast makes no threat. On the
         * old world row (20 threat, spell_threat) the cast makes `threat=+20` (BUG).
         */
        class PaladinHolyShield : public BulwarkScenario
        {
        public:
            PaladinHolyShield() : BulwarkScenario("paladin-holy-shield", 2198, "holyShield") {}

        protected:
            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != kActStep || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["gear"] = StageGear(*p) ? 1 : 0;
                StageMaxHealth(*p, kHealth);
                reads["armorOff"] = NoArmor(*p) ? 1 : 0;
                reads["pinned"] = CamelDamage(*camel, uint32(kSwingTotal)) ? 1 : 0;
                HoldInCombat(*p, *camel);

                Swing(*p, *camel, "plain", reads);
                float const before = camel->Combat().GetThreatManager().getThreat(p);
                ReadyAgain(*p, kHolyShield);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                reads["cast"] = CastAsHandler(p, kHolyShield, p, uint8(k + 1)) == kHolyShield ? 1 : 0;
                float const after = camel->Combat().GetThreatManager().getThreat(p);
                reads["held"] = Holds(p, kHolyShield);
                reads["before"] = int64(std::llround(double(before)));
                reads["threat"] = int64(std::llround(double(after) - double(before)));
                Swing(*p, *camel, "shield", reads);
                m_rec.Note("the Camel's threat list value of him " + std::to_string(reads["before"]) + " before the "
                           "cast, " + std::to_string(reads["threat"]) + " more after it, no swing between");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const plain = Kept(st, kActStep, "plainPct");
                int64 const shield = Kept(st, kActStep, "shieldPct");
                int64 const threat = Kept(st, kActStep, "threat");
                std::string const value = "blocked=" + std::to_string(plain) + "/" + std::to_string(shield) +
                                          ",threat=" + (threat >= 0 ? "+" : "") + std::to_string(threat);
                if (Kept(st, kActStep, "gear") != 1 || Kept(st, kActStep, "armorOff") != 1 ||
                    Kept(st, kActStep, "pinned") != 1 || Kept(st, kActStep, "plainOk") != 1 ||
                    Kept(st, kActStep, "shieldOk") != 1 || Kept(st, kActStep, "cast") != 1 ||
                    Kept(st, kActStep, "held") != 1 || Kept(st, kActStep, "before") <= 0 ||
                    CastFailedResult(kActStep, kHolyShield) != -1)
                {
                    return value + "(INVALID: his gear or armor, the Camel's damage, a swing forced to a block that "
                           "was read from its log, the cast of Holy Shield or the threat before it did not hold as "
                           "the act needs; the notes name which)";
                }
                bool const ok = plain == 30 && shield == 50 && threat == 0;
                std::string const detail =
                    "a block stops 30 percent of the swing and Holy Shield 50, and the cast of Holy Shield makes no "
                    "threat of its own";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One white swing of the Camel at him forced to a block, read from its own log: whether it was that
            /// block of the pinned total, and the blocked part as a percent of the total.
            void Swing(Player& p, Creature& camel, char const* name, std::map<std::string, int64>& reads)
            {
                p.SetHealth(p.GetMaxHealth());
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
                bool const ok = swing.answered && swing.logged && swing.outcome == MELEE_HIT_BLOCK && swing.total > 0;
                reads[std::string(name) + "Ok"] = ok ? 1 : 0;
                reads[std::string(name) + "Pct"] =
                    swing.total > 0 ? int64(std::llround(double(swing.blocked) * 100.0 / double(swing.total))) : -1;
                m_rec.Note(std::string("the ") + name + " swing blocked " + std::to_string(swing.blocked) + " of " +
                           std::to_string(swing.total));
            }

            /// The swing's total before the block, the health that keeps him alive.
            static constexpr int64 kSwingTotal = 100;
            static constexpr uint32 kHealth = 5000000;
        };
    }

    void RegisterPaladinDivineBulwarkScenarios(Runner& r)
    {
        r.Register(new PaladinDivineBulwark());
        r.Register(new PaladinHolyShield());
    }
}
