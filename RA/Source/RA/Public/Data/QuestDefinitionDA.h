#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/InventoryData.h"
#include "QuestDefinitionDA.generated.h"

class AEnemyChar;
class UDungeonDefinitionDA;

/** 의뢰 조건 한 줄의 종류 (M3-1) */
UENUM(BlueprintType)
enum class EQuestConditionKind : uint8
{
	/** 표식 조사 (지도 기록 기준, FDungeonMarkRow 행) */
	Mark,
	/** 적 처치 (이번 출정 기준) */
	Kill
};

/** 의뢰 조건 한 줄의 현재 상태. UQuestSubsys::GetConditionStates가 만든다(진행 표시·게시판이 읽는다) */
USTRUCT(BlueprintType)
struct RA_API FQuestConditionState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	EQuestConditionKind Kind = EQuestConditionKind::Mark;

	/** 대상 이름 (표식 행 DisplayName 또는 적 GetEnemyDisplayName) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	FText Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	int32 Current = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	int32 Required = 1;

	bool IsDone() const { return Current >= Required; }
};

/**
 * 길드 의뢰 하나 = 에셋 하나 (M3-1, 에셋 타입 Quest, DA_Quest_<이름>). README 7.3.
 * 조건·보상·완료 문구를 모두 데이터로 둔다. 코드에 의뢰·던전·적 이름이 없다.
 *
 * 완료 규칙 (UQuestSubsys)
 * - 선행 의뢰(PrerequisiteQuests)를 모두 끝냈고 아직 완료하지 않은 의뢰는 자동으로 진행 중이다(수락 단계 없음).
 * - 그 의뢰의 Dungeon에서 **무사 귀환**(귀환 지점·긴급 귀환 부적)할 때 조건을 모두 채웠으면 완료한다. 사망하면 완료하지 않는다.
 *   · RequiredMarks: 이번 지도 기록(들고 간 보관 지도의 기록 포함, 모든 층)에서 그 행의 표식을 조사한 수. 같은 행을 두 번 적으면 2개.
 *   · RequiredKills: 이번 출정에서 그 클래스(또는 자식 클래스) 적을 처치한 수. 같은 클래스를 두 번 적으면 2마리.
 * - 완료 보상: RewardGold는 이번 지도의 판매가에 "의뢰 완료금"으로 더해진다(지도를 팔 때 받는다).
 *   RewardItems는 거점 창고로(제작서는 들어오며 제작식 해금), RewardRunes는 영구 해금.
 * - CompletionTitle이 있으면 거점 결과창을 닫은 뒤 완료 화면(UQuestCompleteWdgt)을 한 번 띄운다(MVP 완료 등).
 */
UCLASS(BlueprintType)
class RA_API UQuestDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 에셋 매니저 경로로 정의를 찾는다(동기 로드). 없으면 nullptr */
	static UQuestDefinitionDA* Resolve(const FPrimaryAssetId& QuestId);

	/** 에셋 타입 Quest의 모든 ID (SortOrder, 같으면 이름 순) */
	static TArray<FPrimaryAssetId> GetAllQuestIds();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FText DisplayName;

	/** 게시판에 보일 설명 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = "true"))
	FText Description;

	/** 게시판 정렬 (작을수록 위) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	int32 SortOrder = 0;

	/** 이 의뢰의 던전. 이 던전에서 귀환할 때만 완료 판정한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Condition")
	TSoftObjectPtr<UDungeonDefinitionDA> Dungeon;

	/** 먼저 끝내야 하는 의뢰 (비면 처음부터 진행 중) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Condition", meta = (AllowedTypes = "Quest"))
	TArray<FPrimaryAssetId> PrerequisiteQuests;

	/** 조사해야 하는 표식 (Dungeon의 MarkTable 행 이름, 예: BoundaryStone). 같은 행을 두 번 넣으면 두 개 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Condition")
	TArray<FName> RequiredMarks;

	/** 이번 출정에서 처치해야 하는 적 클래스 (보스 BP 등). 같은 클래스를 두 번 넣으면 두 마리 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Condition")
	TArray<TSoftClassPtr<AEnemyChar>> RequiredKills;

	/** 의뢰 완료금. 완료한 지도의 판매가에 더한다(README 7.3 "의뢰 완료금") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Reward", meta = (ClampMin = "0"))
	int32 RewardGold = 0;

	/** 창고에 넣는 보상 아이템 (창 제작서 등. 제작서는 들어오며 제작식 해금) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Reward")
	TArray<FItemStack> RewardItems;

	/** 영구 해금하는 룬 (README 5장 "일부 룬은 의뢰 보상으로 확정 해금") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Reward", meta = (AllowedTypes = "Rune"))
	TArray<FPrimaryAssetId> RewardRunes;

	/** 게시판의 보상 문구. 비면 화면이 RewardGold·RewardItems·RewardRunes로 만든다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Reward", meta = (MultiLine = "true"))
	FText RewardDescription;

	/** 완료 화면 제목 (예: "MVP 완료"). 비면 완료 화면을 띄우지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Completion")
	FText CompletionTitle;

	/** 완료 화면 본문 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest|Completion", meta = (MultiLine = "true"))
	FText CompletionMessage;

	/** 표시 이름 (비면 에셋 이름) */
	FText GetDisplayNameSafe() const;
};
