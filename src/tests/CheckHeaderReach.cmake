# Checks that no file in REACH_RULES reaches a header its rule forbids through its includes, and that
# entities/unit/Unit.h reaches only Mobility.h of the kernel, src/motion outside movement/; reads src/game, src/shared, src/proto, src/motion and src/scripts.
cmake_minimum_required(VERSION 3.18)
include("${CMAKE_CURRENT_LIST_DIR}/GateGuards.cmake")
gate_require_source_root(HeaderReach)

set(GAME_DIR "${SOURCE_ROOT}/src/game")
set(MOTION_DIR "${SOURCE_ROOT}/src/motion")
get_filename_component(MOTION_DIR "${MOTION_DIR}" REALPATH)
set(MOVEMENT_DIR "${MOTION_DIR}/movement")

# The include roots of the four libraries, one per target: an include is the path from one of them, or from the
# includer's own directory (CheckLayout and include_paths.py say the same).
set(INCLUDE_DIRS "${GAME_DIR}" "${SOURCE_ROOT}/src/shared" "${SOURCE_ROOT}/src/proto" "${MOTION_DIR}" "${SOURCE_ROOT}/src/scripts")

set(REACH_RULES
    "entities/player/Player.h|social/tickets/GMTicketMgr.h,entities/item/Bag.h,data/dbc/DBCStores.h,data/records/GossipRecords.h,commands/Chat.h,session/WorldSession.h,pvp/battleground/BattleGround.h,social/groups/Group.h,entities/creature/Pet.h,maps/Map.h,entities/player/achievements/AchievementMgr.h,entities/player/CinematicFlyover.h,dbscripts/ScriptMgr.h,Database/DatabaseEnv.h,proto/WorldPacket.h,proto/Opcodes.h,entities/player/quests/QuestStatusMgr.h,entities/player/talents/TalentMgr.h,entities/player/talents/GlyphMgr.h,entities/player/inventory/InventoryMgr.h,entities/player/inventory/CurrencyMgr.h,entities/player/spells/RuneMgr.h,entities/player/pets/PetMgr.h,entities/player/pets/PlayerPetCache.h,entities/player/social/SocialList.h,entities/player/social/ReputationMgr.h,entities/player/pvp/HonorMgr.h,entities/player/world/PlayerTaxi.h,entities/player/CUFProfile.h,entities/player/PlayerClientFacts.h,entities/player/inventory/ItemCallbacks.h,entities/player/ClientCallbacks.h,spells/SpellModMgr.h,spells/SpellCooldownMgr.h,entities/player/interaction/TradeData.h,entities/player/world/PlayerTransfer.h,data/records/CreatureRecords.h,entities/unit/UnitAuras.h"
    "entities/unit/Unit.h|entities/motion/MotionMaster.h,motion/State.h,entities/player/Player.h,session/WorldSession.h,proto/WorldPacket.h,data/dbc/Path.h,proto/Opcodes.h,entities/unit/UnitAuras.h,entities/unit/UnitCombat.h,entities/unit/UnitCasting.h,combat/ThreatManager.h,combat/HostileRefManager.h,combat/UnitEvents.h,spells/SpellCooldownMgr.h,combat/DamageInfo.h,entities/unit/CharmInfo.h,spells/GlobalCooldownMgr.h,data/records/CreatureRecords.h"
    "entities/unit/UnitAuras.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,spells/pipeline/Spell.h,session/WorldSession.h,proto/WorldPacket.h,proto/Opcodes.h,data/dbc/DBCStructure.h"
    "entities/unit/UnitCombat.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,spells/pipeline/Spell.h,session/WorldSession.h,proto/WorldPacket.h,proto/Opcodes.h,data/dbc/DBCStructure.h,combat/ThreatManager.h,combat/HostileRefManager.h"
    "entities/unit/UnitCasting.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,spells/pipeline/Spell.h,session/WorldSession.h,proto/WorldPacket.h,proto/Opcodes.h,data/dbc/DBCStructure.h,spells/SpellCooldownMgr.h"
    "entities/creature/Creature.h|data/records/CreatureRecords.h,entities/unit/CharmInfo.h,combat/DamageInfo.h"
    "entities/object/Object.h|proto/WorldPacket.h,proto/Opcodes.h,data/hooks/GameConfig.h"
    "spells/auras/SpellAuras.h|spells/pipeline/Spell.h"
    "maps/Map.h|proto/WorldPacket.h,proto/Opcodes.h,maps/GridMap.h,maps/DynamicCollision.h,maps/CreatureLinkingHolder.h,data/dbc/DBCStructure.h"
    "social/groups/Group.h|proto/WorldPacket.h,proto/Opcodes.h"
    "spells/pipeline/Spell.h|proto/WorldPacket.h,proto/Opcodes.h,entities/player/Player.h"
    "session/WorldSession.h|economy/AuctionHouseMgr.h,social/lfg/LFGMgr.h,entities/item/Item.h,entities/object/Object.h,social/groups/Group.h,maps/Map.h"
    "combat/ArmorReduction.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "combat/MeleeChances.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "combat/HitInheritance.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "combat/SpellBonus.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "combat/WeaponDamage.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "combat/GrayLevel.h|entities/unit/Unit.h,entities/object/Object.h,entities/player/Player.h,entities/creature/Creature.h,spells/auras/SpellAuras.h,session/WorldSession.h,data/dbc/DBCStores.h,data/dbc/DBCStructure.h"
    "entities/player/quests/QuestStatusMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "entities/player/quests/QuestStatusMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,Database/DatabaseEnv.h"
    "session/packets/chat/MessageChatPacket.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,commands/Chat.h,app/World.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "session/packets/chat/SystemMessage.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,commands/Chat.h,app/World.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "session/packets/quests/QuestCompletePacket.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/world/QuestDef.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "session/packets/quests/QuestCompletePacket.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/world/QuestDef.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "entities/player/quests/QuestRewardRules.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/world/QuestDef.h,app/World.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "entities/player/quests/QuestRewardRules.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "entities/player/talents/TalentMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "entities/player/talents/TalentMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,Database/DatabaseEnv.h"
    "entities/player/inventory/InventoryMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,entities/item/Bag.h,entities/item/Item.h"
    "entities/player/inventory/InventoryMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "entities/player/spells/RuneMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,proto/WorldPacket.h"
    "entities/player/spells/RuneMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h"
    "entities/player/PlayerClientFacts.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,proto/WorldPacket.h"
    "entities/player/PlayerSession.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,proto/WorldPacket.h,social/lfg/LFGMgr.h,social/calendar/Calendar.h,economy/AuctionHouseMgr.h,social/tickets/GMTicketMgr.h"
    "entities/player/world/PlayerTaxi.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "entities/player/quests/QuestLookups.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "entities/player/CUFProfile.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "entities/player/ClientCallbacks.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "entities/player/inventory/ItemCallbacks.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h"
    "data/hooks/ResetSchedule.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,session/SessionRegistry.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/ServerControl.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,session/SessionRegistry.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/WorldBroadcast.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,session/SessionRegistry.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "session/SessionRegistry.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "social/groups/GroupRegistry.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,social/groups/Group.h,maps/MapPersistentStateMgr.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "social/arena/ArenaTeamRegistry.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,social/arena/ArenaTeam.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "entities/unit/GroupUpdateFacts.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,proto/WorldPacket.h,social/groups/Group.h"
    "spells/SpellCooldownMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,proto/WorldPacket.h,spells/pipeline/Spell.h"
    "spells/SpellCooldownMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,spells/pipeline/Spell.h,proto/WorldPacket.h,proto/Opcodes.h,Database/DatabaseEnv.h"
    "spells/SpellModMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,proto/WorldPacket.h,spells/pipeline/Spell.h"
    "spells/SpellModMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,spells/pipeline/Spell.h,proto/WorldPacket.h,proto/Opcodes.h"
    "entities/player/talents/GlyphMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,proto/WorldPacket.h,spells/pipeline/Spell.h"
    "entities/player/talents/GlyphMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,spells/auras/SpellAuras.h,spells/data/SpellMgr.h,spells/pipeline/Spell.h,proto/WorldPacket.h,Database/DatabaseEnv.h"
    "entities/player/pets/PetMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,entities/creature/Pet.h,proto/WorldPacket.h"
    "entities/player/pets/PetMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,entities/creature/Pet.h"
    "entities/player/social/SocialList.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,proto/WorldPacket.h,app/World.h,entities/player/PlayerRegistry.h,social/friends/SocialMgr.h"
    "entities/player/social/SocialList.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,data/dbc/DBCStores.h,social/friends/SocialMgr.h,proto/WorldPacket.h,proto/Opcodes.h,Database/DatabaseEnv.h"
    "entities/player/inventory/CurrencyMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,spells/auras/SpellAuras.h,entities/player/achievements/AchievementMgr.h,proto/WorldPacket.h"
    "entities/player/inventory/CurrencyMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,spells/auras/SpellAuras.h,entities/player/achievements/AchievementMgr.h,Database/DatabaseEnv.h"
    "entities/player/social/ReputationMgr.h|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/achievements/AchievementMgr.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "entities/player/social/ReputationMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/achievements/AchievementMgr.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,Database/DatabaseEnv.h"
    "entities/player/pvp/HonorMgr.h|entities/player/Player.h,entities/unit/Unit.h,entities/creature/Creature.h,session/WorldSession.h,ObjectMgr.h,app/World.h,spells/auras/SpellAuras.h,entities/player/achievements/AchievementMgr.h,entities/player/inventory/CurrencyMgr.h,pvp/battleground/BattleGround.h,combat/Formulas.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "entities/player/pvp/HonorMgr.cpp|entities/player/Player.h,entities/unit/Unit.h,entities/creature/Creature.h,session/WorldSession.h,ObjectMgr.h,app/World.h,entities/player/PlayerRegistry.h,entities/object/ObjectLookup.h,entities/corpse/CorpseManager.h,maps/MapManager.h,spells/auras/SpellAuras.h,entities/player/achievements/AchievementMgr.h,entities/player/inventory/CurrencyMgr.h,pvp/battleground/BattleGround.h,combat/Formulas.h,data/dbc/DBCStores.h,Database/DatabaseEnv.h"
    "data/world/ObjectMgr.h|entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,entities/creature/Creature.h,entities/gameobject/GameObject.h,entities/creature/Pet.h,entities/item/Bag.h,entities/item/Item.h,entities/corpse/Corpse.h,maps/Map.h,maps/MapPersistentStateMgr.h,entities/player/PlayerRegistry.h,session/WorldSession.h,app/World.h,proto/WorldPacket.h,data/stores/AreaTriggerStore.h,data/stores/CellObjectGuidStore.h,data/records/CellObjectGuids.h,data/stores/CreatureAddonStore.h,data/stores/CreatureClassLevelStatsStore.h,data/stores/CreatureEquipmentStore.h,data/stores/CreatureModelRaceStore.h,data/stores/CreatureSpawnStore.h,data/stores/ExplorationBaseXpStore.h,data/stores/FishingBaseSkillStore.h,data/stores/GameObjectTemplateStore.h,data/stores/GraveyardStore.h,data/stores/InstanceTemplateStore.h,data/stores/ItemConvertStore.h,data/stores/LfgDungeonEntranceStore.h,data/stores/MailLevelRewardStore.h,data/stores/MangosStringStore.h,data/stores/NpcTextStore.h,data/stores/PageTextStore.h,data/stores/PetLevelInfoStore.h,data/stores/PetNameStore.h,data/records/PlayerCreateInfo.h,data/stores/PlayerCreateInfoStore.h,data/stores/PointOfInterestStore.h,data/records/ReputationRecords.h,data/stores/ReputationStore.h,data/stores/ReservedNameStore.h,data/stores/ServerSpellStore.h,data/stores/TrainerSpellStore.h,data/stores/VendorItemStore.h"
    "data/stores/MailLevelRewardStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ExplorationBaseXpStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/FishingBaseSkillStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureModelInfoStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureAddonStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/KeyedRecordStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/SpellScriptTargetStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/VehicleAccessoryStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureEquipmentStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/InstanceTemplateStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/PageTextStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/MapGeometry.h|ObjectMgr.h,DBCStores.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,maps/Map.h,maps/MapManager.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/PointOfInterestStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/QuestStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/QuestRelationStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/AreaTriggerStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/GameTeleStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/GraveyardStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/GossipMenuStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/NpcTextStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureSpawnStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureModelRaceStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/SpellClickStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/GameObjectSpawnStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CellObjectGuidStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ItemConvertStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ItemRequiredTargetStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/PlayerCreateInfoStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/PetLevelInfoStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ReservedNameStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/PetNameStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ReputationStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/DungeonEncounterStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/HotfixStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/VendorItemStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/TrainerSpellStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/MangosStringStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/CreatureClassLevelStatsStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/QuestPOIStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/DungeonFinderStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/LfgDungeonEntranceStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/TextPool.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/GameObjectTemplateStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/MultiRecordStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ServerSpellStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/GameConfig.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/DbScriptStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/stores/ScriptNameStore.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/GameObjectRecords.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,entities/gameobject/GameObject.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/GossipRecords.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/PlayerCreateInfo.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/ReputationRecords.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/TerrainFacts.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,session/WorldSession.h,app/World.h,maps/GridMap.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/ArenaSlots.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/CellObjectGuids.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,maps/Map.h,maps/MapPersistentStateMgr.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/records/CreatureRecords.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,entities/object/Object.h,entities/creature/Creature.h,maps/Map.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/DbScriptHooks.h|maps/Map.h,dbscripts/ScriptMgr.h,commands/Chat.h,app/World.h,entities/object/Object.h,entities/unit/Unit.h,entities/player/Player.h,session/WorldSession.h,proto/WorldPacket.h,ObjectMgr.h,Database/DatabaseEnv.h"
    "data/hooks/CommandHooks.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,commands/Chat.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "data/hooks/ScriptHooks.h|ObjectMgr.h,entities/player/Player.h,entities/unit/Unit.h,session/WorldSession.h,app/World.h,Database/DatabaseEnv.h,proto/WorldPacket.h"
    "session/handlers/combat/CombatHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/connection/ClientHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/connection/WardenHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/economy/AuctionHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,economy/AuctionHouseMgr.h"
    "session/handlers/economy/LootHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/economy/TradeHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/economy/VendorHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/CharacterHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/CharacterCustomizeHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/DeathHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/EnchantHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/ItemHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/NpcHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,commands/Chat.h"
    "session/handlers/entities/PetHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/PlayerHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/QueryHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/QuestHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/SkillHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/TaxiHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/MovementHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/entities/VehicleHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/spells/SpellHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/maps/MapHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/pvp/PvpHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,pvp/battleground/BattleGround.h,pvp/battleground/BattleGroundMgr.h,social/arena/ArenaTeam.h"
    "session/handlers/social/LfgHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/ContactHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/MailHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,commands/Chat.h"
    "session/handlers/social/GroupHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/GuildHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/GuildRecipeHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/TicketHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/PetitionHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/ChatHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,commands/Chat.h"
    "session/handlers/social/CalendarHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/ChannelHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/WhoHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h"
    "session/handlers/social/ChatLinks.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h,commands/Chat.h"
    "session/handlers/social/VoiceChatHandlers.h|session/WorldSession.h,entities/player/Player.h,entities/unit/Unit.h,proto/WorldPacket.h,ObjectMgr.h,app/World.h")
