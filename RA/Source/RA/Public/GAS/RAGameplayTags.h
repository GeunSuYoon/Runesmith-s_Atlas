#pragma once

#include "NativeGameplayTags.h"

/**
 * 프로젝트 공용 네이티브 GameplayTag.
 * 새 태그는 이 파일과 RAGameplayTags.cpp에만 추가한다.
 */
namespace RATags
{
	// 캐릭터 상태
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dodging);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_AimLocked);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Shielded);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_StaggerResist);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Staggered);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invincible);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_HitRecovery);
	/** 연출(UCinematicSubsys) 중: 적 행동 정지·피해 무시. 연출이 모든 ACombatChar에 붙이고 뗀다 (M3-2) */
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Cinematic);

	// 튜토리얼 과제 이벤트 (M3-2). ARAPC가 입력을 처리할 때 UTutorialSubsys::NotifyTutorialEvent로 보낸다.
	// 공격 과제는 기존 룬 훅 태그(Event.Rune.BasicHit·ComboFinisherHit)를 플레이어 ASC 이벤트로 받는다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tutorial_Move);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tutorial_Dodge);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tutorial_Interact);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tutorial_Map);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tutorial_QuickSlot);

	// 상태이상
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Burn);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Stun);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Slow);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Knockback);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_BloodCharge);

	// 진영. ACombatChar::DefaultOwnedTags로 붙인다. 룬 효과 액터의 대상 조건에 쓴다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Team_Player);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Team_Enemy);

	// 어빌리티
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combo);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Dodge);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_EnemyAttack);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Item);

	// 쿨다운
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Dodge);

	// 입력·콤보 진행 이벤트
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Input_Attack);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Hit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Next);

	// 피격 쪽 이벤트 (맞은 액터에 보낸다). 룬 최초 발동 훅이 아니다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hit_Finisher);

	// 룬 최초 발동 훅 (README 8.1)
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_BasicHit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_ComboFinisherHit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_RoomEnter);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_EnemyKill);

	// 능력치 이벤트 (UStatAttrSet이 자기 액터에 보낸다). 룬 후속 효과가 듣는다. 룬 최초 발동 훅이 아니다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Stat_Damaged);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Stat_ShieldBroken);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Stat_Overheal);

	// 룬 식별 태그 (URuneDefinitionDA::RuneTag). 로직에서 특정 룬을 고르는 데 쓰지 않는다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Break);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Guard);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Fire);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Gust);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Lightning);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rune_Vampire);

	// 효과 표지 (GE 스펙의 동적 에셋 태그). 받는 쪽이 자신의 이벤트로 후속 처리한다.
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_CrackedWall_Break);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Hit_NoReact);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Effect_Hit_Finisher);

	// SetByCaller 수치 전달
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Damage);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Magnitude);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_DamageMultiplier);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Duration);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_PushScale);
}
