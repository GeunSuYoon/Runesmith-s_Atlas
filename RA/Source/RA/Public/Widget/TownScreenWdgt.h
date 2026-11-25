#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Input/Reply.h"
#include "TownScreenWdgt.generated.h"

class SVerticalBox;
class UDungeonDefinitionDA;
class UExpeditionSubsys;

/**
 * 최소 거점 화면 (M1-4). UExpeditionSubsys만 읽고 부르며, 위젯은 상태를 갖지 않는다.
 * 위젯 트리를 에디터에서 짜지 않도록 RebuildWidget에서 Slate로 직접 만든다(UDungeonMapWdgt가 NativePaint로 그리는 것과 같은 이유).
 * WBP_Town_Screen은 이 클래스를 부모로 한 빈 위젯 블루프린트이고, 문구·글자 크기·색만 클래스 기본값에서 바꾼다.
 *
 * 화면 구성 (위에서부터, Refresh 때마다 ContentBox를 비우고 다시 채운다)
 * 1. 머리: TitleText, 골드(GoldFormat)
 * 2. 정산 대기(HasPendingResult일 때만): 던전 이름·MapSeed·칸 수·표식 수·판매가 내역(PendingFormat) + [판매] [보관] 버튼.
 *    보관함이 가득 차면 [보관]을 끄고 StorageFullText를 보인다.
 * 3. 보관 지도: 한 장마다 던전 이름·MapSeed·칸 수·표식 수·판매가(StoredMapFormat) + [이 지도로 출정] [판매]. 없으면 EmptyStorageText.
 * 4. 새 지도로 출정: UExpeditionDS::ExpeditionDungeons마다 [<던전 이름> 새 지도로 출정] 버튼.
 * 출정 버튼은 CanDepart가 false면 끈다(정산 대기 중).
 * 버튼을 누르면 UExpeditionSubsys 함수를 부르고, OnTownStateChanged로 Refresh가 다시 불린다.
 */
UCLASS(Abstract)
class RA_API UTownScreenWdgt : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 서브시스템 상태로 화면을 다시 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Town")
	void Refresh();

protected:
	/** UExpeditionSubsys::OnTownStateChanged 구독 */
	virtual void NativeConstruct() override;
	/** 구독 해제 */
	virtual void NativeDestruct() override;
	/** 바깥 테두리(SBorder, PanelColor) 안에 스크롤 + ContentBox를 만들어 돌려주고 Refresh한다. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	// ---- 문구 (FText::Format 인자 이름은 주석대로) ----

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText TitleText = NSLOCTEXT("Town", "Title", "대장간");

	/** {Gold} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText GoldFormat = NSLOCTEXT("Town", "Gold", "골드: {Gold}");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PendingHeaderText = NSLOCTEXT("Town", "PendingHeader", "이번 탐사 지도");

	/** {Dungeon} {MapSeed} {Cells} {CellGold} {Marks} {MarkGold} {Quest} {Total} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText PendingFormat = NSLOCTEXT("Town", "Pending", "{Dungeon} (시드 {MapSeed})\n칸 {Cells}개 = {CellGold}G, 표식 {Marks}개 = {MarkGold}G, 의뢰 {Quest}G\n판매가 {Total}G");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText StoredHeaderText = NSLOCTEXT("Town", "StoredHeader", "보관 지도");

	/** {Dungeon} {MapSeed} {Cells} {Marks} {Total} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText StoredMapFormat = NSLOCTEXT("Town", "StoredMap", "{Dungeon} (시드 {MapSeed}) 칸 {Cells} · 표식 {Marks} · {Total}G");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText EmptyStorageText = NSLOCTEXT("Town", "EmptyStorage", "보관한 지도가 없습니다.");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText StorageFullText = NSLOCTEXT("Town", "StorageFull", "보관함이 가득 찼습니다. 판매만 할 수 있습니다.");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText DepartHeaderText = NSLOCTEXT("Town", "DepartHeader", "출정");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText SellText = NSLOCTEXT("Town", "Sell", "판매");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText StoreText = NSLOCTEXT("Town", "Store", "보관");

	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText DepartStoredText = NSLOCTEXT("Town", "DepartStored", "이 지도로 출정");

	/** {Dungeon} */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Text")
	FText DepartNewFormat = NSLOCTEXT("Town", "DepartNew", "{Dungeon} 새 지도로 출정");

	// ---- 모양 ----

	UPROPERTY(EditDefaultsOnly, Category = "Town|Style", meta = (ClampMin = "1"))
	int32 TitleFontSize = 28;

	UPROPERTY(EditDefaultsOnly, Category = "Town|Style", meta = (ClampMin = "1"))
	int32 FontSize = 16;

	UPROPERTY(EditDefaultsOnly, Category = "Town|Style")
	FLinearColor TextColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category = "Town|Style")
	FLinearColor PanelColor = FLinearColor(0.02f, 0.02f, 0.03f, 0.85f);

	/** 구역 사이 세로 간격 */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Style", meta = (ClampMin = "0"))
	float SectionSpacing = 16.f;

	/** 화면 가장자리에서 패널까지 여백 */
	UPROPERTY(EditDefaultsOnly, Category = "Town|Style")
	FMargin PanelPadding = FMargin(48.f);

private:
	UExpeditionSubsys* GetExpeditionSubsys() const;

	// 구역 채우기 (Refresh가 순서대로 부른다)
	void AddHeaderSection(UExpeditionSubsys& Expedition);
	void AddPendingSection(UExpeditionSubsys& Expedition);
	void AddStoredMapsSection(UExpeditionSubsys& Expedition);
	void AddDepartSection(UExpeditionSubsys& Expedition);

	// 버튼 처리 (SButton::OnClicked에 람다나 CreateUObject로 연결)
	FReply HandleSellPending();
	FReply HandleStorePending();
	FReply HandleSellStoredMap(FGuid MapId);
	FReply HandleDepartStoredMap(FGuid MapId);
	FReply HandleDepartNew(TSoftObjectPtr<UDungeonDefinitionDA> Dungeon);

	UFUNCTION()
	void HandleTownStateChanged();

	TSharedPtr<SVerticalBox> ContentBox;
};
