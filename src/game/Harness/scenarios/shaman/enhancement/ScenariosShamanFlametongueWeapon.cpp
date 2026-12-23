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
#include "data/world/ObjectMgr.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFlametongueWeapon.cpp
 * @brief Flametongue Weapon's hits (1640): the fire damage of each hit of the imbued weapon, for an Enhancement shaman
 * (his attack power) and for another (his spell power).
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Flametongue Weapon (8024: the enchantment at effect 0, the damage of a hit at effect 1), its
        /// equip spell (10400: the proc holder), Flametongue Attack (10444: the school damage a hit casts) and Glyph of
        /// Flametongue Weapon (55451), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FlametonguePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8024: 49 fields, fnv 16c92a72
                { 8024, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 10400: 72 fields, fnv 808ec768
                { 10400, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 326 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1100480512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 10444: 26 fields, fnv 3284c579
                { 10444, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 55451: 49 fields, fnv a1969d4a
                { 55451, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1640 `shaman-flametongue-weapon`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) with the
         * one-hand mace of his start outfit in his main hand (Worn Mace, 36, speed 1.9: read at the first step) and 2000
         * attack power put on him as an item's attack power stat adds it, and a Camel 10 yards ahead whose armor is taken
         * to 0 by call. Flametongue Weapon (8024) is cast at the weapon (a triggered cast with the item as its target); the
         * weapon holds enchantment 5 and he holds its equip spell 10400. Then he swings at the Camel ten times as an
         * Enhancement shaman (Enhanced Elements, 77223, the melee tree's mastery, taught: the tree he is of), and ten
         * times with that spell taken off him (any other tree); each swing is one step, so each hit's cast is read in its
         * own step's windows.
         *
         * `flametongue`: `flametongue=enh:casts=<n>,hits=<n>,exact=<n>,crits=<n>,power=<his attack power>;other:casts=
         * <n>,hits=<n>,exact=<n>,crits=<n>,power=<his fire spell power>,weapon=<its speed in ms>,done=<the percent of
         * 10400 effect 1>`. A swing may miss, dodge or parry, and a hit's cast may miss or be resisted, so the counts of
         * casts and hits are printed and not judged beyond one of each per tree. OK when the weapon holds enchantment 5,
         * he holds 10400 with its done percent 5, he held Enhanced Elements through the first ten swings and not through
         * the last ten, and every landed 10444 hit that did not crit dealt (its damage and what was absorbed and resisted)
         * the hit of the client's rule and the done percent: 7644 (8024 effect 1, 7.61 x the level's scaling 1004.4879) x
         * the weapon's speed / 100, plus 0.1253 x speed / 4 x his power (his attack power for Enhancement, his fire spell
         * power for the other tree), rounded down, then x 1.05 (the done percent of 10400 effect 1, taken as the engine
         * does: the amount first, then the percent), to within 2. The want is refused when its power term is under 8
         * above the bare base (the staging could not tell the two apart). The master's proc casts the absent spell 8026,
         * so it records no 10444: BUG at `casts=0,hits=0` (the same for both trees).
         */
        class ShamanFlametongueWeapon : public ShamanProofScenario
        {
        public:
            ShamanFlametongueWeapon() : ShamanProofScenario("shaman-flametongue-weapon", 1640, "flametongue") {}

        protected:
            std::vector<uint32> Spells() const override { return { kEnhancedElements }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kImbueMs));
                for (uint32 i = 0; i < kSteps - 1; ++i)
                {
                    steps.push_back(Wait(kSwingMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), FlametonguePrints().begin(), FlametonguePrints().end());
                return prints;
            }

            /// 2000 attack power as an item's stat adds it (Scenario::StagePlayer's calls), so that the attack power term
            /// shows against the base.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAttackPower), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kAttackPower), true);
                m_rec.Note("his attack power " + std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))) + " with " +
                           std::to_string(kAttackPower) + " added; his fire spell power " +
                           std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)));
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
                Item* weapon = p->GetWeaponForAttack(BASE_ATTACK, true, true);
                if (k == kImbueStep)
                {
                    camel->SetArmor(0);
                    weapon = MainHandWeapon(*p);
                    reads["weapon"] = weapon ? 1 : 0;
                    reads["delay"] = weapon ? int64(weapon->GetProto()->Delay) : 0;
                    reads["cast"] = Imbue(*p, weapon, kFlametongueWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(weapon);
                    reads["holds"] = Holds(p, kFlametonguePassive);
                    reads["pct"] = AmountOf(p, kFlametonguePassive, EFFECT_INDEX_1);
                    m_rec.Note("his main-hand weapon " + std::string(weapon ? U(weapon->GetEntry()) + ", speed " + U(weapon->GetProto()->Delay) + " ms"
                                                                            : std::string("none")) +
                               "; the Camel's armor " + U(camel->GetArmor()) + "; Flametongue Weapon cast at it: enchantment " +
                               std::to_string(reads["enchant"]) + ", he " + (reads["holds"] ? "holds " : "does not hold ") +
                               U(kFlametonguePassive) + " (done percent " + std::to_string(reads["pct"]) + ")");
                    return;
                }
                if (k == kSwitchStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kEnhancedElements);
                    reads["melee"] = Holds(p, kEnhancedElements);
                    m_rec.Note(std::string("Enhanced Elements taken off him: he ") + (reads["melee"] ? "still holds it" : "does not hold it"));
                    return;
                }
                reads["melee"] = Holds(p, kEnhancedElements);
                reads["delay"] = weapon ? int64(weapon->GetProto()->Delay) : 0;
                reads["enchant"] = TemporaryEnchantOf(weapon);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
                reads["pct"] = AmountOf(p, kFlametonguePassive, EFFECT_INDEX_1);
                p->Combat().AttackerStateUpdate(camel);
                m_rec.Note(std::string("he swings; ") + (reads["melee"] ? "Enhanced Elements held" : "no Enhanced Elements") + ", attack power " +
                           std::to_string(reads["ap"]) + ", fire spell power " + std::to_string(reads["sp"]) + ", weapon speed " +
                           std::to_string(reads["delay"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const delay = Kept(st, kImbueStep, "delay");
                int64 const percent = Kept(st, kImbueStep, "pct");
                bool staged = Kept(st, kImbueStep, "weapon") == 1 && delay > 0 && Kept(st, kImbueStep, "cast") == 1 &&
                              Kept(st, kImbueStep, "enchant") == kFlametongueEnchantment && Kept(st, kImbueStep, "holds") == 1 &&
                              percent == kDonePercent && Kept(st, kSwitchStep, "melee") == 0;
                std::string text;
                bool ok = staged;
                bool tooSmall = false;
                char const* const trees[] = { "enh", "other" };
                for (uint32 tree = 0; tree < 2; ++tree)
                {
                    uint32 const first = tree ? kSwitchStep + 1 : kImbueStep + 1;
                    uint32 casts = 0, hits = 0, exact = 0, crits = 0;
                    int64 power = 0;
                    for (uint32 k = first; k < first + kSwingsPerTree; ++k)
                    {
                        bool const melee = Kept(st, k, "melee") == 1;
                        staged = staged && melee == (tree == 0) && Kept(st, k, "delay") == delay && Kept(st, k, "enchant") == kFlametongueEnchantment;
                        power = melee ? Kept(st, k, "ap") : Kept(st, k, "sp");
                        casts += CountOf(st.seen[k].triggered, kFlametongueAttack);
                        int64 const want = Want(delay, power, percent);
                        tooSmall = tooSmall || want - Want(delay, 0, percent) < kMinTerm;
                        std::vector<HitLog> const logs = HitLogsOf(k, kFlametongueAttack);
                        for (size_t i = 0; i < logs.size(); ++i)
                        {
                            if (logs[i].crit)
                            {
                                ++crits;
                                continue;
                            }
                            ++hits;
                            int64 const total = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                            exact += std::llabs(total - want) <= kTolerance ? 1 : 0;
                        }
                    }
                    text += std::string(tree ? ";" : "") + trees[tree] + ":casts=" + U(casts) + ",hits=" + U(hits) + ",exact=" + U(exact) +
                            ",crits=" + U(crits) + ",power=" + std::to_string(power);
                    ok = ok && casts >= 1 && hits >= 1 && exact == hits;
                }
                ok = ok && staged && !tooSmall;
                std::string const value = "flametongue=" + text + ",weapon=" + std::to_string(delay) + ",done=" + std::to_string(percent);
                std::string const detail =
                    std::string("each landed hit of Flametongue Attack (") + U(kFlametongueAttack) + ") deals 7644 x the weapon's speed / 100 plus 0.1253 x speed / 4 "
                    "x his power (attack power for Enhancement, fire spell power otherwise), then the 5 percent of the imbue's aura; the master "
                    "casts the absent 8026 and records no hit" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapon, the imbue, or Enhanced Elements through the trees)")) +
                    (tooSmall ? std::string("; the power term was too slight to tell from the base") : std::string());
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The hit of the client's rule for a weapon of speed `delayMs`, with `power` and the imbue's done `percent`.
            static int64 Want(int64 delayMs, int64 power, int64 percent)
            {
                double const speed = double(delayMs) / 1000.0;
                double const hit = double(kScaledBase) * speed / 100.0 + kPowerCoefficient * (speed / 4.0) * double(power);
                return int64(hit) * (100 + percent) / 100;
            }

            static constexpr uint32 kFlametongueWeapon = 8024;
            static constexpr uint32 kFlametonguePassive = 10400;
            static constexpr uint32 kFlametongueAttack = 10444;
            static constexpr uint32 kEnhancedElements = 77223;     ///< the melee tree's mastery passive: held only by an Enhancement shaman
            static constexpr int64 kFlametongueEnchantment = 5;    ///< 8024 effect 0's enchantment
            static constexpr int64 kDonePercent = 5;               ///< 10400 effect 1
            static constexpr int64 kScaledBase = 7644;             ///< 8024 effect 1: 7.61 x 1004.4879 at level 85, rounded down
            static constexpr double kPowerCoefficient = 0.1253;    ///< ruling 4: the 4.3.3 model's fit
            static constexpr int32 kAttackPower = 2000;
            static constexpr int64 kTolerance = 2;
            static constexpr int64 kMinTerm = 8;
            static constexpr uint32 kSwingsPerTree = 10;
            static constexpr uint32 kImbueMs = 1000;
            static constexpr uint32 kSwingMs = 700;
            static constexpr uint32 kImbueStep = 0;
            static constexpr uint32 kSwitchStep = 1 + kSwingsPerTree;
            static constexpr uint32 kSteps = 2 + 2 * kSwingsPerTree;
        };

        /**
         * S1716 `shaman-flametongue-stack`: a level 85 dwarf shaman at 3000 spell power with no talent tree, Enhanced Elements
         * (77223, the melee tree's mastery) learnt by call as 1640 learns it, the Glyph of Flametongue Weapon (55451) put on
         * him by call, a Worn Mace in his main hand and a second mace in his off hand (OffHandWeapon). Flametongue Weapon
         * (8024) is cast at each weapon in turn (a triggered cast with the weapon as its target), and each imbue puts the
         * equip spell 10400 on him: two holders of his, one for each weapon. Steps (waits whose acts are named):
         *  1. at 0.3 s: the weapons staged, the holders read (none);
         *  2. Flametongue Weapon on the main hand: the holders read (one);
         *  3. Flametongue Weapon on the off hand: the two holders read, the effects of each and the amounts of effects 1 and 2;
         *  4. Flametongue Weapon on the main hand again (a refresh: the engine takes the weapon's holder off and adds a new
         *     one) while the off hand's holder stands: the main hand's new holder read;
         *  5. the main hand's imbue taken off (the enchantment applied off and cleared, as the engine takes an imbue off): the
         *     holder that is left read.
         * Each holder is named by its weapon (the holder's cast item), not by its place among his holders.
         *
         * `flametongueStack`: `flametongueStack=first=<effects>,second=<effects>,refresh=<effects>,crit=<the amounts of effect
         * 2>,done=<the amounts of effect 1>,after=<effects>`, each list the holder's effect indexes joined by `+` (`first` the
         * main hand's, `second` the off hand's, `refresh` the main hand's after its refresh), `crit` and `done` the sums over
         * his 10400 holders at step 3 (effect 2 is 0 + the glyph's 2, effect 1 the damage percent, 5) and `after` the effects
         * of the off hand's holder left when the main hand's imbue is taken off. OK at `first=0+1+2,second=0,refresh=0+1+2,
         * crit=2,done=5,after=0`: the second imbue adds its weapon's hits alone (effect 0) and the damage percent and the glyph
         * crit are counted once (the retail 4.3.4 sniff, build 15595, 2012-05-28, shows the second holder with effect 0 alone);
         * a refreshed weapon beside a holder of effect 0 alone takes all three again; the second holder keeps effect 0 alone
         * when the first goes, until re-imbued (the engine keeps the holder as it was). The master holds every effect twice:
         * BUG at `first=0+1+2,second=0+1+2,refresh=0+1+2,crit=4,done=10,after=0+1+2`.
         */
        class ShamanFlametongueStack : public EnhancementProofScenario
        {
        public:
            ShamanFlametongueStack() : EnhancementProofScenario("shaman-flametongue-stack", 1716, "flametongueStack") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
            std::vector<uint32> Spells() const override { return { kEnhancedElements }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), FlametonguePrints().begin(), FlametonguePrints().end());
                return prints;
            }

            /// The glyph put on him by call, as the glyph's holder is (it is a spell modifier of the imbue's equip spell).
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                PutAura(&p, kGlyph, &p);
                m_rec.Note(std::string("the Glyph of Flametongue Weapon (") + U(kGlyph) + ") put on him by call: " + (Holds(&p, kGlyph) ? "held" : "not held"));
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
                if (k == kStageStep)
                {
                    Item* main = MainHandWeapon(*p);
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["main"] = main ? 1 : 0;
                    reads["off"] = off ? 1 : 0;
                    m_main = main ? main->GetObjectGuid() : ObjectGuid();
                    m_off = off ? off->GetObjectGuid() : ObjectGuid();
                    m_rec.Note(std::string("his main hand: ") + (main ? "a weapon" : "none") + "; his off hand: " + (off ? "a weapon" : "none"));
                }
                else if (k == kMainStep)
                {
                    reads["cast"] = Imbue(*p, WeaponOf(*p, m_main), kFlametongueWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(WeaponOf(*p, m_main));
                }
                else if (k == kOffStep)
                {
                    reads["cast"] = Imbue(*p, WeaponOf(*p, m_off), kFlametongueWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(WeaponOf(*p, m_off));
                    m_rec.Note("his Fire damage done multiplier of the damage-percent auras: " +
                               std::to_string(p->Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_FIRE)) +
                               " (Enhanced Elements' mastery share beside the holders' effect 1)");
                }
                else if (k == kRefreshStep)
                {
                    reads["cast"] = Imbue(*p, WeaponOf(*p, m_main), kFlametongueWeapon) ? 1 : 0;
                    reads["enchant"] = TemporaryEnchantOf(WeaponOf(*p, m_main));
                }
                else
                {
                    if (Item* main = WeaponOf(*p, m_main))
                    {
                        p->ApplyEnchantment(main, TEMP_ENCHANTMENT_SLOT, false, false);
                        main->ClearEnchantment(TEMP_ENCHANTMENT_SLOT);
                        reads["enchant"] = TemporaryEnchantOf(main);
                    }
                }
                ReadHolders(reads, *p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "main") == 1 && Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "holders") == 0 &&
                                    Kept(st, kMainStep, "cast") == 1 && Kept(st, kMainStep, "enchant") == kFlametongueEnchantment &&
                                    Kept(st, kMainStep, "holders") == 1 && Kept(st, kOffStep, "cast") == 1 &&
                                    Kept(st, kOffStep, "enchant") == kFlametongueEnchantment && Kept(st, kOffStep, "holders") == 2 &&
                                    Kept(st, kRefreshStep, "cast") == 1 && Kept(st, kRefreshStep, "enchant") == kFlametongueEnchantment &&
                                    Kept(st, kRefreshStep, "holders") == 2 &&
                                    Kept(st, kRemoveStep, "enchant") == 0 && Kept(st, kRemoveStep, "holders") == 1;
                int64 const crit = Kept(st, kOffStep, "h0.a2") + Kept(st, kOffStep, "h1.a2");
                int64 const done = Kept(st, kOffStep, "h0.a1") + Kept(st, kOffStep, "h1.a1");
                std::string const first = Effects(Kept(st, kOffStep, "main.mask"));
                std::string const second = Effects(Kept(st, kOffStep, "off.mask"));
                std::string const refresh = Effects(Kept(st, kRefreshStep, "main.mask"));
                std::string const after = Effects(Kept(st, kRemoveStep, "off.mask"));
                bool const ok = staged && first == "0+1+2" && second == "0" && refresh == "0+1+2" && crit == kGlyphCrit &&
                                done == kDonePercent && after == "0";
                std::string const value = "flametongueStack=first=" + first + ",second=" + second + ",refresh=" + refresh + ",crit=" +
                                          std::to_string(crit) + ",done=" + std::to_string(done) + ",after=" + after;
                std::string const detail =
                    "a second Flametongue Weapon imbue (equip spell " + U(kFlametonguePassive) + ") adds its weapon's hits alone, effect 0: the damage percent (effect 1: " +
                    std::to_string(kDonePercent) + ") and the crit (effect 2, with the glyph's " + std::to_string(kGlyphCrit) + ") are counted once, as the sniff shows, "
                    "and a refreshed weapon beside the holder of effect 0 alone takes all three; the master holds all three effects of both holders" +
                    (staged ? std::string() : std::string("; the staging did not hold (the weapons, the imbues or the holders)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The effect indexes a mask holds, joined by `+`; `none` for 0 and for a mask never read (-1).
            static std::string Effects(int64 mask)
            {
                if (mask < 0)
                {
                    return "none";
                }
                std::string out;
                for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
                {
                    if (mask & (int64(1) << e))
                    {
                        out += (out.empty() ? "" : "+") + U(e);
                    }
                }
                return out.empty() ? std::string("none") : out;
            }

            /// The weapon of his with the guid `guid`; NULL when he holds none.
            static Item* WeaponOf(Player& p, ObjectGuid const& guid)
            {
                for (WeaponAttackType attack : { BASE_ATTACK, OFF_ATTACK })
                {
                    Item* weapon = p.GetWeaponForAttack(attack, true, true);
                    if (weapon && weapon->GetObjectGuid() == guid)
                    {
                        return weapon;
                    }
                }
                return NULL;
            }

            /// His holders of 10400, in the order the holder map keeps them: how many, and for each the effects it holds (as a
            /// mask) and the amounts of its effects 1 and 2; the mask of each is kept by its weapon too (`main.mask`,
            /// `off.mask`: the holder's cast item against the two weapons' guids).
            void ReadHolders(std::map<std::string, int64>& reads, Player& p)
            {
                UnitAuras::SpellAuraHolderBounds bounds = p.Auras().GetSpellAuraHolderBounds(kFlametonguePassive);
                int64 count = 0;
                std::string text;
                for (UnitAuras::SpellAuraHolderMap::iterator i = bounds.first; i != bounds.second && count < 2; ++i, ++count)
                {
                    SpellAuraHolder* holder = i->second;
                    int64 mask = 0;
                    for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
                    {
                        mask |= holder->GetAuraByEffectIndex(SpellEffectIndex(e)) ? int64(1) << e : 0;
                    }
                    Aura const* one = holder->GetAuraByEffectIndex(EFFECT_INDEX_1);
                    Aura const* two = holder->GetAuraByEffectIndex(EFFECT_INDEX_2);
                    std::string const key = "h" + std::to_string(count);
                    reads[key + ".mask"] = mask;
                    if (holder->GetCastItemGuid() == m_main)
                    {
                        reads["main.mask"] = mask;
                    }
                    else if (holder->GetCastItemGuid() == m_off)
                    {
                        reads["off.mask"] = mask;
                    }
                    reads[key + ".a1"] = one ? int64(one->GetModifier()->m_amount) : 0;
                    reads[key + ".a2"] = two ? int64(two->GetModifier()->m_amount) : 0;
                    text += (count ? "; " : "") + std::string("holder ") + std::to_string(count + 1) + " effects " + Effects(mask) + ", effect 1 " +
                            std::to_string(reads[key + ".a1"]) + ", effect 2 " + std::to_string(reads[key + ".a2"]);
                }
                reads["holders"] = count;
                m_rec.Note("his holders of " + U(kFlametonguePassive) + ": " + std::to_string(count) + (count ? " (" + text + ")" : std::string()));
            }

            static constexpr uint32 kFlametongueWeapon = 8024;
            static constexpr uint32 kFlametonguePassive = 10400;
            static constexpr uint32 kEnhancedElements = 77223;
            static constexpr uint32 kGlyph = 55451;                    ///< +2 to effect 2 of 10400 (the crit), op 23 on its effect index 2
            static constexpr int64 kFlametongueEnchantment = 5;
            static constexpr int64 kDonePercent = 5;                   ///< 10400 effect 1
            static constexpr int64 kGlyphCrit = 2;                     ///< 10400 effect 2's 0 plus the glyph's 2
            static constexpr uint32 kStepMs = 800;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kMainStep = 1;
            static constexpr uint32 kOffStep = 2;
            static constexpr uint32 kRefreshStep = 3;
            static constexpr uint32 kRemoveStep = 4;
            static constexpr size_t kSteps = 5;

            ObjectGuid m_main;
            ObjectGuid m_off;
        };
    }

    void RegisterShamanFlametongueWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanFlametongueWeapon());
        r.Register(new ShamanFlametongueStack());
    }
}
