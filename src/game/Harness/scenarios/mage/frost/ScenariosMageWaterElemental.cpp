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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"
#include "entities/unit/CharmInfo.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageWaterElemental.cpp
 * @brief Scenarios for Summon Water Elemental (31687). No mechanic file mirrors it: MageFrostWaterElemental (1018),
 * MageFrostPetAssist (1019).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1018 `mage-frost-water-elemental`: a staged Frost mage's Water Elemental (MageFrostPetScenario) on its own:
     * Waterbolt (31707) autocast, its spell power, and its Invisibility (96243) with the mage's. The pet learns its
     * spells as a summoned one does (PetLearnsSpells), so Waterbolt and Freeze are on its bar. Frostbolt (116) and
     * Invisibility (66) learned. Steps:
     *  1. a wait whose act reads the pet's two spells' buttons on its bar, its spell power share and Waterbolt's spell
     *     power part, and sends the Assist button; read: the stance;
     *  2. Frostbolt at the Camel, nine seconds to the next step: the Assist pet attacks the Camel and fires Waterbolt
     *     on its own; read: its victim;
     *  3. a wait whose act sends the Passive button, three seconds long; read: the pet's victim and whether it casts
     *     (the button ends its cast, and a bolt already in flight starts no attack);
     *  4. the fade (66) cast by him at himself, four seconds to the next step: its expiry at three seconds casts his
     *     Invisibility (32612); read: his 32612 and the pet's 96243;
     *  5. Frostbolt at the Camel, which takes his 32612 off him; the pet's 96243 is read right after the cast, before
     *     the pet's own next cast can end it; read: his 32612 and the pet's 96243, then the pet is ended.
     *
     * `pet`: `autocast=<Waterbolt's button>,<Freeze's button>,stance=<step 1's read>,bolts=<yes when the pet's
     * Waterbolt hit the Camel in step 2's windows, else none>,fit=<yes when each bolt that did not crit is Waterbolt's
     * base at level 85 (kBoltLow..kBoltHigh) plus the spell power part read at step 1, no when one is not, none without
     * such a bolt>,coefficient=<row when the part is 0.833 of the pet's spell power, cast-time when 2.5 / 3.5 of it,
     * else other>,share=<yes when the pet's spell power is 0.4 of his frost spell power>,invis=<the pet's 96243 at step
     * 4's read>,<right after step 5's cast>,passive=<idle when the pet has no victim and casts nothing at step 3's
     * read, else attacks>`. OK at `autocast=on,off,stance=assist,bolts=yes,fit=yes,coefficient=row,share=yes,
     * invis=yes,no,passive=idle`: a fresh Water Elemental's Waterbolt is on and its Freeze off, the client's Assist button
     * is taken, the pet fires on its own, each bolt takes 0.833 of its spell power (the world's spell_bonus_data row),
     * and the pet turns invisible with the mage and back with him.
     */
    class MageFrostWaterElemental : public MageFrostPetScenario
    {
    public:
        MageFrostWaterElemental() : MageFrostPetScenario("mage-frost-water-elemental", 1018, "pet") {}

    protected:
        bool PetLearnsSpells() const override { return true; }
        std::vector<uint32> Spells() const override { return { kFrostbolt, kFade }; }

        std::vector<Step> Steps() const override
        {
            Step bolt = Cast(kFrostbolt, false);
            bolt.everyMs = kBoltWindowMs;
            return { Wait(500), bolt, Wait(3000), SelfAura(kFade, 4000), Cast(kFrostbolt, false) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = FrostPetPrints();
            const std::vector<SpellPrint> invisibility = {
                // 66: 49 fields, fnv a17ad32c
                { 66, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 35009 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                { 35009, { { "absent", 1 } } },
                // 32612: 72 fields, fnv c904b48b
                { 32612, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 96243: 72 fields, fnv 61182939
                { 96243, { { "eff0.present", 1 }, { "eff0.Effect", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 18 }, { "eff1.EffectBasePoints", 340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 335 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            prints.insert(prints.end(), invisibility.begin(), invisibility.end());
            return prints;
        }

        /// Step 1's act: the pet's buttons, its spell power share and Waterbolt's part, then the Assist button. Each
        /// read: what the step keeps (the stance, the victim, the two Invisibilities); the last read ends the pet.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            Pet* pet = p->GetPet();
            Seen& seen = st.seen[k];
            if (!atRead && k == kStanceStep)
            {
                if (!pet)
                {
                    m_rec.Note("he has no pet");
                    return;
                }
                m_pet = pet->GetObjectGuid().GetRawValue();
                seen.reads["boltButton"] = ButtonOf(pet, kWaterbolt);
                seen.reads["freezeButton"] = ButtonOf(pet, kFreeze);
                const int32 frost = int32(p->GetUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + SPELL_SCHOOL_FROST));
                const int32 power = pet->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST) + pet->GetBonusDamage();
                SpellEntry const* bolt = sSpellStore.LookupEntry(kWaterbolt);
                const int32 part = bolt ? pet->Combat().SpellBonusWithCoeffs(bolt, 0, power, 0, SPELL_DIRECT_DAMAGE, true,
                                                                    SPELL_BONUS_KIND_DAMAGE)
                                        : -1;
                seen.reads["frost"] = frost;
                seen.reads["petBonus"] = pet->GetBonusDamage();
                seen.reads["power"] = power;
                seen.reads["part"] = part;
                m_rec.Note("his frost spell power " + std::to_string(frost) + "; the pet's bonus damage " +
                           std::to_string(pet->GetBonusDamage()) + ", its frost spell power " + std::to_string(power) +
                           "; Waterbolt's spell power part " + std::to_string(part) + "; its buttons: Waterbolt " +
                           std::to_string(seen.reads["boltButton"]) + ", Freeze " +
                           std::to_string(seen.reads["freezeButton"]));
                PetAction(p, kAssistButton);
            }
            else if (!atRead && k == kPassiveStep)
            {
                PetAction(p, kPassiveButton);
            }
            else if (!atRead && k == kLastStep)
            {
                seen.reads["petInvisibleAtCast"] = pet && pet->Auras().HasAura(kPetInvisibility) ? 1 : 0;
                m_rec.Note("right after his cast, the pet's 96243 " + HolderOf(pet, kPetInvisibility));
            }
            else if (atRead)
            {
                seen.reads["victim"] = pet && pet->getVictim() ? 1 : 0;
                seen.reads["casting"] = pet && pet->Casting().IsNonMeleeSpellCasted(false) ? 1 : 0;
                seen.reads["petInvisible"] = pet && pet->Auras().HasAura(kPetInvisibility) ? 1 : 0;
                seen.reads["invisible"] = p->Auras().HasAura(kInvisibility) ? 1 : 0;
                m_stances.resize(st.steps.size());
                m_stances[k] = StanceOf(pet);
                m_rec.Note("the pet's stance " + m_stances[k] + ", its victim " + VictimOf(st, pet) + "; his 32612 " +
                           HolderOf(p, kInvisibility) + ", the pet's 96243 " + HolderOf(pet, kPetInvisibility));
                if (k + 1 == st.steps.size())
                {
                    EndPet(p);
                }
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 5 || st.seen.size() != 5 || m_stances.size() != 5)
            {
                return "BUG(the steps did not run)";
            }
            const int64 power = Kept(st, kStanceStep, "power");
            const int64 part = Kept(st, kStanceStep, "part");
            const int64 frost = Kept(st, kStanceStep, "frost");
            const int64 petBonus = Kept(st, kStanceStep, "petBonus");
            const std::vector<std::pair<uint32, bool> > hits = PetHits(kBoltStep, kWaterbolt, m_pet);
            std::string fit = "none", amounts;
            for (size_t i = 0; i < hits.size(); ++i)
            {
                amounts += (i ? "+" : "") + U(hits[i].first) + (hits[i].second ? "c" : "");
                if (hits[i].second)
                {
                    continue;
                }
                const int64 amount = int64(hits[i].first);
                const bool fits = part >= 0 && amount >= kBoltLow + part && amount <= kBoltHigh + part;
                fit = fit == "no" || !fits ? "no" : "yes";
            }
            const float rowPart = float(power) * kRowCoefficient;
            const float castTimePart = float(power) * kCastTimeCoefficient;
            const std::string coefficient = power <= 0 || part < 0 ? "unread"
                                            : std::fabs(float(part) - rowPart) <= 1.0f ? "row"
                                            : std::fabs(float(part) - castTimePart) <= 1.0f ? "cast-time" : "other";
            const bool share = frost >= 0 && petBonus == int64(float(frost) * kShare);
            const std::string value = "autocast=" + ButtonName(Kept(st, kStanceStep, "boltButton")) + "," +
                                      ButtonName(Kept(st, kStanceStep, "freezeButton")) + ",stance=" +
                                      m_stances[kStanceStep] + ",bolts=" + (hits.empty() ? "none" : "yes") +
                                      ",fit=" + fit +
                                      ",coefficient=" + coefficient + ",share=" + (share ? "yes" : "no") + ",invis=" +
                                      (Kept(st, kFadeStep, "petInvisible") == 1 ? "yes" : "no") + "," +
                                      (Kept(st, kLastStep, "petInvisibleAtCast") == 1 ? "yes" : "no") + ",passive=" +
                                      (Kept(st, kPassiveStep, "victim") == 0 && Kept(st, kPassiveStep, "casting") == 0
                                           ? "idle" : "attacks");
            const std::string detail = "the pet's Waterbolts " + (amounts.empty() ? std::string("none") : amounts) +
                                       "; its frost spell power " + std::to_string(power) + ", Waterbolt's part " +
                                       std::to_string(part) + "; his frost spell power " + std::to_string(frost) +
                                       ", the pet's bonus damage " + std::to_string(petBonus) +
                                       "; wanted Waterbolt on and Freeze off, the Assist stance, bolts that fit, the "
                                       "0.833 row, the 0.4 share, the pet invisible with him and back, and the Passive pet idle)";
            return value == kWanted ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        /// A spell's button on the pet's bar: 1 autocast on, 0 off, -1 not on the bar.
        static int64 ButtonOf(Pet* pet, uint32 spell)
        {
            CharmInfo* info = pet->GetCharmInfo();
            for (uint8 slot = ACTION_BAR_INDEX_PET_SPELL_START; info && slot < ACTION_BAR_INDEX_PET_SPELL_END; ++slot)
            {
                UnitActionBarEntry const* entry = info->GetActionBarEntry(slot);
                if (entry->IsActionBarForSpell() && entry->GetAction() == spell)
                {
                    return entry->GetType() == ACT_ENABLED ? 1 : 0;
                }
            }
            return -1;
        }

        static std::string ButtonName(int64 button)
        {
            return button == 1 ? "on" : button == 0 ? "off" : "none";
        }

        static constexpr uint32 kFade = 66;
        static constexpr uint32 kInvisibility = 32612;
        static constexpr uint32 kPetInvisibility = 96243;
        static constexpr uint32 kStanceStep = 0;
        static constexpr uint32 kBoltStep = 1;
        static constexpr uint32 kPassiveStep = 2;
        static constexpr uint32 kFadeStep = 3;
        static constexpr uint32 kLastStep = 4;
        static constexpr uint32 kBoltWindowMs = 9000;
        /// Waterbolt's base at level 85 by the client's rule: 0.405 of the mage's gtSpellScaling value (937.33), its
        /// integer 379, and half of a quarter of it either side.
        static constexpr int64 kBoltLow = 332;
        static constexpr int64 kBoltHigh = 426;
        static constexpr float kRowCoefficient = 0.833f;
        static constexpr float kCastTimeCoefficient = 2500.0f / 3500.0f;
        static constexpr float kShare = 0.4f;

        const std::string kWanted =
            "autocast=on,off,stance=assist,bolts=yes,fit=yes,coefficient=row,share=yes,invis=yes,no,passive=idle";
        uint64 m_pet = 0;
        std::vector<std::string> m_stances;
    };

    /**
     * S1019 `mage-frost-pet-assist`: a staged Frost mage's Water Elemental (MageFrostPetScenario) in the Assist and
     * Defensive stances. Camel A stands ten yards in front of him and Camel B eight yards ahead and eight to the side
     * (ExtraTargets); Frostbolt (116), Ice Lance (30455) and Polymorph (118) learned. Each cast is read kReadMs after
     * it, a wait 300 ms. Steps:
     *  1. a wait whose act sends the Assist button;
     *  2. Frostbolt at A, three seconds to the next step: its hit sends the idle pet at A;
     *  3. a wait read after the Frostbolt's hit;
     *  4. Ice Lance at B, 1.7 s: B becomes the pet's candidate;
     *  5. Ice Lance at A, 2.5 s: the pet's own target again drops the candidate, 1.7 s after it began;
     *  6. Ice Lance at B, 1.7 s: B the candidate again, its time from this hit;
     *  7. Ice Lance at B, two seconds: the same candidate keeps its time;
     *  8. a wait read 3.7 s after step 6's hit: the pet has switched to B;
     *  9. a wait whose act sends the Defensive button;
     * 10. Ice Lance at A, four seconds: a Defensive pet keeps B;
     * 11. a wait read four seconds after it: still B;
     * 12. a wait whose act sends the Passive button, which stops the pet;
     * 13. a wait whose act sends the Defensive button, then starts his melee attack on A (UnitCombat::Attack; A stands
     * out of
     *     his reach, so he never swings): a Defensive pet with no victim attacks only a unit attacking him, and A is
     *     not; his attack is stopped at its read;
     * 14. Polymorph at B, kPolymorphEveryMs; its act sends the Assist button while the cast runs, so the idle pet is in
     *     Assist when the Polymorph lands (its cast time is 1.7 s);
     * 15. a wait read a second after the Polymorph has landed: a Polymorph deals no damage and breaks on damage, so it
     *     is not his attack for the Assist pet, which stays idle; then the pet is ended at its read.
     *
     * `assist`: `victim=<the pet's victim at each read: A, B, - for none>,stance=<the stance at steps 1, 9, 12, 13 and
     * 14>`. OK at `victim=-,-,A,A,A,A,A,B,B,B,B,-,-,-,-,stance=assist,defensive,passive,defensive,assist`: the Assist
     * pet attacks what he attacks, switches only after he has attacked a new target for three seconds and drops the
     * switch when he attacks its target again; a Defensive pet keeps its target and does not take his; an idle Assist
     * pet does not attack a Camel he polymorphs.
     */
    class MageFrostPetAssist : public MageFrostPetScenario
    {
    public:
        MageFrostPetAssist() : MageFrostPetScenario("mage-frost-pet-assist", 1019, "assist") {}

    protected:
        std::vector<uint32> Spells() const override { return { kFrostbolt, kIceLance, kPolymorph }; }
        std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -2.0f, 8.0f } }; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            Step frostbolt = Cast(kFrostbolt, false);
            frostbolt.everyMs = 3000;
            return { Wait(600), frostbolt, Wait(600), LanceAt(kCamelB, 1700), LanceAt(kCamelA, 2500),
                     LanceAt(kCamelB, 1700), LanceAt(kCamelB, 2000), Wait(800), Wait(500), LanceAt(kCamelA, 4000),
                     Wait(500), Wait(500), Wait(1500), AuraCastAt(kPolymorph, kCamelB, kPolymorphEveryMs), Wait(500) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = FrostPetPrints();
            // 30455: 49 fields, fnv c88f610e
            prints.push_back({ 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
            // 118: 49 fields, fnv ffbe2272
            prints.push_back({ 118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 16372 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
            return prints;
        }

        /// The stance steps' acts send their buttons, the melee step's also starts his melee attack on A, and the
        /// Polymorph's sends the Assist button. Each read keeps the pet's victim and stance; the melee step's read ends
        /// his attack, the last read ends the pet.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            Pet* pet = p->GetPet();
            if (!atRead)
            {
                if (k == kAssistStep || k == kPolymorphStep)
                {
                    PetAction(p, kAssistButton);
                }
                else if (k == kDefensiveStep || k == kMeleeStep)
                {
                    PetAction(p, kDefensiveButton);
                }
                else if (k == kPassiveStep)
                {
                    PetAction(p, kPassiveButton);
                }
                if (k == kMeleeStep)
                {
                    Creature* a = Get(st.targets[kCamelA]);
                    const bool started = a && p->Combat().Attack(a, true);
                    Unit* victim = p->getVictim();
                    m_rec.Note(std::string("his melee attack on A ") + (started ? "started" : "refused") +
                               "; his victim " + (victim ? U(victim->GetEntry()) : std::string("none")));
                }
                return;
            }
            m_victims.resize(st.steps.size());
            m_stances.resize(st.steps.size());
            m_victims[k] = VictimOf(st, pet);
            m_stances[k] = StanceOf(pet);
            m_rec.Note("the pet's victim " + m_victims[k] + ", its stance " + m_stances[k]);
            if (k == kMeleeStep)
            {
                p->Combat().AttackStop();
            }
            else if (k == kLastStep)
            {
                EndPet(p);
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps || st.seen.size() != kSteps || m_victims.size() != kSteps)
            {
                return "BUG(the steps did not run)";
            }
            std::string victims;
            for (uint32 k = 0; k < kSteps; ++k)
            {
                victims += (k ? "," : "") + (m_victims[k].empty() ? std::string("unread") : m_victims[k]);
            }
            const std::string value = "victim=" + victims + ",stance=" + m_stances[kAssistStep] + "," +
                                      m_stances[kDefensiveStep] + "," + m_stances[kPassiveStep] + "," +
                                      m_stances[kMeleeStep] + "," + m_stances[kPolymorphStep];
            const std::string detail = "wanted the Assist pet at A from the Frostbolt's hit, on A through a candidate "
                                       "dropped by a hit on A, at B three seconds after the hits on B began, kept on B "
                                       "in Defensive, idle in Defensive while he attacks A unattacked, and idle in "
                                       "Assist when his Polymorph lands on B)";
            return value == kWanted ? value + "(OK: " + detail : "BUG(" + value + ": " + detail;
        }

    private:
        static Step LanceAt(uint32 camel, uint32 everyMs)
        {
            Step s = Cast(kIceLance, false);
            s.target = camel;
            s.everyMs = everyMs;
            return s;
        }

        static constexpr uint32 kIceLance = 30455;
        static constexpr uint32 kPolymorph = 118;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kReadMs = 1000;
        /// Polymorph's 1.7 s cast and 0.7 s more, so the next step's read comes 1 s after it lands.
        static constexpr uint32 kPolymorphEveryMs = 2400;
        static constexpr uint32 kSteps = 15;
        static constexpr uint32 kAssistStep = 0;
        static constexpr uint32 kDefensiveStep = 8;
        static constexpr uint32 kPassiveStep = 11;
        static constexpr uint32 kMeleeStep = 12;
        static constexpr uint32 kPolymorphStep = 13;
        static constexpr uint32 kLastStep = 14;

        const std::string kWanted =
            "victim=-,-,A,A,A,A,A,B,B,B,B,-,-,-,-,stance=assist,defensive,passive,defensive,assist";
        std::vector<std::string> m_victims;
        std::vector<std::string> m_stances;
    };

    void RegisterMageWaterElementalScenarios(Runner& r)
    {
        r.Register(new MageFrostWaterElemental());
        r.Register(new MageFrostPetAssist());
    }
}
