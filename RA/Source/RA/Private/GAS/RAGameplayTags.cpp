#include "GAS/RAGameplayTags.h"

namespace RATags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "체력이 0이 된 상태");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "회피 중 (무적 판정)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Burn, "Status.Burn", "화상 지속 피해");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Stun, "Status.Stun", "기절");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Slow, "Status.Slow", "이동 속도 감소");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Combo, "Ability.Combo", "무기 3연타");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "회피");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_BasicHit, "Event.Rune.BasicHit", "룬 훅: 기본 공격 적중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_ComboFinisherHit, "Event.Rune.ComboFinisherHit", "룬 훅: 3타 피니시 적중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_RoomEnter, "Event.Rune.RoomEnter", "룬 훅: 방 진입");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_EnemyKill, "Event.Rune.EnemyKill", "룬 훅: 적 처치");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "GE에 전달하는 피해량");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Magnitude, "SetByCaller.Magnitude", "GE에 전달하는 일반 수치");
}
