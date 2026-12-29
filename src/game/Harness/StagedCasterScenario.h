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

#ifndef MANGOS_HARNESS_STAGEDCASTERSCENARIO_H
#define MANGOS_HARNESS_STAGEDCASTERSCENARIO_H

#include "SpellScenario.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file StagedCasterScenario.h
 * @brief StagedCasterScenario, the base of every scenario that stages a caster of a class against a target and runs
 * steps at it. The mage's scenarios derive from it through MageProcScenario (below); a class's scenario
 * file, Harness/Scenarios<Class><Topic>.cpp, derives from it with the class it stages.
 */

namespace Harness
{
    /**
     * What every scenario derived from this class shares, directly or through a base of its own: a human of the class
     * the scenario names (`classId`; the mage scenarios' MageProcScenario names CLASS_MAGE) staged to level 85 with the
     * scenario's talents, glyphs, spell power, ratings and spells (Scenario::StagePlayer), then whatever the scenario
     * does to him once staged
     * (AfterStage), then the pet the scenario names (PetEntry), with its own AI when the scenario keeps it
     * (PetRunsAI) and the spells a summoned pet learns for its level when the scenario asks (PetLearnsSpells), and a
     * Camel (50249, or the creature TargetEntry names) staged to level TargetLevel() (85 unless the scenario sets its
     * own) ten yards in front of him (Scenario::SpawnTarget), as 950 stages them; then the scenario's steps, in order:
     *  - a cast: for a scenario that names an aura for its caster (CasterAura: one its spell asks for on its caster, or
     *    a hit aura), that aura put on him when he does not hold it, by a triggered self-cast or, when CasterAuraPut()
     *    is set, without a cast; his mana set to its maximum by call; for a step that must crit, Increased Critical
     *    Spell (23434, a spell crit chance aura) put on him at kCritAuraPoints by a triggered self-cast, and for one
     *    that must not, taken off him by call, or put on him at NonCritAuraPoints() when the scenario names such points
     *    (a holder of 23434 at other points is taken off first); then the spell cast at the Camel through the
     *    CAST_SPELL handler's calls. One every CastEveryMs() (kCastEveryMs unless the scenario sets its own), read
     *    CastReadMs() after (kCastReadMs unless the scenario sets its own). An aura cast is the same cast of a spell
     *    that applies an aura and sends no damage log of its own.
     *    A moving cast (MovingCast) is made with his client's movement word at MOVEFLAG_FORWARD from just before the
     *    cast to its read, where the word he had is put back; a cast that clears its cooldown first takes the spell's
     *    cooldown off him by call (UnitCasting::RemoveSpellCooldown), since the stepped clock never runs out a cooldown
     *    that ends on time(NULL); a cast the Camel strikes (CastStruckAt) has the Camel's swing at him the step's
     *    `swingAtMs` after the cast starts, inside the cast's windows, his health set as for a swing first. A cast
     *    without the caster aura (`noCasterAura`) takes the scenario's caster aura off him by call instead of putting it
     *    on; a cast as the client (`asClient`) is sent as the client's CMSG_CAST_SPELL to the CAST_SPELL handler itself
     *    (CastAsClient), so the spell the server casts is the one the handler chooses, and the record reads the step's
     *    cast from the packets that carry its cast count;
     *  - a pet cast (PetCast): the step's spell cast by the pet the scenario named;
     *  - a self aura: the step's spell cast by him at himself, triggered, with nothing put on him first;
     *  - a swing: his health set by call to the step's thousandths of his maximum when it names them (at least 1), else
     *    to SwingHealth() (his maximum unless the scenario names one), then the Camel's melee swing at him
     *    (UnitCombat::AttackerStateUpdate). One every kSwingEveryMs, read kSwingReadMs after;
     *  - a blow: his health set as for a swing, then the Camel strikes him for the step's amount of the step's school
     *    through the calls the `.damage <amount> <school>` command makes (his CalculateDamageAbsorbAndResist, then,
     *    when anything is left, the Camel's DealDamageMods, DealDamage and SendAttackStateUpdate); his health is noted
     *    right after it. Read kSwingReadMs after; a blow that killed him has him resurrected at full health there, so
     *    the steps after it run;
     *  - his health set to its maximum by call, read kSwingReadMs after;
     *  - a kill: he deals the Camel its health as plain damage (UnitCombat::DealDamage, no spell), read kSwingReadMs
     *    after; a killing cast (KillingCast) is a cast whose hit kills the Camel, its health set below the hit by an
     *    earlier step, and the achievement plan counts that kill as it counts a kill step's;
     *  - a removal: the holder of the step's spell taken off the Camel, by dispel
     *    (UnitAuras::RemoveAuraHolderDueToSpellByDispel, one stack) or by the plain call (UnitAuras::RemoveAurasDueToSpell),
     *    read kSwingReadMs after;
     *  - a Camel health step (TargetHealth): the Camel's health set by call to the step's percent of its maximum, read
     *    kSwingReadMs after;
     *  - a wait: nothing done, read kSwingReadMs after, or at the time WaitRead names;
     *  - a cancel: the holder of the step's spell on him removed through RemoveAurasDueToSpellByCancel, as the client's
     *    right-click does, read kSwingReadMs after.
     * A step that names its own time to the next step takes it instead. A step is not run when a holder on either
     * unit that a proc can reach is not one the guard fingerprinted. Each step's rolls are drawn in map updates under
     * the map hook's RNG::Seed(TickSeed(base, order, elapsed)), so every run draws the same ones. Right after a step
     * acts and at its read, the scenario's own reads (ReadOwn) note what it keeps of the step in Seen::reads. At the
     * stage read, ReadModifiers notes each spell modifier read the scenario lists (Modifiers) and keeps its value.
     *
     * A scenario with several Camels (TargetCount) spawns them in a line across his front ten yards ahead,
     * kTargetSpacing apart, the first of them the recorder's `target`, and each step names its Camel. Around a cast it
     * marks his holders of the cast's spell on the other Camels in use and reads after the cast which of them the cast
     * removed, and with which remove mode; each read notes the watched holder on every Camel; the `steps` category
     * writes an aura cast's Camel after `@`. A scenario may spawn more Camels at offsets of its own from the first
     * (ExtraTargets), after those.
     *
     * Categories: `template`; `staged` the level, the free talent points against the level's, the primary tree, each
     * talent's rank spell known, the glyph slots, and for a scenario that stages glyphs or ratings each glyph's aura
     * and the two ratings with the haste and mastery they give; its text also names his cast-speed and cast-haste
     * fields; `steps` each step as the record reads it (a cast's spell, `>` and the spell the server cast when a cast
     * as the client cast another, `c` added when its damage log is a crit,
     * `miss` when SPELL_GO lists the Camel as missed, `none` when no damage log came; an aura cast's spell, `miss`
     * added as for a cast; a swing's `hit` when his health fell, else `swing`; a blow's `blow`; a health step's
     * `full`; a Camel health step's `health` and its percent; a kill's `kill`; a removal's `dispel` or `remove`), a
     * BUG when a step was refused or not read, a cast's crit flag is not the step's or an aura cast missed, but not
     * for a cast whose refusal the step wants (`refusal`), which the scenario's own category judges, nor for the crit
     * flag of a cast that may crit or not (`critAllowed`), which it judges too;
     * `triggered` the spells of the SPELL_GO packets in each step's windows other than the step's own, the crit
     * aura's and the caster aura's, which are what his procs and the auras cast; the scenario's own category;
     * `noPersistence`; `digest`.
     */
    class StagedCasterScenario : public SpellScenario
    {
    public:
        /// `classId` is the class of the human the scenario stages (MageProcScenario's is CLASS_MAGE).
        StagedCasterScenario(char const* name, int order, char const* ownCategory, uint8 classId)
            : SpellScenario(name, order, { "template", "staged", "steps", "triggered", ownCategory, "noPersistence",
                                           "digest" }),
              m_classId(classId) {}

