#include "GAS/RAGameplayTags.h"

namespace RATags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "체력이 0이 된 상태");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "회피 중 (무적 판정)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_AimLocked, "State.AimLocked", "공격 중 방향 고정 (마우스 조준 무시)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Shielded, "State.Shielded", "방어막(Shield)이 0보다 크다. UStatAttrSet이 루스 태그로 붙이고 뗀다");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_StaggerResist, "State.StaggerResist", "경직 저항. 피격 경직을 받지 않는다 (경직은 M2-4)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Burn, "Status.Burn", "화상 지속 피해");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Stun, "Status.Stun", "기절");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Slow, "Status.Slow", "이동 속도 감소");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Knockback, "Status.Knockback", "넉백으로 밀려나는 중 (ARuneKnockbackAct)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_BloodCharge, "Status.BloodCharge", "혈기: 초과 회복으로 쌓이고 다음 3타에 소모된다");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Team_Player, "Team.Player", "플레이어 진영");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Team_Enemy, "Team.Enemy", "적 진영");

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

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Stat_Damaged, "Event.Stat.Damaged", "피해를 받았다. Instigator = 공격자, EventMagnitude = 최종 피해량");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Stat_ShieldBroken, "Event.Stat.ShieldBroken", "방어막이 0이 되었다. EventMagnitude = 깨지기 전 방어막 최고치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Stat_Overheal, "Event.Stat.Overheal", "최대 체력을 넘는 회복. EventMagnitude = 넘친 양");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune, "Rune", "룬 식별 태그의 부모");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Break, "Rune.Break", "파쇄 룬 (식별용)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Guard, "Rune.Guard", "수호 룬 (식별용)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Fire, "Rune.Fire", "불꽃 룬 (식별용)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Gust, "Rune.Gust", "돌풍 룬 (식별용)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Lightning, "Rune.Lightning", "벼락 룬 (식별용)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rune_Vampire, "Rune.Vampire", "흡혈 룬 (식별용)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_CrackedWall_Break, "Effect.CrackedWall.Break", "이 태그를 단 GE를 받은 금 간 벽은 부서진다");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Hit_NoReact, "Effect.Hit.NoReact", "이 피해 GE는 피격 반응(경직·몽타주·무적)을 일으키지 않는다 (지속 피해 등)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Hit_Finisher, "Effect.Hit.Finisher", "피니시 타의 피해 GE 스펙. UComboAttackGA가 동적 에셋 태그로 붙인다");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Hit_Finisher, "Event.Hit.Finisher", "피니시 타에 맞았다. UComboAttackGA가 맞은 액터에 보낸다 (룬 훅 아님)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_EnemyAttack, "Ability.EnemyAttack", "적 공격 어빌리티(UEnemyAttackGA) 진행 중. 경직·기절 때 취소된다");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Item, "Ability.Item", "소비 아이템 사용 어빌리티(UItemUseGA) 진행 중");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Staggered, "State.Staggered", "피격 경직. UHitReactComp가 붙이고 뗀다. 적 AI 행동과 공격이 멈춘다");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invincible, "State.Invincible", "피격 후 무적. UStatDamageEC가 피해를 0으로 한다");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_HitRecovery, "State.HitRecovery", "피격 후 역경직(행동 금지). UHitReactComp가 붙이고 뗀다. 적은 이동·공격을 멈추고(AEnemyChar ActionBlockedTags), 끝나면 BT가 행동을 다시 시작한다");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "GE에 전달하는 피해량");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Magnitude, "SetByCaller.Magnitude", "GE에 전달하는 일반 수치");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_DamageMultiplier, "SetByCaller.DamageMultiplier", "피해 배율. 최종 피해 = 공격력 × 배율 × (1 - 피해 감소)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Duration, "SetByCaller.Duration", "GE 지속 시간 (쿨다운 등)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Cinematic, "State.Cinematic", "연출 중: 적 행동 정지, 피해 무시 (UCinematicSubsys, M3-2)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tutorial_Move, "Tutorial.Move", "튜토리얼 과제: 이동 입력");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tutorial_Dodge, "Tutorial.Dodge", "튜토리얼 과제: 회피 입력");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tutorial_Interact, "Tutorial.Interact", "튜토리얼 과제: E 상호작용 성공");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tutorial_Map, "Tutorial.Map", "튜토리얼 과제: Tab 지도·배낭 열기");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tutorial_QuickSlot, "Tutorial.QuickSlot", "튜토리얼 과제: 퀵슬롯 사용");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_PushScale, "SetByCaller.PushScale", "피해 GE의 피격 밀림 배율. 밀리는 거리 = 대상 HitReactComp.PushDistance × 이 값 (없으면 1)");
}
