#pragma once

#include "CoreMinimal.h"
#include "Character/CombatChar.h"
#include "EnemyChar.generated.h"

/**
 * 적 공용 기반 (M2-4). 적 한 종 = 이 클래스를 상속한 블루프린트(BP_Enemy<이름>Char) 하나.
 * 능력치·어빌리티·무기는 ACombatChar의 데이터(InitStatsTable, StartupAbilities, EquippedWeapon)로 정한다.
 * 종류별 차이는 데이터와 블루프린트 기본값에 두고, 코드에서 특정 적 이름을 참조하지 않는다.
 *
 * 동작 계약 (M2-4에서 구현):
 * - HandleDeath: 이동·충돌을 끄고 OnEnemyDied(BP 연출)를 부른 뒤 DeathLifeSpan 후 제거한다.
 *   처치 룬 훅 Event.Rune.EnemyKill은 마지막으로 피해를 준 쪽(룬 주인)에게
 *   Instigator = 룬 주인, Target = 이 적으로 보낸다. (Architecture.md "훅 Payload")
 * - 부산물 드롭과 AI(AIController·StateTree)는 M2-4에서 데이터로 연결한다.
 */
UCLASS(abstract)
class RA_API AEnemyChar : public ACombatChar
{
	GENERATED_BODY()

public:
	AEnemyChar();

protected:
	virtual void HandleDeath() override;

	/** 사망 연출용 블루프린트 이벤트. HandleDeath에서 한 번 호출된다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnEnemyDied();

	/** 사망 후 액터를 지우기까지의 시간(초). 0 이하면 지우지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float DeathLifeSpan = 3.0f;
};