        void Prepare() override;

    protected:
        static constexpr uint32 kCamel = 50249;
        static constexpr uint32 kCritAura = 23434;
        static constexpr int32 kCritAuraPoints = 100;
        static constexpr uint32 kCastEveryMs = 4100;
        static constexpr uint32 kCastReadMs = 3600;
        static constexpr uint32 kSwingEveryMs = 600;
        static constexpr uint32 kSwingReadMs = 300;
        static constexpr float kTargetSpacing = 15.0f;
        static constexpr float kPetOffset = 4.0f;

        /// One step of a scenario: the Camel's swing at the mage, the mage's cast of `spell` at the Camel or at himself,
        /// the use of an item of his that casts `spell`, the removal of `spell`'s holder from the Camel, the Camel's blow
        /// of `amount` damage of `school` at the mage, the mage's health set to its maximum, the Camel's health set, the
        /// mage's kill of the Camel, a wait that only marks a moment for its reads, or the cancel of `spell`'s holder on
        /// the mage.
        struct Step
        {
            bool swing = false;
            uint32 spell = 0;
            bool crit = false;                  ///< a cast that must crit; one that must not when false
            bool critAllowed = false;           ///< a cast that may crit or not: the steps check leaves its crit to the own category
            bool aura = false;                  ///< a cast whose spell applies an aura and sends no damage log of its own
            bool remove = false;                ///< the removal of `spell`'s holder from the Camel
            AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT;   ///< a removal's mode: AURA_REMOVE_BY_DISPEL, or the plain call's
            uint32 everyMs = 0;                 ///< the time to the next step; 0 for the step kind's own
            uint32 target = 0;                  ///< the Camel the step acts on, by its index in St::targets
            bool blow = false;                  ///< the Camel's blow at the mage
            bool fullHealth = false;            ///< the mage's health set to its maximum
            uint32 amount = 0;                  ///< a blow's damage
            SpellSchoolMask school = SPELL_SCHOOL_MASK_NONE;    ///< a blow's school
            bool self = false;                  ///< an aura cast by him at himself, triggered, with nothing put on him first
            bool moving = false;                ///< a cast made with his client's movement word at MOVEFLAG_FORWARD
            bool clearCooldown = false;         ///< a cast whose spell's cooldown is taken off him by call first
            bool refusal = false;               ///< a cast whose refusal (an aura cast's miss) the step wants: the own category judges it
            uint32 swingAtMs = 0;               ///< a cast the Camel's swing strikes this long after it starts; 0 for none
            uint32 healthPct = 0;               ///< the Camel's health set to this percent of its maximum; 0 for no such step
            uint32 healthPermille = 0;          ///< a swing's: his health set to this many thousandths of his maximum
                                                ///< first, at least 1; 0 for SwingHealth()'s
            bool kill = false;                  ///< the mage deals the Camel its health as plain damage
            bool killing = false;               ///< a cast whose hit kills the Camel: the plan counts the kill
            bool wait = false;                  ///< nothing done: the step only marks a moment for its reads
            uint32 readMs = 0;                  ///< a wait's time to its read; 0 for kSwingReadMs
            bool selfRemoval = false;           ///< the holder of `spell` on the mage cancelled as the client's right-click does
            bool noCasterAura = false;          ///< a cast that takes the scenario's caster aura off him instead of putting it on
            bool asClient = false;              ///< a cast sent as the client's CMSG_CAST_SPELL to the cast handler (CastAsClient)
            bool petCast = false;               ///< a cast by his pet at the Camel; its own category judges it
            uint32 item = 0;                    ///< an aura cast at himself as the use of his item of this entry (UseItemAsClient)
        };
        /// The aura of `spell` put on `unit` as the GM aura command puts it: a holder and one aura per aura effect,
        /// with no cast, ready to proc once the unit holds it. `caster` is the holder's caster; `unit` itself when NULL.
        static void PutAura(Unit* unit, uint32 spell, Unit* caster = NULL);
        /// The aura of `spell` put on `unit` as PutAura puts it, for `durationMs`, and ready as a cast leaves it, so
        /// that its procs run.
        static void PutReadyAura(Unit* unit, uint32 spell, int32 durationMs, Unit* caster = NULL);
        static Step Cast(uint32 spell, bool crit);
        static Step Swing();
        /// A swing at him with his health set to `healthPermille` thousandths of his maximum first, `everyMs` before
        /// the next step.
        static Step SwingAt(uint32 healthPermille, uint32 everyMs);
        /// A cast of `spell` by his pet at the Camel, `everyMs` before the next step.
        static Step PetCast(uint32 spell, uint32 everyMs);
        static Step AuraCast(uint32 spell, uint32 everyMs);
        /// An aura cast at the Camel of index `camel`.
        static Step AuraCastAt(uint32 spell, uint32 camel, uint32 everyMs);
        static Step Removal(uint32 spell, AuraRemoveMode mode, uint32 everyMs);
        static Step Blow(uint32 amount, SpellSchoolMask school, uint32 everyMs);
        static Step FullHealth(uint32 everyMs);
        /// A cast that must not crit, made while his client's movement word says he moves forward.
        static Step MovingCast(uint32 spell);
        /// A cast that must not crit, struck by the Camel's swing at him `swingAtMs` after it starts.
        static Step CastStruckAt(uint32 spell, uint32 swingAtMs);
        /// An aura cast by him at himself; `everyMs` the time to the next step, 0 for a cast step's own.
        static Step SelfAura(uint32 spell, uint32 everyMs = 0);
        /// The use of his item `item`, whose use casts `spell`, an aura, at himself, as his client asks it; the scenario
        /// gives him the item before the step (GiveItem). `everyMs` the time to the next step, 0 for a cast step's own.
        static Step ItemUseStep(uint32 item, uint32 spell, uint32 everyMs = 0);
        /// The Camel's health set to `pct` percent of its maximum.
        static Step TargetHealth(uint32 pct, uint32 everyMs);
        /// Nothing done; the step's reads mark a moment, `everyMs` before the next step.
        static Step Wait(uint32 everyMs);
        /// A wait read `readMs` after it starts, before the next step: for a scenario whose own reads make a cast with
        /// a cast time at the step's start and read what the finished cast left.
        static Step WaitRead(uint32 everyMs, uint32 readMs);
        /// The holder of `spell` on the mage cancelled through UnitAuras::RemoveAurasDueToSpellByCancel.
        static Step SelfRemoval(uint32 spell, uint32 everyMs);
        /// The mage's kill of the Camel: he deals it its health as plain damage.
        static Step Kill(uint32 everyMs);
        /// A cast of `spell` at the Camel, which must crit when `crit` and not otherwise, whose hit kills the Camel:
        /// the scenario has set the Camel's health below the hit first.
        static Step KillingCast(uint32 spell, bool crit);
        /// Whether a step is a cast of the mage's, at the Camel or at himself: neither a swing, a removal, a blow, a
        /// health step, a kill, a wait nor a cancel.
        static bool IsCast(Step const& step);

