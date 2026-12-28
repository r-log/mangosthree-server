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
#include "Opcodes.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockInfernal.cpp
 * @brief The Infernal's and the guardian mastery's scenarios: Summon Infernal (1122) cast at the point of a Camel,
 * the Infernal's Awakening (22703) at its landing point, and the Doomguard's Tamed Pet Passive (96101) with the Felguard
 * out. Orders 1322, 1341 and 1411.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1322 `warlock-infernal`: Summon Infernal (1122) cast by a level 85 human warlock with no talents, Summon
         * Infernal and Bane of Agony learned and Precision (13843, by call), at the point of the first of two Camels ten
         * yards apart, the first ten yards ahead of him and the second ten yards across from it, with his Bane of Agony
         * (980) on the second. The cast is a ground cast of 1.5 s, as the client sends it (CastAtPoint). Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: his Bane of Agony on the second Camel (a triggered cast), then Summon Infernal at the first
         *     Camel's point; the step lasts 2.0 s;
         *  2. at 2.3 s, 0.5 s after the Infernal landed: the Infernals within 60 yards of him are counted, and of the
         *     first the Immolation it holds (19483, and the old 39007), its owner, its victim and its distance from the
         *     first Camel's point; when more than one stands they are all ended here; the step lasts 1.5 s;
         *  3. at 3.8 s: the Infernal's victim is read again; the step lasts 0.5 s;
         *  4. at 4.3 s: the Infernal ended (Pet::Unsummon, a guardian is never saved).
         *
         * `infernal`: `infernal=count=<the Infernals one cast made>,immolation=<its auras of 19483>/<holds 39007>,owner=<1 when
         * his>,victim=<at 2.3 s>/<at 3.8 s>,landed=<1 when it stood within 8 yards of the point at 2.3 s>`, a victim
         * `camel1`, `camel2` (the Bane's), `none` or `other`. OK when the cast made one Infernal that holds the 4.3.4
         * Immolation once and not the old one, his, and attacked the Camel that held his Bane of Agony at both reads, though
         * the other Camel stood where it landed (the client's text: "drawn to attack targets afflicted by your Bane of
         * Agony or Bane of Doom"). The master has the effect make one Infernal for each point of its value (the effect's
         * 50 base points and one for each level above its level 50, 85 at level 85) and the guardian attack the Camel it lands beside (BUG).
         */
        class WarlockInfernal : public WarlockGuardiansScenario
        {
        public:
            WarlockInfernal() : WarlockGuardiansScenario("warlock-infernal", 1322, "infernal") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonInfernal, kBaneOfAgony }; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { std::make_pair(0.0f, kCamelGap) }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLandMs), Wait(kFirstReadMs), Wait(kSecondReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 1122: 49 fields, fnv 983ad0ba
                    { 1122, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 89 }, { "eff0.EffectMiscValue_1", 711 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 22703 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 22703: 49 fields, fnv d9cbf0ce
                    { 22703, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061410570 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19483: 26 fields, fnv 7a4e3577
                    { 19483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20153 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 20153: 26 fields, fnv cf2e1011
                    { 20153, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (k == kLandStep)
                {
                    if (!camel || !second)
                    {
                        m_rec.Note("the Camels are not both staged");
                        return;
                    }
                    m_point = Geometry::Vector3(camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                    p->CastSpell(second, kBaneOfAgony, true);
                    reads["agony"] = second->Auras().GetSpellAuraHolder(kBaneOfAgony, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note(std::string("his Bane of Agony on the second Camel: ") + (reads["agony"] ? "held" : "not held"));
                    reads["cast"] = int64(CastAtPoint(p, kSummonInfernal, m_point.x, m_point.y, m_point.z, uint8(k + 1)));
                    return;
                }
                if (k == kFirstReadStep || k == kSecondReadStep)
                {
                    std::vector<Creature*> const infernals = Alive(p, kInfernalEntry);
                    Pet* first = p->FindGuardianWithEntry(kInfernalEntry);
                    reads["count"] = int64(infernals.size());
                    reads["immolation"] = HoldersOf(first, kImmolation);
                    reads["old"] = Holds(first, kOldImmolation);
                    reads["owner"] = first && first->GetOwner() == p ? 1 : 0;
                    reads["victim"] = VictimOf(st, first);
                    reads["landed"] = first && first->Where().DistanceTo(m_point) <= kLandedYards ? 1 : 0;
                    m_rec.Note(U(uint32(infernals.size())) + " Infernals within " + U(uint32(kSearchYards)) + " yards of him; the first holds " +
                               U(kImmolation) + ": " + (reads["immolation"] ? "yes" : "no") + ", " + U(kOldImmolation) + ": " +
                               (reads["old"] ? "yes" : "no") + "; its victim: " + VictimText(reads["victim"]));
                    if (k == kFirstReadStep && infernals.size() > 1)
                    {
                        m_rec.Note(U(EndGuardians(p, kInfernalEntry)) + " Infernals ended");
                    }
                    return;
                }
                if (k == kEndStep)
                {
                    m_rec.Note(U(EndGuardians(p, kInfernalEntry)) + " Infernals ended");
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
                ran = ran && Kept(st, kLandStep, "agony") == 1 && Kept(st, kLandStep, "cast") == int64(kSummonInfernal);
                int64 const count = Kept(st, kFirstReadStep, "count");
                int64 const victim1 = Kept(st, kFirstReadStep, "victim");
                int64 const victim2 = count == 1 ? Kept(st, kSecondReadStep, "victim") : -2;
                std::string const value = "infernal=count=" + std::to_string(count) + ",immolation=" + std::to_string(Kept(st, kFirstReadStep, "immolation")) + "/" +
                                          std::to_string(Kept(st, kFirstReadStep, "old")) + ",owner=" + std::to_string(Kept(st, kFirstReadStep, "owner")) +
                                          ",victim=" + VictimText(victim1) + "/" + (victim2 == -2 ? std::string("-") : VictimText(victim2)) +
                                          ",landed=" + std::to_string(Kept(st, kFirstReadStep, "landed"));
                bool const ok = ran && count == 1 && Kept(st, kFirstReadStep, "immolation") == 1 && Kept(st, kFirstReadStep, "old") == 0 &&
                                Kept(st, kFirstReadStep, "owner") == 1 && victim1 == 2 && victim2 == 2 && Kept(st, kFirstReadStep, "landed") == 1;
                std::string const detail =
                    "Summon Infernal (" + U(kSummonInfernal) + ") makes one Infernal, which holds the 4.3.4 Immolation (" + U(kImmolation) + ") and attacks the "
                    "target that holds its owner's Bane of Agony (" + U(kBaneOfAgony) + ") rather than the one it landed beside; the master has the "
                    "effect make one Infernal for each point of its value and the Infernal attack the Camel it lands beside";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonInfernal = 1122;
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kInfernalEntry = 89;
            /// How many auras of `spell` a unit holds.
            static int64 HoldersOf(Unit const* unit, uint32 spell)
            {
                int64 count = 0;
                if (unit)
                {
                    for (auto const& held : unit->Auras().GetSpellAuraHolderMap())
                    {
                        count += held.first == spell ? 1 : 0;
                    }
                }
                return count;
            }

            static constexpr uint32 kImmolation = 19483;        ///< the Infernal's 4.3.4 Immolation, the aura of creature_template_addon 89
            static constexpr uint32 kOldImmolation = 39007;     ///< the Infernal's 3.3.5 Immolation, the aura of the world's row before DB-W2
            static constexpr float kCamelGap = 10.0f;           ///< the second Camel's distance from the first, across his front
            static constexpr float kLandedYards = 8.0f;

            static constexpr uint32 kLandMs = 2000;             ///< the cast's 1.5 s and the Infernal's first update
            static constexpr uint32 kFirstReadMs = 1500;
            static constexpr uint32 kSecondReadMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kLandStep = 0;
            static constexpr uint32 kFirstReadStep = 1;
            static constexpr uint32 kSecondReadStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;

            Geometry::Vector3 m_point;                          ///< the first Camel's point, where the cast is aimed
        };

        /**
         * S1341 `warlock-guardian-mastery`: the warlock of 1340 with his Felguard out, a Bane of Doom (603) on the Camel
         * ten yards ahead and Summon Doomguard (18540, the stage of 1323), the Doomguard's Tamed Pet Passive (96101: one
         * effect of MOD_DAMAGE_PERCENT_DONE for every school, 0 base points, the class mask Master Demonologist reads) and
         * his mastery, which changes after the Doomguard stands. A guardian is no demon the pet's own re-read reaches, so
         * the Doomguard keeps the amount it was made with, while the Felguard follows. Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: Summon Felguard cast as the cast handler casts it (mana full); the step lasts 7.0 s;
         *  2. at 7.3 s: his Bane of Doom on the Camel (a triggered cast), then Summon Doomguard (mana full); the step lasts
         *     1.2 s, so that the Doomguard has had its first updates;
         *  3. at 8.5 s: the reads, then 1793 mastery rating added by call; the step lasts 1.2 s, a pet update;
         *  4. at 9.7 s: the reads again, the rating taken off by call, the Doomguard and the Felguard ended; the step lasts
         *     0.5 s.
         * Each read is his mastery in hundredths of a point, the done percent it gives (2.3 a point, whole), whether the
         * Doomguard stands and holds 96101, the Doomguard's done percent for every school and the Felguard's for the
         * physical school.
         *
         * `guardian-mastery`: `guardian-mastery=doomguard=<stands>/<holds 96101>/<its percent> at the first read,
         * <the same at the second>,want=<the wanted percent at the two reads>,felguard=<its physical percent at the two
         * reads>`. OK when the Doomguard stands and holds 96101 at both reads with the percent the first read wants (18)
         * at both, the first being its snapshot, while the Felguard holds 18 and then 41. The master gives the Doomguard no
         * passive (stands/0/0 twice) and keeps the Felguard at 18 (BUG).
         */
        class WarlockGuardianMastery : public WarlockMasteryScenario
        {
        public:
            WarlockGuardianMastery() : WarlockMasteryScenario("warlock-guardian-mastery", 1341, "guardian-mastery") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonFelguard, kSummonDoomguard, kBaneOfDoom, kMasteryPassive }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStandMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const own = {
                    // 18540: 26 fields, fnv 813665b7
                    { 18540, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectTriggerSpell", 60478 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60478: 26 fields, fnv c963618d
                    { 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85692: 26 fields, fnv ef715569
                    { 85692, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067748164 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 96101: 26 fields, fnv 77705199
                    { 96101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                AppendDemonPrints(prints, DEMON_FELGUARD);
                return prints;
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
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    m_rec.Note("he casts Summon Felguard: spell " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kStandStep)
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
                    m_rec.Note(std::string("his Bane of Doom on the Camel: ") + (reads["doom"] ? "held" : "not held") + "; he casts Summon Doomguard: spell " +
                               U(uint32(reads["cast"])));
                    return;
                }

                Pet* felguard = p->GetPet();
                Pet* doomguard = p->FindGuardianWithEntry(kDoomguardEntry);
                reads["felguardStands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                reads["stands"] = doomguard ? 1 : 0;
                reads["holds"] = Holds(doomguard, kGuardianPassive);
                reads["points"] = MasteryHundredths(*p);
                reads["want"] = WantedPercent(*p);
                reads["doomguard"] = DonePercent(doomguard, SPELL_SCHOOL_MASK_ALL);
                reads["felguard"] = DonePercent(felguard, SPELL_SCHOOL_MASK_NORMAL);
                m_rec.Note(std::string("the Doomguard ") + (reads["stands"] ? "stands" : "is not there") + " and " + (reads["holds"] ? "holds " : "does not hold ") +
                           U(kGuardianPassive) + "; his mastery " + std::to_string(reads["points"]) + " hundredths of a point wants " +
                           std::to_string(reads["want"]) + "%; the Doomguard's done percent " + std::to_string(reads["doomguard"]) +
                           ", the Felguard's physical " + std::to_string(reads["felguard"]));
                if (k == kFirstReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating added by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                    uint32 ended = 0;
                    while (ended < kMaxEnded)
                    {
                        Pet* guardian = p->FindGuardianWithEntry(kDoomguardEntry);
                        if (!guardian)
                        {
                            break;
                        }
                        guardian->Unsummon(PET_SAVE_AS_DELETED, p);
                        ++ended;
                    }
                    EndSummonedDemon(p);
                    m_rec.Note(U(ended) + " Doomguards and the Felguard ended; the rating taken off by call");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ok = ok && Kept(st, k, "ran") == 1;
                }
                ok = ok && Kept(st, kSummonStep, "cast") == int64(kSummonFelguard) && Kept(st, kStandStep, "doom") == 1 &&
                     Kept(st, kStandStep, "cast") == int64(kSummonDoomguard);

                // the Doomguard's read at each of the two reads: stands/holds/percent
                std::string doomguard;
                std::vector<int64> want, felguard;
                for (uint32 k = kFirstReadStep; k <= kRaisedReadStep; ++k)
                {
                    doomguard += (k == kFirstReadStep ? "" : ",") + std::to_string(Kept(st, k, "stands")) + "/" + std::to_string(Kept(st, k, "holds")) + "/" +
                                 std::to_string(Kept(st, k, "doomguard"));
                    want.push_back(Kept(st, k, "want"));
                    felguard.push_back(Kept(st, k, "felguard"));
                    ok = ok && Kept(st, k, "felguardStands") == 1 && Kept(st, k, "stands") == 1 && Kept(st, k, "holds") == 1;
                }
                // the first read is the Mastery passive's 8 points; the Doomguard keeps the amount it was made with, the first
                // read's wanted percent; the Felguard follows
                ok = ok && Kept(st, kFirstReadStep, "points") == kClassMasteryPoints * 100 && want[1] > want[0] && Kept(st, kFirstReadStep, "doomguard") == want[0] && Kept(st, kRaisedReadStep, "doomguard") == want[0] &&
                     felguard[0] == want[0] && felguard[1] == want[1];

                std::string const value = "guardian-mastery=doomguard=" + doomguard + ",want=" + Slashed(want) + ",felguard=" + Slashed(felguard);
                std::string const detail =
                    "the Doomguard (11859) carries the Tamed Pet Passive of its family (" + U(kGuardianPassive) + ") with the warlock's mastery of the moment "
                    "it was summoned, times Master Demonologist's 2.3, and keeps it while his mastery changes, which the Felguard's follows; the master gives "
                    "the Doomguard no passive";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonMs = 7000;
            static constexpr uint32 kStandMs = 1200;
            static constexpr uint32 kReadMs = 1200;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kStandStep = 1;
            static constexpr uint32 kFirstReadStep = 2;
            static constexpr uint32 kRaisedReadStep = 3;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kMaxEnded = 10;             ///< the most Doomguards the end looks for
        };

        /**
         * S1411 `warlock-infernal-awakening`: Summon Infernal (1122, a ground cast of 1,500 ms, as the client sends it) at the
         * point of a Camel twenty yards ahead of a level 85 human warlock with no talents and Precision (range 30 yards),
         * with a control Camel five yards ahead of him and fifteen yards short of that point. The Infernal's Awakening
         * (22703: Fire damage and a stun of 2,000 ms to the enemies within the 10 yards of SpellRadius 13 of the landing
         * point) is triggered by 1122's effect 1. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Summon Infernal at the landing Camel's point; the step lasts 2.0 s;
         *  2. at 2.3 s: the stun of Awakening read on each Camel by its guid; the step lasts 1.5 s;
         *  3. at 3.8 s: the Infernals ended.
         *
         * `awakening`: `awakening=landing=<damage logs of 22703 at the landing Camel in steps 1 and 2>/<the damage>/<whole
         * duration, ms, of its 22703 holder or none>,near=<damage logs of 22703 at the control Camel>/<whole duration of its
         * holder or none>`. OK at `landing=1/<1 or more>/2000,near=0/none`: the effect falls where the Infernal lands and
         * only there ("An infernal falls from the sky, dealing $s1 Fire damage to all targets, stunning them for $d", the
         * spell's text; "stunning all enemy targets in the area" of 1122; #913's capture 34454-34487, the issue's To
         * prove 3). BUG expected on both trees: 22703's targets are 87, which `data/dbc/SharedDefines.h:1635` names
         * TARGET_SELF2 and the engine takes as the caster himself (`SpellTargetList.cpp:270-275`, `SpellTargeting.cpp:292-294`):
         * `EffectTriggerSpell` makes the warlock cast 22703 at himself (`SpellEffectDamageTeleport.cpp:533`), the destination
         * is his own position (22703's Targets 0x40, `entities/unit/Unit.cpp:659-664`) and the 10 yard area is centred on him
         * (`SpellTargeting.cpp:726`, `Spell.h:896-904`). The line then reads `landing=0/0/none,near=1/<damage>/2000`. In 4.3.4's
         * client data 87 is DEST_DEST, the spell's destination; treating it as the caster is engine-wide (87's other users:
         * `spells/data/SpellMgr.cpp:1308`, `:1320`), filed on #941.
         */
        class WarlockInfernalAwakening : public WarlockGuardiansScenario
        {
        public:
            WarlockInfernalAwakening() : WarlockGuardiansScenario("warlock-infernal-awakening", 1411, "awakening") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonInfernal }; }
            float TargetDistance() const override { return kLandingYards; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { std::make_pair(-kNearBehindYards, 0.0f) }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLandMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 1122: 49 fields, fnv 983ad0ba
                    { 1122, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 89 }, { "eff0.EffectMiscValue_1", 711 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 22703 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 19483: 26 fields, fnv 7a4e3577
                    { 19483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20153 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 22703: 49 fields, fnv d9cbf0ce
                    { 22703, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061410570 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 20153: 26 fields, fnv cf2e1011
                    { 20153, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k == kEndStep)
                {
                    m_rec.Note(U(EndGuardians(p, kInfernalEntry)) + " Infernals ended");
                    return;
                }
                if (!camel)
                {
                    m_rec.Note("the Camel is not staged");
                    return;
                }
                if (k == kLandStep)
                {
                    Creature* control = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                    if (!control)
                    {
                        m_rec.Note("the control Camel is not staged");
                        return;
                    }
                    reads["camel"] = int64(camel->GetObjectGuid().GetRawValue());
                    reads["control"] = int64(control->GetObjectGuid().GetRawValue());
                    reads["cast"] = int64(CastAtPoint(p, kSummonInfernal, camel->Where().X(), camel->Where().Y(), camel->Where().Z(), uint8(k + 1)));
                    return;
                }
                for (uint32 i = 0; i < 2; ++i)
                {
                    Creature* unit = i < st.targets.size() ? Get(st.targets[i]) : NULL;
                    SpellAuraHolder* stun = unit ? unit->Auras().GetSpellAuraHolder(kAwakening) : NULL;
                    std::string const key = i == 0 ? "landing" : "near";
                    reads[key + "Stun"] = stun ? 1 : 0;
                    reads[key + "Whole"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
                    m_rec.Note("the " + key + " Camel's stun from Awakening: " + (stun ? "held" : "not held") + ", whole " + std::to_string(reads[key + "Whole"]) + " ms");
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kLandStep, "cast") == int64(kSummonInfernal) && Kept(st, kLandStep, "control") != 0;
                uint64 const camelRaw = uint64(Kept(st, kLandStep, "camel"));
                uint64 const controlRaw = uint64(Kept(st, kLandStep, "control"));
                uint32 hits[2] = { 0, 0 };
                uint32 damage[2] = { 0, 0 };
                for (uint32 k = kLandStep; k <= kReadStep; ++k)
                {
                    std::vector<std::string> const windows = StepWindows(k);
                    std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                    for (size_t i = 0; i < packets.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                            std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                            Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kAwakening)
                        {
                            uint32 const side = log.target == camelRaw ? 0 : (log.target == controlRaw ? 1 : 2);
                            if (side < 2)
                            {
                                ++hits[side];
                                damage[side] = log.damage;
                            }
                        }
                    }
                }
                int64 const landingStun = Kept(st, kReadStep, "landingStun");
                int64 const landingWhole = Kept(st, kReadStep, "landingWhole");
                int64 const nearStun = Kept(st, kReadStep, "nearStun");
                int64 const nearWhole = Kept(st, kReadStep, "nearWhole");
                bool const ok = ran && hits[0] == 1 && damage[0] >= 1 && landingStun == 1 && landingWhole == kStunMs && hits[1] == 0 && nearStun == 0;
                std::string const value = "awakening=landing=" + U(hits[0]) + "/" + U(damage[0]) + "/" + (landingStun == 1 ? std::to_string(landingWhole) : std::string("none")) +
                                          ",near=" + U(hits[1]) + "/" + (nearStun == 1 ? std::to_string(nearWhole) : std::string("none"));
                std::string const detail =
                    "the Infernal's Awakening (" + U(kAwakening) + ") hits and stuns the Camel at the landing point for 2,000 ms and not the Camel five yards from the warlock; "
                    "the engine takes the effect's target 87 (the spell's destination) as the caster, so the area is his (#941)";
                return ok ? value + "(OK: " + detail + ")" : "BUG(" + value + "; " + detail + ")";
            }

        private:
            static constexpr uint32 kSummonInfernal = 1122;
            static constexpr uint32 kAwakening = 22703;
            static constexpr uint32 kInfernalEntry = 89;
            static constexpr float kLandingYards = 20.0f;       ///< the landing Camel's distance from him (1122's range is 30)
            static constexpr float kNearBehindYards = 15.0f;    ///< the control Camel stands this far short of the landing Camel: five yards from him
            static constexpr int64 kStunMs = 2000;             ///< 22703's duration (`spell_info.py 22703`)
            static constexpr uint32 kLandMs = 2000;             ///< the cast's 1.5 s and the Infernal's first update
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kLandStep = 0;
            static constexpr uint32 kReadStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockInfernalScenarios(Runner& r)
    {
        r.Register(new WarlockInfernal());
        r.Register(new WarlockGuardianMastery());
        r.Register(new WarlockInfernalAwakening());
    }
}
