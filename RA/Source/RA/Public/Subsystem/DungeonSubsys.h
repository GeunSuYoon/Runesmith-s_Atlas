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
/** 층을 (다시) 지었을 때. 출정 시작(1층)과 계단 이동 모두 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDungeonFloorChangedSignature, int32, FloorIndex);
/** 플레이어가 다른 칸으로 들어갔을 때. bFirstVisit은 이번 출정에서 처음 들른 칸인지 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDungeonCellEnteredSignature, FIntPoint, Coord, bool, bFirstVisit);
/** 두 칸 사이 경계가 바뀌었을 때 (금 간 벽 파괴 등) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDungeonEdgeChangedSignature, FIntPoint, Coord, EDungeonDir, Dir, EDungeonEdge, NewEdge);
/** 표식 조사를 마쳤을 때 (칸, 표식 행 이름) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDungeonMarkSurveyedSignature, FIntPoint, Coord, FName, MarkRowName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDungeonCombatLockSignature, FIntPoint, Coord, bool, bLocked);

/**
 * 현재 월드의 격자 던전을 만들고 추적한다.
 * - 던전은 층(UDungeonDefinitionDA::Floors)으로 나뉜다. 한 번에 현재 층 하나만 월드에 지어 두고, 계단(ADungeonStairsAct)으로 옮겨 가면 그 층을 다시 짓는다.
 * - 지형(칸 역할·통로·금 간 벽·모듈·표식·계단 칸)은 MapSeed에서 가른 층 시드만으로, 적·발견물 배치는 RunSeed에서 가른 층 시드만으로 정한다.
 * - 플레이어 폰이 있는 칸을 매 틱 확인해 칸 진입 이벤트와 룬 훅(Event.Rune.RoomEnter)을 보낸다.
 * - 이번 출정의 지도 기록(FDungeonMapRecord: 방문 칸, 조사한 표식)을 가진다. 지도 화면과 귀환·판매(M1-4)가 읽는다.
 */