        /// One spell modifier read: what the player's modifiers of `op` make of `base` for `spell`.
        struct ModifierRead
        {
            uint32 spell;
            SpellModOp op;
            float base;
        };

        /// What a step's two moments and its windows saw.
        struct Seen
        {
            bool ran = false, refused = false, read = false;
            uint32 castId = 0;
            uint32 cost = 0;                            ///< a cast's mana cost, Spell::CalculatePowerCost
            /// The Camel's for a cast and a kill, the mage's for a swing, a blow and a health step: before the step,
            /// and at its read, or for a blow right after it.
            uint32 healthBefore = 0, healthAfter = 0;
            bool targetFrozen = false;                  ///< UnitAuras::IsFrozen on the Camel when the step ran
            std::string watchedBefore;                  ///< HolderOf the watched spell when the step ran
            std::string holder;                         ///< HolderOf the scenario's watched spell, at the read
            int32 watchedAmount = 0;                    ///< the watched holder's effect 0 amount at the read; 0 for none
            float castSpeed = 0.0f, castHaste = 0.0f;   ///< his cast-speed and cast-haste fields at the read
            bool periodicRead = false;                  ///< PeriodicOf answered for the watched holder, at the read
            int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
            std::vector<std::string> holders;           ///< several Camels: HolderOf the watched spell on each, at the read
            std::string removed;                        ///< several Camels: what ReleaseOtherTargets answered
            bool watchedOnCooldown = false;             ///< the watched spell on cooldown on the mage, at the read
            bool logRead = false, crit = false, missed = false, goSeen = false;
            uint32 amount = 0;
            std::vector<uint32> triggered;
            uint32 wordBefore = 0;                      ///< a moving cast: his client's movement word before the step
            uint32 swingHealthBefore = 0, swingHealthAfter = 0;   ///< a cast the Camel strikes: his health around the swing
            std::map<std::string, int64> reads;         ///< what the scenario's own reads (ReadOwn) kept of the step
            int64 threatUpdate = -1;                    ///< the last SMSG_THREAT_UPDATE value for the mage in the windows; -1 for none
            /// A cast as the client: the spell of the first SMSG_SPELL_START or SMSG_SPELL_GO of the step's cast count in
            /// its windows, the spell the handler cast; 0 when neither came.
            uint32 castSpell = 0;
        };

