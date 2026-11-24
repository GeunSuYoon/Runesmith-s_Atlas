# UE Project Context

*Engine: UE 5.8.4 · Last updated: 2026-11-24*

## Engine & Project
- Project: RA / Runesmith's Atlas, quarter-view single-player action roguelite RPG, Windows PC (README.md).
- RA/RA.uproject EngineAssociation: 5.8.
- Installed engine: C:/Program Files/Epic Games/UE_5.8; Build.version: 5.8.4, changelist 58902052, ++UE5+Release-5.8.
- Engine modifications: [unknown].

## Modules & Build
- RA: Runtime, Default loading phase.
- Public dependencies: Core, CoreUObject, Engine, InputCore, EnhancedInput, GameplayAbilities, GameplayTags, GameplayTasks, AIModule, NavigationSystem, StateTreeModule, GameplayStateTreeModule, Niagara, UMG, Slate.
- Private dependencies: none.
- Targets: RA (Game), RAEditor (Editor); BuildSettingsVersion.V7, Unreal5_8 include order.

## Plugins
Explicitly enabled in RA.uproject:
- GameplayAbilities, StateTree, GameplayStateTree.
- Editor-only: ModelingToolsEditorMode, ModelContextProtocol, EditorToolset, GASToolsets, GameplayTagsToolset, AIModuleToolset, StateTreeToolset, AnimationAssistantToolset, NiagaraToolsets, UMGToolSet, ConfigSettingsToolset, AutomationTestToolset, LiveCodingToolset.
- EnhancedInput and Niagara are module dependencies; not explicitly listed in the project descriptor.
- In-house plugins: none found in the tracked file inventory.

## Conventions
- Follow AGENTS.md and Docs/Rules/GenerateRules.md; Epic C++ style, CRLF, Public/Private mirrored paths.
- Names: parent-family suffixes (GM, PC, Char, Comp, AttrSet); RA prefix only for project-wide framework types.
- Existing GAS types use RA_API; renamed template classes retain their existing export declarations.
- Reflected object members use TObjectPtr; shared log category is LogRA in RA.h/RA.cpp.
- Gameplay quantities must be editor-editable; preserve existing behavior during T001.
- Never edit Variant_Strategy, Variant_TwinStick, external originals, or generated files manually.
- Binary assets must be changed through the editor MCP.

## Gameplay & GAS
- ACombatChar (abstract, ACharacter + IAbilitySystemInterface) owns ASC and UStatAttrSet.
- APlayerChar (abstract) derives from ACombatChar after T001.
- ARAGM derives from AGameModeBase; ARAPC derives from APlayerController; both abstract.
- UStatAttrSet: Health, MaxHealth, Shield, AttackPower, DamageReduction, MoveSpeed, Damage.
- Native tags: Public/GAS/RAGameplayTags.h and Private/GAS/RAGameplayTags.cpp.
- Single-player per README; networking implementation beyond that: [unknown].
- GameInstance, save system, enemy framework: not yet established in the inspected custom source.

## Input, UI & Maps
- Enhanced Input configured in DefaultInput.ini; ARAPC binds click/touch destination actions.
- UMG/Slate dependencies; project-specific UI framework: [unknown].
- Default/editor map: /Game/TopDown/Lvl_TopDown.
- Default GameMode: /Game/TopDown/Blueprints/BP_TopDownGameMode.BP_TopDownGameMode_C.
- Existing template variants are outside T001 scope.

## T001 Verification Notes
- Six CoreRedirects map RA and TP_TopDown legacy class names directly to the renamed classes.
- LogRA already existed before T001; only the unused LogTemplateCharacter declaration needed removal.
- DefaultGame.ini still has a legacy RACharacter section with FixedCameraPitch/FixedCameraDistance; neither property exists on the inspected character. Reported, not modified.
- Follow-up editor MCP verification: the three TopDown Blueprints directly inherit Engine.GameModeBase, Engine.PlayerController, and Engine.Character, not the renamed RA C++ classes. All three compile without warnings/errors; save_assets returned success with no Git asset changes. Lvl_TopDown PIE mouse-click movement passed; PIE was stopped afterward. This does not verify the renamed C++ runtime path. Reparenting/Blueprint logic migration requires a separate scope decision.
