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
#include "session/handlers/entities/PetHandlers.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <list>
#include <map>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockGuardians.cpp
 * @brief The warlock's guardian and charm scenarios, orders 1322 to 1324: Summon Infernal at a Camel with a Bane of
 * Agony on another, Summon Doomguard with a Bane of Doom on a Camel and Shadow Trance on the warlock, and Enslave Demon
 * with the pet bar's attack and Passive buttons. The file includes no class header and calls no leaf of the class
 * files, so it builds on master too.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock with no talents, Precision (13843, put on him by call,
         * so that no hit can miss) and the reads of what a step's act kept (Kept, Holds). The steps are waits whose acts
         * are in ReadOwn. No pet number and no guid is printed.
         */
        class WarlockGuardiansScenario : public StagedWarlockScenario
        {
        public:
            WarlockGuardiansScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that no hit can miss
            static constexpr uint32 kFirstAtMs = 300;           ///< the time of the first step: StagedCasterScenario::Prepare's
            static constexpr float kSearchYards = 60.0f;        ///< the distance from him within which a guardian is looked for

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// How many times `spell` is among the spells of step k's SPELL_GO packets that were not the step's own.
            static uint32 WentIn(St const& st, uint32 k, uint32 spell)
            {
                if (k >= st.seen.size())
                {
                    return 0;
                }
                std::vector<uint32> const& fired = st.seen[k].triggered;
                return uint32(std::count(fired.begin(), fired.end(), spell));
            }

            /// The live creatures of `entry` within kSearchYards of `p`. A guardian is a Pet, which the map keeps among a
            /// cell's world objects (Map::AddToGrid), so both stores are searched.
            static std::vector<Creature*> Alive(Player* p, uint32 entry)
            {
                std::vector<Creature*> out;
                if (!p || !p->IsInWorld())
                {
                    return out;
                }
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck check(p, entry, kSearchYards);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                Cell::VisitAllObjects(p, searcher, kSearchYards);
                for (Creature* creature : found)
                {
                    if (creature->IsAlive())
                    {
                        out.push_back(creature);
                    }
                }
                return out;
            }

            /// Every guardian of `entry` he has ended (Pet::Unsummon in its delete mode, as the summon spell ends the
            /// guardian a second cast replaces); answers how many.
            static uint32 EndGuardians(Player* p, uint32 entry)
            {
                uint32 ended = 0;
                while (p && ended < 400)
                {
                    Pet* guardian = p->FindGuardianWithEntry(entry);
                    if (!guardian)
                    {
                        break;
                    }
                    guardian->Unsummon(PET_SAVE_AS_DELETED, p);
                    ++ended;
                }
                return ended;
            }

            /// The victim of `unit` as the scenario reads it: 0 for none, 1 for the first Camel, 2 for the second, 9 for
            /// any other unit.
            static int64 VictimOf(St const& st, Unit const* unit)
            {
                Unit* victim = unit ? unit->getVictim() : NULL;
                if (!victim)
                {
                    return 0;
                }
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    if (victim->GetObjectGuid() == st.targets[i])
                    {
                        return int64(i) + 1;
                    }
                }
                return 9;
            }

            /// The victim number of VictimOf as a trace prints it.
            static std::string VictimText(int64 victim)
            {
                switch (victim)
                {
                    case 0: return "none";
                    case 1: return "camel1";
                    case 2: return "camel2";
                    case 9: return "other";
                }
                return "?";
            }

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook
            /// check, his mana set to its maximum, then a spell whose targets hold the point alone, started
            /// (Spell::SpellStart). Answers the spell cast; 0 when his spellbook refuses it.
            uint32 CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return 0;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                char buf[160];
                snprintf(buf, sizeof(buf), "he casts %u at a point %.2f yards from him", spellId,
                         p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
                m_rec.Note(buf);
                return spellId;
            }
        };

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
         * `infernal`: `infernal=count=<the Infernals one cast made>,immolation=<holds 19483>/<holds 39007>,owner=<1 when
         * his>,victim=<at 2.3 s>/<at 3.8 s>,landed=<1 when it stood within 8 yards of the point at 2.3 s>`, a victim
         * `camel1`, `camel2` (the Bane's), `none` or `other`. OK when the cast made one Infernal that holds the 4.3.4
         * Immolation and not the old one, his, and attacked the Camel that held his Bane of Agony at both reads, though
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
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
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
                    reads["agony"] = second->GetSpellAuraHolder(kBaneOfAgony, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note(std::string("his Bane of Agony on the second Camel: ") + (reads["agony"] ? "held" : "not held"));
                    reads["cast"] = int64(CastAtPoint(p, kSummonInfernal, m_point.x, m_point.y, m_point.z, uint8(k + 1)));
                    return;
                }
                if (k == kFirstReadStep || k == kSecondReadStep)
                {
                    std::vector<Creature*> const infernals = Alive(p, kInfernalEntry);
                    Pet* first = p->FindGuardianWithEntry(kInfernalEntry);
                    reads["count"] = int64(infernals.size());
                    reads["immolation"] = Holds(first, kImmolation);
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
         * S1323 `warlock-doomguard`: Summon Doomguard (18540) cast by a level 85 human warlock with no talents, Summon
         * Doomguard and Bane of Doom learned and Precision (13843, by call), with his Bane of Doom (603) on the Camel
         * ten yards ahead and Shadow Trance (17941, the proc of Nightfall, which makes his Shadow Bolt instant) put on
         * him by call. The Doomguard (creature 11859) stands seven and a half seconds, its casting state read every 100 ms.
         * Steps, each a wait whose act is named:
         *  1. at 0.3 s: his Bane of Doom on the Camel, Shadow Trance on him, then Summon Doomguard as the cast handler
         *     casts it; the step lasts 7.5 s, the sampled casts in it, two Doom Bolts of 3.0 s each in its windows;
         *  2. at 7.8 s: the Doomguards within 60 yards of him are counted, whether he still holds Shadow Trance and
         *     whether the Camel lost health are read, and the Doomguard is ended (Pet::Unsummon).
         *
         * `doomguard`: `doomguard=count=<the Doomguards at the end>,bolts=<the SPELL_GO packets of 85692>,time=<the cast
         * times the samples found a Doom Bolt cast with, in milliseconds, joined by +; none for no cast seen>,at-camel=<1
         * when every sample that found a Doom Bolt cast found the Camel the Doomguard's victim, 0 otherwise, - when none
         * did>,trance=<1 when he held Shadow Trance after the summon>/<at the end>,hurt=<1 when the Camel lost health>`.
         * OK when one Doomguard stands, it cast Doom Bolt at least twice, every cast the samples saw had the cast time the
         * engine gives a guardian of its level (PetCastMs: the client's scaling row gives 3.0 s from level 20; none
         * instant, which Shadow Trance would make of a Shadow Bolt of his) and the Camel for its victim, he holds Shadow
         * Trance at the end (Doom Bolt does not use it up) and the Camel lost health. The master has no AI for the
         * Doomguard that casts it: no casts (BUG).
         */
        class WarlockDoomguard : public WarlockGuardiansScenario
        {
        public:
            WarlockDoomguard() : WarlockGuardiansScenario("warlock-doomguard", 1323, "doomguard") {}

            void Prepare() override
            {
                m_player = ObjectGuid();
                m_camel = ObjectGuid();
                m_castTimes.clear();
                m_atCamel.clear();
                m_doomguardLevel = 0;
                WarlockGuardiansScenario::Prepare();
                for (uint32 i = 1; i <= kSamples; ++i)
                {
                    At(kFirstAtMs + i * kSampleMs, [this]() { Sample(); });
                }
            }

        protected:
            std::vector<uint32> Spells() const override { return { kSummonDoomguard, kBaneOfDoom }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 18540: 26 fields, fnv 813665b7
                    { 18540, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectTriggerSpell", 60478 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60478: 26 fields, fnv c963618d
                    { 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85692: 26 fields, fnv ef715569
                    { 85692, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067748164 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 17941: 26 fields, fnv c414789c
                    { 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_player = p.GetObjectGuid();
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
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
                    if (!camel)
                    {
                        m_rec.Note("the Camel is not staged");
                        return;
                    }
                    m_camel = camel->GetObjectGuid();
                    m_healthBefore = camel->GetHealth();
                    p->CastSpell(camel, kBaneOfDoom, true);
                    reads["doom"] = camel->GetSpellAuraHolder(kBaneOfDoom, p->GetObjectGuid()) ? 1 : 0;
                    PutAura(p, kShadowTrance);
                    reads["trance"] = Holds(p, kShadowTrance);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonDoomguard, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Bane of Doom on the Camel: ") + (reads["doom"] ? "held" : "not held") + "; Shadow Trance: " +
                               (reads["trance"] ? "held" : "not held") + "; Summon Doomguard cast " + U(uint32(reads["cast"])));
                    return;
                }
                reads["count"] = int64(Alive(p, kDoomguardEntry).size());
                reads["trance"] = Holds(p, kShadowTrance);
                reads["hurt"] = camel && camel->GetHealth() < m_healthBefore ? 1 : 0;
                m_rec.Note(U(uint32(reads["count"])) + " Doomguards; Shadow Trance " + (reads["trance"] ? "still held" : "gone") + "; the Camel " +
                           (reads["hurt"] ? "lost health" : "lost none"));
                EndGuardians(p, kDoomguardEntry);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = Kept(st, kSummonStep, "ran") == 1 && Kept(st, kEndStep, "ran") == 1;
                ran = ran && Kept(st, kSummonStep, "doom") == 1 && Kept(st, kSummonStep, "trance") == 1 &&
                      Kept(st, kSummonStep, "cast") == int64(kSummonDoomguard);

                // what the samples that found a Doom Bolt cast saw: its cast times and whether the Camel was the victim
                std::vector<int> times;
                uint32 casting = 0, atCamel = 0;
                for (size_t i = 0; i < m_castTimes.size(); ++i)
                {
                    if (m_castTimes[i] < 0)
                    {
                        continue;
                    }
                    ++casting;
                    atCamel += m_atCamel[i] ? 1 : 0;
                    if (std::find(times.begin(), times.end(), m_castTimes[i]) == times.end())
                    {
                        times.push_back(m_castTimes[i]);
                    }
                }
                std::sort(times.begin(), times.end());
                std::string timeText;
                for (size_t i = 0; i < times.size(); ++i)
                {
                    timeText += (i ? "+" : "") + std::to_string(times[i]);
                }
                uint32 const went = WentIn(st, kSummonStep, kDoomBolt);
                std::string const value = "doomguard=count=" + std::to_string(Kept(st, kEndStep, "count")) + ",bolts=" + U(went) +
                                          ",time=" + (timeText.empty() ? std::string("none") : timeText) +
                                          ",at-camel=" + (casting ? std::string(atCamel == casting ? "1" : "0") : std::string("-")) +
                                          ",trance=" + std::to_string(Kept(st, kSummonStep, "trance")) + "/" + std::to_string(Kept(st, kEndStep, "trance")) +
                                          ",hurt=" + std::to_string(Kept(st, kEndStep, "hurt"));
                bool const ok = ran && Kept(st, kEndStep, "count") == 1 && went >= 2 && times.size() == 1 && times[0] == PetCastMs(kDoomBolt, m_doomguardLevel) &&
                                casting > 0 && atCamel == casting && Kept(st, kEndStep, "trance") == 1 && Kept(st, kEndStep, "hurt") == 1;
                std::string const detail =
                    "the Doomguard casts Doom Bolt (" + U(kDoomBolt) + ", 3.0 s at its level) at the target that holds its owner's Bane of Doom (" + U(kBaneOfDoom) +
                    ") and his Shadow Trance (" + U(kShadowTrance) + ") neither shortens it nor is used up by it; the master has no AI that casts it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonDoomguard = 18540;
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kShadowTrance = 17941;
            static constexpr uint32 kDoomBolt = 85692;
            static constexpr uint32 kDoomguardEntry = 11859;
            static constexpr uint32 kSampleMs = 100;
            static constexpr uint32 kSamples = 76;              ///< the samples of the 7.5 s after the act

            static constexpr uint32 kRunMs = 7500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kEndStep = 1;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_player;                                ///< the warlock
            ObjectGuid m_camel;                                 ///< the Camel
            uint32 m_healthBefore = 0;                          ///< the Camel's health at the act
            uint32 m_doomguardLevel = 0;                        ///< the Doomguard's level at the first sample that found it; 0 before
            std::vector<int> m_castTimes;                       ///< each sample: the cast time of the Doom Bolt the Doomguard is casting, -1 when it casts none
            std::vector<bool> m_atCamel;                        ///< each sample: the Doomguard's victim is the Camel

            /// The cast time in milliseconds the engine gives `spellId` for a caster whose guid is a pet's, at `level`:
            /// GetSpellCastTime (SpellRules.cpp:173-188) takes a spell's SpellScaling row for a player or a caster with a
            /// pet guid (a guardian has one): CastTimeMin at level 1, CastTimeMin + (level - 1) * (CastTimeMax -
            /// CastTimeMin) / (CastTimeMaxLevel - 1) below CastTimeMaxLevel, CastTimeMax from it. Doom Bolt's row (629,
            /// the client's SpellScaling.dbc) is 1700, 3000 and level 20: the 1.7 s of its cast time index 90 is the
            /// level 1 value, 3.0 s is the Doomguard's at level 85, as Shadow Bolt's (686). -1 when the spell has no
            /// scaling row (the engine then reads the cast time index).
            static int PetCastMs(uint32 spellId, uint32 level)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || level == 0)
                {
                    return -1;
                }
                if (level == 1)
                {
                    return int(scaling->CastTimeMin);
                }
                if (level < scaling->CastTimeMaxLevel)
                {
                    return int(uint32(scaling->CastTimeMin + float(level - 1) *
                        (scaling->CastTimeMax - scaling->CastTimeMin) / (scaling->CastTimeMaxLevel - 1)));
                }
                return int(scaling->CastTimeMax);
            }

            /// One look at the Doomguard: the cast time of the Doom Bolt it is casting and whether its victim is the Camel.
            void Sample()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Pet* doomguard = p ? p->FindGuardianWithEntry(kDoomguardEntry) : NULL;
                int castTime = -1;
                bool atCamel = false;
                if (doomguard)
                {
                    if (!m_doomguardLevel)
                    {
                        m_doomguardLevel = doomguard->getLevel();
                    }
                    Spell* spell = doomguard->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (spell && spell->m_spellInfo && spell->m_spellInfo->ID == kDoomBolt)
                    {
                        castTime = int(spell->GetCastTime());
                    }
                    Unit* victim = doomguard->getVictim();
                    atCamel = victim && victim->GetObjectGuid() == m_camel;
                }
                m_castTimes.push_back(castTime);
                m_atCamel.push_back(atCamel);
            }
        };

        /**
         * S1324 `warlock-enslave-demon`: Enslave Demon (1098) cast by a level 85 human warlock with no talents, Enslave
         * Demon learned and Precision (13843, by call), at a Felhound (55662, a demon of the world database whose template
         * is level 85, with no mechanic immunity, no AI name and no aura of its own), ten yards ahead of him, with a Camel
         * ten yards across from it. The demon's pet bar is worked as the 4.3.4 client works it (CMSG_PET_ACTION to
         * PetHandlers::HandlePetAction). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Enslave Demon at the demon, a cast of 3 s; the step lasts 3.5 s;
         *  2. at 3.8 s: whether the demon is his charm and which AI it runs are read; the attack button at the Camel; the
         *     step lasts 2.0 s;
         *  3. at 5.8 s: the demon's victim is read; the Passive button; then the Camel's swing at him (his health set to
         *     its maximum first); the step lasts 2.5 s;
         *  4. at 8.3 s: the demon's victim, its stance and whether he has a pet are read; the charm is taken off
         *     (Unit::Uncharm), and the fresh AI that returns to the demon, which turns on him at once, is put under the
         *     recording decorator again, silenced, and its combat stopped (as scenario 938 does); the step lasts 0.5 s.
         *
         * `enslave`: `enslave=charmed=<1 when the demon is his charm>,ai=<pet-bar when it runs the AI that obeys the pet
         * bar, own otherwise>,attack=<its victim after the attack button>,passive=<its victim after the Passive button
         * and the Camel's swing>/<1 when its stance is Passive>,pets=<1 when he has a pet>`, a victim `camel2` (the Camel),
         * `camel1` (the demon itself), `none` or `other`. OK when the demon is his charm, runs the pet bar's AI, attacks
         * the Camel when the attack button is pressed and, after the Passive button and the Camel's swing at him, has no
         * victim and holds the Passive stance, and he has no pet of his own (an enslaved demon is saved as no pet). The
         * master leaves the demon its own AI, which goes on attacking after Passive (BUG).
         */
        class WarlockEnslaveDemon : public WarlockGuardiansScenario
        {
        public:
            WarlockEnslaveDemon() : WarlockGuardiansScenario("warlock-enslave-demon", 1324, "enslave") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEnslaveDemon }; }
            bool TakesDamage() const override { return true; }
            uint32 TargetEntry() const override { return kFelhound; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { std::make_pair(0.0f, kCamelGap) }; }
            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override { return std::make_pair(uint32(kCamel), uint32(85)); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kEnslaveMs), Wait(kAttackMs), Wait(kPassiveMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 1098: 72 fields, fnv a61ef5a3
                    { 1098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 6 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 138 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* demon) override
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
                Creature* camel = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!demon || !camel)
                {
                    m_rec.Note("the demon and the Camel are not both staged");
                    return;
                }
                if (k == kEnslaveStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kEnslaveDemon, demon, uint8(k + 1)));
                    m_rec.Note("his Enslave Demon at the demon: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kAttackStep)
                {
                    reads["charmed"] = demon->IsCharmed() && demon->GetCharmer() == p ? 1 : 0;
                    reads["ai"] = RunsPetBarAI(demon) ? 1 : 0;
                    m_rec.Note(std::string("the demon is ") + (reads["charmed"] ? "" : "not ") + "his charm; its AI is the " +
                               (reads["ai"] ? "pet bar's" : "creature's own") + "; its stance " + StanceOf(demon));
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(COMMAND_ATTACK, ACT_COMMAND), camel->GetObjectGuid());
                    return;
                }
                if (k == kPassiveStep)
                {
                    reads["attack"] = VictimOf(st, demon);
                    m_rec.Note("the demon's victim after the attack button: " + VictimText(reads["attack"]));
                    PetAction(p, demon, MAKE_UNIT_ACTION_BUTTON(REACT_PASSIVE, ACT_REACTION), ObjectGuid());
                    p->SetHealth(p->GetMaxHealth());
                    camel->AttackerStateUpdate(p);
                    m_rec.Note("the Camel swings at him; the demon's victim " + VictimText(VictimOf(st, demon)) + ", its stance " + StanceOf(demon));
                    return;
                }
                if (k == kReadStep)
                {
                    reads["passiveVictim"] = VictimOf(st, demon);
                    CharmInfo* info = demon->GetCharmInfo();
                    reads["passive"] = info && info->HasReactState(REACT_PASSIVE) ? 1 : 0;
                    reads["pet"] = p->GetPet() ? 1 : 0;
                    m_rec.Note("the demon's victim " + VictimText(reads["passiveVictim"]) + ", its stance " + StanceOf(demon) + "; he has " +
                               (reads["pet"] ? "a pet" : "no pet"));
                    p->Uncharm();
                    // The charm's removal gives the demon a fresh AI of the factory's (Aura::HandleModCharm), which attacks
                    // him at once: the decorator goes back over it, it is silenced and its combat stopped before the verdict.
                    demon->SetAI(new HarnessAI(demon, demon->AI(), this));
                    Silence(demon);
                    demon->CombatStop(true);
                    return;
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
                ran = ran && Kept(st, kEnslaveStep, "cast") == int64(kEnslaveDemon);
                int64 const charmed = Kept(st, kAttackStep, "charmed");
                int64 const ai = Kept(st, kAttackStep, "ai");
                int64 const attack = Kept(st, kPassiveStep, "attack");
                int64 const after = Kept(st, kReadStep, "passiveVictim");
                int64 const passive = Kept(st, kReadStep, "passive");
                int64 const pet = Kept(st, kReadStep, "pet");
                std::string const value = "enslave=charmed=" + std::to_string(charmed) + ",ai=" + (ai == 1 ? "pet-bar" : "own") + ",attack=" + VictimText(attack) +
                                          ",passive=" + VictimText(after) + "/" + std::to_string(passive) + ",pets=" + std::to_string(pet);
                bool const ok = ran && charmed == 1 && ai == 1 && attack == 2 && after == 0 && passive == 1 && pet == 0;
                std::string const detail =
                    "the demon Enslave Demon (" + U(kEnslaveDemon) + ") enslaves obeys the pet bar: it attacks what the attack button names and, once the Passive "
                    "button is pressed, attacks nothing though a Camel strikes its master; the master leaves it its own AI, which goes on attacking";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEnslaveDemon = 1098;
            static constexpr uint32 kFelhound = 55662;          ///< a demon of the world database: level 85..85, creature type demon, MechanicImmuneMask 0, no AIName, no addon aura
            static constexpr float kCamelGap = 10.0f;           ///< the Camel's distance from the demon, across his front

            static constexpr uint32 kEnslaveMs = 3500;          ///< the cast's 3 s and the charm's apply
            static constexpr uint32 kAttackMs = 2000;
            static constexpr uint32 kPassiveMs = 2500;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnslaveStep = 0;
            static constexpr uint32 kAttackStep = 1;
            static constexpr uint32 kPassiveStep = 2;
            static constexpr uint32 kReadStep = 3;
            static constexpr size_t kSteps = 5;

            /// The pet action `action` as the 4.3.4 client sends it (CGPetInfo::SendPetAction): the demon's guid, the action
            /// word, the target's guid and three zero floats, handed to the pet action handler.
            void PetAction(Player* p, Creature* demon, uint32 action, ObjectGuid const& target)
            {
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << demon->GetObjectGuid();
                packet << uint32(action);
                packet << target;
                packet << float(0.0f) << float(0.0f) << float(0.0f);
                PetHandlers::HandlePetAction(*SessionOf(*p), packet);
            }

            /// Whether `demon` runs the AI that obeys the pet bar: the class of its AI is named CharmedPetAI (the
            /// decorating harness AI is gone once the charm has chosen the demon's AI again).
            static bool RunsPetBarAI(Creature* demon)
            {
                CreatureAI* ai = demon->AI();
                return ai && std::string(typeid(*ai).name()).find("CharmedPetAI") != std::string::npos;
            }

            /// The demon's stance by its charm info: `passive`, `defensive`, `aggressive`, `assist`, `none` without a
            /// charm info.
            static std::string StanceOf(Creature* demon)
            {
                CharmInfo* info = demon->GetCharmInfo();
                if (!info)
                {
                    return "none";
                }
                return info->HasReactState(REACT_PASSIVE) ? "passive" : info->HasReactState(REACT_DEFENSIVE) ? "defensive" :
                       info->HasReactState(REACT_AGGRESSIVE) ? "aggressive" : info->HasReactState(REACT_ASSIST) ? "assist" : "other";
            }
        };
    }

    void RegisterWarlockGuardiansScenarios(Runner& r)
    {
        r.Register(new WarlockInfernal());
        r.Register(new WarlockDoomguard());
        r.Register(new WarlockEnslaveDemon());
    }
}