        struct St
        {
            ObjectGuid player;
            ObjectGuid target;
            std::vector<ObjectGuid> targets;            ///< every Camel, `target` first
            std::map<ObjectGuid, uint32> setHealth;     ///< what a TargetHealth step set, until the Camel fights
            std::string templateOk;
            uint32 levelSet = 0;
            bool noReachLevel = false;
            std::set<uint32> achievementsAtSpawn;
            bool dealsDamage = false;
            QuestPlan plan;
            bool staged = false;
            std::string stagedText;
            bool stagedOk = false;
            float stagedCastSpeed = 0.0f, stagedCastHaste = 0.0f;   ///< his cast-speed and cast-haste fields once staged
            std::set<uint32> printed;
            std::vector<std::pair<uint32, uint32> > talents;
            std::vector<Step> steps;
            std::vector<Seen> seen;
            float stagedFireCrit = 0.0f;                ///< his fire spell crit at the stage read
            std::vector<float> modifiers;               ///< the values of Modifiers(), in its order, at the stage read
        };

        /// The talents to stage, as (talent id, rank index), in the order LearnTalent takes them.
        virtual std::vector<std::pair<uint32, uint32> > Talents() const = 0;
        /// The spells to stage besides the talents.
        virtual std::vector<uint32> Spells() const { return std::vector<uint32>(); }
        /// The spells the scenario teaches him at its own steps, after the stage; the achievement plan counts them with
        /// the staged ones.
        virtual std::vector<uint32> SpellsLearnedLater() const { return std::vector<uint32>(); }
        /// The glyphs to stage, as GlyphProperties ids.
        virtual std::vector<uint32> Glyphs() const { return std::vector<uint32>(); }
        /// The haste rating to stage.
        virtual int32 HasteRating() const { return 0; }
        /// The mastery rating to stage.
        virtual int32 MasteryRating() const { return 0; }
        /// The spell power to stage.
        virtual int32 SpellPower() const { return 0; }
        /// Whether the mage can take damage besides the Camel's swings and blows.
        virtual bool TakesDamage() const { return false; }
        /// Whether the mage heals or is healed.
        virtual bool Heals() const { return false; }
        /// Whether the caster dies in the run.
        virtual bool Dies() const { return false; }
        /// His health set before a swing or a blow; 0 for his maximum.
        virtual uint32 SwingHealth() const { return 0; }
        /// What the scenario does to him right after he is staged, before the staged line is read.
        virtual void AfterStage(Player& /*p*/) {}
        virtual std::vector<Step> Steps() const = 0;
        /// Every spell the scenario reaches: the casts, the holders that can proc and what they cast, the crit aura.
        virtual std::vector<SpellPrint> Prints() const = 0;
        /// The spell whose holder each read records; 0 for none.
        virtual uint32 Watched() const { return 0; }
        /// Whether the watched holder is the Camel's rather than the mage's.
        virtual bool WatchedOnTarget() const { return false; }
        /// Whether each step notes, before it acts, the Camel's frozen state and the watched holder.
        virtual bool NotesBeforeStep() const { return false; }
        /// Whether each read also records the watched holder's periodic timing (PeriodicOf).
        virtual bool ReadsPeriodic() const { return false; }
        /// The aura put on him before a cast step when he does not hold it: one the step's spell asks for on its caster,
        /// or one that keeps the cast from missing; 0 for none.
        virtual uint32 CasterAura() const { return 0; }
        /// Whether the caster aura is put on him as the GM aura command puts it (PutAura), with no cast and so no area
        /// or other cast check; false for a triggered self-cast.
        virtual bool CasterAuraPut() const { return false; }
        /// The aura each Camel casts on itself at its spawn: one that keeps the casts of a unit other than him from
        /// missing it; 0 for none.
        virtual uint32 TargetAura() const { return 0; }
        /// The level the Camels are spawned at; 85 by default.
        virtual uint32 TargetLevel() const { return 85; }
        /// The creature entry the Camels are spawned from; the Camel (50249) by default.
        virtual uint32 TargetEntry() const { return kCamel; }
        /// True when the first Camel's creature (TargetEntry) keeps its template's AI, which the actor check would
        /// otherwise refuse (CheckActor): only for a creature whose AI the scenario is about, such as a training
        /// dummy's EventAI, which turns off its swing and its combat movement; its draws run on the seeded tick.
        virtual bool TargetKeepsItsAI() const { return false; }
        /// The creature entry of a pet built for him after he is staged (Scenario::BuildOwnedPet), kPetOffset yards to
        /// his side; 0 for none.
        virtual uint32 PetEntry() const { return 0; }
        /// Whether the pet keeps its own AI (Scenario::BuildOwnedPet's keepAI), so it acts on its own; false by
        /// default.
        virtual bool PetRunsAI() const { return false; }
        /// Whether the pet learns the spells of its level as a summoned pet does (Pet::InitLevelupSpellsForLevel);
        /// false by default.
        virtual bool PetLearnsSpells() const { return false; }
        /// The yards above the ground the mage stands at; none by default.
        virtual float PlayerLift() const { return 0.0f; }
        /// The way the mage faces, in radians; +x by default.
        virtual float PlayerFacing() const { return 0.0f; }
        /// How far ahead of him on +x the first Camel stands, in yards; ten by default.
        virtual float TargetDistance() const { return 10.0f; }
        /// The time from one cast step to the next.
        virtual uint32 CastEveryMs() const { return kCastEveryMs; }
        /// The points of the crit aura a cast that must not crit puts on him; 0 takes the aura off him instead.
        virtual int32 NonCritAuraPoints() const { return 0; }
        /// The time from a cast step to its read.
        virtual uint32 CastReadMs() const { return kCastReadMs; }
        /// The Camels to spawn: one ten yards in front of him, or several in a line across his front ten yards ahead,
        /// kTargetSpacing apart.
        virtual uint32 TargetCount() const { return 1; }
        /// More Camels, each at its offset from the first Camel (ahead of him, then across his front), in St::targets
        /// after TargetCount's; none unless the scenario names some.
        virtual std::vector<std::pair<float, float> > ExtraTargets() const { return std::vector<std::pair<float, float> >(); }
        /// The creature entry and the level of the extra Camel `camel` (ExtraTargets' order, from 0); TargetEntry() at
        /// TargetLevel() unless the scenario names another.
        virtual std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const;
        /// The spell modifier reads the stage read notes and keeps (ReadModifiers); none by default.
        virtual std::vector<ModifierRead> Modifiers() const { return std::vector<ModifierRead>(); }
        /// The scenario's own reads of step k, right after the step acts (`atRead` false) and at its read (`atRead`
        /// true): what it notes in the step's window and keeps in st.seen[k].reads. Nothing by default.
        virtual void ReadOwn(St& /*st*/, uint32 /*k*/, bool /*atRead*/, Player* /*p*/, Creature* /*target*/) {}
        /// The scenario's own category, from what the steps saw.
        virtual std::string Own(St const& st) const = 0;

