#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Data/DungeonLayout.h"
#include "DungeonSubsys.generated.h"

class UDungeonDefinitionDA;
class ADungeonModuleAct;
struct FActorSpawnParameters;
struct FDungeonMarkRow;

DECLARE_LOG_CATEGORY_EXTERN(LogDungeon, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonBuiltSignature);
/** 플레이어가 다른 칸으로 들어갔을 때. bFirstVisit은 이번 출정에서 처음 들른 칸인지 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDungeonCellEnteredSignature, FIntPoint, Coord, bool, bFirstVisit);
/** 두 칸 사이 경계가 바뀌었을 때 (금 간 벽 파괴 등) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDungeonEdgeChangedSignature, FIntPoint, Coord, EDungeonDir, Dir, EDungeonEdge, NewEdge);
/** 표식 조사를 마쳤을 때 (칸, 표식 행 이름) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDungeonMarkSurveyedSignature, FIntPoint, Coord, FName, MarkRowName);

/**
 * 현재 월드의 격자 던전을 만들고 추적한다.
 * - 지형(칸 역할·통로·금 간 벽·모듈·표식)은 MapSeed만으로, 적·발견물 배치는 RunSeed만으로 정한다.
 * - 플레이어 폰이 있는 칸을 매 틱 확인해 칸 진입 이벤트와 룬 훅(Event.Rune.RoomEnter)을 보낸다.
 * - 이번 출정의 지도 기록(FDungeonMapRecord: 방문 칸, 조사한 표식)을 가진다. 지도 화면과 귀환·판매(M1-4)가 읽는다.
 */