UCLASS()
class RA_API UDungeonSubsys : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// ---- 생성 (순수 함수. 같은 입력이면 항상 같은 결과) ----

	/** MapSeed로 FloorIndex 층의 지형을 만든다. 실패하면 false (프리셋 테이블이 비었을 때 등) */
	static bool GenerateLayout(const UDungeonDefinitionDA& Definition, int32 MapSeed, int32 FloorIndex, FDungeonLayout& OutLayout);

	/** 층 시드. 1층(0)은 Seed 그대로, 그 아래 층은 Seed와 층 번호로 가른 값 */
	static int32 GetFloorSeed(int32 Seed, int32 FloorIndex);

	/** RunSeed로 그 지형(층)의 적·발견물 배치를 만든다. 층 시드는 안에서 가른다. 지형은 바꾸지 않는다. */
	static void GeneratePlacements(const UDungeonDefinitionDA& Definition, const FDungeonLayout& Layout, int32 RunSeed, TArray<FDungeonPlacement>& OutPlacements);

	/** 0이면 새 무작위 시드(양수)를 돌려준다. 0이 아닌 값은 그대로 돌려준다. */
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

	/**
	 * 보관 지도를 들고 재출정할 때 쓴다 (M1-4). MapSeed = CarriedRecord.MapSeed로 고정하고, RunSeed는 새로(0이면 무작위) 정한다.
	 * BuildDungeon과 같지만, 지도 기록을 비운 직후(1층을 짓기 전에) CarriedRecord의 층별 VisitedCells·SurveyedMarks를 넣는다.
	 * 던전 정의의 bKeepOpenedWallsInMap이 켜져 있으면 OpenedWalls도 넣어, 지난번에 부순 금 간 벽을 처음부터 통로로 짓는다
	 * (끄면 출정마다 다시 막힌다). 그래서 지도 화면은 처음부터 그려진 상태이고,
	 * 조사한 표식은 스폰될 때 조사 완료 모습이며, 판매가는 들고 간 기록 + 이번 기록이다.
	 * 룬 훅 RoomEnter는 지도 기록이 아니라 이번 출정에 들어간 방(RunEnteredRooms)으로 판단한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool BuildDungeonWithMap(UDungeonDefinitionDA* Definition, const FDungeonMapRecord& CarriedRecord, int32 RunSeed, const FTransform& Origin);

	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void ClearDungeon();

	/** 첫 번째 로컬 플레이어 폰을 현재 층 입구 칸 중심으로 옮긴다. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool MovePlayerToEntrance();

	/** 첫 번째 로컬 플레이어 폰을 현재 층의 그 칸 중심으로 옮긴다. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool MovePlayerToCell(FIntPoint Coord);

	/**
	 * 층을 옮긴 뒤 플레이어를 도착한 층의 계단 위에 둔다(2026-12-13 사용자 요청): 지금 층에 있는 계단 중 FromFloor로 이어지는 것
	 * (내려왔으면 올라가는 계단, 올라왔으면 내려가는 계단)의 ADungeonStairsAct::GetArrivalTransform 자리, 방향은 계단 방향.
	 * 계단이 없으면 MovePlayerToCell(FallbackCell).
	 */
	bool MovePlayerToStairs(int32 FromFloor, FIntPoint FallbackCell);

	/**
	 * 다른 층으로 옮긴다. 다음 틱에 현재 층을 지우고 새 층을 지은 뒤, 내려가면 그 층 입구에, 올라가면 그 층 아래층 계단 칸에 플레이어를 둔다.
	 * 계단 액터가 E 입력으로 부른다. 범위 밖이면 false
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool RequestFloorChange(int32 NewFloorIndex);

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

	/**
	 * 현재 층의 칸들을 지도에 드러낸다(탐지 조명탄, M2-5, 본문 T020). 격자 밖·쓰지 않는 칸(Role None)·이미 드러낸 칸은 건너뛰고,
	 * 새로 드러낸 칸을 FDungeonFloorRecord::RevealedCells에 더한다. 하나라도 더했으면 OnCellsRevealed를 보내고 그 수를 반환한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	int32 RevealCells(const TArray<FIntPoint>& Coords);

	// ---- 조회 ----

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool HasDungeon() const { return Layout.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonLayout& GetLayout() const { return Layout; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	UDungeonDefinitionDA* GetDefinition() const { return Definition; }

	/**
	 * 발견물(룬 성소 등)을 썼다고 알린다(2026-11-30 사용자 요청). 이번 출정 동안 그 층을 다시 지어도 사용한 상태로 되살린다.
	 * 이 서브시스템이 스폰한 발견물만 기록된다(테스트 레벨에 직접 놓은 것은 무시).
	 */
	void NotifyPlacementUsed(AActor* PlacedActor);

	/**
	 * 지도 기록(모든 층)에서 조사한 표식의 행 이름(FDungeonMarkRow). 같은 행을 여러 개 조사했으면 여러 번 들어간다 (M3-1 의뢰 조건).
	 * 층 지형이 캐시된 층(지어 본 층, 들고 간 지도에 기록이 있는 층)만 센다.
	 */
	void GetSurveyedMarkRowNames(TArray<FName>& OutRowNames) const;

	/** 보스 배치의 행 이름 (FDungeonPlacement::RowName, 데이터 테이블 행이 아니다) */
	static inline const FName BossPlacementRowName = TEXT("Boss");

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetMapSeed() const { return Layout.MapSeed; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetRunSeed() const { return RunSeed; }

	/** 현재 층 (0 = 1층) */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetCurrentFloor() const { return CurrentFloor; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetNumFloors() const;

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

	/** 현재 층에서 이번 출정에 들른 서로 다른 칸 (처음 들른 순서) */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const TArray<FIntPoint>& GetVisitedCells() const { return GetCurrentFloorRecord().VisitedCells; }

	/** 이번 출정의 지도 기록 (층별 방문 칸·조사한 표식). 판매가 계산(M1-4)은 이 값만 읽으면 된다. */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonMapRecord& GetMapRecord() const { return MapRecord; }

	/** 현재 층의 기록 */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	const FDungeonFloorRecord& GetCurrentFloorRecord() const;

	/** 이번 출정에서 지은 적이 있는 층의 지형 (부순 금 간 벽 반영). 아직 안 간 층이면 nullptr. 지도 화면의 층 넘겨 보기용 */
	const FDungeonLayout* FindFloorLayout(int32 FloorIndex) const;

	/** 그 층의 기록. 범위 밖이면 nullptr */
	const FDungeonFloorRecord* FindFloorRecord(int32 FloorIndex) const;

	/** 현재 층의 그 칸 표식을 조사했는지 */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool IsMarkSurveyed(FIntPoint Coord) const { return GetCurrentFloorRecord().IsSurveyed(Coord); }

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
	FDungeonFloorChangedSignature OnFloorChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonCellEnteredSignature OnCellEntered;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonEdgeChangedSignature OnEdgeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonMarkSurveyedSignature OnMarkSurveyed;

	/** RevealCells로 칸을 새로 드러냈을 때 (지도 화면 갱신용) */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonBuiltSignature OnCellsRevealed;

	/** 전투 잠금이 걸리거나(true) 풀렸을 때(false). 칸 = 잠긴 칸 */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon")
	FDungeonCombatLockSignature OnCombatLockChanged;

	/** 전투 잠금 중인지 (문이 닫혀 있고 그 칸의 적이 남아 있음) */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	bool IsCombatLocked() const { return bCombatLocked; }

	/** 개발용(자동 측정): 적이 대기 중인 칸 하나(보스 칸 우선, 없으면 플레이어에게 가장 가까운 칸). 없으면 false */
	bool GetNextPendingCombatCell(FIntPoint& OutCoord) const;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool BuildDungeonInternal(UDungeonDefinitionDA* InDefinition, int32 MapSeed, int32 InRunSeed, const FTransform& Origin,
		const FDungeonMapRecord* CarriedRecord);

	/** 현재 층 액터를 지우고 FloorIndex 층을 짓는다. 기록은 지우지 않는다. bArriveAtExit = 아래층에서 올라와 그 층의 아래층 계단 칸에 선다 */
	bool BuildFloor(int32 FloorIndex, bool bArriveAtExit = false);
	void DestroySpawnedActors();
	FDungeonFloorRecord* GetCurrentFloorRecordMutable();

	/**
	 * 표식 탐지 (2026-12-03, 가죽 방어구 탐지 반경): MarkDetectInterval마다 플레이어 ASC의 UStatAttrSet::MarkDetectRadius(cm) 안에
	 * 칸 중심이 있는 미조사 표식 칸을 RevealCells로 지도에 드러낸다(지도는 흐린 미리보기로 표식을 그린다). 반경 0이면 아무것도 하지 않는다.
	 */
	void UpdateMarkDetection(const APawn* Pawn, float DeltaTime);

	float MarkDetectTimer = 0.f;
	static constexpr float MarkDetectInterval = 0.25f;
	void SpawnModules();

	/** 그 칸 중심 + 귀환 지점 클래스의 GetSpawnOffset에 귀환 지점(던전 정의 ReturnClass, 비면 기본)을 스폰한다 */
	static AActor* SpawnReturnPoint(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FTransform& Origin, FIntPoint Coord,
		const FActorSpawnParameters& SpawnParams);

	/**
	 * 현재 층에 보스 칸이 있고 이번 출정에서 그 칸 전투를 끝냈으며 층 정의 bReturnPointAfterBoss면 그 칸에 귀환 지점을 놓는다 (M3-1).
	 * UnlockCombatCell(보스 처치 순간)과 BuildFloor(같은 출정에서 층을 다시 지을 때)가 부른다. 층마다 한 번.
	 */
	void SpawnBossReturnPointIfCleared();
	AActor* SpawnPlacement(const FDungeonPlacement& Placement);
	/** SpawnPlacement + 표식이면 InitializeMark (층 생성·전투 후 등장 공용) */
	AActor* SpawnLayoutPlacement(const FDungeonPlacement& Placement);
	void HandleCellEntered(const FIntPoint& Coord);

	/**
	 * 전투 잠금 (던전 정의 bLockCellsDuringCombat). 매 틱:
	 * - 잠겨 있으면 UEnemyEncounterSubsys의 (현재 층, 잠긴 칸) 살아 있는 적이 0일 때 UnlockCombatCell.
	 * - 아니면 플레이어 칸에 대기 중인 적(PendingEnemies)이 있고 플레이어가 네 변에서 LockInsetDistance 이상 안쪽이면
	 *   LockCombatCell: 그 칸의 통로 변마다 문을 스폰한 뒤 대기 중인 적을 스폰한다.
	 */
	void UpdateCombatLock(const APawn* Pawn);
	void LockCombatCell(const FIntPoint& Coord);
	void UnlockCombatCell();
	/** 경계 중앙에 문을 스폰한다(SpawnedActors에 넣는다). 잠금 문·봉쇄 문 공용 */
	AActor* SpawnEdgeDoor(const FIntPoint& Coord, EDungeonDir Dir);
	void SpawnLockDoor(const FIntPoint& Coord, EDungeonDir Dir);

	/**
	 * 미개방 칸 봉쇄 (던전 정의 bSealUnopenedCells, 2026-12-03). 현재 층의 통로 변마다 양쪽 칸이 모두 열리지 않았으면 봉쇄 문을 두고,
	 * 하나라도 열렸으면 문을 연다. BuildFloor 끝·OpenCell·SetEdge(금 간 벽 파괴) 때 부른다.
	 */
	void RefreshSealDoors();

	/** 칸을 연다(이번 출정·층 기록 RunFloorStates.OpenedCells) → RefreshSealDoors. 이미 열렸으면 무시 */
	void OpenCell(const FIntPoint& Coord);

	bool IsCellOpened(const FIntPoint& Coord) const;

	/** 경계 하나의 키: 남·서 변은 이웃 칸의 북·동 변으로 바꾼다 (X, Y, 0 = 북 / 1 = 동) */
	static FIntVector MakeEdgeKey(const FIntPoint& Coord, EDungeonDir Dir);
	void ResetCombatLock();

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

	/**
	 * 이번 출정에서 들어간 방 (X, Y, 층). RoomEnter 훅을 출정마다 방당 1회로 제한할 때 쓴다(bRoomEnterOnRevisit가 false일 때).
	 * 들고 간 지도의 방문 기록과 섞이지 않게 MapRecord와 따로 둔다. BuildDungeon·BuildDungeonWithMap·ClearDungeon 때 비운다.
	 */
	TSet<FIntVector> RunEnteredRooms;

	/** 층별 지형 사본 (이번 출정에서 지은 층만 유효). 현재 층은 Layout과 같게 유지한다. */
	TArray<FDungeonLayout> FloorLayouts;

	int32 CurrentFloor = 0;
	int32 BaseMapSeed = 0;
	int32 PendingFloor = INDEX_NONE;
	/** 층 이동이 로딩 화면 뒤에서 기다리는 중 (2026-12-13) */
	bool bFloorChangeLoading = false;
	FIntPoint PlayerCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	bool bHasPlayerCell = false;

	/** 전투 잠금: 아직 스폰하지 않은 적 배치(현재 층, 칸별). BuildFloor 때 다시 채운다 */
	TMap<FIntPoint, TArray<FDungeonPlacement>> PendingEnemies;

	/** 전투 잠금: 적이 있는 칸의 발견물(룬 성소 등)과 표식. 그 칸 잠금이 풀릴 때(UnlockCombatCell) 스폰한다 */
	TMap<FIntPoint, TArray<FDungeonPlacement>> PendingRewards;

	/**
	 * 이번 출정에서 층별로 전투를 끝낸 칸과 사용한 발견물 번호(2026-11-30 사용자 요청: 다른 층에 갔다 와도 적이 다시 나오거나 성소가 되살아나지 않게).
	 * 키 = 층. BuildFloor가 끝낸 칸의 적은 스폰하지 않고(발견물·표식은 바로 놓는다), 사용한 발견물은 RestoreUsed로 사용한 상태로 놓는다.
	 * 들고 간 지도와 섞지 않는다(재출정은 새 RunSeed). ClearDungeon 때 비운다.
	 */
	struct FFloorRunState
	{
		TSet<FIntPoint> ClearedCells;
		TSet<int32> UsedPlacements;
		/** 열린 칸(봉쇄 문이 열린 칸, 2026-12-03) */
		TSet<FIntPoint> OpenedCells;
	};
	TMap<int32, FFloorRunState> RunFloorStates;

	/** 지금 층에 스폰한 발견물 → 배치 번호 */
	TMap<TWeakObjectPtr<AActor>, int32> SpawnedPlacementIndices;

	/** 전투 잠금 중 닫힌 문 (SpawnedActors에도 들어 있다) */
	UPROPERTY()
	TArray<TObjectPtr<AActor>> LockDoors;

	FIntPoint LockedCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	bool bCombatLocked = false;

	/** 나눠 하는 전투 해제 (bStaggerCombatUnlock): 해제한 칸과 다음에 할 단계(0 = 없음, 2 = 문 열기, 3 = 발견물) */
	FIntPoint StagedUnlockCell = FIntPoint(INDEX_NONE, INDEX_NONE);
	int32 StagedUnlockStep = 0;
	void TickStagedUnlock();
	/** 전투 중 미리 보이기: 잠긴 칸의 이웃 중 아직 숨긴 칸 하나를 보이게 한다 */
	void PreRevealLockedNeighbor();
	void OpenLockDoors();
	void FinishUnlockRewards(const FIntPoint& Coord);

	/** 봉쇄 문 (경계 키 → 문, SpawnedActors에도 들어 있다) */
	TMap<FIntVector, TWeakObjectPtr<AActor>> SealDoors;

	/** 현재 층에 보스방 귀환 지점을 놓았는지 (BuildFloor 때 false) */
	bool bBossReturnSpawned = false;

	// ---- 칸 모듈 필요할 때 짓기 (던전 정의 bSpawnModulesOnDemand, 2026-12-07 사용자 결정) ----

	/** 이번 층을 필요할 때 짓기로 지었는지 (BuildFloor 때 정한다) */
	bool bOnDemandModules = false;

	/** 층에 도착하는 칸(입구, 올라온 경우 아래층 계단 칸). 열린 칸처럼 그 칸과 이웃을 바로 짓는다 */
	FIntPoint ArrivalCell = FIntPoint(INDEX_NONE, INDEX_NONE);

	/** 지은 칸 → 보이는지(false = 미리 숨긴 채 지음) */
	TMap<FIntPoint, bool> BuiltCells;

	/** 칸에 딸린 액터(모듈·계단·귀환 지점·발견물·표식). 숨김을 풀 때 함께 푼다 */
	TMap<FIntPoint, TArray<TWeakObjectPtr<AActor>>> CellActors;

	/** 금 간 벽 액터 (경계 키 → 벽). 양쪽 칸 중 하나라도 보이면 보인다 */
	TMap<FIntVector, TWeakObjectPtr<AActor>> EdgeWalls;

	/** 아직 짓지 않은 칸의 발견물·표식(적 없는 칸). 그 칸을 지을 때 놓는다 */
	TMap<FIntPoint, TArray<FDungeonPlacement>> DeferredPlacements;

	/** 숨긴 채 미리 지을 칸 (Tick이 HiddenModuleSpawnsPerTick개씩) */
	TArray<FIntPoint> HiddenBuildQueue;

	/** 필요할 때 짓기: 보일 칸은 바로 짓거나 숨김을 풀고, 미리 지을 칸은 대기열에 넣는다. BuildFloor·OpenCell·SetEdge·칸 진입 때 */
	void UpdateModuleStreaming();
	/** 칸 하나를 짓는다(이미 지었으면 bVisible일 때 숨김만 푼다): 모듈 → 계단·귀환 지점 → 금 간 벽 → 대기 중인 발견물·표식 */
	void BuildCell(const FIntPoint& Coord, bool bVisible);
	void SetCellVisible(const FIntPoint& Coord);
	bool IsCellBuilt(const FIntPoint& Coord) const { return !bOnDemandModules || BuiltCells.Contains(Coord); }
	bool IsCellVisible(const FIntPoint& Coord) const;
	/** 통로·금 간 벽으로 이어진 활성 이웃 칸 */
	void GetConnectedNeighbors(const FIntPoint& Coord, TArray<FIntPoint>& OutNeighbors) const;
	/** 숨김 대기열을 HiddenModuleSpawnsPerTick개 처리 */
	void ProcessHiddenBuildQueue();

	/** 칸 하나의 모듈을 스폰한다(미리보기·전체 짓기·필요할 때 짓기 공용) */
	/** 게임 월드면 오브젝트 풀에서 꺼내고(UObjectPoolSubsys), 에디터 미리보기처럼 풀이 없으면 SpawnActor (2026-12-13) */
	static AActor* SpawnOrAcquire(UWorld* World, UClass* ActorClass, const FTransform& Transform, const FActorSpawnParameters& SpawnParams);

	static ADungeonModuleAct* SpawnCellModule(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FDungeonCell& Cell, const FTransform& Origin,
		const FActorSpawnParameters& SpawnParams, bool bFillCrackedWalls);
	/** 그 칸이 계단·1층 입구면 계단·귀환 지점을 스폰한다 */
	static void SpawnCellFixtures(UWorld* World, const UDungeonDefinitionDA& InDefinition, const FDungeonLayout& InLayout, const FIntPoint& Coord,
		const FTransform& Origin, const FActorSpawnParameters& SpawnParams, TArray<AActor*>& OutActors);
	/** 경계 중앙에 금 간 벽 액터를 스폰한다 (Dir = 북·동) */
	static AActor* SpawnCrackedWall(UWorld* World, UClass* CrackedWallClass, const UDungeonDefinitionDA& InDefinition, const FIntPoint& Coord, EDungeonDir Dir,
		const FTransform& Origin, const FActorSpawnParameters& SpawnParams);
};