        /// The windows of step k (0-based), in their order.
        static std::vector<std::string> StepWindows(uint32 k);

        /// The delays of the SMSG_SPELL_DELAYED packets about him in step k's windows, in order: each packet read as
        /// Spell::Delayed writes it (BuildSpellDelayedPacket: the caster's packed guid, then the delay as uint32).
        std::vector<uint32> CastDelays(uint32 k) const;

        /// The result of the first SMSG_CAST_FAILED of `spell` in step k's windows; -1 when none came.
        int32 CastFailedResult(uint32 k, uint32 spell) const;

        /// The name of a cast result the mage scenarios read, else its number.
        static std::string CastResultName(int32 result);

        /// The amounts of the periodic damage ticks of `spell` he dealt in step k's windows, in order.
        std::vector<uint32> TickAmounts(uint32 k, uint32 spell) const;

        /// The damage logs of `spell` he dealt in step k's windows, in order: each one's amount, `c` added for a crit.
        std::vector<std::string> HitAmounts(uint32 k, uint32 spell) const;

        /// The cast count of an SMSG_SPELL_START or SMSG_SPELL_GO payload: the byte after the two packed guids its writer
        /// puts first (BuildSpellStartPacket, BuildSpellGoPacket); -1 when the payload ends before it.
        static int32 CastCountOf(std::vector<uint8> const& payload);

