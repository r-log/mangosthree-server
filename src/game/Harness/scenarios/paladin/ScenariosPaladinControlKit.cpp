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

#include "scenarios/paladin/PaladinScenarioHelpers.h"
#include "spells/SpellModMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinControlKit.cpp
 * @brief The scenario of the paladin's control spells as a kit (2064): Rebuke, Hammer of Justice, Turn Evil, Hand of
 * Reckoning and Righteous Defense, with the glyphs of the first three. It proves what master does already.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2064 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Rebuke (96231) with Glyph of Rebuke (54925), Hammer of Justice (853) with Glyph of
        /// Hammer of Justice (54923), Turn Evil (10326) with Glyph of Turn Evil (54931), Hand of Reckoning (62124),
        /// Righteous Defense (31789) with the taunt it casts (31790) and the spell its second effect triggers (31980:
        /// the client data has no spell of that id, so its entry is `absent`) and the Camel's Spark (32110), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& ControlKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 96231: 26 fields, fnv 4daf6710
{ 96231, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54925: 26 fields, fnv 9a8736d2
{ 54925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags2", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54923: 26 fields, fnv a82f7cfd
{ 54923, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 10326: 49 fields, fnv d09cdea9
{ 10326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54931: 49 fields, fnv 68fcfdf2
{ 54931, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 8000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62124: 49 fields, fnv f85d673f
{ 62124, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31789: 49 fields, fnv 04a52c7d
{ 31789, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 31980 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31790: 49 fields, fnv cc608df3
{ 31790, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31980: the client data holds no spell of this id: Righteous Defense (31789) names it as the spell its second effect
// triggers.
{ 31980, { { "absent", 1 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2064 `paladin-control-kit`: a level 85 human paladin with no talents, taught Rebuke (96231), Hammer of
         * Justice (853), Turn Evil (10326), Hand of Reckoning (62124) and Righteous Defense (31789), a friend (a priest
         * of level 85 in his group), the Camel three yards ahead, two more eight yards to either side of it and a
         * Restless Infantry (46823: an Undead of level 85, hostile, no AI, no script) five yards to the side of the
         * first. Eight steps, each acting at its start with his mana full and the cooldowns of the spell it casts taken
         * off first (each cast is made as the cast handler makes it, CastAsHandler). The rolls are armed by each
         * spell's damage class (SpellCategories DefenseType): Rebuke and Hand of Reckoning are melee-class (2) and take
         * a plain special hit (ForceCleanHit); Hammer of Justice and Turn Evil are magic-class (1) and take the magic
         * hit, resist and partial-resist rolls as plain hits; Righteous Defense and its taunt have no class and roll
         * none:
         *  - 0 (0.8 s): the Camel starts its Spark (32110, 2 s, Nature) at him;
         *  - 1 (2.5 s): Rebuke at the Camel, a plain hit armed: whether it casts before and after, whether its Nature
         *    school is locked, and Rebuke's cost with Glyph of Rebuke (put on him by call) read from his spell
         *    modifiers, as a percent of the cost without it;
         *  - 2 (2.5 s): Hammer of Justice at the Camel, its hit and resists made certain: its holder and the holder's
         *    maximum duration, and the spell's range (10 yd) with and without Glyph of Hammer of Justice (put on him by
         *    call);
         *  - 3 (2.5 s): Turn Evil at the Camel, a Beast: whether the cast is refused, and the spell's cast time (1500
         *    ms) and cooldown (none) with and without Glyph of Turn Evil (put on him by call);
         *  - 4 (2.5 s): Turn Evil at the Restless Infantry, the glyph on him (no cast time), its magic rolls armed;
         *  - 5 (2.5 s): the holder of Turn Evil on the Restless Infantry and its maximum duration;
         *  - 6 (2.5 s): Hand of Reckoning at the Camel, a plain hit armed: its holder and the holder's maximum
         *    duration;
         *  - 7: the three Camels made to attack the friend (Unit::Attack), Righteous Defense at him: how many of the
         *    three hold the taunt 31790 afterwards (the Restless Infantry attacks no one).
         * Turn Evil's creature-type gate (Demon or Undead) is read at both: refused at the Camel (a Beast, as at the
         * plan's Humanoid) and the 20 s fear held on the Undead.
         *
         * `controlKit`: `rebuke=<stopped or runs>/<locked or free>/<cost>/<glyphed cost>,hammer=<ms>/<range>/<glyphed
         * range>,turnEvil=<refused or taken>/<cast ms>/<glyphed cast ms>/<cooldown ms>/<glyphed cooldown ms>/<the
         * fear's ms on the Undead, -1 for none>,reckoning=<ms>,defense=<n>` (one line). OK at
         * `rebuke=stopped/locked/100/0,hammer=6000/10/15,turnEvil=refused/1500/0/0/8000/20000,reckoning=3000,
         * defense=3`: the Camel's cast stopped and its school locked, the 6 s stun and the 3 s taunt held, Turn Evil
         * refused at a Beast and held for 20 s on an Undead, each glyph's modifier (Rebuke free, +5 yd, no cast time
         * and 8 s more cooldown) and all three attackers of the friend taunted. Master runs all of it already: the
         * line reads the same at the W1 master with world 22.16.046.
         */
        class PaladinControlKit : public PaladinProofScenario
        {
        public:
            PaladinControlKit() : PaladinProofScenario("paladin-control-kit", 2064, "controlKit") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kRebuke, kHammerOfJustice, kTurnEvil, kHandOfReckoning, kRighteousDefense };
            }

            /// The Camel's Spark hurts nobody (it is stopped), and Righteous Defense takes no damage; the Camel's cast
            /// and the taunts are read.
            bool TakesDamage() const override { return true; }

            /// Two more Camels, to either side of the first, and the Restless Infantry beside it.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kExtraSide }, { 0.0f, -kExtraSide }, { 0.0f, kUndeadSide } };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return camel == kUndeadIndex ? std::make_pair(kUndead, uint32(85))
                                             : std::make_pair(TargetEntry(), TargetLevel());
            }

            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(kLeadMs) };
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ControlKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    DropForced();
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["friend"] = mate && st.targets.size() == kTargets ? 1 : 0;
                switch (k)
                {
                    case kStartStep:
                        HoldInCombat(*p, *camel);
                        reads["casting"] = EnemyStartsCast(*camel, *p, kSpark) ? 1 : 0;
                        m_rec.Note(std::string("the Camel starts ") + U(kSpark) + " at him: " +
                                   (reads["casting"] ? "it casts" : "it casts nothing"));
                        break;
                    case kRebukeStep:
                        ReadRebuke(k, *p, *camel, reads);
                        break;
                    case kHammerStep:
                        ReadHammer(k, *p, *camel, reads);
                        break;
                    case kTurnEvilStep:
                        ReadTurnEvil(k, *p, *camel, reads);
                        break;
                    case kTurnEvilUndeadStep:
                        ReadUndeadCast(k, *p, st, reads);
                        break;
                    case kTurnEvilReadStep:
                        ReadUndeadFear(st, reads);
                        break;
                    case kReckoningStep:
                        Ready(*p, kHandOfReckoning);
                        ForceCleanHit(*p);
                        reads["cast"] = CastAsHandler(p, kHandOfReckoning, camel, uint8(k + 1)) ? 1 : 0;
                        p->AttackStop();
                        reads["held"] = Holds(camel, kHandOfReckoning);
                        reads["ms"] = int64(HolderDuration(camel, kHandOfReckoning));
                        m_rec.Note("his Hand of Reckoning at the Camel: " + HolderOf(camel, kHandOfReckoning));
                        break;
                    default:
                        ReadDefense(k, *p, mate, st, reads);
                        break;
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
                if (Kept(st, kStartStep, "friend") != 1 || Kept(st, kStartStep, "casting") != 1 ||
                    Kept(st, kRebukeStep, "castingBefore") != 1)
                {
                    return "INVALID(the friend or the three Camels were not staged, or the Camel did not start its "
                           "cast)";
                }
                if (Kept(st, kTurnEvilUndeadStep, "undead") != 1)
                {
                    return "INVALID(the Restless Infantry was not staged)";
                }
                if (CastFailedResult(kRebukeStep, kRebuke) != -1 ||
                    CastFailedResult(kHammerStep, kHammerOfJustice) != -1 ||
                    CastFailedResult(kTurnEvilUndeadStep, kTurnEvil) != -1 ||
                    CastFailedResult(kReckoningStep, kHandOfReckoning) != -1 ||
                    CastFailedResult(kDefenseStep, kRighteousDefense) != -1)
                {
                    return "INVALID(a cast the line needs was refused)";
                }
                if (Kept(st, kDefenseStep, "attackers") != 3)
                {
                    return "INVALID(the friend has " + std::to_string(Kept(st, kDefenseStep, "attackers")) +
                           " attackers, not three)";
                }
                int32 const turnEvil = CastFailedResult(kTurnEvilStep, kTurnEvil);
                std::string const value =
                    std::string("rebuke=") + (Kept(st, kRebukeStep, "castingAfter") == 0 ? "stopped" : "runs") + "/" +
                    (Kept(st, kRebukeStep, "locked") == 1 ? "locked" : "free") + "/" +
                    std::to_string(Kept(st, kRebukeStep, "cost")) + "/" +
                        std::to_string(Kept(st, kRebukeStep, "costGlyph")) +
                    ",hammer=" + std::to_string(Kept(st, kHammerStep, "ms")) + "/" +
                    std::to_string(Kept(st, kHammerStep, "range")) + "/" +
                        std::to_string(Kept(st, kHammerStep, "rangeGlyph")) +
                    ",turnEvil=" + (turnEvil == -1 ? "taken" : "refused") + "/" +
                    std::to_string(Kept(st, kTurnEvilStep, "castMs")) + "/" +
                    std::to_string(Kept(st, kTurnEvilStep, "castMsGlyph")) + "/" +
                    std::to_string(Kept(st, kTurnEvilStep, "cooldown")) + "/" +
                    std::to_string(Kept(st, kTurnEvilStep, "cooldownGlyph")) + "/" +
                    std::to_string(Kept(st, kTurnEvilReadStep, "ms")) +
                    ",reckoning=" + std::to_string(Kept(st, kReckoningStep, "ms")) +
                    ",defense=" + std::to_string(Kept(st, kDefenseStep, "taunted"));
                bool const ok = value == kWanted && Kept(st, kHammerStep, "held") == 1 &&
                                Kept(st, kReckoningStep, "held") == 1;
                std::string const detail =
                    "a Rebuke stops the Camel's Spark and locks its Nature school, a Hammer of Justice stuns it for 6 "
                    "s and a Hand of Reckoning taunts it for 3 s, Turn Evil is refused at a Beast and fears an Undead "
                    "for 20 s, the three glyphs' "
                    "modifiers read as their texts (Rebuke's cost gone, +5 yd of Hammer's range, Turn Evil without "
                    "its cast time and 8 s longer to wait), and Righteous Defense taunts all three attackers of the "
                    "friend";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His cooldown of `spell`, its category's and the global cooldown off and his mana full: a cast of it in
            /// this act is taken by the cooldowns (every one is stored on a clock the stepped harness never runs out).
            void Ready(Player& p, uint32 spell)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
            }

            /// The rolls of a magic-class spell (Hammer of Justice, Turn Evil: DefenseType 1) armed as plain hits, the
            /// magic hit, resist and partial-resist rolls, whatever was armed dropped first. A melee-class spell takes
            /// ForceCleanHit instead, which drops every armed outcome: never call it after this.
            void ArmMagic(Player& p)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
            }

            /// A spell modifier read: what his modifiers of `op` make of `value` for `spell`.
            static int64 Modified(Player& p, uint32 spell, SpellModOp op, int32 value)
            {
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(value);
            }

            /// Whether the Camel is casting Spark.
            static int64 CastsSpark(Creature const& camel)
            {
                Spell const* cast = camel.GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
            }

            /// Rebuke at the Camel while it casts Spark, a plain hit forced, then the Camel's faction put back; and
            /// Rebuke's cost with Glyph of Rebuke put on him.
            void ReadRebuke(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                Ready(p, kRebuke);
                ForceCleanHit(p);
                reads["castingBefore"] = CastsSpark(camel);
                CastAsHandler(&p, kRebuke, &camel, uint8(k + 1));
                p.AttackStop();
                reads["castingAfter"] = CastsSpark(camel);
                EnemyCastDone(camel);
                reads["locked"] = camel.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                reads["cost"] = Modified(p, kRebuke, SPELLMOD_COST, 100);
                PutAura(&p, kGlyphOfRebuke, &p);
                reads["costGlyph"] = Modified(p, kRebuke, SPELLMOD_COST, 100);
                m_rec.Note("his Rebuke at the Camel, casting Spark: the Camel casting before " +
                           std::to_string(reads["castingBefore"]) + " and after " +
                               std::to_string(reads["castingAfter"]) +
                           ", its Nature school " + (reads["locked"] ? "locked" : "free") + "; Rebuke's cost " +
                           std::to_string(reads["cost"]) + " percent, with the glyph " +
                               std::to_string(reads["costGlyph"]));
            }

            /// Hammer of Justice at the Camel, its magic rolls made certain (a magic-class spell: no ForceCleanHit,
            /// which would drop them); the holder and its duration; the spell's range with and without Glyph of Hammer
            /// of Justice.
            void ReadHammer(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Ready(p, kHammerOfJustice);
                ArmMagic(p);
                CastAsHandler(&p, kHammerOfJustice, &camel, uint8(k + 1));
                p.AttackStop();
                reads["held"] = Holds(&camel, kHammerOfJustice);
                reads["ms"] = int64(HolderDuration(&camel, kHammerOfJustice));
                reads["range"] = Modified(p, kHammerOfJustice, SPELLMOD_RANGE, 10);
                PutAura(&p, kGlyphOfHammerOfJustice, &p);
                reads["rangeGlyph"] = Modified(p, kHammerOfJustice, SPELLMOD_RANGE, 10);
                m_rec.Note("his Hammer of Justice at the Camel: " + HolderOf(&camel, kHammerOfJustice) +
                    "; its range 10 yd, " +
                           std::to_string(reads["range"]) + " as his modifiers make it, with the glyph " +
                           std::to_string(reads["rangeGlyph"]));
            }

            /// Turn Evil at the Camel (refused by the spell's creature types, read from the step's own refusal), and
            /// the spell's cast time and cooldown with and without Glyph of Turn Evil.
            void ReadTurnEvil(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Ready(p, kTurnEvil);
                ArmMagic(p);
                CastAsHandler(&p, kTurnEvil, &camel, uint8(k + 1));
                p.AttackStop();
                reads["castMs"] = Modified(p, kTurnEvil, SPELLMOD_CASTING_TIME, 1500);
                reads["cooldown"] = Modified(p, kTurnEvil, SPELLMOD_COOLDOWN, 0);
                PutAura(&p, kGlyphOfTurnEvil, &p);
                reads["castMsGlyph"] = Modified(p, kTurnEvil, SPELLMOD_CASTING_TIME, 1500);
                reads["cooldownGlyph"] = Modified(p, kTurnEvil, SPELLMOD_COOLDOWN, 0);
                m_rec.Note("his Turn Evil at the Camel; its cast time " + std::to_string(reads["castMs"]) +
                    " ms and cooldown " +
                           std::to_string(reads["cooldown"]) + " ms, with the glyph " +
                               std::to_string(reads["castMsGlyph"]) +
                           " and " + std::to_string(reads["cooldownGlyph"]));
            }

            /// Turn Evil at the Restless Infantry, its magic rolls made certain, with the glyph on him (the cast has
            /// no cast time, so that the aura lands in the act).
            void ReadUndeadCast(uint32 k, Player& p, St const& st, std::map<std::string, int64>& reads)
            {
                Creature* undead = st.targets.size() == kTargets ? Get(st.targets[kUndeadIndex + 1]) : NULL;
                reads["undead"] = undead ? 1 : 0;
                if (!undead)
                {
                    return;
                }
                Ready(p, kTurnEvil);
                ArmMagic(p);
                CastAsHandler(&p, kTurnEvil, undead, uint8(k + 1));
                p.AttackStop();
                m_rec.Note("his Turn Evil at the Restless Infantry: " + HolderOf(undead, kTurnEvil));
            }

            /// The holder of Turn Evil on the Restless Infantry and its maximum duration, a step after the cast.
            void ReadUndeadFear(St const& st, std::map<std::string, int64>& reads)
            {
                Creature* undead = st.targets.size() == kTargets ? Get(st.targets[kUndeadIndex + 1]) : NULL;
                reads["held"] = Holds(undead, kTurnEvil);
                reads["ms"] = int64(HolderDuration(undead, kTurnEvil));
                m_rec.Note("the Restless Infantry's Turn Evil: " + HolderOf(undead, kTurnEvil));
            }

            /// The three Camels at the friend (each attacks him), then Righteous Defense at him: the friend's attackers
            /// and how many of the three Camels hold the taunt afterwards.
            void ReadDefense(uint32 k, Player& p, Player* mate, St const& st, std::map<std::string, int64>& reads)
            {
                if (!mate)
                {
                    return;
                }
                for (size_t i = 0; i < kCamels; ++i)
                {
                    if (Creature* unit = Get(st.targets[i]))
                    {
                        unit->Attack(mate, false);
                    }
                }
                reads["attackers"] = int64(mate->getAttackers().size());
                ReadyAgain(p, kRighteousDefense);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                CastAsHandler(&p, kRighteousDefense, mate, uint8(k + 1));
                reads["taunted"] = 0;
                for (size_t i = 0; i < kCamels; ++i)
                {
                    reads["taunted"] += Holds(Get(st.targets[i]), kRighteousDefenseTaunt);
                }
                m_rec.Note("the friend's attackers " + std::to_string(reads["attackers"]) + "; Righteous Defense: " +
                           std::to_string(reads["taunted"]) + " of the three Camels hold the taunt");
            }

            static constexpr uint32 kRebuke = 96231;
            static constexpr uint32 kHammerOfJustice = 853;
            static constexpr uint32 kTurnEvil = 10326;
            static constexpr uint32 kHandOfReckoning = 62124;
            static constexpr uint32 kRighteousDefense = 31789;
            static constexpr uint32 kRighteousDefenseTaunt = 31790;
            static constexpr uint32 kGlyphOfRebuke = 54925;
            static constexpr uint32 kGlyphOfHammerOfJustice = 54923;
            static constexpr uint32 kGlyphOfTurnEvil = 54931;
            static constexpr uint32 kSpark = 32110;             ///< the Camel's cast: 2000 ms, Nature, interruptible
            static constexpr uint32 kFriendLevel = 85;
            /// Restless Infantry: an Undead of level 85, hostile (faction 14), no AI and no script.
            static constexpr uint32 kUndead = 46823;
            static constexpr float kExtraSide = 8.0f;
            static constexpr float kUndeadSide = 5.0f;          ///< within the 180 degrees ahead of him, 20 yd of range
            static constexpr size_t kCamels = 3;                ///< the first Camel and the two beside it
            static constexpr size_t kUndeadIndex = 2;           ///< the Undead's place among the extra targets
            static constexpr size_t kTargets = 4;               ///< the Camels and the Undead
            static constexpr uint32 kLeadMs = 800;              ///< the Camel's cast to Rebuke, inside Spark's 2000 ms
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kStartStep = 0;
            static constexpr uint32 kRebukeStep = 1;
            static constexpr uint32 kHammerStep = 2;
            static constexpr uint32 kTurnEvilStep = 3;
            static constexpr uint32 kTurnEvilUndeadStep = 4;
            static constexpr uint32 kTurnEvilReadStep = 5;
            static constexpr uint32 kReckoningStep = 6;
            static constexpr uint32 kDefenseStep = 7;
            static constexpr size_t kSteps = 8;

            /// The value the line reads on both trees.
            static constexpr char const* kWanted =
                "rebuke=stopped/locked/100/0,hammer=6000/10/15,turnEvil=refused/1500/0/0/8000/20000,reckoning=3000,"
                "defense=3";

            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinControlKitScenarios(Runner& r)
    {
        r.Register(new PaladinControlKit());
    }
}
