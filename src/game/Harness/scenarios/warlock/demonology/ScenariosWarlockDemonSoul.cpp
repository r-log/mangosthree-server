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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "combat/HostileRefManager.h"
#include "entities/creature/Pet.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonSoul.cpp
 * @brief Demon Soul's scenarios: Demon Soul (77801) with a Felhunter and then an Imp out, and with a Voidwalker out,
 * whose power (79464) redirects the warlock's threat. Orders 1318, 1351, 1463 (the Doomguard's Doom Bolt under Demon Soul: Imp) and 1503 (the Succubus' and the Felguard's pick and the four powers' effects).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1318 `warlock-demon-soul`: Demon Soul (77801) cast by a level 85 human warlock with no talents, mana set to
         * its maximum before each cast (the cast handler's, CastAsHandler), first with his Felhunter out and then with an
         * Imp. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Demon Soul at himself; the step lasts 3.0 s;
         *  2. at 3.3 s: which powers he holds and the whole duration of the Felhunter's are read, the Felhunter's power
         *     taken off him by call, the Felhunter ended by call and an Imp built in its place (the demon scaling scenarios'
         *     way), Demon Soul's cooldown taken off him by call (the cooldown store runs on the wall clock, which the
         *     harness does not advance) and Demon Soul cast again; the step lasts 3.0 s;
         *  3. at 6.3 s: which powers he holds and the whole duration of the Imp's are read; the step marks the end.
         *
         * `soul`: `soul=felhunter=<his demon's creature entry>:<the powers he held, joined by +>/<the whole duration of
         * 79460, ms>,imp=<the entry>:<the powers>/<the whole duration of 79459, ms>`; the powers are among 79459 (the Imp's),
         * 79460 (the Felhunter's), 79462 (the Felguard's), 79463 (the Succubus') and 79464 (the Voidwalker's), `none` for none.
         * OK when he held 79460 alone for 20000 ms after the first cast and 79459 alone for 20000 ms after the second (the
         * text: "granting the Warlock a temporary power depending on the demon currently enslaved"; the retail 4.3.4 sniff,
         * build 15595, 2012-05-28: the cast in packet 189058, then 79460 in packet 189110, 20 s in packet 182284). The
         * master casts nothing for the script effect: `none` both times (BUG).
         */
        class WarlockDemonSoul : public WarlockControlScenario
        {
        public:
            WarlockDemonSoul() : WarlockControlScenario("warlock-demon-soul", 1318, "demonsoul") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDemonSoul }; }
            uint32 PetEntry() const override { return kFelhunterEntry; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulMs), Wait(kImpMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 77801: 26 fields, fnv 4811224d
                    { 77801, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79459: 26 fields, fnv 16a36c1f
                    { 79459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 563774587142405 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79460: 26 fields, fnv c1e6e9a5
                    { 79460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1181116023834 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79462: 49 fields, fnv 8142f7a8
                    { 79462, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 563224831328261 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 79463: 26 fields, fnv 31b6f32c
                    { 79463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79464: 49 fields, fnv e032c84f
                    { 79464, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                AppendDemonPrints(prints, DEMON_IMP);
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
                if (k == kFelhunter)
                {
                    CastSoul(reads, p, k);
                    return;
                }
                // what the first cast gave him (at the second step) or the second (at the end) and his demon's entry, read before
                // the demon is changed
                ReadPowers(reads, p, k == kImp ? kFelhunterPower : kImpPower);
                if (k == kImp)
                {
                    p->Auras().RemoveAurasDueToSpell(kFelhunterPower);
                    EndDemon(p);
                    if (!BuildOwnedPet(p, kImpEntry, P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI()))
                    {
                        m_rec.Note("his Imp was not built");
                    }
                    p->Casting().RemoveSpellCooldown(kDemonSoul, true);
                    m_rec.Note("his Felhunter's power taken off, his Felhunter ended and an Imp built by call; his Demon Soul cooldown taken off by call: " +
                               std::string(p->HasSpellCooldown(kDemonSoul) ? "still held" : "gone"));
                    CastSoul(reads, p, k);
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
                ran = ran && Kept(st, kFelhunter, "cast") == int64(kDemonSoul) && Kept(st, kImp, "cast") == int64(kDemonSoul);
                // the first cast's powers are read at the second step's act, the second cast's at the end's
                int64 const felhunterPowers = Kept(st, kImp, "powers");
                int64 const impPowers = Kept(st, kEnd, "powers");
                std::string const value = std::string("soul=felhunter=") + U(uint32(Kept(st, kImp, "demon"))) + ":" + Powers(felhunterPowers) + "/" +
                                          std::to_string(Kept(st, kImp, "whole")) + ",imp=" + U(uint32(Kept(st, kEnd, "demon"))) + ":" +
                                          Powers(impPowers) + "/" + std::to_string(Kept(st, kEnd, "whole"));
                bool const ok = ran && Kept(st, kImp, "demon") == int64(kFelhunterEntry) && felhunterPowers == kFelhunterBit &&
                                Kept(st, kImp, "whole") == kPowerMs && Kept(st, kEnd, "demon") == int64(kImpEntry) && impPowers == kImpBit &&
                                Kept(st, kEnd, "whole") == kPowerMs;
                std::string const detail =
                    "Demon Soul (" + U(kDemonSoul) + ") gives the power of the demon he has out: " + U(kFelhunterPower) + " with the Felhunter and " + U(kImpPower) +
                    " with the Imp, 20 s each (the retail 4.3.4 sniff, packets 189058, 189110 and 182284); the master gives none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonSoul = 77801;
            static constexpr uint32 kImpPower = 79459;
            static constexpr uint32 kFelhunterPower = 79460;
            static constexpr uint32 kFelguardPower = 79462;
            static constexpr uint32 kSuccubusPower = 79463;
            static constexpr uint32 kVoidwalkerPower = 79464;
            static constexpr int64 kImpBit = 1;                 ///< bit 0 of the powers mask
            static constexpr int64 kFelhunterBit = 2;           ///< bit 1
            static constexpr int64 kPowerMs = 20000;            ///< the whole duration of a power: 20 s
            static constexpr uint32 kSoulMs = 3000;
            static constexpr uint32 kImpMs = 3000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFelhunter = 0;
            static constexpr uint32 kImp = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;

            /// The five powers by their bit in a powers mask: the Imp's, the Felhunter's, the Felguard's, the Succubus' and
            /// the Voidwalker's.
            static uint32 const* PowerIds()
            {
                static uint32 const ids[5] = { kImpPower, kFelhunterPower, kFelguardPower, kSuccubusPower, kVoidwalkerPower };
                return ids;
            }

            /// The powers of a mask joined by `+`; `none` for none, `?` for a step not read.
            static std::string Powers(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                std::string out;
                for (uint32 i = 0; i < 5; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        out += (out.empty() ? "" : "+") + U(PowerIds()[i]);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// Demon Soul cast at himself with his mana at its maximum, the cast kept in `reads`.
            void CastSoul(std::map<std::string, int64>& reads, Player* p, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kDemonSoul, p, uint8(k + 1)));
                Pet* demon = p->GetPet();
                m_rec.Note("his Demon Soul with his demon of creature " + U(demon ? demon->GetEntry() : 0) + " out: cast " + U(uint32(reads["cast"])));
            }

            /// The powers `p` holds as a mask, the creature entry of his demon and the whole duration of `power`, kept in
            /// `reads`.
            void ReadPowers(std::map<std::string, int64>& reads, Player* p, uint32 power)
            {
                int64 mask = 0;
                for (uint32 i = 0; i < 5; ++i)
                {
                    mask |= Holds(p, PowerIds()[i]) << i;
                }
                Pet* demon = p->GetPet();
                reads["powers"] = mask;
                reads["demon"] = demon ? int64(demon->GetEntry()) : 0;
                reads["whole"] = HolderDuration(p, power);
                m_rec.Note("his demon of creature " + std::to_string(reads["demon"]) + "; the powers he holds [" + Powers(mask) + "], whole duration of " +
                           U(power) + " " + std::to_string(reads["whole"]) + " ms");
            }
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
                Unit* redirected = p->Combat().GetHostileRefManager().GetThreatRedirectionTarget();
                reads["toDemon"] = redirected && redirected == static_cast<Unit*>(demon) ? 1 : 0;
                reads["percent"] = int64(p->Combat().GetHostileRefManager().GetThreatRedirectionMod() * 100.0f + 0.5f);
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
         * S1463 `warlock-doom-bolt-demon-soul`: Doom Bolt (85692) untouched by Demon Soul: Imp (79459: ADD_FLAT_MODIFIER of 30 on
         * the critical chance, misc 7, class mask [261, 131264, 0], the cast-time Destruction spells; `spell_info.py 79459
         * 85692`: Doom Bolt's class mask is empty; issue #932, To prove 4 and #960: "Doom Bolt untouched by Demon Soul: Imp (a
         * guardian has no spell modifiers; the 4.3.4 data gives Doom Bolt an empty class mask)"). A level 85 human warlock with
         * no talent, Summon Doomguard (18540) and Bane of Doom (603) learned and Precision by call, as 1323 stages him, who
         * summons the Doomguard (creature 11859) as the cast handler takes the cast, with his Bane of Doom on the Camel. The
         * Doomguard's own damage bonus of 1000 for Doom Bolt at the Camel (UnitCombat::SpellDamageBonusDone of the guardian; a
         * guardian takes its owner's spell modifiers through the spell-modifier owner, as 1378 reads the Imp) and the critical
         * chance his modifiers give Doom Bolt are read with no Demon Soul and with Demon Soul: Imp put on him by call (him as its
         * caster, lesson 22). The control is Shadow Bolt (686, whose class mask the aura names): his modifiers must give it
         * the 30 points while Doom Bolt gets none, or the aura did not stand. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Bane of Doom at the Camel, Summon Doomguard (a guardian is there at the next step);   the step lasts 2 s;
         *  2. at 2.3 s: the Doomguard counted, the reads with no Demon Soul, the aura put on him, the reads again; the step lasts
         *     0.5 s;
         *  3. at 2.8 s: the Doomguards ended; the step marks the end.
         *
         * `doomboltsoul`: `doomboltsoul=count=<Doomguards>,done=<the bonus of 1000 without>/<with>,crit=<Doom Bolt's critical
         * points without>/<with>,control=<Shadow Bolt's critical points without>/<with>`. OK at `count=1,done=<d>/<d>,crit=0/0,
         * control=0/30`: Doom Bolt reads the same with and without Demon Soul: Imp (equal bonuses, no critical points) while the
         * aura gives the control its 30; a third read with Demon Soul taken off and Metamorphosis (47241: form 22, MOD_DAMAGE_PERCENT_DONE
         * of 20 on him) put on him by call gives `meta=<the bonus of 1000>/<the critical points>`, OK at `meta=<d>/0` with the bonus equal to
         * the first read (the Doomguard is untouched by his Metamorphosis, L16 of issue #932). The critical points are read through the Doomguard's own modifier owner (`guard->GetSpellMods()`:
         * its owner's for a Pet-class guardian, none otherwise, which reads -1: BUG), not through his. `done` is a print, not a proof:
         * Demon Soul: Imp holds no damage modifier, so the bonus is equal with or without it whatever the engine does. Units: points
         * of damage for the bonus of 1000 and percentage points for the critical chance. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockDoomBoltDemonSoul : public WarlockGuardiansScenario
        {
        public:
            WarlockDoomBoltDemonSoul() : WarlockGuardiansScenario("warlock-doom-bolt-demon-soul", 1463, "doomboltsoul") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonDoomguard, kBaneOfDoom }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 18540: 26 fields, fnv 813665b7
{ 18540, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectTriggerSpell", 60478 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60478: 26 fields, fnv c963618d
{ 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 603: 49 fields, fnv 410f86f8
{ 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17941: 26 fields, fnv c414789c
{ 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13843: 49 fields, fnv c66a1548
{ 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85692: 26 fields, fnv ef715569
{ 85692, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067748164 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47241: 72 fields, fnv 7283bd5c
{ 47241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 79459: 26 fields, fnv 16a36c1f
{ 79459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 563774587142405 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.Auras().HasAura(kPrecision) ? "held" : "not held"));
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
                if (k == 0)
                {
                    if (!camel)
                    {
                        m_rec.Note("the Camel is not staged");
                        return;
                    }
                    p->CastSpell(camel, kBaneOfDoom, true);
                    reads["doom"] = camel->Auras().GetSpellAuraHolder(kBaneOfDoom, p->GetObjectGuid()) ? 1 : 0;
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonDoomguard, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Bane of Doom on the Camel: ") + (reads["doom"] ? "held" : "not held") + "; Summon Doomguard cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == 2)
                {
                    EndGuardians(p, kDoomguardEntry);
                    m_rec.Note("the Doomguards ended");
                    return;
                }
                std::vector<Creature*> const guards = Alive(p, kDoomguardEntry);
                reads["count"] = int64(guards.size());
                Creature* guard = guards.empty() ? NULL : guards[0];
                for (uint32 pass = 0; pass < 3; ++pass)
                {
                    if (pass == 1)
                    {
                        PutAura(p, kDemonSoulImp, p);
                        reads["aura"] = Holds(p, kDemonSoulImp);
                        m_rec.Note("Demon Soul: Imp (" + U(kDemonSoulImp) + ") put on him by call: " + HolderOf(p, kDemonSoulImp));
                    }
                    else if (pass == 2)
                    {
                        p->Auras().RemoveAurasDueToSpell(kDemonSoulImp);
                        PutAura(p, kMetamorphosis, p);
                        reads["form"] = p->GetShapeshiftForm();
                        m_rec.Note("Demon Soul taken off, Metamorphosis (" + U(kMetamorphosis) + ") put on him by call: " + HolderOf(p, kMetamorphosis) + ", his form " +
                                   std::to_string(reads["form"]));
                    }
                    SpellEntry const* info = sSpellStore.LookupEntry(kDoomBolt);
                    std::string const tag = pass == 2 ? "meta" : (pass ? "with" : "without");
                    reads[tag + ".done"] = guard && info && camel ? int64(guard->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
                    reads[tag + ".crit"] = CriticalPoints(guard, kDoomBolt);
                    reads[tag + ".control"] = CriticalPoints(guard, kShadowBolt);
                    m_rec.Note("Doom Bolt " + tag + " Demon Soul: the Doomguard's bonus of 1000 " + std::to_string(reads[tag + ".done"]) + ", his critical points for Doom Bolt " +
                               std::to_string(reads[tag + ".crit"]) + ", for Shadow Bolt " + std::to_string(reads[tag + ".control"]));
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
                int64 const without = Kept(st, 1, "without.done"), with = Kept(st, 1, "with.done");
                int64 const meta = Kept(st, 1, "meta.done");
                bool const ok = ran && meta == without && Kept(st, 1, "meta.crit") == 0 && Kept(st, 1, "form") == 22 && Kept(st, 0, "doom") == 1 && Kept(st, 0, "cast") == int64(kSummonDoomguard) && Kept(st, 1, "count") == 1 && Kept(st, 1, "aura") == 1 &&
                                without > 0 && without == with && Kept(st, 1, "without.crit") == 0 && Kept(st, 1, "with.crit") == 0 &&
                                Kept(st, 1, "without.control") == 0 && Kept(st, 1, "with.control") == 30;
                std::string const value = "doomboltsoul=count=" + std::to_string(Kept(st, 1, "count")) + ",done=" + std::to_string(without) + "/" + std::to_string(with) +
                                          ",crit=" + std::to_string(Kept(st, 1, "without.crit")) + "/" + std::to_string(Kept(st, 1, "with.crit")) +
                                          ",control=" + std::to_string(Kept(st, 1, "without.control")) + "/" + std::to_string(Kept(st, 1, "with.control")) +
                                          ",meta=" + std::to_string(meta) + "/" + std::to_string(Kept(st, 1, "meta.crit"));
                std::string const detail =
                    "Demon Soul: Imp (" + U(kDemonSoulImp) + ") leaves the Doomguard's Doom Bolt (" + U(kDoomBolt) + ") as it was and gives Shadow Bolt (" + U(kShadowBolt) +
                    ") its 30 critical points";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What the spell modifiers of the critical chance of `unit` (the Doomguard) make of 0 for `spell`
            /// (SpellModMgr::ApplySpellMod through the guardian's own modifier owner, as UnitCombat::IsSpellCrit takes
            /// them: UnitCombatBonus.cpp), rounded; -1 when it has none (a guardian that is not of the Pet class has no
            /// owner of modifiers, and a read on his own would not be the guardian's).
            static int64 CriticalPoints(Unit* unit, uint32 spell)
            {
                float value = 0.0f;
                SpellModMgr* mods = unit ? unit->GetSpellMods() : NULL;
                if (!mods)
                {
                    return -1;
                }
                mods->ApplySpellMod(spell, SPELLMOD_CRITICAL_CHANCE, value);
                return int64(std::lround(value));
            }

            static constexpr uint32 kSummonDoomguard = 18540;
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kDoomBolt = 85692;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kDemonSoulImp = 79459;
            static constexpr uint32 kMetamorphosis = 47241;     ///< the form: +20 percent damage done to him, which the Doomguard does not take
            static constexpr uint32 kDoomguardEntry = 11859;
            static constexpr uint32 kSummonMs = 2000;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1503 `warlock-demon-soul-powers`: Demon Soul's pick by demon and its Imp, Felhunter, Succubus and Felguard powers (issue
         * #932, To prove 2, "Demon Soul's pick by demon and its Imp, Felhunter, Succubus and Felguard powers"; 1318 reads the
         * Felhunter's and the Imp's pick and 1351 the Voidwalker's). Demon Soul (77801: a script effect that casts the power of the
         * demon he has, `DemonSoul.cpp:40-60` names the five) is cast by a level 85 human warlock (3000 spell power, Precision, no
         * crit, no talent), his mana set to its maximum before each cast (the cast handler's, `CastAsHandler`), first with a
         * Succubus (1863) and then with a Felguard (17252), each built by call (`BuildOwnedPet`, as 1318 swaps its demons) beside
         * him, the demon before ended (`EndDemon`) and Demon Soul's cooldown taken off him by call. Each power is then put on him
         * by call with him as caster (lesson 22) in turn, taken off before the next, and what it does is read through his spell
         * modifiers (`SpellModMgr::ApplySpellMod`) and the done step of his spells (`UnitCombat::SpellDamageBonusDone` for 1000):
         * the Imp's 79459 (ADD_FLAT_MODIFIER of 30 on the critical chance, misc 7, the cast-time Destruction spells), the Felhunter's
         * 79460 (ADD_PCT_MODIFIER of 20 on the damage over time, misc 22), the Succubus' 79463 (ADD_PCT_MODIFIER of 10 on the damage,
         * misc 0, Shadow Bolt), the Felguard's 79462 (MOD_CASTING_SPEED_NOT_STACK of 15 and MOD_DAMAGE_PERCENT_DONE of 10 on the
         * Fire and Shadow school mask 36); `spell_info.py 77801 79459 79460 79462 79463`. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Succubus built, Demon Soul;            the step lasts 3 s;
         *  2. at 3.3 s: the powers he holds read, the Succubus' power taken off, the Succubus ended, a Felguard built, the cooldown
         *     taken off, Demon Soul;                               the step lasts 3 s;
         *  3. at 6.3 s: the powers he holds read, the Felguard's power taken off, then each of the four powers put on by call, read and
         *     taken off in turn;                                  the step lasts 0.5 s;
         *  4. at 6.8 s: the step marks the end; the Felguard is ended by call.
         *
         * `soulpowers`: `soulpowers=pick=<the powers he held after the first cast, joined by +>/<after the second>,imp=<the critical
         * chance modifier of Shadow Bolt 686 with 79459>/<of Corruption 172>,felhunter=<the modifier of the damage over time of 172
         * with 79460, of 10000>,succubus=<the modifier of the damage of 686 with 79463, of 10000>/<of Incinerate 29722>,felguard=
         * <his cast haste in hundredths of a percent with 79462>/<the done step of 686 with 79462 over the done step before it, in
         * thousandths>/<of 29722>/<of Frostbolt 116>,done=<the three done steps with it>,plain=<the three before it>`, the done steps
         * for 1000 points read just before the aura is put by call and again after it. OK at
         * `pick=79463/79462,imp=30/0,felhunter=12000,succubus=11000/10000,felguard=1500/1100/1100/1000` (the first two ratios
         * within 1): the done steps are judged as ratios, never as absolutes, because his done includes his 3000 spell power times
         * the spell's coefficient (`UnitCombatBonus.cpp`); the Succubus gives its own
         * power alone and the Felguard its own, the Imp's 30 percent crit on Shadow Bolt and none on Corruption, the Felhunter's 20
         * percent on the periodic damage, the Succubus' 10 percent on Shadow Bolt only, the Felguard's 15 percent haste and 10 percent
         * on Fire and Shadow (1100 for Shadow Bolt and Incinerate, 1000 for the Frost control). Units: hundredths of a percent and
         * thousandths. The master casts nothing for the script effect: `pick=none/none` (BUG). The line is otherwise the same on both
         * trees.
         */
        class WarlockDemonSoulPowers : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonSoulPowers() : WarlockSpecProofScenario("warlock-demon-soul-powers", 1503, "soulpowers") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDemonSoul }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulMs), Wait(kSoulMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagePrints({
// 77801: 26 fields, fnv 4811224d
{ 77801, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79459: 26 fields, fnv 16a36c1f
{ 79459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 563774587142405 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79460: 26 fields, fnv c1e6e9a5
{ 79460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1181116023834 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79462: 49 fields, fnv 8142f7a8
{ 79462, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 563224831328261 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79463: 26 fields, fnv 31b6f32c
{ 79463, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79464: 49 fields, fnv e032c84f
{ 79464, { { "eff0.present", 1 }, { "eff0.Effect", 130 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
                AppendDemonPrints(prints, DEMON_SUCCUBUS);
                AppendDemonPrints(prints, DEMON_FELGUARD);
                return prints;
            }

            /// The powers he holds as a mask, one bit for each of kPowers in order.
            static int64 PowersOf(Player* p)
            {
                int64 mask = 0;
                for (uint32 i = 0; i < 5; ++i)
                {
                    mask |= (p->Auras().HasAura(kPowers[i]) ? int64(1) : int64(0)) << i;
                }
                return mask;
            }

            /// A mask's powers as a list of spell ids joined by +, `none` for none, `?` for a step not read.
            static std::string PowersText(int64 mask)
            {
                if (mask < 0)
                {
                    return "?";
                }
                std::vector<int64> held;
                for (uint32 i = 0; i < 5; ++i)
                {
                    if (mask & (int64(1) << i))
                    {
                        held.push_back(int64(kPowers[i]));
                    }
                }
                return JoinedWith(held);
            }

            /// The done step of `spell` for 1000 points at the Camel: UnitCombat::SpellDamageBonusDone.
            static int64 DoneOf(Player* p, Creature* camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(p->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
            }

            /// His cast haste in hundredths of a percent, -1 for a field that is not above 0 (ApplyHasteRating's formula).
            static int64 HasteNow(Player* p)
            {
                float const castHaste = p->GetFloatValue(UNIT_MOD_CAST_HASTE);
                return castHaste > 0.0f ? int64((1.0 / double(castHaste) - 1.0) * 10000.0 + 0.5) : -1;
            }

            void Soul(std::map<std::string, int64>& reads, Player* p, uint32 k)
            {
                p->Casting().RemoveSpellCooldown(kDemonSoul, true);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kDemonSoul, p, uint8(k + 1)));
                Pet* demon = p->GetPet();
                m_rec.Note("his Demon Soul with his demon of creature " + U(demon ? demon->GetEntry() : 0) + " out: cast " + U(uint32(reads["cast"])));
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
                if (k == 0)
                {
                    if (!BuildOwnedPet(p, kSuccubusEntry, P0.x, P0.y + kPetOffset, 0.0f, false))
                    {
                        m_rec.Note("his Succubus was not built");
                    }
                    Soul(reads, p, k);
                    return;
                }
                if (k == kEnd)
                {
                    EndDemon(p);
                    return;
                }
                reads["picked"] = PowersOf(p);
                m_rec.Note("the powers he holds [" + PowersText(reads["picked"]) + "]");
                if (k == 1)
                {
                    for (uint32 power : kPowers)
                    {
                        p->Auras().RemoveAurasDueToSpell(power);
                    }
                    EndDemon(p);
                    if (!BuildOwnedPet(p, kFelguardEntry, P0.x, P0.y + kPetOffset, 0.0f, false))
                    {
                        m_rec.Note("his Felguard was not built");
                    }
                    Soul(reads, p, k);
                    return;
                }
                for (uint32 power : kPowers)
                {
                    p->Auras().RemoveAurasDueToSpell(power);
                }
                PutAura(p, kImp, p);
                reads["impBolt"] = ModifiedBy(p, kShadowBolt, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["impCorruption"] = ModifiedBy(p, kCorruption, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                p->Auras().RemoveAurasDueToSpell(kImp);
                PutAura(p, kFelhunter, p);
                reads["felhunter"] = ModifiedBy(p, kCorruption, SPELLMOD_DOT, 10000.0f);
                p->Auras().RemoveAurasDueToSpell(kFelhunter);
                PutAura(p, kSuccubus, p);
                reads["succubusBolt"] = ModifiedBy(p, kShadowBolt, SPELLMOD_DAMAGE, 10000.0f);
                reads["succubusIncinerate"] = ModifiedBy(p, kIncinerate, SPELLMOD_DAMAGE, 10000.0f);
                p->Auras().RemoveAurasDueToSpell(kSuccubus);
                reads["plainBolt"] = DoneOf(p, camel, kShadowBolt);
                reads["plainIncinerate"] = DoneOf(p, camel, kIncinerate);
                reads["plainFrostbolt"] = DoneOf(p, camel, kFrostbolt);
                PutAura(p, kFelguard, p);
                reads["haste"] = HasteNow(p);
                reads["doneBolt"] = DoneOf(p, camel, kShadowBolt);
                reads["doneIncinerate"] = DoneOf(p, camel, kIncinerate);
                reads["doneFrostbolt"] = DoneOf(p, camel, kFrostbolt);
                p->Auras().RemoveAurasDueToSpell(kFelguard);
                m_rec.Note("by call, each in turn: Imp's crit on Shadow Bolt " + std::to_string(reads["impBolt"]) + " and Corruption " + std::to_string(reads["impCorruption"]) +
                           "; Felhunter's damage over time of Corruption " + std::to_string(reads["felhunter"]) + "; Succubus' damage of Shadow Bolt " + std::to_string(reads["succubusBolt"]) +
                           " and Incinerate " + std::to_string(reads["succubusIncinerate"]) + "; Felguard's haste " + std::to_string(reads["haste"]) + ", done for Shadow Bolt " +
                           std::to_string(reads["doneBolt"]) + ", Incinerate " + std::to_string(reads["doneIncinerate"]) + ", Frostbolt " + std::to_string(reads["doneFrostbolt"]) +
                           " (before it: " + std::to_string(reads["plainBolt"]) + "/" + std::to_string(reads["plainIncinerate"]) + "/" + std::to_string(reads["plainFrostbolt"]) + ")");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const first = PowersText(Kept(st, 1, "picked"));
                std::string const second = PowersText(Kept(st, 2, "picked"));
                int64 const boltRatio = Permille(Kept(st, 2, "doneBolt"), Kept(st, 2, "plainBolt"));
                int64 const incinerateRatio = Permille(Kept(st, 2, "doneIncinerate"), Kept(st, 2, "plainIncinerate"));
                int64 const frostRatio = Permille(Kept(st, 2, "doneFrostbolt"), Kept(st, 2, "plainFrostbolt"));
                bool const ok = Kept(st, 0, "cast") == int64(kDemonSoul) && Kept(st, 1, "cast") == int64(kDemonSoul) && first == U(kSuccubus) && second == U(kFelguard) &&
                                Kept(st, 2, "impBolt") == 30 && Kept(st, 2, "impCorruption") == 0 && Kept(st, 2, "felhunter") == 12000 &&
                                Kept(st, 2, "succubusBolt") == 11000 && Kept(st, 2, "succubusIncinerate") == 10000 && Kept(st, 2, "haste") == 1500 &&
                                Kept(st, 2, "plainBolt") > 0 && Kept(st, 2, "plainIncinerate") > 0 && Kept(st, 2, "plainFrostbolt") > 0 &&
                                boltRatio >= 1099 && boltRatio <= 1101 && incinerateRatio >= 1099 && incinerateRatio <= 1101 && frostRatio == 1000;
                std::string const value = "soulpowers=pick=" + first + "/" + second + ",imp=" + std::to_string(Kept(st, 2, "impBolt")) + "/" + std::to_string(Kept(st, 2, "impCorruption")) +
                                          ",felhunter=" + std::to_string(Kept(st, 2, "felhunter")) + ",succubus=" + std::to_string(Kept(st, 2, "succubusBolt")) + "/" +
                                          std::to_string(Kept(st, 2, "succubusIncinerate")) + ",felguard=" + std::to_string(Kept(st, 2, "haste")) + "/" +
                                          std::to_string(boltRatio) + "/" + std::to_string(incinerateRatio) + "/" + std::to_string(frostRatio) +
                                          ",done=" + std::to_string(Kept(st, 2, "doneBolt")) + "/" + std::to_string(Kept(st, 2, "doneIncinerate")) + "/" + std::to_string(Kept(st, 2, "doneFrostbolt")) +
                                          ",plain=" + std::to_string(Kept(st, 2, "plainBolt")) + "/" + std::to_string(Kept(st, 2, "plainIncinerate")) + "/" + std::to_string(Kept(st, 2, "plainFrostbolt"));
                std::string const detail =
                    "Demon Soul (" + U(kDemonSoul) + ") gives the Succubus' power (" + U(kSuccubus) + ") with a Succubus and the Felguard's (" + U(kFelguard) + ") with a Felguard, and the "
                    "powers read: 30 percent crit on Shadow Bolt (Imp), 20 percent on periodic damage (Felhunter), 10 percent on Shadow Bolt (Succubus), 15 percent haste and 10 percent "
                    "Fire and Shadow (Felguard)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonSoul = 77801;
            static constexpr uint32 kImp = 79459;               ///< +30 percent crit on the cast-time Destruction spells, 20 s
            static constexpr uint32 kFelhunter = 79460;         ///< +20 percent periodic Shadow damage, 20 s
            static constexpr uint32 kFelguard = 79462;          ///< +15 percent spell haste and +10 percent Fire and Shadow damage, 20 s
            static constexpr uint32 kSuccubus = 79463;          ///< +10 percent Shadow Bolt damage, 20 s
            static constexpr uint32 kVoidwalker = 79464;        ///< the threat redirection, 15 s
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kFrostbolt = 116;           ///< the control: a Frost spell
            static constexpr uint32 kPowers[5] = { kImp, kFelhunter, kFelguard, kSuccubus, kVoidwalker };
            static constexpr uint32 kSoulMs = 3000;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockDemonSoulScenarios(Runner& r)
    {
        r.Register(new WarlockDemonSoul());
        r.Register(new WarlockDemonSoulVoidwalker());
        r.Register(new WarlockDoomBoltDemonSoul());
        r.Register(new WarlockDemonSoulPowers());
    }
}
