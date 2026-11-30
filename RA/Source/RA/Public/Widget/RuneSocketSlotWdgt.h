#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RuneSocketSlotWdgt.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UWidget;
class URuneDefinitionDA;

/** 소켓 한 칸의 상태 */
UENUM(BlueprintType)
enum class ERuneSocketState : uint8
{
	Empty,
	/** 거점에서 낀 영구 룬 */
	Permanent,
	/** 이번 출정의 임시 룬 */
	Temporary,
	/** 거점 보유 룬 목록의 한 칸 (무기에 끼지 않은 룬) */
	Owned,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRuneSocketClickedSignature, int32, SlotIndex);

/**
 * 룬 소켓 한 칸 (M2-2, WBP_Rune_SocketSlot, 본문 T024). 던전 소켓 표시·3지선다 교체·거점 장착 화면이 같이 쓴다.
 * 문구("영구", "임시", "빈 소켓")는 WBP에 미리 적은 표지 위젯이고 C++는 보이기만 정한다.
 *
 * 동작 계약
 * - SetSocket(Index, State, Rune): Index 기억. Icon = Rune->Icon(없으면 숨김), NameText = Rune->DisplayName(빈 칸이면 빈 글자).
 *   PermanentMark·TemporaryMark·EmptyMark 중 State에 맞는 것만 보이고 나머지는 Collapsed(Owned면 셋 다 숨김).
 * - SetClickable(bool): SlotButton 활성. 버튼이 없거나 꺼져 있으면 클릭을 무시한다.
 * - SetSelected(bool): SelectedFrame 보이기.
 * - SlotButton 클릭 → OnSocketClicked(Index).
 */
UCLASS(abstract)
class RA_API URuneSocketSlotWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Rune Socket")
	void SetSocket(int32 InIndex, ERuneSocketState InState, URuneDefinitionDA* Rune);

	UFUNCTION(BlueprintCallable, Category = "Rune Socket")
	void SetClickable(bool bClickable);

	UFUNCTION(BlueprintCallable, Category = "Rune Socket")
	void SetSelected(bool bSelected);

	int32 GetIndex() const { return Index; }
	ERuneSocketState GetState() const { return State; }

	UPROPERTY(BlueprintAssignable, Category = "Rune Socket")
	FRuneSocketClickedSignature OnSocketClicked;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SlotButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PermanentMark;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TemporaryMark;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EmptyMark;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SelectedFrame;

private:
	UFUNCTION()
	void HandleClicked();

	int32 Index = INDEX_NONE;
	ERuneSocketState State = ERuneSocketState::Empty;
};
