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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFireElemental.cpp
 * @brief The Fire Elemental's scenario (1630): Fire Elemental Totem calls the Greater Fire Elemental as his guardian, which
 * takes his numbers once, casts Fire Blast at his victim, and leaves with its totem at Totemic Recall.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Fire Elemental Totem (2894), the summon the shaman casts at the end of its cast (32982) and
        /// the spell its first effect triggers, which the client's data lacks (32186), the elemental's Fire Blast (57984),
        /// Fire Nova (12470) and Fire Shield (13376), Glyph of Fire Elemental Totem (55455), Totemic Recall (36936) and Hit
        /// Me (100446), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ElementalPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2894: 26 fields, fnv 1dbabb52
{ 2894, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3888 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15439 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32982: 72 fields, fnv b5ac8653
{ 32982, { { "eff0.present", 1 }, { "eff0.Effect", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32186 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15438 }, { "eff2.EffectMiscValue_1", 61 }, { "eff2.EffectRadiusIndex_0", 8 }, { "eff2.ImplicitTarget_0", 32 }, { "eff2.EffectIndex", 2 } } },
// 32186: the spell 32982's first effect triggers; the client's data lacks it, so no cast reaches it
{ 32186, { { "absent", 1 } } },
// 57984: 26 fields, fnv b1b17d3d
{ 57984, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12470: 26 fields, fnv e26378a3
{ 12470, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 48 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 10 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13376: 26 fields, fnv 0347e55e
{ 13376, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1023611503 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55455: 49 fields, fnv 4323a565
{ 55455, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -300000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 36936: 26 fields, fnv 9e3ddaa1
{ 36936, { { "eff0.present", 1 }, { "eff0.Effect", 110 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1630 `shaman-fire-elemental`: a level 85 dwarf shaman at 3000 spell power (his crit taken to none) and a Camel
         * 10 yards ahead of him with Hit Me (+20 percent spell hit for whoever casts at it, so that no Fire Blast misses).
         * Fire Elemental Totem is dropped (his triggered cast of 2894); at the end of that cast the class script casts 32982 at
         * him, triggered, which calls the Greater Fire Elemental (creature 15438) as his guardian. The elemental's AI takes
         * the numbers of his snapshot at its first update, attacks his victim, and casts Fire Blast (57984) at it. Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: his stamina, his intellect and his fire spell power read (the numbers the elemental takes), his attack
         *     on the Camel (his victim, UnitCombat::Attack with no melee swing), Fire Elemental Totem dropped; the step lasts 9.5 s
         *     (Fire Nova at once, the Camel being within its 10 yards, then Fire Blast at about 2.4 s and 8.4 s);
         *  2. at 9.8 s: the elemental read (its owner, its level, its maximum health and mana, its weapon, its swing, its
         *     bonus damage) and the Fire Blasts of step 1 read; Totemic Recall cast (his triggered cast of 36936: it ends the
         *     totem); the step lasts 1.0 s;
         *  3. at 10.8 s: the elementals within 60 yards of him are counted, and the elemental and the totem ended.
         *
         * `fire`: `fire=totem=<the totem's creature entry in his fire slot>,count=<the Fire Elementals at step 2>,his=<1 when its
         * owner is him>,health=<its maximum health>/<wanted>,mana=<its maximum mana>/<wanted>,weapon=<minimum>..<maximum>,
         * swing=<ms>,bonus=<its bonus damage>/<wanted>,blast=<Fire Blasts judged>/<outside the want>,hit=<least>..<greatest>,
         * want=<lowest>..<highest>,after=<the Fire Elementals at step 3>`. The wants are from his staged values and the
         * rulings: health 4,643 + 7.5 x his stamina and mana 8,508 + 4.5 x his intellect (each truncated), the weapon 427 to 461
         * at 2.0 s, bonus damage 55 percent of his fire spell power (truncated; patch 4.3.0). A Fire Blast's want is the client's
         * number: its effect's value at the elemental's level (the base 23 and a die of 6 by the level rule of 57984's attribute,
         * x 6.4476: 148 to 186) and its coefficient 0.429 of that bonus damage, truncated, a
         * few points of room; the hits are what the logs held before absorb and resist, the critical ones left out (the
         * elemental rolls a creature's own chance); a hit must be over the bare base. OK at `fire=totem=15439,count=1,his=1,`
         * the numbers equal, `blast=<n>/0` with n at least 1 (2: one crit of the elemental's own 5 percent still leaves one) and `after=0`: the Greater Fire Elemental is his, takes his
         * numbers, casts, and leaves with its totem. The master has no elemental (its totem's 3.3.5 summon row is gone): BUG at
         * `count=0`.
         */
        class ShamanFireElemental : public ShamanProofScenario
        {
        public:
            ShamanFireElemental() : ShamanProofScenario("shaman-fire-elemental", 1630, "fire") {}

        protected:
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRecallMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ElementalPrints().begin(), ElementalPrints().end());
                return prints;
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
                reads["camel"] = camel ? 1 : 0;
                if (!camel)
                {
                    return;
                }
                if (k == kDropStep)
                {
                    reads["stamina"] = int64(p->GetStat(STAT_STAMINA));
                    reads["intellect"] = int64(p->GetStat(STAT_INTELLECT));
                    reads["power"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                    reads["victim"] = p->Combat().Attack(camel, false) && p->getVictim() == camel ? 1 : 0;
                    DropTotem(*p, kFireElementalTotemSpell);
                    Totem* totem = TotemIn(*p, kFireSlot);
                    reads["totem"] = totem ? int64(totem->GetEntry()) : 0;
                    reads["madeAtOnce"] = GuardianOf(*p, kFireElemental) ? 1 : 0;
                    m_rec.Note("his stamina " + std::to_string(reads["stamina"]) + ", intellect " + std::to_string(reads["intellect"]) +
                               ", fire spell power " + std::to_string(reads["power"]) + "; his attack on the Camel " +
                               (reads["victim"] ? "started" : "refused"));
                    m_rec.Note(TotemText(ReadTotem(totem)));
                    m_rec.Note(std::string("a Fire Elemental of his stands at once after the cast: ") + (reads["madeAtOnce"] ? "yes" : "no"));
                    return;
                }
                if (k == kReadStep)
                {
                    Pet* guardian = GuardianOf(*p, kFireElemental);
                    GuardianRead const read = ReadGuardian(*p, guardian);
                    reads["count"] = int64(Alive(p, kFireElemental).size());
                    reads["present"] = read.present ? 1 : 0;
                    reads["his"] = read.his ? 1 : 0;
                    reads["level"] = int64(read.level);
                    reads["health"] = int64(read.maxHealth);
                    reads["mana"] = int64(read.maxMana);
                    reads["bonus"] = int64(read.bonusDamage);
                    reads["weaponLow"] = int64(read.minDamage);
                    reads["weaponHigh"] = int64(read.maxDamage);
                    reads["swing"] = int64(read.swing);
                    m_rec.Note(GuardianText(read));
                    int64 bare = 0;
                    int64 low = 0;
                    int64 high = 0;
                    reads["want"] = Want(Kept(st, kDropStep, "power"), kLevel, bare, low, high) ? 1 : 0;
                    reads["bare"] = bare;
                    reads["low"] = low;
                    reads["high"] = high;
                    Blasts(st, reads, kDropStep, low, high);
                    reads["standing"] = TotemIn(*p, kFireSlot) ? 1 : 0;
                    p->CastSpell(p, kTotemicRecall, true);
                    reads["gone"] = TotemIn(*p, kFireSlot) ? 0 : 1;
                    m_rec.Note(std::string("his Totemic Recall: the fire totem stood before it and ") + (reads["gone"] ? "is gone after it" : "stands after it"));
                    return;
                }
                reads["after"] = int64(Alive(p, kFireElemental).size());
                reads["stays"] = GuardianOf(*p, kFireElemental) ? 1 : 0;
                m_rec.Note(U(uint32(reads["after"])) + " Fire Elementals of his stand after the Recall; he " + (reads["stays"] ? "still lists one" : "lists none"));
                EndGuardians(p, kFireElemental);
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const stamina = Kept(st, kDropStep, "stamina");
                int64 const intellect = Kept(st, kDropStep, "intellect");
                int64 const power = Kept(st, kDropStep, "power");
                int64 const healthWant = kHealthBase + stamina * kHealthPerStaminaTwice / 2;
                int64 const manaWant = kManaBase + intellect * kManaPerIntellectTwice / 2;
                int64 const bonusWant = power > 0 ? power * kSharePercent / 100 : 0;
                int64 const count = Kept(st, kReadStep, "count");
                int64 const health = Kept(st, kReadStep, "health");
                int64 const mana = Kept(st, kReadStep, "mana");
                int64 const bonus = Kept(st, kReadStep, "bonus");
                int64 const weaponMin = Kept(st, kReadStep, "weaponLow");
                int64 const weaponMax = Kept(st, kReadStep, "weaponHigh");
                int64 const swing = Kept(st, kReadStep, "swing");
                int64 const judged = Kept(st, kReadStep, "judged");
                int64 const outside = Kept(st, kReadStep, "outside");
                int64 const least = Kept(st, kReadStep, "least");
                int64 const greatest = Kept(st, kReadStep, "greatest");
                int64 const after = Kept(st, kEndStep, "after");
                bool const staged = Kept(st, kDropStep, "camel") == 1 && Kept(st, kDropStep, "victim") == 1 &&
                                    Kept(st, kDropStep, "totem") == int64(kFireElementalTotem) && Kept(st, kReadStep, "want") == 1;
                bool const made = count == 1 && Kept(st, kReadStep, "present") == 1 && Kept(st, kReadStep, "his") == 1 &&
                                  Kept(st, kReadStep, "level") == kLevel;
                bool const numbers = health == healthWant && mana == manaWant && weaponMin == kWeaponMin && weaponMax == kWeaponMax &&
                                     swing == kSwingMs && bonus == bonusWant && bonusWant > 0;
                bool const blasts = judged >= kMinBlasts && outside == 0 && least > Kept(st, kReadStep, "bare");
                bool const ended = Kept(st, kReadStep, "standing") == 1 && Kept(st, kReadStep, "gone") == 1 && after == 0 &&
                                   Kept(st, kEndStep, "stays") == 0;
                bool const ok = staged && made && numbers && blasts && ended;
                std::string const value = "fire=totem=" + std::to_string(Kept(st, kDropStep, "totem")) + ",count=" + std::to_string(count) +
                                          ",his=" + std::to_string(Kept(st, kReadStep, "his")) + ",health=" + std::to_string(health) + "/" +
                                          std::to_string(healthWant) + ",mana=" + std::to_string(mana) + "/" + std::to_string(manaWant) +
                                          ",weapon=" + std::to_string(weaponMin) + ".." + std::to_string(weaponMax) + ",swing=" +
                                          std::to_string(swing) + ",bonus=" + std::to_string(bonus) + "/" + std::to_string(bonusWant) +
                                          ",blast=" + std::to_string(judged) + "/" + std::to_string(outside) + ",hit=" + std::to_string(least) +
                                          ".." + std::to_string(greatest) + ",want=" + std::to_string(Kept(st, kReadStep, "low")) + ".." +
                                          std::to_string(Kept(st, kReadStep, "high")) + ",after=" + std::to_string(after);
                std::string const detail =
                    "Fire Elemental Totem (" + U(kFireElementalTotemSpell) + ") calls the Greater Fire Elemental (" + U(kFireElemental) +
                    ") as his guardian: it takes health 4,643 + 7.5 x his stamina, mana 8,508 + 4.5 x his intellect, a weapon of 427 to 461 "
                    "at 2.0 s and 55 percent of his fire spell power as bonus damage once, casts Fire Blast (" + U(kFireBlast) +
                    ") at his victim for its base and 0.429 of that bonus damage, and leaves with its totem at Totemic Recall (" +
                    U(kTotemicRecall) + "); the master's totem calls none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The least and the greatest hit a Fire Blast may deal. Its effect's value as the elemental's cast reckons it
            /// (UnitCombat::CalculateSpellDamage with the cast's points: the base 23 and a die of 6, 24 to 29 as the client's rule
            /// reads it; the span taken here, 23 to 29, is a point wider at the low end), times the level rule of SPELL_ATTR_LEVEL_DAMAGE_CALCULATION, which
            /// 57984 holds (0.25 x e^(L x (70 - S) / 1000), S the spell's level 20, L the caster's level above it, 85 - 20:
            /// x 6.4476, truncated, 148 to 186), plus its bonus coefficient of the elemental's bonus damage, 55 percent of
            /// `power`, truncated; a few points either side. `bare` is the greatest hit with no share. False when the data is
            /// not there.
            static bool Want(int64 power, int64 casterLevel, int64& bare, int64& low, int64& high)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kFireBlast);
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!effect)
                {
                    return false;
                }
                float scale = 1.0f;
                int64 const spellLevel = int64(info->GetSpellLevel());
                if ((info->Attributes & SPELL_ATTR_LEVEL_DAMAGE_CALCULATION) && spellLevel > 0)
                {
                    int64 const baseLevel = int64(info->GetBaseLevel());
                    int64 level = casterLevel > baseLevel ? casterLevel : baseLevel;
                    level = (level > spellLevel ? level : spellLevel) - spellLevel;
                    scale = 0.25f * float(std::exp(float(level * (70 - spellLevel)) / 1000.0f));
                }
                int64 const bonus = power > 0 ? power * kSharePercent / 100 : 0;
                int64 const share = int64(int32(float(bonus) * effect->EffectBonusCoefficient));
                int64 const die = effect->EffectDieSides > 1 ? int64(effect->EffectDieSides) : 1;
                int64 const first = int64(int32(float(effect->EffectBasePoints) * scale));
                int64 const last = int64(int32(float(int64(effect->EffectBasePoints) + die) * scale));
                bare = last;
                low = first + share - kRoom;
                high = last + share + kRoom;
                return true;
            }

            /// The Fire Blasts at the Camel logged in step `window`'s windows, read at step k: those that were not critical
            /// are judged (`judged`; how many fell outside [`low`, `high`] is `outside`, and the least and the greatest of
            /// them); the Fire Novas and Fire Shields logged at the Camel are counted in a note.
            void Blasts(St const& st, std::map<std::string, int64>& reads, uint32 window, int64 low, int64 high)
            {
                int64 judged = 0;
                int64 crits = 0;
                int64 outside = 0;
                int64 least = 0;
                int64 greatest = 0;
                int64 novas = 0;
                int64 shields = 0;
                std::vector<std::string> const windows = StepWindows(window);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.target != st.targets[0].GetRawValue())
                    {
                        continue;
                    }
                    if (log.spell == kFireNova)
                    {
                        ++novas;
                    }
                    else if (log.spell == kFireShield)
                    {
                        ++shields;
                    }
                    if (log.spell != kFireBlast)
                    {
                        continue;
                    }
                    if (log.hitInfo & 0x2)
                    {
                        ++crits;
                        continue;
                    }
                    int64 const hit = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                    least = judged == 0 || hit < least ? hit : least;
                    greatest = hit > greatest ? hit : greatest;
                    ++judged;
                    outside += hit < low || hit > high ? 1 : 0;
                }
                reads["judged"] = judged;
                reads["outside"] = outside;
                reads["least"] = least;
                reads["greatest"] = greatest;
                m_rec.Note("the Fire Blasts of step " + U(window + 1) + " at the Camel: " + std::to_string(judged) + " judged (" + std::to_string(crits) +
                           " critical left out), " + std::to_string(outside) + " outside " + std::to_string(low) + " to " + std::to_string(high) +
                           ", from " + std::to_string(least) + " to " + std::to_string(greatest) + "; Fire Novas " + std::to_string(novas) +
                           ", Fire Shields " + std::to_string(shields));
            }

            static constexpr uint32 kFireElementalTotemSpell = 2894;
            static constexpr uint32 kTotemicRecall = 36936;
            static constexpr uint32 kFireBlast = 57984;
            static constexpr uint32 kFireNova = 12470;
            static constexpr uint32 kFireShield = 13376;
            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kFireSlot = 0;
            static constexpr int64 kLevel = 85;
            /// The rulings' numbers (the 4.3.3 simulation model's, section 7 ruling 2): health 4,643 and 7.5 for each point of
            /// his stamina, mana 8,508 and 4.5 for each point of his intellect (each as twice the factor over two, truncated as
            /// a float does for a whole number), the weapon 427 to 461 at 2.0 s, 55 percent of his fire spell power (patch 4.3.0).
            static constexpr int64 kHealthBase = 4643;
            static constexpr int64 kHealthPerStaminaTwice = 15;
            static constexpr int64 kManaBase = 8508;
            static constexpr int64 kManaPerIntellectTwice = 9;
            static constexpr int64 kWeaponMin = 427;
            static constexpr int64 kWeaponMax = 461;
            static constexpr int64 kSwingMs = 2000;
            static constexpr int64 kSharePercent = 55;
            static constexpr int64 kRoom = 2;                       ///< points of room for the whole numbers of a hit
            static constexpr int64 kMinBlasts = 1;
            static constexpr uint32 kRunMs = 9500;
            static constexpr uint32 kRecallMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kDropStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterShamanFireElementalScenarios(Runner& r)
    {
        r.Register(new ShamanFireElemental());
    }
}
