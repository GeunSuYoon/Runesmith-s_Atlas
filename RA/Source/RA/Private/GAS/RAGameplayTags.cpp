#include "GAS/RAGameplayTags.h"

namespace RATags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "체력이 0이 된 상태");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "회피 중 (무적 판정)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_AimLocked, "State.AimLocked", "공격 중 방향 고정 (마우스 조준 무시)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Burn, "Status.Burn", "화상 지속 피해");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Stun, "Status.Stun", "기절");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Slow, "Status.Slow", "이동 속도 감소");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Combo, "Ability.Combo", "무기 3연타");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "회피");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Dodge, "Cooldown.Dodge", "회피 재사용 대기");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Input_Attack, "Event.Input.Attack", "콤보 중 공격 입력 (다음 타 예약)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Combo_Hit, "Event.Combo.Hit", "애님 노티파이: 현재 타의 히트 판정 시점");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Combo_Next, "Event.Combo.Next", "애님 노티파이: 예약된 다음 타로 넘어가는 시점");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_BasicHit, "Event.Rune.BasicHit", "룬 훅: 기본 공격 적중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_ComboFinisherHit, "Event.Rune.ComboFinisherHit", "룬 훅: 3타 피니시 적중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_RoomEnter, "Event.Rune.RoomEnter", "룬 훅: 방 진입");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Rune_EnemyKill, "Event.Rune.EnemyKill", "룬 훅: 적 처치");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune, "Rune", "룬 식별 태그의 부모");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Break, "Rune.Break", "파쇄 룬 (식별용)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_CrackedWall_Break, "Effect.CrackedWall.Break", "이 태그를 단 GE를 받은 금 간 벽은 부서진다");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "GE에 전달하는 피해량");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Magnitude, "SetByCaller.Magnitude", "GE에 전달하는 일반 수치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_DamageMultiplier, "SetByCaller.DamageMultiplier", "피해 배율. 최종 피해 = 공격력 × 배율 × (1 - 피해 감소)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Duration, "SetByCaller.Duration", "GE 지속 시간 (쿨다운 등)");
}
