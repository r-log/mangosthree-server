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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonicEmpowerment.cpp
 * @brief Demonic Empowerment's scenario, order 1504: the buff each of the five demons gets.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1504 `warlock-demonic-empowerment-demons`: Demonic Empowerment's pick and the buff of each demon (issue #932, To prove 2,
         * "Demonic Empowerment's pick and its Imp (30 percent heal), Voidwalker (+20 percent health and threat), Succubus
         * (invisibility), Felhunter (a dispel) and Felguard (stun and turn immunity)"; 1371 reads the Imp's heal). Demonic
         * Empowerment (47193: a script effect at his demon, a recovery of 60 s; `spell_info.py 47193`) has the demon cast its own
         * buff at itself (`DemonicEmpowerment.cpp:40-55` names the five): the Imp's 54444 (a heal of 30 percent of its health),
         * the Voidwalker's 54443 (MOD_INCREASE_HEALTH and MOD_THREAT of 20, 20 s), the Succubus' 54435 (two EffectTriggerSpell
         * effects, cast at itself, triggering 54436, a script effect and MOD_INVISIBILITY of 10 s, and 54437, which has no effect
         * data), the Felhunter's 54509 (a DISPEL of 100 magic at itself) and the Felguard's 54508 (MECHANIC_IMMUNITY
         * of stun and of turn, 15 s). A level 85 human warlock (3000 spell power, Precision, no crit, no talent), his mana set to its
         * maximum before each cast (the cast handler's, `CastAsHandler`), has each demon made by its summon spell
         * (`SummonDemon`, 1371's way) and Demonic Empowerment's cooldown taken off him by call before each cast. Each demon is
         * made one step BEFORE its cast (2 s, so every passive has landed: the box run lc2c-fix-1/2 cast in the step that made it
         * and read the Imp at 66 percent and the Voidwalker's maximum up 2651, not 8306: the Imp's Blood Pact 6307 had raised the
         * warlock's maximum health from 39268 to 47444 when the Voidwalker was made, the Imp was ended in the same step, and when
         * the Blood Pact fell off the Voidwalker's scaling passive 34947 reckoned its effect 0 again at the lower maximum,
         * 0.6916 x 8176 = 5655 less, while the buff's 8306 stayed, a staging fault and no engine one: `Pet::UpdateOwnerScaling`,
         * `StatSystem.cpp:1421-1470`). Before each cast the demon is read to hold the scaling passive 34947. Each demon is read in
         * the step after its cast (2 s later), then ended (`EndSummonedDemon`) before the next is made. Steps of 2 s, each a wait
         * whose act is named:
         *  1. 0.3 s Imp made;  2. 2.3 s Imp: 34947 and maximum health read, health set to half by call, cast;
         *  3. 4.3 s the Imp read and ended, Voidwalker made;  4. 6.3 s Voidwalker: 34947 and maximum health read, cast;
         *  5. 8.3 s the Voidwalker read and ended, Succubus made;  6. 10.3 s Succubus: 34947 read, cast;
         *  7. 12.3 s the Succubus read and ended, Felhunter made;  8. 14.3 s Felhunter: 34947 read, the Camel's Slow (31589, put on it
         *  by call with the Camel as caster) on it, cast;  9. 16.3 s the Felhunter read and ended, Felguard made;  10. 18.3 s Felguard:
         *  34947 read, cast;  11. 20.3 s the Felguard read and ended;  12. 20.8 s the step marks the end.
         *
         * `empowerdemons`: `empowerdemons=imp=<the heal 54444 logged>=<30 percent of its maximum health read just before the cast>/<its
         * health after, percent of its maximum>,voidwalker=<its maximum health after over before, thousandths>/<54443's whole duration,
         * ms>/<its effect 1 amount>/<its effect 0 amount>,succubus=<54436 held>/<an invisibility aura held>,felhunter=<the Slow held
         * before>/<after>,felguard=<54508's whole duration, ms>/<1 when it is immune to Axe Toss' stun effect (89766 effect 0)>/<the
         * miscvalue of its effect 1>,scaled=<demons holding 34947 before their cast>/5`. OK at `imp=<h>=<h>/<p>,voidwalker=1200/20000/20/<h>=<h>,
         * succubus=1/1,felhunter=1/0,felguard=15000/1/23,scaled=5/5`: the Imp's heal equal to 30 percent of its maximum health (within 1;
         * the percent after is printed, not judged: its maximum health moves with its passives); the Voidwalker's maximum health up 20
         * percent (within a thousandth) for 20 s with 20 percent threat; the effect 0 amount is the converted health:
         * `AuraIncreaseHealthPercent` sets it to the maximum health at the apply x 20 / 100, which is judged equal to maxBefore x 20 /
         * 100 and printed with it as `<read>=<wanted>`; the Succubus invisible; the Felhunter's magic Slow dispelled; the Felguard
         * immune to stun for 15 s with the turn immunity (mechanic 23). The Succubus' "removes all stuns" has no data effect and is
         * not read. Units: percent, thousandths, milliseconds. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockDemonicEmpowermentDemons : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonicEmpowermentDemons() : WarlockSpecProofScenario("warlock-demonic-empowerment-demons", 1504, "empowerdemons") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEmpowerment }; }
            bool Heals() const override { return true; }    ///< the Imp's buff heals it

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (size_t i = 0; i + 1 < kSteps; ++i)
                {
                    steps.push_back(Wait(kRunMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagePrints({
// 47193: 26 fields, fnv 4811224d
{ 47193, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54444: 26 fields, fnv 2589c250
{ 54444, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54443: 49 fields, fnv 1f50f9f3
{ 54443, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54435: 72 fields, fnv 6ccbeb84
{ 54435, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 54436 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54437 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 79 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 54437: no effect data in the client's row and absent from the server's spell store (box run lc2c-030: the template
// refused "spell 54437: not in the spell store")
{ 54437, { { "absent", 1 } } },
// 54436: 49 fields, fnv fb910fdd
{ 54436, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54509: 26 fields, fnv 7b856988
{ 54509, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54508: 49 fields, fnv bd38637f
{ 54508, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31589: 72 fields, fnv b6a65259
{ 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 89766: 26 fields, fnv 8e0a4500
{ 89766, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                for (Demon demon : { DEMON_IMP, DEMON_VOIDWALKER, DEMON_SUCCUBUS, DEMON_FELHUNTER, DEMON_FELGUARD })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            static Demon DemonOf(uint32 index) { return Demon(index); }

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
                if (k == kEnd)
                {
                    return;
                }
                uint32 const index = k / 2;
                if (k % 2 == 0)
                {
                    // the step after a cast: the demon of that cast is read and ended, the next is made (it casts a step later)
                    if (k > 0)
                    {
                        ReadDemonOf(reads, p, DemonOf(index - 1));
                        EndSummonedDemon(p);
                    }
                    if (index < 5)
                    {
                        Pet* demon = SummonDemon(*p, DemonOf(index));
                        reads["made"] = demon ? int64(demon->GetEntry()) : 0;
                        m_rec.Note(std::string("his demon ") + U(index + 1) + " made: " + (demon ? "entry " + U(demon->GetEntry()) + ", health " + U(demon->GetHealth()) + " of " + U(demon->GetMaxHealth())
                                                                                                  : std::string("none")));
                    }
                    return;
                }
                // the cast step: every passive of the demon made 2 s ago has landed
                Pet* demon = p->GetPet();
                if (demon)
                {
                    reads["scaled"] = Holds(demon, kScaling);
                    reads["maxBefore"] = int64(demon->GetMaxHealth());
                    if (index == uint32(DEMON_IMP))
                    {
                        demon->SetHealth(demon->GetMaxHealth() / 2);
                    }
                    if (index == uint32(DEMON_FELHUNTER))
                    {
                        PutAura(demon, kSlow, camel);
                        reads["slowBefore"] = Holds(demon, kSlow);
                    }
                }
                m_rec.Note(std::string("his demon ") + U(index + 1) + " before the cast: " + (demon ? "entry " + U(demon->GetEntry()) + ", health " + U(demon->GetHealth()) + " of " + U(demon->GetMaxHealth()) + ", holds " + U(kScaling) + ": " + std::to_string(reads["scaled"])
                                                                                                 : std::string("none")));
                p->Casting().RemoveSpellCooldown(kEmpowerment, true);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = Cast(p, kEmpowerment, p, k);
                m_rec.Note("he casts Demonic Empowerment: cast " + U(uint32(reads["cast"])));
            }

            /// The first heal log of `spell` in step k's windows into `out`; whether there was one.
            bool HealLogOf(uint32 k, uint32 spell, Trace::SpellHealLog& out) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        out = log;
                        return true;
                    }
                }
                return false;
            }

            /// What demon `which` (made at the step before) holds now, kept in `reads` under the names Own reads.
            void ReadDemonOf(std::map<std::string, int64>& reads, Player* p, Demon which)
            {
                Pet* demon = p->GetPet();
                reads["stands"] = demon && demon->GetEntry() == DemonEntry(which) ? 1 : 0;
                if (!demon)
                {
                    return;
                }
                switch (which)
                {
                    case DEMON_IMP:
                    {
                        reads["percent"] = (int64(demon->GetHealth()) * 100 + int64(demon->GetMaxHealth()) / 2) / int64(demon->GetMaxHealth());
                        Trace::SpellHealLog heal;
                        bool const healed = HealLogOf(uint32(which) * 2 + 1, kImpBuff, heal);
                        reads["heal"] = healed ? int64(heal.heal) + int64(heal.overheal) + int64(heal.absorb) : -1;
                        break;
                    }
                    case DEMON_VOIDWALKER:
                    {
                        reads["maxAfter"] = int64(demon->GetMaxHealth());
                        reads["whole"] = int64(HolderDuration(demon, kVoidwalkerBuff));
                        reads["amount"] = Amount(demon, kVoidwalkerBuff, EFFECT_INDEX_1);
                        reads["health"] = Amount(demon, kVoidwalkerBuff, EFFECT_INDEX_0);
                        break;
                    }
                    case DEMON_SUCCUBUS:
                        reads["buff"] = Holds(demon, kSuccubusBuff);
                        reads["invisible"] = demon->Auras().HasAuraType(SPELL_AURA_MOD_INVISIBILITY) ? 1 : 0;
                        break;
                    case DEMON_FELHUNTER:
                        reads["slowAfter"] = Holds(demon, kSlow);
                        break;
                    case DEMON_FELGUARD:
                    {
                        SpellEntry const* toss = sSpellStore.LookupEntry(kAxeToss);
                        SpellAuraHolder* holder = demon->Auras().GetSpellAuraHolder(kFelguardBuff);
                        Aura* turn = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                        reads["whole"] = int64(HolderDuration(demon, kFelguardBuff));
                        reads["immune"] = toss && demon->IsImmuneToSpellEffect(toss, EFFECT_INDEX_0, false) ? 1 : 0;
                        reads["misc"] = turn ? int64(turn->GetModifier()->m_miscvalue) : -1;
                        break;
                    }
                }
                m_rec.Note(std::string("the demon of step ") + U(uint32(which) + 1) + (reads["stands"] ? " stands" : " is not the one made") + ", its reads: health percent " +
                           std::to_string(reads["percent"]) + ", heal " + std::to_string(reads["heal"]) + ", maximum health " + std::to_string(reads["maxAfter"]) + ", whole " + std::to_string(reads["whole"]) +
                           ", amount " + std::to_string(reads["amount"]) + ", buff " + std::to_string(reads["buff"]) + ", invisible " + std::to_string(reads["invisible"]) +
                           ", slow after " + std::to_string(reads["slowAfter"]) + ", immune " + std::to_string(reads["immune"]) + ", misc " + std::to_string(reads["misc"]));
            }

            /// The amount of effect `index` of the holder of `spell` on `unit`; -9999 for none.
            static int64 Amount(Unit* unit, uint32 spell, SpellEffectIndex index)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                Aura* aura = holder ? holder->GetAuraByEffectIndex(index) : NULL;
                return aura ? int64(aura->GetModifier()->m_amount) : -9999;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool ok = true;
                // demon d is made at step 2d, cast at 2d+1 and read at 2d+2
                int64 scaled = 0;
                for (uint32 i = 0; i < 5; ++i)
                {
                    ok = ok && Kept(st, 2 * i, "made") == int64(DemonEntry(DemonOf(i))) && Kept(st, 2 * i + 1, "cast") == int64(kEmpowerment) && Kept(st, 2 * i + 2, "stands") == 1;
                    scaled += Kept(st, 2 * i + 1, "scaled") == 1 ? 1 : 0;
                }
                ok = ok && scaled == 5;
                int64 const impHeal = Kept(st, 2, "heal"), impPercent = Kept(st, 2, "percent");
                int64 const impWanted = Kept(st, 1, "maxBefore") * 30 / 100;
                int64 const ratio = Permille(Kept(st, 4, "maxAfter"), Kept(st, 3, "maxBefore"));
                int64 const health = Kept(st, 4, "health"), wantedHealth = Kept(st, 3, "maxBefore") * 20 / 100;
                ok = ok && impWanted > 0 && impHeal >= impWanted - 1 && impHeal <= impWanted + 1 &&
                     ratio >= 1199 && ratio <= 1201 && Kept(st, 4, "whole") == 20000 && Kept(st, 4, "amount") == 20 && health == wantedHealth && wantedHealth > 0 &&
                     Kept(st, 6, "buff") == 1 && Kept(st, 6, "invisible") == 1;
                bool const felhunter = Kept(st, 7, "slowBefore") == 1 && Kept(st, 8, "slowAfter") == 0;
                bool const felguard = Kept(st, 10, "whole") == 15000 && Kept(st, 10, "immune") == 1 && Kept(st, 10, "misc") == 23;
                std::string const value = "empowerdemons=imp=" + std::to_string(impHeal) + "=" + std::to_string(impWanted) + "/" + std::to_string(impPercent) + ",voidwalker=" + std::to_string(ratio) + "/" + std::to_string(Kept(st, 4, "whole")) + "/" +
                                          std::to_string(Kept(st, 4, "amount")) + "/" + std::to_string(health) + "=" + std::to_string(wantedHealth) + ",succubus=" + std::to_string(Kept(st, 6, "buff")) + "/" + std::to_string(Kept(st, 6, "invisible")) +
                                          ",felhunter=" + std::to_string(Kept(st, 7, "slowBefore")) + "/" + std::to_string(Kept(st, 8, "slowAfter")) +
                                          ",felguard=" + std::to_string(Kept(st, 10, "whole")) + "/" + std::to_string(Kept(st, 10, "immune")) + "/" + std::to_string(Kept(st, 10, "misc")) +
                                          ",scaled=" + std::to_string(scaled) + "/5";
                std::string const detail =
                    "Demonic Empowerment (" + U(kEmpowerment) + ") has each demon cast its buff: the Imp's heal (30 percent), the Voidwalker's +20 percent health and threat for 20 s, the Succubus' "
                    "invisibility, the Felhunter's dispel of a magic Slow and the Felguard's 15 s immunity to stun and turn";
                return value + (ok && felhunter && felguard ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEmpowerment = 47193;
            static constexpr uint32 kVoidwalkerBuff = 54443;    ///< +20 percent health and threat, 20 s
            static constexpr uint32 kSuccubusBuff = 54436;      ///< invisibility
            static constexpr uint32 kFelguardBuff = 54508;      ///< immunity to stun and turn, 15 s
            static constexpr uint32 kSlow = 31589;              ///< Slow: a magic snare the Felhunter's buff dispels
            static constexpr uint32 kAxeToss = 89766;           ///< the Felguard's stun, read as the stun effect to be immune to
            static constexpr uint32 kScaling = 34947;           ///< Scaling 01, the demon's first passive: held before the cast
            static constexpr uint32 kImpBuff = 54444;           ///< the Imp's heal
            static constexpr uint32 kRunMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 11;
            static constexpr size_t kSteps = 12;
        };
    }

    void RegisterWarlockDemonicEmpowermentScenarios(Runner& r)
    {
        r.Register(new WarlockDemonicEmpowermentDemons());
    }
}
