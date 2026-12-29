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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueGlyphs.cpp
 * @brief The scenarios of the glyphs of Backstab, Sinister Strike and Kick (2890), and of Gouge's facing with the
 * glyphs of Gouge and Blind (2891).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2890 `rogue-glyphs`: a level 85 orc rogue with no talents and a Camel 3 yards ahead. Each glyph's aura is
         * put on him by call before the step that reads it, every strike is a forced hit.
         *  1. and 2. Backstab (53) from behind with Glyph of Backstab (56800): a critical one, then a plain one; the
         *     energy its trigger 89765 gave;
         *  3. and 4. Sinister Strike (1752) with Glyph of Sinister Strike (56821) and the glyph's roll forced: a plain
         *     one, then a critical one; the combo points after it (his own point is one);
         *  5. the Camel starts Spark (32110) at him; 6. Kick (1766) with Glyph of Kick (56805) stops it;
         *  7. a Kick at the idle Camel. The seconds left of Kick's cooldown after each.
         *
         * `stab=<n>,stabPlain=<n>,sinister=<n>,sinisterCrit=<n>,kick=<s>,kickIdle=<s>`. Needs the spell_proc_event rows
         * of 56800 and 56821 (procEx 3).
         */
        class RogueGlyphs : public RogueProofScenario
        {
        public:
            RogueGlyphs() : RogueProofScenario("rogue-glyphs", 2890, "rogueGlyphs") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kBackstab, kSinisterStrike, kKick }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kLeadMs), Wait(kLongMs),
                         Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 53: 72 fields, fnv a3a851f7
{ 53, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 109 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1069279085 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1766: 26 fields, fnv 4daf6710
{ 1766, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56800: 49 fields, fnv f6b5218a
{ 56800, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4672924418048 }, { "eff0.EffectTriggerSpell", 89765 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56805: 49 fields, fnv c7c2691a
{ 56805, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 6000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56821: 26 fields, fnv dba66fe8
{ 56821, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14189 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89765: 26 fields, fnv 17b21478
{ 89765, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14189: 26 fields, fnv fde0756d
{ 14189, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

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
                    if (k == kSinister || k == kSinisterCrit)
                    {
                        reads["combo"] = p->GetComboPoints();
                        m_rec.Note("his combo points after it: " + std::to_string(reads["combo"]));
                    }
                    return;
                }
                switch (k)
                {
                    case kStab:
                    case kStabPlain:
                        Stab(*p, *camel, k == kStab, reads);
                        break;
                    case kSinister:
                    case kSinisterCrit:
                        Sinister(*p, *camel, k == kSinisterCrit, reads);
                        break;
                    case kSpark:
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfSinisterStrike);
                        PutAura(p, kGlyphOfKick, p);
                        PlaceTarget(*p, *camel, 3.0f);
                        HoldInCombat(*p, *camel);
                        reads["casting"] = EnemyStartsCast(*camel, *p, kSparkSpell) ? 1 : 0;
                        break;
                    default:
                        Kick(*p, *camel, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value =
                    "stab=" + std::to_string(Kept(st, kStab, "energy")) +
                    ",stabPlain=" + std::to_string(Kept(st, kStabPlain, "energy")) +
                    ",sinister=" + std::to_string(Kept(st, kSinister, "combo")) +
                    ",sinisterCrit=" + std::to_string(Kept(st, kSinisterCrit, "combo")) +
                    ",kick=" + std::to_string(Kept(st, kKickCast, "left")) +
                    ",kickIdle=" + std::to_string(Kept(st, kKickIdle, "left"));
                bool staged = Kept(st, kSpark, "casting") == 1 && Kept(st, kKickCast, "castingBefore") == 1 &&
                              Kept(st, kKickCast, "castingAfter") == 0 && Kept(st, kKickIdle, "castingBefore") == 0;
                for (uint32 k : { kStab, kStabPlain, kSinister, kSinisterCrit, kKickCast, kKickIdle })
                {
                    staged = staged && Kept(st, k, "result") == int64(SPELL_CAST_OK);
                }
                if (!staged)
                {
                    return "INVALID(a strike was refused or the Camel's cast was not as the scenario needs: " + value +
                           ")";
                }
                bool const ok = value == "stab=5,stabPlain=0,sinister=2,sinisterCrit=2,kick=8,kickIdle=14";
                std::string const detail = "Glyph of Backstab gives 5 energy at a critical Backstab, Glyph of Sinister "
                                           "Strike a second point at a plain one too, and Glyph of Kick 4 s more with "
                                           "6 s back when the Kick stopped a cast";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStab, kStabPlain, kSinister, kSinisterCrit, kSpark, kKickCast, kKickIdle,
                kSteps
            };

            static constexpr uint32 kBackstab = 53;
            static constexpr uint32 kSinisterStrike = 1752;
            static constexpr uint32 kKick = 1766;
            static constexpr uint32 kGlyphOfBackstab = 56800;
            static constexpr uint32 kGlyphOfKick = 56805;
            static constexpr uint32 kGlyphOfSinisterStrike = 56821;
            static constexpr uint32 kBackstabEnergy = 89765;
            static constexpr uint32 kSparkSpell = 32110;    ///< the Camel's cast: 2000 ms, Nature, interruptible
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kLeadMs = 800;          ///< from the Camel's cast to Kick, inside Spark's 2000 ms
            static constexpr uint32 kLongMs = 3000;

            /// `glyph` on him once: a passive aura put on again would stand beside itself.
            static void HoldGlyph(Player& p, uint32 glyph)
            {
                if (!Holds(&p, glyph))
                {
                    PutAura(&p, glyph, &p);
                }
            }

            /// A forced-hit Backstab from behind, critical or not; read: the energy 89765 gave at it.
            void Stab(Player& p, Creature& camel, bool crit, std::map<std::string, int64>& reads)
            {
                HoldGlyph(p, kGlyphOfBackstab);
                PlaceBehind(p, camel, 3.0f);
                ReadyAgain(p, kBackstab);
                if (crit)
                {
                    ArmStrikeCrit(p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmStrike(p, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                reads["result"] = Strike(p, camel, kBackstab);
                p.Combat().AttackStop();
                DropForced();
                int64 energy = 0;
                for (int64 amount : EnergizesSince(m_rec, from, p, kBackstabEnergy))
                {
                    energy += amount;
                }
                reads["energy"] = energy;
                m_rec.Note(std::string(crit ? "a critical" : "a plain") + " Backstab: " +
                           RefusalName(int32(reads["result"])) + ", energy given " + std::to_string(energy));
            }

            /// A forced-hit Sinister Strike, critical or not, the glyph's roll forced.
            void Sinister(Player& p, Creature& camel, bool crit, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kGlyphOfBackstab);
                HoldGlyph(p, kGlyphOfSinisterStrike);
                PlaceTarget(p, camel, 3.0f);
                p.ClearComboPoints();
                ReadyAgain(p, kSinisterStrike);
                DropForcedProcs();
                ForceProcs(p, kGlyphOfSinisterStrike, true);
                if (crit)
                {
                    ArmStrikeCrit(p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmStrike(p, Combat::ForcedOutcome::Hit);
                }
                reads["result"] = Strike(p, camel, kSinisterStrike);
                p.Combat().AttackStop();
                DropForced();
                DropForcedProcs();
            }

            /// A forced-hit Kick; read: whether the Camel was casting before and after, and the seconds left of Kick.
            void Kick(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, kKick);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                reads["castingBefore"] = Casting(camel);
                int64 const now = WorldClock::NowUnixMs();
                reads["result"] = Strike(p, camel, kKick);
                reads["left"] = (p.Casting().GetSpellCooldownMgr().GetSpellCooldownDelayMs(kKick, now) + 999) / 1000;
                p.Combat().AttackStop();
                DropForced();
                reads["castingAfter"] = Casting(camel);
                EnemyCastDone(camel);
                m_rec.Note("his Kick: " + RefusalName(int32(reads["result"])) + ", the Camel casting before " +
                           std::to_string(reads["castingBefore"]) + " and after " +
                           std::to_string(reads["castingAfter"]) + ", seconds left " + std::to_string(reads["left"]));
            }

            /// Whether the Camel is casting Spark.
            static int64 Casting(Creature const& camel)
            {
                Spell const* cast = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == kSparkSpell ? 1 : 0;
            }
        };

        /**
         * S2891 `rogue-gouge-blind`: a level 85 orc rogue with no talents and two Camels, each moved before him.
         *  1. a forced-hit Gouge (1776) at the Camel facing him; 2. the same with its back to him;
         *  3. the same with Glyph of Gouge (56809);
         *  4. with Glyph of Blind (91299): his Rupture (1943, 5 points) and a friend's Rend (94009) on the Camel, then
         *     Blind (2094); read 6 s later: the two bleeds left and whether Blind holds;
         *  5. the same without the glyph at a second Camel: the first one goes home when its Blind ends.
         * The friend is a second rogue, so that the stage gives no holder of another class.
         *
         * `front=<cast result>,behind=<cast result>,glyph=<cast result>,dots=<n>,blind=<holds|broken>,
         * bare=<holds|broken>`.
         */
        class RogueGougeBlind : public RogueProofScenario
        {
        public:
            RogueGougeBlind() : RogueProofScenario("rogue-gouge-blind", 2891, "rogueGougeBlind") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kGouge, kRupture, kBlind }; }

            uint32 TargetCount() const override { return 2; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), WaitRead(kBlindMs, kReadMs),
                         WaitRead(kBlindMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1776: 72 fields, fnv 08798496
{ 1776, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 12 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 14 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 2094: 49 fields, fnv dc461f15
{ 2094, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56809: 26 fields, fnv 27323df4
{ 56809, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91299: 26 fields, fnv 020bff3c
{ 91299, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k == kBareBlind && st.targets.size() == TargetCount())
                {
                    camel = Get(st.targets[1]);
                }
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kGlyphBlind)
                    {
                        reads["dots"] = Bleeds(*p, *camel);
                        reads["holds"] = Holds(camel, kBlind);
                        m_rec.Note("6 s after Blind: bleeds " + std::to_string(reads["dots"]) + ", Blind " +
                                   std::to_string(reads["holds"]));
                    }
                    if (k == kBareBlind)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                switch (k)
                {
                    case kFront:
                        Gouge(*p, *camel, false, reads);
                        break;
                    case kBehind:
                        Gouge(*p, *camel, true, reads);
                        break;
                    case kGlyphGouge:
                        PutAura(p, kGlyphOfGouge, p);
                        Gouge(*p, *camel, true, reads);
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfGouge);
                        break;
                    case kGlyphBlind:
                        m_mate = FriendCaster(CLASS_ROGUE);
                        PutAura(p, kGlyphOfBlind, p);
                        Blind(*p, *camel, reads);
                        break;
                    default:
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfBlind);
                        Blind(*p, *camel, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                auto gouge = [&st](uint32 k)
                {
                    int32 const result = int32(Kept(st, k, "result"));
                    return result == SPELL_FAILED_NOT_INFRONT ? std::string("notInFront") : RefusalName(result);
                };
                auto blind = [&st](uint32 k)
                {
                    return std::string(Kept(st, k, "holds") == 1 ? "holds" : "broken");
                };
                std::string const value =
                    "front=" + gouge(kFront) + ",behind=" + gouge(kBehind) + ",glyph=" + gouge(kGlyphGouge) +
                    ",dots=" + std::to_string(Kept(st, kGlyphBlind, "dots")) + ",blind=" + blind(kGlyphBlind) +
                    ",bare=" + blind(kBareBlind);
                bool staged = Kept(st, kFront, "faces") == 1 && Kept(st, kBehind, "faces") == 0 &&
                              Kept(st, kGlyphGouge, "faces") == 0;
                for (uint32 k : { kGlyphBlind, kBareBlind })
                {
                    staged = staged && Kept(st, k, "bleeding") == 2 && Kept(st, k, "result") == int64(SPELL_CAST_OK) &&
                             Kept(st, k, "landed") == 1;
                }
                if (!staged)
                {
                    return "INVALID(the Camel's facing, the bleeds or Blind were not as the scenario needs: " + value +
                           ")";
                }
                bool const ok =
                    value == "front=ok,behind=notInFront,glyph=ok,dots=0,blind=holds,bare=broken";
                std::string const detail = "Gouge needs a target that faces him unless he has Glyph of Gouge, and "
                                           "Glyph of Blind takes every bleed off, so that Blind holds";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kFront, kBehind, kGlyphGouge, kGlyphBlind, kBareBlind,
                kSteps
            };

            static constexpr uint32 kGouge = 1776;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kRendBleed = 94009;     ///< the bleed of a warrior's Rend
            static constexpr uint32 kBlind = 2094;
            static constexpr uint32 kGlyphOfGouge = 56809;
            static constexpr uint32 kGlyphOfBlind = 91299;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kBlindMs = 7000;
            static constexpr uint32 kReadMs = 6000;

            /// A forced-hit Gouge at the Camel moved to face him, or to turn its back; the Gouge taken off again.
            void Gouge(Player& p, Creature& camel, bool behind, std::map<std::string, int64>& reads)
            {
                if (behind)
                {
                    PlaceBehind(p, camel, 3.0f);
                }
                else
                {
                    PlaceTarget(p, camel, 3.0f);
                }
                reads["faces"] = camel.Where().HasInArc(p.Where(), M_PI_F) ? 1 : 0;
                ReadyAgain(p, kGouge);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                reads["result"] = Strike(p, camel, kGouge);
                p.Combat().AttackStop();
                DropForced();
                camel.Auras().RemoveAurasDueToSpell(kGouge);
                m_rec.Note(std::string("Gouge, the Camel ") + (reads["faces"] ? "facing him" : "turned away") + ": " +
                           RefusalName(int32(reads["result"])));
            }

            /// Both bleeds put on the Camel, then Blind at once.
            void Blind(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.Auras().RemoveAurasDueToSpell(kBlind);
                camel.Auras().RemoveAurasDueToSpell(kRupture);
                camel.Auras().RemoveAurasDueToSpell(kRendBleed);
                PlaceTarget(p, camel, 3.0f);
                SetCombo(p, camel, 5);
                ReadyAgain(p, kRupture);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                Strike(p, camel, kRupture);
                DropForced();
                if (m_mate)
                {
                    Force(*m_mate, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    m_mate->CastSpell(&camel, kRendBleed, true);
                    m_mate->Combat().AttackStop();
                }
                reads["bleeding"] = Bleeds(p, camel);
                ReadyAgain(p, kBlind);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                reads["result"] = Strike(p, camel, kBlind);
                p.Combat().AttackStop();
                DropForced();
                reads["landed"] = Holds(&camel, kBlind);
                m_rec.Note("bleeds before Blind " + std::to_string(reads["bleeding"]) + ", Blind " +
                           RefusalName(int32(reads["result"])) + ", on the Camel " + std::to_string(reads["landed"]));
            }

            /// How many of the two bleeds the Camel holds.
            int64 Bleeds(Player const& p, Creature const& camel) const
            {
                int64 held = camel.Auras().GetSpellAuraHolder(kRupture, p.GetObjectGuid()) ? 1 : 0;
                if (m_mate && camel.Auras().GetSpellAuraHolder(kRendBleed, m_mate->GetObjectGuid()))
                {
                    ++held;
                }
                return held;
            }

            Player* m_mate = NULL;
        };
    }

    void RegisterRogueGlyphsScenarios(Runner& r)
    {
        r.Register(new RogueGlyphs());
        r.Register(new RogueGougeBlind());
    }
}