        /// What step k's windows hold of his cast with the step's cast count (k + 1): the spell of the first
        /// SMSG_SPELL_START, its cast time and the window it came in, the spell of the first SMSG_SPELL_GO and its window,
        /// and the spell and result of the first SMSG_CAST_FAILED; 0 and -1 where none came. A window is its index in
        /// StepWindows(k), 0 being the step's own, which closes when the step's calls return.
        struct CastPath
        {
            uint32 start = 0;
            uint32 castTime = 0;
            int32 startWindow = -1;
            uint32 go = 0;
            int32 goWindow = -1;
            uint32 failed = 0;
            int32 result = -1;
        };
        CastPath CastPathOf(uint32 k) const;

        /// The spell step k cast as the record reads it: for a cast as the client, the spell the handler cast when its
        /// packets came; the step's spell otherwise.
        static uint32 CastSpellOf(Step const& step, Seen const& seen);

        /// Whether `amount` lies in [low, high], one point either side allowed for the float product of the percent
        /// auras the engine multiplies before it truncates.
        static bool InBand(uint32 amount, uint32 low, uint32 high);

        /// The maximum duration of the holder of `spell` on `unit`, as HolderOf finds it; -1 when there is none.
        static int32 HolderDuration(Unit* unit, uint32 spell);

