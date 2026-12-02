#include "Widget/BossHealthBarWdgt.h"

#include "Enemy/EnemyChar.h"

// 본문은 T034(Codex)가 채운다. 헤더의 동작 계약을 따른다.

void UBossHealthBarWdgt::NativeConstruct()
{
	Super::NativeConstruct();
	// T034
}

void UBossHealthBarWdgt::NativeDestruct()
{
	// T034
	Super::NativeDestruct();
}

void UBossHealthBarWdgt::BindBoss(AEnemyChar* Boss)
{
	// T034
}

void UBossHealthBarWdgt::UnbindBoss()
{
	// T034
}

void UBossHealthBarWdgt::UpdateBar()
{
	// T034
}

void UBossHealthBarWdgt::HandleBossChanged(AEnemyChar* Boss, bool bAlive)
{
	// T034
}

void UBossHealthBarWdgt::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateBar();
}