set(MOTION_ONLY_HEADER "entities/unit/Unit.h")
set(MOTION_ALLOWED "Mobility.h")

function(resolve_include INCLUDE FROM_DIR OUT_VAR)
    set(CANDIDATE "${FROM_DIR}/${INCLUDE}")
    if(EXISTS "${CANDIDATE}" AND NOT IS_DIRECTORY "${CANDIDATE}")
        get_filename_component(CANDIDATE "${CANDIDATE}" REALPATH)
        set(${OUT_VAR} "${CANDIDATE}" PARENT_SCOPE)
        return()
    endif()
    foreach(DIR IN LISTS INCLUDE_DIRS)
        set(CANDIDATE "${DIR}/${INCLUDE}")
        if(EXISTS "${CANDIDATE}" AND NOT IS_DIRECTORY "${CANDIDATE}")
            get_filename_component(CANDIDATE "${CANDIDATE}" REALPATH)
            set(${OUT_VAR} "${CANDIDATE}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(${OUT_VAR} "" PARENT_SCOPE)
endfunction()

function(walk_includes START OUT_VAR)
    set(QUEUE "${START}")
    set(SEEN "")
    while(QUEUE)
        list(POP_FRONT QUEUE CURRENT)
        file(STRINGS "${CURRENT}" LINES REGEX "^[ \t]*#[ \t]*include")
        get_filename_component(CURRENT_DIR "${CURRENT}" DIRECTORY)
        foreach(LINE IN LISTS LINES)
            string(REGEX MATCH "[\"<]([^\">]+)[\">]" _ "${LINE}")
            set(INCLUDE "${CMAKE_MATCH_1}")
            if(NOT INCLUDE)
                continue()
            endif()
            resolve_include("${INCLUDE}" "${CURRENT_DIR}" RESOLVED)
            if(RESOLVED AND NOT RESOLVED IN_LIST SEEN)
                list(APPEND SEEN "${RESOLVED}")
                list(APPEND QUEUE "${RESOLVED}")
            endif()
        endforeach()
    endwhile()
    set(${OUT_VAR} "${SEEN}" PARENT_SCOPE)
endfunction()

string(REPLACE "|" ";" SELF_TEST "x.h|a.h,b.h,c.h")
list(GET SELF_TEST 1 SELF_TEST_FORBIDDEN)
string(REPLACE "," ";" SELF_TEST_FORBIDDEN "${SELF_TEST_FORBIDDEN}")
list(LENGTH SELF_TEST_FORBIDDEN SELF_TEST_COUNT)
if(NOT SELF_TEST_COUNT EQUAL 3)
    message(FATAL_ERROR "Header reach: the rule parser split 'a.h,b.h,c.h' into ${SELF_TEST_COUNT} entries, not 3")
endif()

set(TREE_FILES "")
foreach(TOP IN ITEMS "${GAME_DIR}" "${SOURCE_ROOT}/src/shared" "${SOURCE_ROOT}/src/proto" "${MOTION_DIR}" "${SOURCE_ROOT}/src/scripts")
    file(GLOB_RECURSE TOP_FILES LIST_DIRECTORIES false "${TOP}/*")
    list(APPEND TREE_FILES ${TOP_FILES})
endforeach()
list(LENGTH TREE_FILES TREE_FILE_COUNT)
gate_require_scanned(HeaderReach "${TREE_FILE_COUNT}" "files under src/game, src/shared, src/proto, src/motion and src/scripts")

function(forbidden_exists SUFFIX OUT_VAR)
    string(REPLACE "." "\\." SUFFIX_RE "${SUFFIX}")
    set(MATCHES ${TREE_FILES})
    list(FILTER MATCHES INCLUDE REGEX "(^|/)${SUFFIX_RE}$")
    if(MATCHES)
        set(${OUT_VAR} TRUE PARENT_SCOPE)
    else()
        set(${OUT_VAR} FALSE PARENT_SCOPE)
    endif()
endfunction()

forbidden_exists("entities/player/Player.h" SELF_TEST_FOUND)
forbidden_exists("Object/NoSuchHeader.h" SELF_TEST_MISSING)
forbidden_exists("ntities/player/Player.h" SELF_TEST_PARTIAL)
if(NOT SELF_TEST_FOUND OR SELF_TEST_MISSING OR SELF_TEST_PARTIAL)
    message(FATAL_ERROR "Header reach: the forbidden-entry existence check is broken "
        "(entities/player/Player.h ${SELF_TEST_FOUND}, Object/NoSuchHeader.h ${SELF_TEST_MISSING}, ntities/player/Player.h ${SELF_TEST_PARTIAL})")
endif()

set(INERT "")
foreach(RULE IN LISTS REACH_RULES)
    string(REPLACE "|" ";" PARTS "${RULE}")
    list(GET PARTS 0 HEADER)
    list(LENGTH PARTS PART_COUNT)
    if(PART_COUNT GREATER 1)
        list(GET PARTS 1 FORBIDDEN)
        string(REPLACE "," ";" FORBIDDEN "${FORBIDDEN}")
        foreach(SUFFIX IN LISTS FORBIDDEN)
            if(NOT SUFFIX)
                continue()
            endif()
            forbidden_exists("${SUFFIX}" FOUND)
            if(NOT FOUND)
                list(APPEND INERT "${HEADER} forbids ${SUFFIX}")
            endif()
        endforeach()
    endif()
endforeach()
if(INERT)
    string(REPLACE ";" "\n  " REPORT "${INERT}")
    message(FATAL_ERROR
        "Header reach: a rule forbids a header that does not exist in the tree, so it can never fire:\n  ${REPORT}\n"
        "Name the header by its current path (renamed or split?).")
endif()

set(VIOLATIONS "")
foreach(RULE IN LISTS REACH_RULES)
    string(REPLACE "|" ";" PARTS "${RULE}")
    list(GET PARTS 0 HEADER)
    list(LENGTH PARTS PART_COUNT)
    set(FORBIDDEN "")
    if(PART_COUNT GREATER 1)
        list(GET PARTS 1 FORBIDDEN)
        string(REPLACE "," ";" FORBIDDEN "${FORBIDDEN}")
    endif()
    get_filename_component(START "${GAME_DIR}/${HEADER}" REALPATH)
    if(NOT EXISTS "${START}")
        message(FATAL_ERROR "Header reach: ${HEADER} does not exist")
    endif()
    walk_includes("${START}" REACHED)
    list(LENGTH REACHED REACHED_COUNT)
    message(STATUS "header reach: ${HEADER} -> ${REACHED_COUNT} headers")
    foreach(SUFFIX IN LISTS FORBIDDEN)
        if(NOT SUFFIX)
            continue()
        endif()
        string(REPLACE "." "\\." SUFFIX_RE "${SUFFIX}")
        foreach(PATH IN LISTS REACHED)
            string(REGEX MATCH "(^|/)${SUFFIX_RE}$" HIT "${PATH}")
            if(HIT)
                list(APPEND VIOLATIONS "${HEADER} reaches ${SUFFIX} (${PATH})")
            endif()
        endforeach()
    endforeach()
    if(HEADER STREQUAL MOTION_ONLY_HEADER)
        foreach(PATH IN LISTS REACHED)
            string(FIND "${PATH}" "${MOTION_DIR}/" AT)
            string(FIND "${PATH}" "${MOVEMENT_DIR}/" IN_MOVEMENT)
            if(AT EQUAL 0 AND NOT IN_MOVEMENT EQUAL 0)
                get_filename_component(NAME "${PATH}" NAME)
                if(NOT NAME IN_LIST MOTION_ALLOWED)
                    list(APPEND VIOLATIONS "${HEADER} reaches the movement kernel header ${NAME}; only ${MOTION_ALLOWED} is allowed")
                endif()
            endif()
        endforeach()
    endif()
endforeach()

if(VIOLATIONS)
    string(REPLACE ";" "\n  " REPORT "${VIOLATIONS}")
    message(FATAL_ERROR
        "A god header reaches a layer it must only forward-declare:\n  ${REPORT}\n"
        "Forward-declare the type and move the include to the .cpp that needs it.")
endif()
