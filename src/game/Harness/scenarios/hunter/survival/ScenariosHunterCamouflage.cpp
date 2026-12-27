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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "Geometry/Placement.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterCamouflage.cpp
 * @brief Camouflage (51753): what it puts on him and his pet (2583), who may aim at them (2584) and what ends it
 * (2585).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kCamouflage = 51753;
        constexpr uint32 kHidden = 51755;
        constexpr uint32 kStealth = 80325;
        constexpr uint32 kWatch = 80326;
        constexpr uint32 kWaterElementalPet = 510;      ///< a pet with level stats; the script reads any pet alike
        constexpr uint32 kArcaneShot = 3044;
        constexpr uint32 kFreezingTrap = 1499;
        constexpr uint32 kHuntersMark = 1130;
        constexpr uint32 kExplosiveTrap = 13813;
        constexpr uint32 kExplosion = 13812;            ///< the damage the Explosive Trap deals
        constexpr uint32 kIceLance = 30455;
        constexpr uint32 kFlashHeal = 2061;

        std::vector<SpellPrint> CamouflagePrints(std::vector<uint32> const& shots)
        {
            std::vector<SpellPrint> prints =
            {
// 51753: 26 fields, fnv 1b2f1172
{ 51753, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51755: 72 fields, fnv fad15680
{ 51755, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 322 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 152 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 353 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", -33554433 }, { "eff2.EffectSpellClassMask.Flags2", 4294967295 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 80325: 49 fields, fnv 4ae4ad34
{ 80325, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 353 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", -18014398546182401 }, { "eff1.EffectSpellClassMask.Flags2", 4294954991 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80326: 26 fields, fnv b2494430
{ 80326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.EffectTriggerSpell", 80325 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 30455: 49 fields, fnv c88f610e
{ 30455, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 160 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1078774989 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2061: 26 fields, fnv b42e3764
{ 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1499: 26 fields, fnv 7aa41b49
{ 1499, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2561 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1130
{ 1130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13813
{ 13813, { { "eff0.present", 1 }, { "eff0.Effect", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 164839 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            std::vector<SpellPrint> kept;
            for (SpellPrint const& print : prints)
            {
                bool wanted = print.spell == kCamouflage || print.spell == kHidden || print.spell == kStealth ||
                              print.spell == kWatch;
                for (uint32 shot : shots)
                {
                    wanted = wanted || print.spell == shot;
                }
                if (wanted)
                {
                    kept.push_back(print);
                }
            }
            return HunterPrints(kept);
        }

        /// The Camouflage auras `unit` holds, joined by `+`; `none` without one.
        std::string CamouflageOn(Unit const* unit)
        {
            std::string held;
            for (uint32 spell : { kHidden, kStealth, kWatch })
            {
                if (unit && unit->Auras().HasAura(spell))
                {
                    held += (held.empty() ? "" : "+") + std::to_string(spell);
                }
            }
            return held.empty() ? "none" : held;
        }

        /// `held` when he holds the hiding, else `none`.
        std::string Hidden(Unit const* unit)
        {
            return unit && unit->Auras().HasAura(kHidden) ? "held" : "none";
        }

        /**
         * S2583 `hunter-camouflage`: he and his pet stand, Camouflage is cast, he moves a yard and stands again.
         *
         * `own=<auras>,pet=<auras>,range=<before>/<in>,still=<y/n>,step=<y/n>,again=<y/n>`: the auras of each right
         * after the cast, the distance at which the level 85 Camel notices him before and in it, the stealth while he
         * stands, at his step and a tick later while he moves, and a tick after he stops. BUG on the base:
         * `own=none,pet=none,range=20/20,still=no,step=no,again=no`. OK:
         * `own=51755+80325+80326,pet=51755+80325+80326,range=20/5,still=yes,step=no,again=yes`.
         */
        class HunterCamouflage : public HunterProofScenario
        {
        public:
            HunterCamouflage() : HunterProofScenario("hunter-camouflage", 2583, "hunterCamouflage") {}

        protected:
            uint32 PetEntry() const override { return kWaterElementalPet; }
            std::vector<uint32> KitSpells() const override { return { kCamouflage }; }
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), WaitRead(kActMs, kLateMs), WaitRead(kActMs, kLateMs) };
            }
            std::vector<SpellPrint> Prints() const override { return CamouflagePrints({}); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    m_before = Range(*camel, *p);
                    m_hadPet = p->GetPet() != NULL;
                    ReadyCast(*p, kCamouflage);
                    p->CastSpell(p, kCamouflage, false);
                }
                else if (k == 0)
                {
                    m_own = CamouflageOn(p);
                    m_pet = CamouflageOn(p->GetPet());
                    m_in = Range(*camel, *p);
                    m_still = p->Auras().HasAura(kStealth);
                }
                else if (k == 1 && !atRead)
                {
                    PlanExploration(st, *p);
                    Walk(*p, true);
                    p->SetPosition(p->Where().X() + 1.0f, p->Where().Y(), p->Where().Z(), p->Where().Facing());
                    m_step = p->Auras().HasAura(kStealth);
                }
                else if (k == 1)
                {
                    m_step = m_step || p->Auras().HasAura(kStealth);
                }
                else if (!atRead)
                {
                    Walk(*p, false);
                }
                else
                {
                    m_again = p->Auras().HasAura(kStealth);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hadPet)
                {
                    return "INVALID(he has no pet)";
                }
                std::string const value = "own=" + m_own + ",pet=" + m_pet + ",range=" + std::to_string(m_before) +
                                          "/" + std::to_string(m_in) + ",still=" + Word(m_still) +
                                          ",step=" + Word(m_step) + ",again=" + Word(m_again);
                bool const ok = value == "own=51755+80325+80326,pet=51755+80325+80326,range=20/5,still=yes,step=no,"
                                         "again=yes";
                std::string const detail = "both are hidden, he is noticed 15 yards later and is stealthed only while "
                                           "he stands";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 2000;
            static constexpr uint32 kLateMs = 1500;     ///< past a tick of the watch
            static constexpr size_t kSteps = 3;

            static int32 Range(Creature const& camel, Player const& p)
            {
                return int32(camel.GetAttackDistance(&p) + 0.5f);
            }

            /// His client's movement word at forward, or at rest.
            static void Walk(Player& p, bool forward)
            {
                MovementInfo status = p.ClientStatus();
                uint32 const word = uint32(status.GetMovementFlags());
                status.SetMovementFlags(MovementFlags(forward ? word | MOVEFLAG_FORWARD : word & ~MOVEFLAG_FORWARD));
                p.AcceptClientStatus(status);
            }

            std::string m_own, m_pet;
            int32 m_before = -1, m_in = -1;
            bool m_hadPet = false, m_still = false, m_step = false, m_again = false;
        };

        /**
         * S2584 `hunter-camouflage-aim`: two hostile mages, 20 and 3 yards ahead of him, ask whether each may cast Ice
         * Lance at him, and a priest of his side 20 yards behind him whether Flash Heal may, all under Camouflage.
         *
         * `far=<answer>,near=<answer>,heal=<answer>`, each Spell::CheckCast's answer. BUG on the base:
         * `far=ok,near=ok,heal=ok`. OK: `far=bad-targets,near=ok,heal=ok`.
         */
        class HunterCamouflageAim : public HunterProofScenario
        {
        public:
            HunterCamouflageAim() : HunterProofScenario("hunter-camouflage-aim", 2584, "hunterCamouflageAim") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCamouflage }; }
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }
            std::vector<SpellPrint> Prints() const override
            {
                return CamouflagePrints({ kIceLance, kFlashHeal });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead) || atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    m_farMage = Other(*p, CLASS_MAGE, RACE_HUMAN, 20.0f);
                    m_nearMage = Other(*p, CLASS_MAGE, RACE_HUMAN, 3.0f);
                    m_friend = Other(*p, CLASS_PRIEST, RACE_ORC, -20.0f);
                    ReadyCast(*p, kCamouflage);
                    p->CastSpell(p, kCamouflage, false);
                    return;
                }
                Player* atRange = sPlayerRegistry.Find(m_farMage);
                Player* close = sPlayerRegistry.Find(m_nearMage);
                Player* mate = sPlayerRegistry.Find(m_friend);
                if (atRange && close && mate)
                {
                    m_value = "far=" + Answer(*atRange, kIceLance, *p) + ",near=" + Answer(*close, kIceLance, *p) +
                              ",heal=" + Answer(*mate, kFlashHeal, *p);
                    m_rec.Note(m_value);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (m_value.empty())
                {
                    return "INVALID(a caster is missing)";
                }
                bool const ok = m_value == "far=bad-targets,near=ok,heal=ok";
                std::string const detail = "an enemy out of melee reach may not aim at him, one in reach and a friend "
                                           "may";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 2;

            /// A level 85 player of `classId` and `race`'s side, `yards` ahead of him (behind when negative), facing
            /// him, with full mana.
            ObjectGuid Other(Player& p, uint8 classId, uint8 race, float yards)
            {
                float const facing = p.Where().Facing();
                float const x = p.Where().X() + yards * std::cos(facing);
                float const y = p.Where().Y() + yards * std::sin(facing);
                float const towards =
                    yards > 0.0f ? Geometry::Placement::NormalizeOrientation(facing + 3.14159265f) : facing;
                Player* other = SpawnPlayer(x, y, Ground(x, y, p.Where().Z()), towards, classId);
                if (!other)
                {
                    return ObjectGuid();
                }
                other->setFactionForRace(race);
                other->SetLevel(85);
                other->InitStatsForLevel(true);
                other->SetPower(POWER_MANA, other->GetMaxPower(POWER_MANA));
                return other->GetObjectGuid();
            }

            /// What Spell::CheckCast answers `caster` for `spell` at `target`; nothing is cast.
            static std::string Answer(Unit& caster, uint32 spell, Unit& target)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return "no-spell";
                }
                Spell* cast = new Spell(&caster, info, false);
                cast->m_targets.setUnitTarget(&target);
                SpellCastResult const result = cast->CheckCast(true);
                delete cast;
                return RefusalName(int32(result));
            }

            ObjectGuid m_farMage, m_nearMage, m_friend;
            std::string m_value;
        };

        /**
         * S2585 `hunter-camouflage-ends`: under Camouflage he lays a Freezing Trap; anew, he marks the Camel; anew, he
         * lays an Explosive Trap with the Camel at it; anew, he shoots an Arcane Shot; anew, his pet strikes the Camel;
         * anew, the Camel strikes him. The hiding of both is read after each, and once more as the Explosive Trap is
         * laid, before it goes off: only the damage it deals can end the hiding there.
         *
         * `trap=<his>/<pet's>,shot=..,bite=..,hit=..,mark=..,armed=..,blast=..`, each `held` or `none`. BUG on the
         * base, where nothing hides him: every one `none/none`. OK:
         * `trap=held/held,shot=none/none,bite=none/none,hit=none/none,mark=held/held,armed=held/held,blast=none/none`.
         */
        class HunterCamouflageEnds : public HunterProofScenario
        {
        public:
            HunterCamouflageEnds() : HunterProofScenario("hunter-camouflage-ends", 2585, "hunterCamouflageEnds") {}

        protected:
            uint32 PetEntry() const override { return kWaterElementalPet; }
            std::vector<uint32> KitSpells() const override
            {
                return { kCamouflage, kArcaneShot, kFreezingTrap, kHuntersMark, kExplosiveTrap };
            }
            bool TakesDamage() const override { return true; }
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kLateMs));
            }
            std::vector<SpellPrint> Prints() const override
            {
                return CamouflagePrints({ kArcaneShot, kFreezingTrap, kHuntersMark, kExplosiveTrap });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || k >= kSteps || !Mark(st, k, atRead))
                {
                    return;
                }
                if (atRead)
                {
                    m_reads[k] = Hidden(p) + "/" + Hidden(p->GetPet());
                    if (k == kBlast)
                    {
                        m_blasted = !DamagesSince(m_rec, m_from, *p, kExplosion).empty();
                    }
                    return;
                }
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    return;
                }
                m_hadPet = true;
                // the pet strikes only when told to
                pet->Combat().AttackStop();
                if (CharmInfo* charm = pet->GetCharmInfo())
                {
                    charm->SetReactState(REACT_PASSIVE);
                }
                if (k == kShot)
                {
                    PlaceTarget(*p, *camel, TargetDistance());
                }
                p->Auras().RemoveAurasDueToSpell(kHidden);
                ReadyCast(*p, kCamouflage);
                p->CastSpell(p, kCamouflage, true);
                DropForced();
                if (k == kTrap)
                {
                    ReadyCast(*p, kFreezingTrap);
                    p->CastSpell(p, kFreezingTrap, false);
                    m_trapLaid = TrapIn(*p, kFrostSlot) != NULL;
                }
                else if (k == kMark)
                {
                    ReadyCast(*p, kHuntersMark);
                    p->CastSpell(camel, kHuntersMark, false);
                    m_marked = camel->Auras().HasAura(kHuntersMark);
                }
                else if (k == kBlast)
                {
                    if (GameObject* frost = TrapIn(*p, kFrostSlot))
                    {
                        p->Casting().RemoveGameObject(frost, true);
                    }
                    ArmMagicShot(*p, Combat::ForcedOutcome::Hit);
                    m_from = m_rec.Packets().size();
                    ReadyCast(*p, kExplosiveTrap);
                    p->CastSpell(p, kExplosiveTrap, false);
                    PlaceTarget(*p, *camel, 4.0f);
                    m_armed = Hidden(p) + "/" + Hidden(pet);
                }
                else if (k == kShot)
                {
                    ReadyCast(*p, kArcaneShot);
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kArcaneShot, false);
                }
                else if (k == kBite)
                {
                    Force(*pet, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    pet->Combat().AttackerStateUpdate(camel);
                }
                else
                {
                    Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    camel->Combat().AttackerStateUpdate(p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hadPet || !m_trapLaid || !m_marked)
                {
                    return "INVALID(he has no pet, laid no trap or did not mark the Camel)";
                }
                if (m_armed == "held/held" && !m_blasted)
                {
                    return "INVALID(the Explosive Trap dealt no damage)";
                }
                std::string const value = "trap=" + m_reads[kTrap] + ",shot=" + m_reads[kShot] + ",bite=" +
                                          m_reads[kBite] + ",hit=" + m_reads[kHit] + ",mark=" + m_reads[kMark] +
                                          ",armed=" + m_armed + ",blast=" + m_reads[kBlast];
                bool const ok = value == "trap=held/held,shot=none/none,bite=none/none,hit=none/none,"
                                         "mark=held/held,armed=held/held,blast=none/none";
                std::string const detail = "a trap and a mark leave it, damage dealt (a trap's too) or taken ends it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 2000;
            static constexpr uint32 kLateMs = 1500;
            /// The steps, in their order: the quiet ones first, then the three that fight.
            static constexpr uint32 kTrap = 0, kMark = 1, kBlast = 2, kShot = 3, kBite = 4, kHit = 5;
            static constexpr size_t kSteps = 6;
            static constexpr uint8 kFrostSlot = 0;

            std::string m_reads[kSteps];
            std::string m_armed = "unread";
            size_t m_from = 0;
            bool m_hadPet = false, m_trapLaid = false, m_marked = false, m_blasted = false;
        };
    }

    void RegisterHunterCamouflageScenarios(Runner& r)
    {
        r.Register(new HunterCamouflage());
        r.Register(new HunterCamouflageAim());
        r.Register(new HunterCamouflageEnds());
    }
}
