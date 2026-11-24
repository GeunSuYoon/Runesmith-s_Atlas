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

	// 상태이상
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Burn);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Stun);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Slow);

	// 어빌리티
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combo);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Dodge);

	// 쿨다운
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Dodge);

	// 입력·콤보 진행 이벤트
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Input_Attack);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Hit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Next);

	// 룬 최초 발동 훅 (README 8.1)
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_BasicHit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_ComboFinisherHit);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_RoomEnter);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Rune_EnemyKill);

	// SetByCaller 수치 전달
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Damage);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Magnitude);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_DamageMultiplier);
	RA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Duration);
}