        /// The cast steps' 1-based numbers, comma-separated, for which `pick` answers true.
        template <class Pick>
        static std::string StepsWhere(St const& st, Pick pick)
        {
            std::string out;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                if (pick(k))
                {
                    out += (out.empty() ? "" : ",") + U(k + 1);
                }
            }
            return out.empty() ? std::string("none") : out;
        }

        static bool Triggered(Seen const& seen, uint32 spell);

        /// The amounts of `spell`'s SMSG_SPELLENERGIZELOG packets in the windows of step `k` (0-based), joined by `+`;
        /// "" when there is none.
        std::string EnergizeAmounts(uint32 k, uint32 spell) const;

        /// The Camel step k acts on.
        static ObjectGuid TargetOf(St const& st, uint32 k);

        /// The recorder's roles with `target` naming the Camel of index `camel`, so a packet decoded with them names
        /// that Camel `target` and the others `other`.
        Trace::Roles RolesAt(St const& st, uint32 camel) const;

        static std::string RemoveModeName(AuraRemoveMode mode);

    private:
        /// With several Camels, before a cast step: his holders of the step's spell on the Camels other than the
        /// step's, each marked in use (SpellAuraHolder::SetInUse), so that one the cast removes stays in memory, its
        /// deletion deferred to its unit's next update, and its remove mode can be read after the cast.
        std::vector<std::pair<uint32, SpellAuraHolder*> > HoldOtherTargets(St const& st, uint32 k, Player* p) const;

        /// Releases what HoldOtherTargets held, right after the cast: answers "<Camel>:<remove mode>" for each holder
        /// the cast removed, comma-separated, "" when it removed none, and notes every held one.
        std::string ReleaseOtherTargets(std::vector<std::pair<uint32, SpellAuraHolder*> > const& held, uint32 spell);

        /// Sets the health a TargetHealth step gave a Camel again: out of combat it regains a third a second.
        void KeepSetHealth(St& st);

        void RunStep(St& st, uint32 k);

        /// The Camel's swing at him during the cast of step k (CastStruckAt): his health set as for a swing, then
        /// UnitCombat::AttackerStateUpdate, inside the cast's windows.
        void StrikeCast(St& st, uint32 k);

        void ReadStep(St& st, uint32 k);

        /// The step's windows as the record holds them: the SPELL_GO packets, the damage log of the step's spell.
        void ReadSeen(St& st) const;

        void ReadStage(St& st, Player* p, Creature* target, uint32 level);

        /// The stage read's note of the spell modifier reads the scenario lists (Modifiers): each `(spell, op, base)`
        /// through his modifier manager's SpellModMgr::ApplySpellMod, the values the engine's own calls take, kept in
        /// st.modifiers in the list's order. Nothing is noted for an empty list.
        void ReadModifiers(St& st, Player* p);

        void Finish(St& st);

        uint8 m_classId;                    ///< the class of the human the scenario stages
    };

    /**
     * The base of the mage scenarios: a StagedCasterScenario whose staged human is a mage.
     */
    class MageProcScenario : public StagedCasterScenario
    {
    public:
        MageProcScenario(char const* name, int order, char const* ownCategory)
            : StagedCasterScenario(name, order, ownCategory, CLASS_MAGE) {}
    };
}

#endif
