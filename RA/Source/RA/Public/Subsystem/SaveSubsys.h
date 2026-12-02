#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "SaveSubsys.generated.h"

class URASG;
class UExpeditionSubsys;

DECLARE_LOG_CATEGORY_EXTERN(LogSave, Log, All);

/**
 * 자동 저장·불러오기 (M2-6, 2026-12-02 사용자 결정: 슬롯 1개, 거점 상태가 바뀔 때마다 자동 저장, 시작할 때 자동 불러오기).
 * 저장 내용은 URASG(FTownState + 정산 대기 지도). 타이틀 화면(새 게임/이어하기)은 나중.
 *
 * 동작 계약 (본문 T030)
 * - Initialize: InitializeDependency<UTownSubsys>()(UExpeditionSubsys도 함께 먼저 초기화된다 — 새 게임 상태와 개발용 시험 지급이 이미 들어 있다).
 *   IsSaveEnabled가 false면 아무것도 하지 않는다(로그 한 줄).
 *   슬롯(UExpeditionDS::SaveSlotName, SaveUserIndex)이 있으면 UGameplayStatics::LoadGameFromSlot → URASG면
 *   UExpeditionSubsys::RestoreSavedState(TownState, PendingResult). 형식 번호가 CurrentVersion보다 크거나 복원이 실패하면
 *   경고 로그를 남기고 새 게임 상태를 그대로 쓴다(저장 파일은 덮어쓰지 않고 다음 변경 때 덮어쓴다).
 *   슬롯이 없으면 지금 상태(새 게임)를 한 번 저장한다.
 *   그 뒤 UExpeditionSubsys::OnTownStateChanged를 구독한다.
 * - HandleTownStateChanged: 출정 중(IsExpeditionActive)이면 무시한다(탐사 중 종료하면 출발 직전 저장으로 재개).
 *   아니면 그 순간의 GetTownState·GetPendingResult를 PendingSave(URASG)에 복사하고, 아직 예약이 없으면 다음 틱 저장을 예약한다(FTSTicker).
 *   한 프레임에 여러 번 바뀌어도(정산 중 여러 Notify) 파일은 한 번만 쓴다. 복사를 바뀐 순간에 하므로 같은 프레임에 출정이 시작돼도 출발 직전 상태가 저장된다.
 * - WritePendingSave: UGameplayStatics::SaveGameToSlot(PendingSave, 슬롯). 실패하면 경고 로그. 성공하면 Verbose 로그.
 * - Deinitialize: 예약된 저장이 있으면 바로 쓰고 티커를 지운다. 구독 해제.
 * - 콘솔 명령(Shipping 제외, .cpp의 FAutoConsoleCommand): "RA.SaveDelete" = 슬롯 삭제(다음 실행부터 새 게임), "RA.SaveNow" = 지금 상태 즉시 저장.
 */
UCLASS()
class RA_API USaveSubsys : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * 저장을 쓰는가. 패키지·Standalone은 항상 true.
	 * 에디터(GIsEditor, PIE)에서는 UExpeditionDS::bUseSaveInEditor일 때만 true(기존 테스트 레벨이 매번 새 게임으로 시작하도록 기본 false).
	 */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool IsSaveEnabled() const;

	/** 지금 상태를 바로 저장한다(예약 무시). 저장을 쓰지 않거나 출정 중이면 false */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveNow();

	/** 저장 슬롯을 지운다. 메모리 상태는 그대로다 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DeleteSave();

private:
	UFUNCTION()
	void HandleTownStateChanged();

	/** 다음 틱에 부른다. PendingSave를 슬롯에 쓰고 예약을 푼다. 티커 반환값 false = 한 번만 */
	bool WritePendingSave(float DeltaTime);

	/** 현재 상태를 PendingSave에 복사한다(없으면 만든다) */
	void CapturePendingSave();

	UExpeditionSubsys* GetExpedition() const;

	UPROPERTY(Transient)
	TObjectPtr<URASG> PendingSave;

	FTSTicker::FDelegateHandle SaveTickerHandle;
};
