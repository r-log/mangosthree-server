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
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinLayOnHands.cpp
 * @brief The scenario of Lay on Hands (2042): the heal of the paladin's maximum health, the mana Glyph of Divinity
 * gives him, and the cooldown Glyph of Lay on Hands cuts.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2042 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Lay on Hands (633), Glyph of Divinity (54939) and its energize (54986), Glyph of Lay on
        /// Hands (57955), Forbearance (25771), its companion aura (61988) and the crit aura (23434), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& LayOnHandsPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 633: 26 fields, fnv 97926bf8
{ 633, { { "eff0.present", 1 }, { "eff0.Effect", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54939: 26 fields, fnv 745f57c7
{ 54939, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54986: 26 fields, fnv e2f36d6f
{ 54986, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57955: 26 fields, fnv 50d77f19
{ 57955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -180000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 25771: 26 fields, fnv 997a9aaa
{ 25771, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61988: the companion aura is a server spell (spell_template, Rel22_16_045_Paladin_Class_Rows), which the client data
// lacks, so prints.py writes no effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target kind
// 25, as the row's columns hold it. The entry is on several lines: reach_check.py reads the client data's shape and
// compares only a one-line entry.
{ 61988,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 25 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2042 `paladin-lay-on-hands`: a level 85 human paladin with no talents and no gear, taught Lay on Hands
         * (633), his spell crit taken to none (the crit aura 23434 at -100), a friend (a level 85 mage in his group)
         * and the Camel three yards ahead. Four steps 2.5 s apart, each acting at its start with the friend at half his
         * health, his mana at half its maximum, Forbearance and its companion aura off the friend, Lay on Hands'
         * cooldown, its category's and the global cooldown off, and the cast made at the friend as the cast handler
         * makes it (CastAsHandler):
         *  - 0: no glyph: the heal, and no energize;
         *  - 1: Glyph of Divinity (54939) put on him by call: the heal and the energize of 54986;
         *  - 2: the glyph of step 1 taken off, Glyph of Lay on Hands (57955) put on him by call: the heal, no energize,
         *    and the cooldown the cast starts;
         *  - 3: nothing (the read of step 2).
         * Lay on Hands heals for the paladin's maximum health, which no crit and no bonus changes (the heal of a spell
         * with no damage class); with Glyph of Divinity he regains 10 percent of his maximum mana (54939's text "10% of
         * your maximum mana": 54986 is an energize of a percent of the maximum mana, its value the glyph's effect), by
         * the energize log of 54986 whose amount is `10 x his maximum mana / 100` to the whole point; the cooldown, 10
         * minutes, is 7 with Glyph of Lay on Hands (57955's -3 minutes, a generic modifier of the cooldown): it is read
         * from the stored cooldown less the clock, within a second of 600 and of 420.
         *
         * `layOnHands`: `heal=<yes|no>,mana=<the energize of step 1, or
         * none>,quiet=<yes|no>,cooldown=<yes|no>/<yes|no>`, where `heal` is the log of step 0, 1 and 2 each once at his
         * maximum health, `quiet` that steps 0 and 2 gave no energize, and the cooldown pair that step 0's and step 2's
         * stored cooldown lay within a second of 600 and 420. OK at `heal=yes,mana=<10 percent of his maximum
         * mana>,quiet=yes,cooldown=yes/yes`. At the W1 master the glyph gives no mana:
         * `heal=yes,mana=none,quiet=yes,cooldown=yes/yes` (BUG).
         */
        class PaladinLayOnHands : public PaladinProofScenario
        {
        public:
            PaladinLayOnHands() : PaladinProofScenario("paladin-lay-on-hands", 2042, "layOnHands") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kLayOnHands }; }

            /// His heal is declared.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return LayOnHandsPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate || k > kCooldownStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->Auras().RemoveAurasDueToSpell(kGlyphOfDivinity);
                p->Auras().RemoveAurasDueToSpell(kGlyphOfLayOnHands);
                if (k == kDivinityStep)
                {
                    PutAura(p, kGlyphOfDivinity, p);
                }
                else if (k == kCooldownStep)
                {
                    PutAura(p, kGlyphOfLayOnHands, p);
                }
                mate->Auras().RemoveAurasDueToSpell(kForbearance);
                mate->Auras().RemoveAurasDueToSpell(kForbearanceMarker);
                ReadyAgain(*p, kLayOnHands);
                SetMana(*p, p->GetMaxPower(POWER_MANA) / 2);
                mate->SetHealth(mate->GetMaxHealth() / 2);
                reads["glyph"] = Holds(p, kGlyphOfDivinity) + 2 * Holds(p, kGlyphOfLayOnHands);
                reads["maxHealth"] = int64(p->GetMaxHealth());
                reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, kLayOnHands, mate, uint8(k + 1)));
                SpellCooldowns const& cooldowns = p->Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator held = cooldowns.find(kLayOnHands);
                reads["left"] = held == cooldowns.end() ? -1 : (held->second.endMs - WorldClock::NowUnixMs()) / 1000;
                m_rec.Note("step " + U(k) + ": Lay on Hands at his friend with the glyphs " +
                           std::to_string(reads["glyph"]) + " (1 Divinity, 2 Lay on Hands): cast " +
                           std::to_string(reads["cast"]) + ", his cooldown of it " + std::to_string(reads["left"]) +
                           " seconds");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                for (uint32 k = 0; k <= kCooldownStep; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kLayOnHands) || Kept(st, k, "glyph") != GlyphOf(k))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the glyph put on "
                               "him was not the step's)";
                    }
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                bool heal = true;
                std::string amounts;
                for (uint32 k = 0; k <= kCooldownStep; ++k)
                {
                    std::vector<int64> found;
                    for (Heal const& log : logs)
                    {
                        if (log.step == k)
                        {
                            found.push_back(log.amount);
                        }
                    }
                    heal = heal && found.size() == 1 && found[0] == Kept(st, k, "maxHealth");
                    amounts += (amounts.empty() ? "" : "/") +
                               (found.empty() ? std::string("none") : std::to_string(found[0]));
                }
                std::string const gained = EnergizeAmounts(kDivinityStep, kGlyphMana);
                int64 const wanted = Kept(st, kDivinityStep, "maxMana") * kManaPercent / 100;
                int64 const mana = gained.empty() ? -1 : int64(strtoul(gained.c_str(), NULL, 10));
                bool const quiet = EnergizeAmounts(0, kGlyphMana).empty() &&
                                   EnergizeAmounts(kCooldownStep, kGlyphMana).empty();
                bool const plain = std::llabs(Kept(st, 0, "left") - kCooldownSeconds) <= 1;
                bool const cut =
                    std::llabs(Kept(st, kCooldownStep, "left") - (kCooldownSeconds - kGlyphCutSeconds)) <= 1;
                std::string const value = "heal=" + std::string(Word(heal)) + ",mana=" +
                                          (mana < 0 ? std::string("none") : std::to_string(mana)) + ",quiet=" +
                                          Word(quiet) + ",cooldown=" + Word(plain) + "/" + Word(cut);
                bool const ok = heal && mana == wanted && wanted > kManaPercent && quiet && plain && cut;
                std::string const detail =
                    "Lay on Hands healed the friend once in each of the three steps for the paladin's maximum health "
                    "(the logs " + amounts + "); with Glyph of Divinity he regained " + std::to_string(mana) +
                    " mana (" + std::to_string(wanted) + " wanted: " + std::to_string(kManaPercent) +
                    " percent of his maximum mana, " + std::to_string(Kept(st, kDivinityStep, "maxMana")) +
                    "), and none in the steps without it; "
                    "his cooldown after the cast was within a second of " + std::to_string(kCooldownSeconds) +
                    " seconds with no glyph (" + std::to_string(Kept(st, 0, "left")) + ") and of " +
                    std::to_string(kCooldownSeconds - kGlyphCutSeconds) + " with Glyph of Lay on Hands (" +
                    std::to_string(Kept(st, kCooldownStep, "left")) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLayOnHands = 633;
            static constexpr uint32 kGlyphOfDivinity = 54939;
            static constexpr uint32 kGlyphMana = 54986;
            static constexpr uint32 kGlyphOfLayOnHands = 57955;
            static constexpr uint32 kForbearance = 25771;
            static constexpr uint32 kForbearanceMarker = 61988;
            static constexpr uint32 kFriendLevel = 85;
            /// Glyph of Divinity's text: "10% of your maximum mana".
            static constexpr int64 kManaPercent = 10;
            /// Lay on Hands' cooldown, 10 minutes (its category's 600000 ms), and what Glyph of Lay on Hands takes off
            /// it, 3 minutes (57955's -180000 ms).
            static constexpr int64 kCooldownSeconds = 600;
            static constexpr int64 kGlyphCutSeconds = 180;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kDivinityStep = 1;
            static constexpr uint32 kCooldownStep = 2;
            static constexpr size_t kSteps = 4;

            ObjectGuid m_friend;

            /// The glyphs step k puts on him, as a number: 1 for Divinity, 2 for Lay on Hands, 0 for none.
            static int64 GlyphOf(uint32 k)
            {
                return k == kDivinityStep ? 1 : (k == kCooldownStep ? 2 : 0);
            }

            /// One heal log of his Lay on Hands: the 0-based step whose windows hold it and the heal with what a shield
            /// took, before the overheal.
            struct Heal
            {
                uint32 step = 0;
                int64 amount = 0;
            };

            /// Every heal log of his Lay on Hands in the steps' windows, in order.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number > 0 &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == kLayOnHands && log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        out.push_back(heal);
                    }
                }
                return out;
            }
        };
    }

    void RegisterPaladinLayOnHandsScenarios(Runner& r)
    {
        r.Register(new PaladinLayOnHands());
    }
}
