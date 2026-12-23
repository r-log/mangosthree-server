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
#include "spells/SpellCooldownMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinAvengingWrath.cpp
 * @brief The scenario of Avenging Wrath with Sanctified Wrath (2060): a paladin who knows a rank of the talent casts
 * Hammer of Wrath at a Camel at full health while Avenging Wrath lasts, and not once it has ended or without the rank.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2060 casts, holds or teaches beyond the base prints (the seals, the auras
        /// and what they trigger): Avenging Wrath (31884), Sanctified Wrath's aura (57318) and its three ranks (53375,
        /// 53376, 90286) and Hammer of Wrath (24275), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& AvengingWrathPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57318: 26 fields, fnv ae6fe1ae
{ 57318, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53375: 49 fields, fnv 94932fc6
{ 53375, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53376: 49 fields, fnv 779f77be
{ 53376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -60000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90286: 49 fields, fnv c31e4dce
{ 90286, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -40000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2060 `paladin-avenging-wrath`: a level 85 human paladin with no talents, taught Sanctified Wrath's third
         * rank (53376), Avenging Wrath (31884) and Hammer of Wrath (24275), and the Camel three yards ahead at full
         * health. Seven steps, each acting at its start, his mana full and the cooldowns of the spell it casts taken
         * off first (each cast is made as the cast handler makes it, CastAsHandler; a refusal is read from the step's
         * own SMSG_CAST_FAILED), the Camel's health set to its maximum before each Hammer of Wrath. Only the cooldowns
         * of the spell cast are taken off: Sanctified Wrath's own cooldown (57318, 180 s, started by every cast,
         * triggered ones too) is never cleared by the scenario, and the stepped clock never runs it out:
         *  - 0: Avenging Wrath at himself: its holder and Sanctified Wrath's aura (57318) on him;
         *  - 1: Hammer of Wrath at the Camel at full health, his plain hit armed: taken or refused;
         *  - 2: a wait of 21 s, past Avenging Wrath's 20 s;
         *  - 3: both holders read, then Hammer of Wrath at the Camel at full health: taken or refused;
         *  - 4: the second Avenging Wrath with the rank, only 31884 made ready (57318's cooldown stands: whether the
         *    store holds it is noted): 57318 on him again, then Hammer of Wrath at the Camel: taken or refused;
         *  - 5: Avenging Wrath's holder taken off him by call (the remove row takes 57318 with it), the rank taken off
         *    him by call (Player::removeSpell), Avenging Wrath at himself again: both holders read, then Hammer of
         *    Wrath at the Camel: taken or refused;
         *  - 6: a last wait.
         * Hammer of Wrath is usable on a target with 20 percent of its health or less (its target aura state, 24275's
         * data, and the health check of Spell::CheckCast, which the spell's visual 7250 names); Sanctified Wrath's aura
         * (an ignore-unit-state aura of misc 127 on its class mask) lets both pass, and goes with the holder of
         * Avenging Wrath. The talent shortens Avenging Wrath's cooldown to 120 s, under 57318's own 180 s: the second
         * cast reads the aura only when the row takes that cooldown off him first.
         *
         * `avengingWrath`: `rank=<buff>/<hammer>,after=<buff>/<hammer>,again=<buff>/<hammer>,none=<buff>/<hammer>` (one
         * line): `buff` is `held` or `none` for 57318 on him, `hammer` is `taken` or the cast's refusal. OK at
         * `rank=held/taken,after=none/target-aurastate,again=held/taken,none=none/target-aurastate`: with the rank
         * 57318 is held with each Avenging Wrath, the second one included, and Hammer of Wrath is taken at full health,
         * and neither once the holder ended or without the rank. At the W1 master with world 22.16.046 the aura is
         * never cast (its apply path looks for a dummy aura the 4.3.4 talent does not hold) and the target aura state
         * refuses every cast: `rank=none/target-aurastate,after=none/target-aurastate,again=none/target-aurastate,
         * none=none/target-aurastate` (BUG).
         */
        class PaladinAvengingWrath : public PaladinProofScenario
        {
        public:
            PaladinAvengingWrath() : PaladinProofScenario("paladin-avenging-wrath", 2060, "avengingWrath") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRankThree, kAvengingWrath, kHammerOfWrath }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kWaitStep ? kLongMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AvengingWrathPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ranked"] = p->HasSpell(kRankThree) ? 1 : 0;
                switch (k)
                {
                    case kCastStep:
                        reads["cast"] = Cast(k, *p, kAvengingWrath, *p);
                        ReadWrath(reads, *p);
                        break;
                    case kHammerStep:
                        reads["cast"] = CastHammer(k, *p, *camel);
                        break;
                    case kAfterStep:
                        ReadWrath(reads, *p);
                        reads["cast"] = CastHammer(k, *p, *camel);
                        break;
                    case kAgainStep:
                        {
                            // only 31884's cooldowns are taken off (Cast): 57318's stands, as the first cast left it
                            auto const& stored = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                            reads["stored"] = stored.find(kSanctifiedWrathAura) != stored.end() ? 1 : 0;
                            reads["cast"] = Cast(k, *p, kAvengingWrath, *p);
                            ReadWrath(reads, *p);
                            reads["hammer"] = CastHammer(k, *p, *camel);
                            m_rec.Note(std::string("57318's cooldown stored before the second cast: ") +
                                       Word(reads["stored"] == 1));
                        }
                        break;
                    case kWithoutStep:
                        p->Auras().RemoveAurasDueToSpell(kAvengingWrath);
                        p->removeSpell(kRankThree, false, false);
                        reads["ranked"] = p->HasSpell(kRankThree) ? 1 : 0;
                        reads["cast"] = Cast(k, *p, kAvengingWrath, *p);
                        ReadWrath(reads, *p);
                        reads["hammer"] = CastHammer(k, *p, *camel);
                        break;
                    default:
                        break;
                }
                if (k == kCastStep || k == kAfterStep || k == kAgainStep || k == kWithoutStep)
                {
                    m_rec.Note("step " + U(k + 1) + ": his Avenging Wrath " + Word(reads["wrath"] == 1) +
                               ", Sanctified Wrath's aura " + Word(reads["buff"] == 1) + ", the rank known " +
                               Word(reads["ranked"] == 1));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kCastStep, "ranked") != 1 || Kept(st, kWithoutStep, "ranked") != 0)
                {
                    return "INVALID(the rank was not known at the first cast, or was known at the last)";
                }
                // each Avenging Wrath cast must have been taken and held, and each Hammer of Wrath cast made
                if (Kept(st, kCastStep, "wrath") != 1 || Kept(st, kAgainStep, "wrath") != 1 ||
                    Kept(st, kWithoutStep, "wrath") != 1 || Kept(st, kAfterStep, "wrath") != 0)
                {
                    return "INVALID(his Avenging Wrath was not held after the casts and gone after 21 s)";
                }
                if (CastFailedResult(kCastStep, kAvengingWrath) != -1 ||
                    CastFailedResult(kAgainStep, kAvengingWrath) != -1 ||
                    CastFailedResult(kWithoutStep, kAvengingWrath) != -1)
                {
                    return "INVALID(a cast of Avenging Wrath was refused: " +
                           RefusalName(CastFailedResult(kCastStep, kAvengingWrath)) + "/" +
                           RefusalName(CastFailedResult(kAgainStep, kAvengingWrath)) + "/" +
                           RefusalName(CastFailedResult(kWithoutStep, kAvengingWrath)) + ")";
                }
                std::string const value =
                    "rank=" + Pair(st, kCastStep, kHammerStep) + ",after=" + Pair(st, kAfterStep, kAfterStep) +
                    ",again=" + Pair(st, kAgainStep, kAgainStep) + ",none=" + Pair(st, kWithoutStep, kWithoutStep);
                bool const ok = value == kWanted;
                std::string const detail =
                    "with a rank of Sanctified Wrath his aura 57318 stands with Avenging Wrath, the second cast with "
                    "the aura's own cooldown still stored included, and Hammer of Wrath is taken at a Camel at full "
                    "health; once the holder ended after 21 s, or without the rank, 57318 is not held and the cast is "
                    "refused for the target's health (the target aura state)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The cast of `spell` at `at` as the cast handler takes it, his mana full and the spell's cooldowns off
            /// first; 1 when the spellbook took it, 0 when it refused it.
            int64 Cast(uint32 k, Player& p, uint32 spell, Unit& at)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                return CastAsHandler(&p, spell, &at, uint8(k + 1)) ? 1 : 0;
            }

            /// Hammer of Wrath at the Camel with its health full and a plain hit armed (a melee-class spell).
            int64 CastHammer(uint32 k, Player& p, Creature& camel)
            {
                camel.SetHealth(camel.GetMaxHealth());
                DropForced();
                ForceCleanHit(p);
                int64 const taken = Cast(k, p, kHammerOfWrath, camel);
                p.Combat().AttackStop();
                return taken;
            }

            /// Whether Avenging Wrath and Sanctified Wrath's aura are on him, kept in the step's reads.
            static void ReadWrath(std::map<std::string, int64>& reads, Player& p)
            {
                reads["wrath"] = Holds(&p, kAvengingWrath);
                reads["buff"] = Holds(&p, kSanctifiedWrathAura);
            }

            /// `<buff>/<hammer>` of step `buffStep`'s read of 57318 and step `hammerStep`'s Hammer of Wrath.
            std::string Pair(St const& st, uint32 buffStep, uint32 hammerStep) const
            {
                int32 const refusal = CastFailedResult(hammerStep, kHammerOfWrath);
                return std::string(Kept(st, buffStep, "buff") == 1 ? "held" : "none") + "/" +
                       (refusal == -1 ? std::string("taken") : RefusalName(refusal));
            }

            static constexpr uint32 kAvengingWrath = 31884;
            static constexpr uint32 kSanctifiedWrathAura = 57318;
            static constexpr uint32 kRankThree = 53376;
            static constexpr uint32 kHammerOfWrath = 24275;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kLongMs = 21000;
            static constexpr uint32 kCastStep = 0;
            static constexpr uint32 kHammerStep = 1;
            static constexpr uint32 kWaitStep = 2;
            static constexpr uint32 kAfterStep = 3;
            static constexpr uint32 kAgainStep = 4;
            static constexpr uint32 kWithoutStep = 5;
            static constexpr size_t kSteps = 7;

            /// The value the line reads at the head.
            static constexpr char const* kWanted =
                "rank=held/taken,after=none/target-aurastate,again=held/taken,none=none/target-aurastate";
        };
    }

    void RegisterPaladinAvengingWrathScenarios(Runner& r)
    {
        r.Register(new PaladinAvengingWrath());
    }
}
