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
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonSoul.cpp
 * @brief Demon Soul's scenarios: Demon Soul (77801) with a Felhunter and then an Imp out, and with a Voidwalker out,
 * whose power (79464) redirects the warlock's threat. Orders 1318 and 1351.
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
                    p->RemoveAurasDueToSpell(kFelhunterPower);
                    EndDemon(p);
                    if (!BuildOwnedPet(p, kImpEntry, P0.x, P0.y + kPetOffset, 0.0f, PetRunsAI()))
                    {
                        m_rec.Note("his Imp was not built");
                    }
                    p->RemoveSpellCooldown(kDemonSoul, true);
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
    }

    void RegisterWarlockDemonSoulScenarios(Runner& r)
    {
        r.Register(new WarlockDemonSoul());
        r.Register(new WarlockDemonSoulVoidwalker());
    }
}
