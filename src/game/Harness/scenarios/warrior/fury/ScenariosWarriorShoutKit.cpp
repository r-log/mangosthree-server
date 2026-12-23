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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorShoutKit.cpp
 * @brief The scenario of the warrior's shouts (1858): Battle Shout and Commanding Shout standing together, the glyphs of
 * Battle, Command and Demoralizing Shout, Demoralizing Shout's reach and Challenging Shout's taunt.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Battle Shout (6673), its rage bonus (92049), Commanding Shout (469), Demoralizing Shout (1160),
        /// Challenging Shout (1161), the glyphs of Battle (58095), Command (68164) and Demoralizing Shout (58099) and Precision
        /// (13843), as prints.py writes them from the client data; the base prints (the stances, Defensive State, Victorious
        /// State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ShoutKitPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 6673: 72 fields, fnv 70500e8d
{ 6673, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92049 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 92049: 49 fields, fnv 8989968c
{ 92049, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 469: 49 fields, fnv 089d67ed
{ 469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 1080 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 92049 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1160: 26 fields, fnv 96423def
{ 1160, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1161: 26 fields, fnv 5d6f7676
{ 1161, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 11 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58095: 49 fields, fnv f47cd531
{ 58095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 120000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 68164: 49 fields, fnv 55acf477
{ 68164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 120000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58099: 49 fields, fnv 3167f9c5
{ 58099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1858 `warrior-shout-kit`: a level 85 human warrior in Battle Stance, taught Battle Shout (6673), Commanding Shout
         * (469), Demoralizing Shout (1160) and Challenging Shout (1161), with Precision (13843) on him so that the shouts
         * that harm cannot miss, in a group with two friends (level 85 priests): one four yards to his side and one forty
         * (beyond the shouts' 30 yards, inside the 45 of a shout with its glyph). A Camel stands three yards ahead (A) and a
         * second twelve yards from him (B, beyond Demoralizing Shout's 10 yards and inside its 15 with the glyph). Every step
         * is a wait whose act is the cast, 2.5 s apart (the cooldowns of the casts are taken off him by call: the stepped
         * clock never runs them out, and Battle Shout and Commanding Shout share a category):
         *  1. Battle Shout, his rage set to 0 first: who holds it, the rage after it, its duration;
         *  2. Commanding Shout, his rage set to 0 first: who holds either, the rage after it, its duration;
         *  3. both shouts taken off the three, Glyph of Battle (58095) put on him by call, Battle Shout: its duration, and
         *     whether the friend forty yards away holds it;
         *  4. both shouts taken off, Glyph of Command (68164) put on him by call, Commanding Shout: the same;
         *  5. Demoralizing Shout at A: who holds it, its duration;
         *  6. the shout taken off both Camels, Glyph of Demoralizing Shout (58099) put on him by call, Demoralizing Shout again;
         *  7. Challenging Shout, a plain hit forced: whether A holds the taunt and for how long.
         * The client's texts: Battle Shout "increases Strength and Agility of all raid and party members within 30 yards by 15,
         * and generates 20 Rage" (92049, an energize of 200 in the engine's tenths, with aura 94 for 6 s), Commanding Shout the
         * same for Stamina; the glyphs add 120 s (Demoralizing's 15 s) and half the area; Challenging Shout "forces all enemies
         * within 10 yards to focus attacks on you for 6 sec". The retail 4.3.4 sniff (build 15595, 2012-05-28) casts Battle Shout
         * with 240000 ms in 129 rows (packet 20495) and 92049's 200 after 18 of 18.
         *
         * `shouts`: `battle=<him>/<near>/<far>,both=<Battle on him>/<Battle on the near friend>/<Commanding on him>/<on the near
         * friend>,rage=<after Battle>/<after Commanding>,glyph=<Battle's ms>/<Commanding's ms>,far=<the far friend holds Battle>/
         * <Commanding>,demo=<A>/<B> <ms>,demoGlyph=<A>/<B> <ms>,challenge=<A holds it> <ms>`. OK at `battle=1/1/0,both=1/1/1/1,
         * rage=200/200,glyph=240000/240000,far=1/1,demo=1/0 30000,demoGlyph=1/1 45000,challenge=1 6000`. The master has
         * Commanding Shout take Battle Shout off (the one-shout-per-caster rule): `both=0/0/1/1` (BUG).
         */
        class WarriorShoutKit : public WarriorPartyScenario
        {
        public:
            WarriorShoutKit() : WarriorPartyScenario("warrior-shout-kit", 1858, "shouts") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBattleShout, kCommandingShout, kDemoralizingShout, kChallengingShout }; }

            /// B twelve yards from the warrior: nine yards behind A, who stands three yards ahead of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(9.0f, 0.0f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                PutAura(&p, kPrecision, &p);
                m_near = ObjectGuid();
                m_far = ObjectGuid();
                if (Player* mate = JoinParty(p, kNearSide, kMateLevel))
                {
                    m_near = mate->GetObjectGuid();
                }
                if (Player* mate = JoinParty(p, kFarSide, kMateLevel))
                {
                    m_far = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(k == kPrep || k == kEnd ? kShortMs : kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ShoutKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* mate = sPlayerRegistry.Find(m_near);
                Player* distant = sPlayerRegistry.Find(m_far);
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                switch (k)
                {
                    case kPrep:
                        reads["stance"] = p->GetShapeshiftForm() == FORM_BATTLESTANCE ? 1 : 0;
                        reads["party"] = PartyMembers(*p);
                        reads["mates"] = (mate ? 1 : 0) + (distant ? 1 : 0);
                        reads["farYd"] = distant ? int64(std::lround(p->Where().DistanceTo(distant->Where()))) : -1;
                        reads["secondYd"] = second ? int64(std::lround(p->Where().DistanceTo(second->Where()))) : -1;
                        m_rec.Note("his group holds " + U(uint32(reads["party"])) + " members; the far friend stands " + std::to_string(reads["farYd"]) +
                                   " yards from him, the second Camel " + std::to_string(reads["secondYd"]));
                        break;
                    case kBattle:
                        Shout(*p, k, kBattleShout, p, reads);
                        reads["him"] = Holds(p, kBattleShout);
                        reads["near"] = Holds(mate, kBattleShout);
                        reads["far"] = Holds(distant, kBattleShout);
                        reads["ms"] = MaxMs(p, kBattleShout);
                        break;
                    case kCommand:
                        Shout(*p, k, kCommandingShout, p, reads);
                        reads["battleHim"] = Holds(p, kBattleShout);
                        reads["battleNear"] = Holds(mate, kBattleShout);
                        reads["commandHim"] = Holds(p, kCommandingShout);
                        reads["commandNear"] = Holds(mate, kCommandingShout);
                        reads["ms"] = MaxMs(p, kCommandingShout);
                        break;
                    case kGlyphBattle:
                        Clear(p, mate, distant, kBattleShout);
                        Clear(p, mate, distant, kCommandingShout);
                        PutAura(p, kGlyphOfBattle, p);
                        reads["glyph"] = Holds(p, kGlyphOfBattle);
                        Shout(*p, k, kBattleShout, p, reads);
                        reads["ms"] = MaxMs(p, kBattleShout);
                        reads["far"] = Holds(distant, kBattleShout);
                        break;
                    case kGlyphCommand:
                        Clear(p, mate, distant, kBattleShout);
                        Clear(p, mate, distant, kCommandingShout);
                        PutAura(p, kGlyphOfCommand, p);
                        reads["glyph"] = Holds(p, kGlyphOfCommand);
                        Shout(*p, k, kCommandingShout, p, reads);
                        reads["ms"] = MaxMs(p, kCommandingShout);
                        reads["far"] = Holds(distant, kCommandingShout);
                        break;
                    case kDemoralize:
                        Shout(*p, k, kDemoralizingShout, camel, reads);
                        reads["a"] = Holds(camel, kDemoralizingShout);
                        reads["b"] = Holds(second, kDemoralizingShout);
                        reads["ms"] = MaxMs(camel, kDemoralizingShout);
                        break;
                    case kGlyphDemoralize:
                        camel->Auras().RemoveAurasDueToSpell(kDemoralizingShout);
                        if (second)
                        {
                            second->Auras().RemoveAurasDueToSpell(kDemoralizingShout);
                        }
                        PutAura(p, kGlyphOfDemoralizing, p);
                        reads["glyph"] = Holds(p, kGlyphOfDemoralizing);
                        Shout(*p, k, kDemoralizingShout, camel, reads);
                        reads["a"] = Holds(camel, kDemoralizingShout);
                        reads["b"] = Holds(second, kDemoralizingShout);
                        reads["ms"] = MaxMs(camel, kDemoralizingShout);
                        break;
                    case kChallenge:
                        ForceCleanHit(*p);
                        Shout(*p, k, kChallengingShout, camel, reads);
                        reads["a"] = Holds(camel, kChallengingShout);
                        reads["ms"] = MaxMs(camel, kChallengingShout);
                        break;
                    case kEnd:
                        GroupBreak(p, { mate, distant });
                        break;
                    default:
                        break;
                }
                if (k >= kBattle && k <= kChallenge)
                {
                    m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]) + ", rage after it " + std::to_string(reads["rage"]) +
                               ", longest duration read " + std::to_string(reads["ms"]) + " ms");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                bool const staged = Kept(st, kPrep, "stance") == 1 && Kept(st, kPrep, "party") == 3 && Kept(st, kPrep, "mates") == 2 &&
                                    Kept(st, kPrep, "farYd") > 30 && Kept(st, kPrep, "farYd") <= 44 &&
                                    Kept(st, kPrep, "secondYd") > 10 && Kept(st, kPrep, "secondYd") <= 14 &&
                                    Kept(st, kGlyphBattle, "glyph") == 1 && Kept(st, kGlyphCommand, "glyph") == 1 &&
                                    Kept(st, kGlyphDemoralize, "glyph") == 1;
                std::string const line =
                    "battle=" + K(st, kBattle, "him") + "/" + K(st, kBattle, "near") + "/" + K(st, kBattle, "far") +
                    ",both=" + K(st, kCommand, "battleHim") + "/" + K(st, kCommand, "battleNear") + "/" + K(st, kCommand, "commandHim") + "/" +
                    K(st, kCommand, "commandNear") +
                    ",rage=" + K(st, kBattle, "rage") + "/" + K(st, kCommand, "rage") +
                    ",glyph=" + K(st, kGlyphBattle, "ms") + "/" + K(st, kGlyphCommand, "ms") +
                    ",far=" + K(st, kGlyphBattle, "far") + "/" + K(st, kGlyphCommand, "far") +
                    ",demo=" + K(st, kDemoralize, "a") + "/" + K(st, kDemoralize, "b") + " " + K(st, kDemoralize, "ms") +
                    ",demoGlyph=" + K(st, kGlyphDemoralize, "a") + "/" + K(st, kGlyphDemoralize, "b") + " " + K(st, kGlyphDemoralize, "ms") +
                    ",challenge=" + K(st, kChallenge, "a") + " " + K(st, kChallenge, "ms");
                if (!staged)
                {
                    return "INVALID(his group, the friends' distances or the glyphs were not staged as the scenario needs them: " + line + ")";
                }
                bool const ok = line == "battle=1/1/0,both=1/1/1/1,rage=200/200,glyph=240000/240000,far=1/1,demo=1/0 30000,"
                                        "demoGlyph=1/1 45000,challenge=1 6000";
                std::string const detail =
                    "Battle Shout (6673) and Commanding Shout (469) stand together on the warrior and his friend, each with its 20 rage "
                    "(92049); their glyphs make them 240 s and reach the friend forty yards away; Demoralizing Shout (1160) reaches "
                    "10 yards, 15 with its glyph, for 30 s, 45 s with it; Challenging Shout (1161) taunts for 6 s; the master has the "
                    "second shout take the first off";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kBattle, kCommand, kGlyphBattle, kGlyphCommand, kDemoralize, kGlyphDemoralize, kChallenge, kEnd,
                kSteps
            };

            static constexpr uint32 kBattleShout = 6673;
            static constexpr uint32 kCommandingShout = 469;
            static constexpr uint32 kDemoralizingShout = 1160;
            static constexpr uint32 kChallengingShout = 1161;
            static constexpr uint32 kGlyphOfBattle = 58095;
            static constexpr uint32 kGlyphOfCommand = 68164;
            static constexpr uint32 kGlyphOfDemoralizing = 58099;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kShoutCategory = 1261;      ///< Battle Shout's and Commanding Shout's shared category (60 s)
            static constexpr uint32 kMateLevel = 85;
            static constexpr float kNearSide = 4.0f;
            static constexpr float kFarSide = 40.0f;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            ObjectGuid m_near;      ///< the friend four yards to his side
            ObjectGuid m_far;       ///< the friend forty yards to his side

            /// What step k's read of `name` kept, as a trace prints it.
            static std::string K(St const& st, uint32 k, char const* name)
            {
                return std::to_string(Kept(st, k, name));
            }

            /// The longest duration, in ms, of `unit`'s holder of `spell`; -1 for none.
            static int64 MaxMs(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// `spell` taken off the three units that can hold it.
            static void Clear(Player* p, Player* mate, Player* distant, uint32 spell)
            {
                for (Player* unit : { p, mate, distant })
                {
                    if (unit)
                    {
                        unit->Auras().RemoveAurasDueToSpell(spell);
                    }
                }
            }

            /// His cast of `spell` at `target`, with its cooldown and the shouts' category taken off him and his rage at 0 for a
            /// shout that gives rage, as the cast handler makes it; what it answered, and his rage right after it, kept.
            void Shout(Player& p, uint32 k, uint32 spell, Unit* target, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(spell, true);
                p.Casting().RemoveSpellCategoryCooldown(kShoutCategory, true);
                SetRage(p, spell == kBattleShout || spell == kCommandingShout ? 0 : 1000);
                reads["cast"] = int64(CastAsHandler(&p, spell, target, uint8(k + 1)));
                reads["rage"] = int64(p.GetPower(POWER_RAGE));
            }
        };
    }

    void RegisterWarriorShoutKitScenarios(Runner& r)
    {
        r.Register(new WarriorShoutKit());
    }
}
