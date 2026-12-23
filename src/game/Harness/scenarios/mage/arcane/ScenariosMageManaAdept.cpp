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
 * @file ScenariosMageManaAdept.cpp
 * @brief Scenarios for Mana Adept (76547), the Arcane mastery. No mechanic file mirrors it: MageArcanePassives (1110).
 */

namespace Harness
{
    using namespace MageScenarios;

    /**
     * S1110 `mage-arcane-passives`: the Arcane passives that change a hit's damage or a cast's speed, on a staged
     * Arcane mage. Staged with Netherwind Presence 3 (44403: +3% spell haste), the first talent, so the stage learns
     * the Arcane tree's spells, Arcane Barrage (44425), Arcane Specialization (84671: +25% Arcane damage) and Mana
     * Adept (76547: every magic school's damage times 1 + its amount, 1.5 x his mastery, x his mana over his maximum
     * mana) among them; the Mastery passive (86473: 8 points of mastery), Arcane Missiles (5143), Arcane Blast (30451)
     * and Fireball (133) learned; Glyph of Arcane Missiles (312, its aura 56363: +5% critical strike chance on Arcane
     * Missiles and its missiles) in a prime slot; kSpellPower spell power. Once staged his Offensive State is taken
     * off, so no Arcane Missiles! comes but the ones the steps cast. Before each cast at the Camel he takes Precision
     * (+6% spell hit), so nothing misses, and the crit aura at -100, so nothing crits. A run is two steps: Arcane
     * Missiles! (79683) cast by him at himself, triggered, then Arcane Missiles at the Camel, three missiles (7268)
     * whose damage has no roll, and Arcane Missiles costs no mana. Steps:
     *  1-2. a run at his maximum mana; at step 1 he selects the Camel, as a client does before it casts at it;
     *  3-4. a run, his mana set to half its maximum right after the channel starts;
     *  5-6. a run, his mana set to 0 there, where Mana Adept adds nothing;
     *  7. Fireball;
     *  8-9. Arcane Specialization taken off him by call at step 8; a run at 0 mana;
     * 10. Fireball;
     * 11-12. at step 11 Arcane Specialization put back on him by a triggered self-cast and kMasteryRating mastery
     *     rating added by call (10 more points of mastery); a run at his maximum mana;
     * 13-14. at step 13 he learns Arcane Tactics (82930: +3% damage for the raid within 100 yards, an area aura that
     *     holds its caster too) through Player::learnSpell; a run at 0 mana; at its read Mana Adept taken off him;
     * 15. Arcane Barrage;
     * 16. Glyph of Arcane Barrage (63092: +4% to Arcane Barrage's damage) cast by him at himself, triggered, as a glyph
     *     slot applies its spell;
     * 17. Arcane Barrage, its cooldown taken off him first;
     * 18. Arcane Blast.
     * Casts are kCastEveryMs apart and the steps named kBuffMs; every cast's read is kReadMs after it, and a hit that
     * lands later is read from the step's windows. Right after each cast at the Camel its health is set to its maximum
     * by call, so the runs never kill it. A run's amount is its first missile's, read in the run's windows
     * (the mana he regains during the channel moves the later ones a little). The stage read keeps his cast-speed field
     * and notes the glyph's modifier on the missiles and on Arcane Blast. Arcane Barrage's band is computed from the
     * spell power he holds at its step: (1192..1456, the scaled base int(1.413 x 937.33) = 1324 with its spread
     * int(1324.45 x 0.2) = 264 halved either side, + int(spell power x 0.907)) x 1.25 (Arcane Specialization) x 1.03
     * (Arcane Tactics), x 1.04 with the glyph.
     *
     * `passives`: `adept=full:<run 2 over run 6>,half:<run 4 over run 6>,rating:<run 12 over run 6>,spec=arcane:<run 6
     * over run 9>,fire:<Fireball 7 over Fireball 10>,tactics=<run 14 over run 6>,barrage=<15>/<17>,haste=<his
     * cast-speed field once staged>/<Arcane Blast's cast time>,crit=<the glyph's modifier on 7268>/<on 30451>`. OK at
     * full x1.12, half x1.06, rating x1.27, arcane x1.25, tactics x1.03 (each within kRunSlack), fire x1.00 (within
     * kFireSlack), both Barrages in their bands, the field 1/1.03 within 0.0001 and the cast 1941 or 1942 ms, and crit
     * 5/0. Arcane Tactics' share on a party member is not read: the harness forms no group, since a group writes the
     * character database.
     */
    class MageArcanePassives : public MageArcaneProofScenario
    {
    public:
        MageArcanePassives() : MageArcaneProofScenario("mage-arcane-passives", 1110, "passives") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kNetherwindTalent, 2 } }; }
        std::vector<uint32> Spells() const override { return { kMasteryPassive, kArcaneMissiles, kArcaneBlast, kFireball }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kArcaneTactics }; }
        std::vector<uint32> Glyphs() const override { return { kGlyphOfArcaneMissilesSlot }; }
        int32 SpellPower() const override { return kSpellPower; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<ModifierRead> Modifiers() const override
        {
            return { { kMissile, SPELLMOD_CRITICAL_CHANCE, 0.0f }, { kArcaneBlast, SPELLMOD_CRITICAL_CHANCE, 0.0f } };
        }

        void AfterStage(Player& p) override
        {
            TakeOff(p, { kOffensiveState });
            NoteAdept(p, "once staged");
        }

        std::vector<Step> Steps() const override
        {
            const Step buff = SelfAura(kMissilesBuff, kBuffMs);
            const Step run = AuraCast(kArcaneMissiles, 0);
            Step barrageAgain = Cast(kArcaneBarrage, false);
            barrageAgain.clearCooldown = true;
            return { buff, run, buff, run, buff, run, Cast(kFireball, false), buff, run, Cast(kFireball, false), buff, run, buff, run,
                     Cast(kArcaneBarrage, false), SelfAura(kGlyphOfArcaneBarrage, kBuffMs), barrageAgain, Cast(kArcaneBlast, false) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return ArcanePrints({
                // 44403: 26 fields, fnv 79e078f5
                { 44403, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 133: 26 fields, fnv 81dba6e7
                { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30451: 49 fields, fnv d3aeb596
                { 30451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 841 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 137 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.EffectTriggerSpell", 36032 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 36032: 72 fields, fnv 62406494
                { 36032, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536875008 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 536870912 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 44425: 26 fields, fnv 6c64d138
                { 44425, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 345 }, { "eff0.EffectBonusCoefficient", 1063792935 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 78 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 63092: 26 fields, fnv 29182bb0
                { 63092, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 56363: 26 fields, fnv 02738c67
                { 56363, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2099200 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 82930: 26 fields, fnv c5010f59
                { 82930, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 84671: 26 fields, fnv a0689de4
                { 84671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (atRead)
            {
                if (k == kTacticsRun)
                {
                    TakeOff(*p, { kManaAdept });
                }
                return;
            }
            switch (k)
            {
                case kSelectStep:
                    p->SetSelectionGuid(target->GetObjectGuid());
                    m_rec.Note("he selects the Camel, as a client does before it casts at it");
                    break;
                case kHalfRun:
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                    break;
                case kEmptyRun:
                case kNoSpecRun:
                case kTacticsRun:
                    p->SetPower(POWER_MANA, 0);
                    break;
                case kSpecOffStep:
                    TakeOff(*p, { kArcaneSpecialization });
                    break;
                case kRatingStep:
                    p->CastSpell(p, kArcaneSpecialization, true);
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                    m_rec.Note("he casts " + U(kArcaneSpecialization) + " at himself, triggered: " + HolderOf(p, kArcaneSpecialization) +
                               "; " + U(uint32(kMasteryRating)) + " mastery rating added by call");
                    NoteAdept(*p, "after the rating");
                    break;
                case kTacticsStep:
                    p->learnSpell(kArcaneTactics, false);
                    m_rec.Note("he learns " + U(kArcaneTactics) + (p->HasSpell(kArcaneTactics) ? " (known, " : " (unknown, ") + "its holder on him: " +
                               HolderOf(p, kArcaneTactics) + ")");
                    break;
                case kFirstBarrage:
                case kSecondBarrage:
                    reads["sp"] = p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ARCANE);
                    m_rec.Note("his arcane spell power " + Num(reads["sp"]) + "; " + U(kManaAdept) + " " + HolderOf(p, kManaAdept));
                    break;
                default:
                    break;
            }
            if (st.steps[k].spell == kArcaneMissiles && IsCast(st.steps[k]))
            {
                reads["mana"] = p->GetPower(POWER_MANA);
                reads["maxMana"] = p->GetMaxPower(POWER_MANA);
                NoteAdept(*p, "right after the channel starts");
            }
            if (IsCast(st.steps[k]) && !st.steps[k].self && target)
            {
                target->SetHealth(target->GetMaxHealth());
                m_rec.Note("the Camel's health set to its maximum by call: " + U(target->GetHealth()));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const uint32 full = RunAmount(kFullRun);
            const uint32 half = RunAmount(kHalfRun);
            const uint32 empty = RunAmount(kEmptyRun);
            const uint32 noSpec = RunAmount(kNoSpecRun);
            const uint32 rating = RunAmount(kRatingRun);
            const uint32 tactics = RunAmount(kTacticsRun);
            const double fullRatio = Ratio(full, empty);
            const double halfRatio = Ratio(half, empty);
            const double ratingRatio = Ratio(rating, empty);
            const double specRatio = Ratio(empty, noSpec);
            const double tacticsRatio = Ratio(tactics, empty);
            const double fireRatio = Ratio(Hit(st, kFireSpec), Hit(st, kFireNoSpec));

            std::string firstBand, secondBand;
            const uint32 firstBarrage = Hit(st, kFirstBarrage);
            const uint32 secondBarrage = Hit(st, kSecondBarrage);
            const bool firstOk = BarrageInBand(firstBarrage, Kept(st, kFirstBarrage, "sp"), 1.0, firstBand);
            const bool secondOk = BarrageInBand(secondBarrage, Kept(st, kSecondBarrage, "sp"), kGlyphBarrage, secondBand);

            const CastPath blast = CastPathOf(kBlastStep);
            char haste[48];
            snprintf(haste, sizeof(haste), "%.6f/%u", st.stagedCastSpeed, blast.castTime);
            char crit[32];
            snprintf(crit, sizeof(crit), "%.0f/%.0f", st.modifiers.size() > 0 ? st.modifiers[0] : -1.0f,
                     st.modifiers.size() > 1 ? st.modifiers[1] : -1.0f);

            const std::string value = "adept=full:" + RatioText(fullRatio) + ",half:" + RatioText(halfRatio) + ",rating:" +
                                      RatioText(ratingRatio) + ",spec=arcane:" + RatioText(specRatio) + ",fire:" + RatioText(fireRatio) +
                                      ",tactics=" + RatioText(tacticsRatio) + ",barrage=" + U(firstBarrage) + "/" + U(secondBarrage) +
                                      ",haste=" + haste + ",crit=" + crit;
            const bool ok = Near(fullRatio, 1.12, kRunSlack) && Near(halfRatio, 1.06, kRunSlack) && Near(ratingRatio, 1.27, kRunSlack) &&
                            Near(specRatio, 1.25, kRunSlack) && Near(fireRatio, 1.0, kFireSlack) && Near(tacticsRatio, 1.03, kRunSlack) &&
                            firstOk && secondOk && std::fabs(st.stagedCastSpeed - 1.0f / 1.03f) < 0.0001f && blast.start == kArcaneBlast &&
                            (blast.castTime == 1941 || blast.castTime == 1942) && st.modifiers.size() == 2 &&
                            std::fabs(st.modifiers[0] - 5.0f) < 0.01f && std::fabs(st.modifiers[1]) < 0.01f;
            const std::string detail = "the runs' first missiles " + U(full) + ", " + U(half) + ", " + U(empty) + ", " + U(noSpec) + ", " +
                                       U(rating) + ", " + U(tactics) + "; the Fireballs " + U(Hit(st, kFireSpec)) + " and " +
                                       U(Hit(st, kFireNoSpec)) + "; Arcane Barrage's bands " + firstBand + " and " + secondBand +
                                       " at spell power " + Num(Kept(st, kFirstBarrage, "sp")) + "; his mana at the runs' starts " +
                                       Num(Kept(st, kFullRun, "mana")) + ", " + Num(Kept(st, kHalfRun, "mana")) + ", " +
                                       Num(Kept(st, kEmptyRun, "mana")) + " of " + Num(Kept(st, kFullRun, "maxMana"));
            return (ok ? "OK(" : "BUG(") + value + "; " + detail + ")";
        }

    private:
        static constexpr uint32 kNetherwindTalent = 9200;
        static constexpr uint32 kMasteryPassive = 86473;
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kMissilesBuff = 79683;
        static constexpr uint32 kArcaneBlast = 30451;
        static constexpr uint32 kFireball = 133;
        static constexpr uint32 kArcaneBarrage = 44425;
        static constexpr uint32 kGlyphOfArcaneBarrage = 63092;
        static constexpr uint32 kGlyphOfArcaneMissilesSlot = 312;
        static constexpr uint32 kArcaneSpecialization = 84671;
        static constexpr uint32 kArcaneTactics = 82930;
        static constexpr int32 kSpellPower = 20000;
        static constexpr int32 kMasteryRating = 1793;
        static constexpr uint32 kBuffMs = 600;
        static constexpr uint32 kReadMs = 400;
        static constexpr size_t kMissiles = 3;
        static constexpr double kRunSlack = 0.01;
        static constexpr double kFireSlack = 0.02;
        static constexpr int64 kBarrageLow = 1192;
        static constexpr int64 kBarrageHigh = 1456;
        static constexpr double kBarrageCoefficient = 0.907;
        static constexpr double kDoneMods = 1.25 * 1.03;
        static constexpr double kGlyphBarrage = 1.04;
        static constexpr uint32 kSelectStep = 0;
        static constexpr uint32 kFullRun = 1;
        static constexpr uint32 kHalfRun = 3;
        static constexpr uint32 kEmptyRun = 5;
        static constexpr uint32 kFireSpec = 6;
        static constexpr uint32 kSpecOffStep = 7;
        static constexpr uint32 kNoSpecRun = 8;
        static constexpr uint32 kFireNoSpec = 9;
        static constexpr uint32 kRatingStep = 10;
        static constexpr uint32 kRatingRun = 11;
        static constexpr uint32 kTacticsStep = 12;
        static constexpr uint32 kTacticsRun = 13;
        static constexpr uint32 kFirstBarrage = 14;
        static constexpr uint32 kSecondBarrage = 16;
        static constexpr uint32 kBlastStep = 17;
        static constexpr size_t kSteps = 18;

        /// Notes his mastery and Mana Adept's amount.
        void NoteAdept(Player& p, char const* when)
        {
            Aura const* adept = p.Auras().GetAura(kManaAdept, EFFECT_INDEX_0);
            char buf[192];
            snprintf(buf, sizeof(buf), "%s: mastery %.4f, %u's effect 0 %d, mana %u of %u, cast-speed field %.6f", when,
                     p.GetFloatValue(PLAYER_MASTERY), kManaAdept, adept ? adept->GetModifier()->m_amount : 0, p.GetPower(POWER_MANA),
                     p.GetMaxPower(POWER_MANA), p.GetFloatValue(UNIT_MOD_CAST_SPEED));
            m_rec.Note(buf);
        }

        /// The first missile of step k's run, when the run dealt kMissiles missiles and none crit; 0 otherwise.
        uint32 RunAmount(uint32 k) const
        {
            const std::vector<std::string> hits = HitAmounts(k, kMissile);
            if (hits.size() != kMissiles)
            {
                return 0;
            }
            for (std::string const& hit : hits)
            {
                if (hit.empty() || hit.find('c') != std::string::npos)
                {
                    return 0;
                }
            }
            return uint32(std::stoul(hits[0]));
        }

        /// Whether `amount` lies in Arcane Barrage's band at spell power `sp`, times `glyph`; `band` gets the band.
        static bool BarrageInBand(uint32 amount, int64 sp, double glyph, std::string& band)
        {
            if (sp < 0)
            {
                band = "?";
                return false;
            }
            const int64 bonus = int64(double(sp) * kBarrageCoefficient);
            const uint32 low = uint32(double(kBarrageLow + bonus) * kDoneMods * glyph);
            const uint32 high = uint32(double(kBarrageHigh + bonus) * kDoneMods * glyph);
            band = U(low) + ".." + U(high);
            return amount && InBand(amount, low, high);
        }
    };

    void RegisterMageManaAdeptScenarios(Runner& r)
    {
        r.Register(new MageArcanePassives());
    }
}