UCLASS()
class RA_API UDungeonSubsys : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// ---- 생성 (순수 함수. 같은 입력이면 항상 같은 결과) ----

	/** MapSeed로 지형을 만든다. 실패하면 false (프리셋 테이블이 비었을 때 등) */
	static bool GenerateLayout(const UDungeonDefinitionDA& Definition, int32 MapSeed, FDungeonLayout& OutLayout);

	/** RunSeed로 적·발견물 배치를 만든다. 지형은 바꾸지 않는다. */
	static void GeneratePlacements(const UDungeonDefinitionDA& Definition, const FDungeonLayout& Layout, int32 RunSeed, TArray<FDungeonPlacement>& OutPlacements);

	/** 0이면 새 무작위 시드(0이 아닌 값)를 돌려준다. */
	static int32 ResolveSeed(int32 Seed);

	/** 지형 요약 한 줄 (MapSeed, 프리셋, 지형 CRC, 표식 수). 로그·에디터 미리보기용 */
	static FString DescribeLayout(const FDungeonLayout& Layout);

	/** Origin을 (0,0) 칸 중심으로 했을 때 칸 중심의 월드 위치 */
	static FVector GridToWorld(const FTransform& Origin, float CellSize, FIntPoint Coord);

	/**
	 * 지형의 칸 모듈과 금 간 벽 액터를 스폰한다. 게임(BuildDungeon)과 에디터 미리보기(ADungeonGridAct)가 함께 쓴다.
	 * 스폰한 액터를 OutActors에 더한다.
	 */
	static void SpawnLayoutModules(UWorld* World, const UDungeonDefinitionDA& Definition, const FDungeonLayout& Layout, const FTransform& Origin,
		const FActorSpawnParameters& SpawnParams, TArray<AActor*>& OutActors);

	// ---- 월드 배치 ----

	/**
	 * 지형을 만들고 칸마다 모듈을, 칸 안에 표식·적·발견물을 스폰한다. 이미 만든 던전이 있으면 먼저 지운다.
	 * @param MapSeed 0이면 Definition->MapSeed, 그것도 0이면 무작위
	 * @param RunSeed 0이면 무작위
	 * @param Origin  (0,0) 칸 중심이 놓일 위치와 회전 (바닥 윗면 높이)
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool BuildDungeon(UDungeonDefinitionDA* Definition, int32 MapSeed, int32 RunSeed, const FTransform& Origin);

	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void ClearDungeon();

	/** 첫 번째 로컬 플레이어 폰을 입구 칸 중심으로 옮긴다. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool MovePlayerToEntrance();

	/**
	 * 두 칸 사이 경계를 바꾸고 OnEdgeChanged를 보낸다. 금 간 벽 파괴(M1-3)가 Passage로 바꿀 때 쓴다.
	 * 모듈 메시는 바꾸지 않는다. 벽 액터는 호출한 쪽이 직접 없앤다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool SetEdge(FIntPoint Coord, EDungeonDir Dir, EDungeonEdge NewEdge);

	/**
	 * 그 칸의 표식을 조사 완료로 기록하고 OnMarkSurveyed를 보낸다. 표식 액터(ADungeonMarkAct)가 E 입력으로 부른다.
	 * 표식이 없거나 이미 조사했으면 false. 같은 표식은 한 번만 기록된다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool SurveyMark(FIntPoint Coord);

	// ---- 조회 ----

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool HasDungeon() const { return Layout.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonLayout& GetLayout() const { return Layout; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	UDungeonDefinitionDA* GetDefinition() const { return Definition; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetMapSeed() const { return Layout.MapSeed; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetRunSeed() const { return RunSeed; }

	/** 격자 밖이면 false */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool GetCell(FIntPoint Coord, FDungeonCell& OutCell) const;

	/** 칸 중심의 월드 위치 (바닥 윗면 높이) */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	FVector CellToWorld(FIntPoint Coord) const;

	/** 월드 위치가 속한 칸. 격자 밖이면 false */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool WorldToCell(const FVector& WorldLocation, FIntPoint& OutCoord) const;

	/** 플레이어가 마지막으로 들어간 칸. 아직 없으면 false */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool GetPlayerCell(FIntPoint& OutCoord) const;

	/** 이번 출정에서 들른 서로 다른 칸 (처음 들른 순서) */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const TArray<FIntPoint>& GetVisitedCells() const { return MapRecord.VisitedCells; }

	/** 이번 출정의 지도 기록 (방문 칸·조사한 표식). 판매가 계산(M1-4)은 이 값만 읽으면 된다. */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonMapRecord& GetMapRecord() const { return MapRecord; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool IsMarkSurveyed(FIntPoint Coord) const { return MapRecord.IsSurveyed(Coord); }

	/**
	 * 월드 위치를 격자 좌표(실수)로 바꾼다. 칸 중심이 정수 좌표다. (X = 북, Y = 동)
	 * 지도 화면이 플레이어 위치를 칸 안의 점으로 그릴 때 쓴다. 던전이 없으면 false.
	 */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool WorldToGridPosition(const FVector& WorldLocation, FVector2D& OutGridPosition) const;

	/** 표식 행 (던전 정의의 MarkTable). 없으면 nullptr */
	const FDungeonMarkRow* FindMarkRow(FName RowName) const;

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	ADungeonModuleAct* GetModuleAt(FIntPoint Coord) const;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonBuiltSignature OnDungeonBuilt;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonCellEnteredSignature OnCellEntered;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonEdgeChangedSignature OnEdgeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonMarkSurveyedSignature OnMarkSurveyed;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void SpawnModules();
	AActor* SpawnPlacement(const FDungeonPlacement& Placement);
	void HandleCellEntered(const FIntPoint& Coord);

	UPROPERTY()
	TObjectPtr<UDungeonDefinitionDA> Definition;

	FDungeonLayout Layout;
	int32 RunSeed = 0;
	FTransform GridOrigin = FTransform::Identity;

	UPROPERTY()
	TArray<TObjectPtr<ADungeonModuleAct>> Modules;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedActors;

	FDungeonMapRecord MapRecord;
	FIntPoint PlayerCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	bool bHasPlayerCell = false;
};
