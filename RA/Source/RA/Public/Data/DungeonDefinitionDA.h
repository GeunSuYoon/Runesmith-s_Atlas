#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Data/DungeonLayout.h"
#include "Data/ObjectPoolDS.h"
#include "DungeonDefinitionDA.generated.h"

class ADungeonModuleAct;
class ADungeonStairsAct;
class ADungeonReturnAct;
class ADungeonDoorAct;
class AEnemyChar;
class UTexture2D;
class URuneChoicePoolDA;
class UNiagaraSystem;

/** 거점 "새 지도로 출정"을 무료로 할 수 있는 조건 (2026-12-03 사용자 결정) */
UENUM(BlueprintType)
enum class ENewMapFreeRule : uint8
{
	/** 늘 NewMapPrice를 낸다 */
	None,
	/** 보관함·정산 대기에 어느 던전 지도도 없으면 무료 (첫 던전: 지도를 모두 잃어도 다시 출정할 수 있게) */
	WhenNoMaps,
	/** 출정 목록(UExpeditionDS::ExpeditionDungeons)에 처음 열리면 빈 지도 1장을 보관함에 한 번 넣어 준다. 새 지도는 늘 유료 */
	GrantOnUnlock
};

/**
 * 격자 프리셋 한 행. 던전 정의의 GridPresetTable에 들어간다.
 * MapSeed가 Weight 비율로 행 하나를 고르고, 그 행의 수치로 지형을 만든다.
 */
USTRUCT(BlueprintType)
struct RA_API FDungeonGridPresetRow : public FTableRowBase
{
	GENERATED_BODY()

	/** MapSeed가 이 프리셋을 고를 비중 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** 격자 크기 (X = 북쪽 칸 수, Y = 동쪽 칸 수) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	FIntPoint GridSize = FIntPoint(6, 6);

	/** 입구 칸 좌표 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	FIntPoint EntranceCoord = FIntPoint(0, 0);

	/** 쓰는 칸 수의 최소·최대 (입구 포함). 이 범위에서 MapSeed가 고른다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	int32 MinActiveCells = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	int32 MaxActiveCells = 28;

	/** 길을 넓힐 때 마지막에 연 칸에서 이어 나갈 확률. 높을수록 굽은 긴 갱도, 낮을수록 가지가 많은 모양 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0", ClampMax = "1"))
	float WindingChance = 0.6f;

	/** 이웃한 두 칸 사이에 고리 모양 일반 통로를 하나 더 뚫을 확률 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0", ClampMax = "1"))
	float LoopPassageChance = 0.1f;

	/** 금 간 벽 개수 (후보가 모자라면 있는 만큼) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0"))
	int32 CrackedWallCount = 2;

	/** 금 간 벽 후보 조건: 두 칸 사이를 일반 통로로 돌아가는 최단 칸 수가 이 값 이상이어야 한다. (지름길 가치) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "2"))
	int32 MinCrackedWallDetour = 4;

	/** 필수 칸은 입구에서 이 칸 수 이상 떨어진 곳을 우선 고른다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	int32 RequiredMinDistance = 5;

	/** 입구·필수 칸이 아닌 칸이 방(채굴실)이 될 확률. 나머지는 통로(갱도) 칸 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0", ClampMax = "1"))
	float ChamberChance = 0.35f;

	/** 필수가 아닌 표식 개수 (MapSeed로 고정) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Marks", meta = (ClampMin = "0"))
	int32 OptionalMarkCount = 3;

	/** 칸마다 적 무리가 생길 확률 (RunSeed. 입구 제외) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float EnemyCellChance = 0.5f;

	/** 적 무리 한 칸의 마릿수 범위 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinEnemiesPerCell = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxEnemiesPerCell = 3;

	/** 칸마다 발견물(부산물 더미, 룬 성소 등)이 생길 확률 (RunSeed. 입구 제외) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float DiscoveryCellChance = 0.2f;
};

/** 표식 한 행. 던전 정의의 MarkTable에 들어간다. */
USTRUCT(BlueprintType)
struct RA_API FDungeonMarkRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 지도에 찍히는 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FText DisplayName;

	/** 지도에 찍히는 기호 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	TSoftObjectPtr<UTexture2D> MapIcon;

	/** 월드에 놓을 표식 액터. 비어 있으면 위치만 기록한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	TSoftClassPtr<AActor> ActorClass;

	/** 필수 표식(의뢰 목표, 경계석 등)이면 매 지형에 하나씩 필수 칸에 놓는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	bool bRequired = false;

	/** 필수가 아닌 표식을 고를 비중 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/** 적·발견물 한 행. 던전 정의의 EnemyTable, DiscoveryTable에 들어간다. */
USTRUCT(BlueprintType)
struct RA_API FDungeonSpawnRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSoftClassPtr<AActor> ActorClass;

	/** RunSeed가 이 행을 고를 비중 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/** 칸 역할별 모듈 후보 */
USTRUCT(BlueprintType)
struct RA_API FDungeonModuleEntry
{
	GENERATED_BODY()

	/** 이 모듈을 쓸 칸 역할 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Module")
	EDungeonCellRole Role = EDungeonCellRole::Corridor;

	/** 칸에 배치할 모듈 액터 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Module")
	TSubclassOf<ADungeonModuleAct> ModuleClass;

	/** 같은 역할 후보 중 MapSeed가 고를 비중 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Module", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** 들어가면 룬 훅 OnRoomEnter를 보내는 방인지 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Module")
	bool bIsRoom = false;
};

/** 층 하나. 던전 정의의 Floors에 위에서부터(1층 = 인덱스 0) 넣는다. */
USTRUCT(BlueprintType)
struct RA_API FDungeonFloorDef
{
	GENERATED_BODY()

	/** 지도 화면에 보이는 층 이름 (예: 1층, 보스층) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor")
	FText DisplayName;

	/** 이 층의 격자 프리셋 테이블 (행 구조 FDungeonGridPresetRow). 비우면 던전 정의의 GridPresetTable */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.DungeonGridPresetRow"))
	TObjectPtr<UDataTable> GridPresetTable;

	/** 필수 표식(경계석 등)을 이 층에 놓는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor")
	bool bPlaceRequiredMarks = false;

	/** 선택 표식을 이 층에 놓는다 (개수는 프리셋의 OptionalMarkCount) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor")
	bool bPlaceOptionalMarks = true;

	/** 보스층 표시. 보스 배치(M3-1)가 읽는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor")
	bool bIsBossFloor = false;

	/**
	 * 보스층의 보스 (M3-1). bIsBossFloor이고 비어 있지 않으면 입구에서 가장 먼 칸(FDungeonLayout::BossCoord) 중심에 하나 놓는다.
	 * 전투 잠금이 켜진 던전이면 다른 적처럼 그 칸에 들어갈 때 문을 닫고 스폰한다. 보스 BP는 AEnemyChar::bIsBoss를 켠다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor", meta = (EditCondition = "bIsBossFloor"))
	TSoftClassPtr<AEnemyChar> BossClass;

	/**
	 * 보스를 처치하면(보스 칸 전투 잠금이 풀리면) 그 칸에 귀환 지점(던전 정의 ReturnClass)을 놓는다 (M3-1, 2026-12-02 사용자 결정).
	 * 같은 출정에서 층을 다시 지어도 처치한 보스 칸이면 바로 놓는다. 전투 잠금(bLockCellsDuringCombat)이 꺼진 던전에서는 동작하지 않는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floor", meta = (EditCondition = "bIsBossFloor"))
	bool bReturnPointAfterBoss = true;
};

/**
 * 던전 정의. 던전마다 에셋 하나를 만든다. (DA_Dungeon_OldMine ...) README 8.1
 * 생성 로직(UDungeonSubsys)은 공통이고, 던전별 차이는 이 데이터로만 둔다.
 */
UCLASS(BlueprintType)
class RA_API UDungeonDefinitionDA : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon")
	FText DisplayName;

	/**
	 * 지도 없이 출정할 때의 MapSeed. 0이면 출정마다 새 지형을 만든다.
	 * 지도를 들고 출정하면 지도의 MapSeed가 이 값보다 우선한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon")
	int32 MapSeed = 0;

	/**
	 * 층 구성 (위에서부터, 1층 = 인덱스 0). 비어 있으면 GridPresetTable 하나로 된 1개 층 던전이다.
	 * 마지막 층이 아니면 층마다 아래층 계단 칸(Exit)이 생기고, 2층부터는 입구에 위층 계단이 놓인다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floors")
	TArray<FDungeonFloorDef> Floors;

	/** 계단 액터. 비우면 ADungeonStairsAct 기본 모습 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floors")
	TSoftClassPtr<ADungeonStairsAct> StairsClass;

	/** 귀환 지점 액터 (1층 입구에 놓인다). 비우면 ADungeonReturnAct 기본 모습 (M1-4) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Floors")
	TSoftClassPtr<ADungeonReturnAct> ReturnClass;

	/** 이 던전으로 출정할 때 여는 레벨. 레벨에는 ADungeonGridAct가 하나 있어야 한다. (M1-4, UExpeditionSubsys) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon")
	TSoftObjectPtr<UWorld> DungeonLevel;

	/** 층 수 (Floors가 비면 1) */
	int32 GetNumFloors() const { return FMath::Max(Floors.Num(), 1); }

	/** 층 정의. Floors가 비었거나 범위 밖이면 nullptr */
	const FDungeonFloorDef* GetFloor(int32 FloorIndex) const { return Floors.IsValidIndex(FloorIndex) ? &Floors[FloorIndex] : nullptr; }

	/**
	 * 화면에 보일 던전 이름. DisplayName이 있으면 그것, 없으면 에셋 이름, 참조가 비었으면 빈 문구.
	 * 지도 화면·거점 화면이 공통으로 쓴다. 소프트 참조는 필요하면 동기 로드한다.
	 */
	static FText GetDisplayNameSafe(const TSoftObjectPtr<UDungeonDefinitionDA>& Dungeon);

	/** 그 층이 쓰는 격자 프리셋 테이블 */
	UDataTable* GetGridPresetTable(int32 FloorIndex) const;

	/** 기본 격자 프리셋 테이블 (행 구조 FDungeonGridPresetRow). 층 정의가 따로 지정하지 않은 층이 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grid", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.DungeonGridPresetRow"))
	TObjectPtr<UDataTable> GridPresetTable;

	/** 한 칸의 한 변 길이 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "100"))
	float CellSize = 1600.f;

	/** 칸 역할별 모듈 후보. 역할에 맞는 후보가 없으면 ADungeonModuleAct 기본 모듈을 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grid")
	TArray<FDungeonModuleEntry> Modules;

	/** 금 간 벽 액터. 경계 중앙에 놓인다. 비어 있으면 모듈이 색만 다른 벽으로 막는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grid")
	TSoftClassPtr<AActor> CrackedWallClass;

	/** 표식 테이블 (행 구조 FDungeonMarkRow). MapSeed로 배치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Marks", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.DungeonMarkRow"))
	TObjectPtr<UDataTable> MarkTable;

	/** 적 테이블 (행 구조 FDungeonSpawnRow). RunSeed로 배치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.DungeonSpawnRow"))
	TObjectPtr<UDataTable> EnemyTable;

	/** 발견물 테이블 (행 구조 FDungeonSpawnRow). RunSeed로 배치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn", meta = (RequiredAssetDataTags = "RowStructure=/Script/RA.DungeonSpawnRow"))
	TObjectPtr<UDataTable> DiscoveryTable;

	/** 적·발견물이 놓이는 범위: 칸 중심에서 (CellSize / 2) × 이 비율 안 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0", ClampMax = "1"))
	float SpawnAreaRatio = 0.6f;

	/** 적·발견물·표식을 바닥에서 띄워 놓는 높이 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float SpawnHeight = 100.f;

	/** 지도 판매가: 방문한 서로 다른 칸 하나당 골드 (README 7.3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map Value", meta = (ClampMin = "0"))
	int32 GoldPerVisitedCell = 0;

	/** 지도 판매가: 조사한 표식 하나당 골드 (README 7.3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map Value", meta = (ClampMin = "0"))
	int32 GoldPerSurveyedMark = 0;

	/** 지도 판매가: 부순 서로 다른 금 간 벽 하나당 골드. 지도에 지름길이 기록된 값어치다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map Value", meta = (ClampMin = "0"))
	int32 GoldPerOpenedWall = 0;

	/** 거점에서 "새 지도로 출정"할 때 내는 골드 (2026-12-03 사용자 결정). 무료 조건은 NewMapFreeRule */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "New Map", meta = (ClampMin = "0"))
	int32 NewMapPrice = 50;

	/** 새 지도를 무료로 주는 조건. 첫 던전(옛 광산) = WhenNoMaps, 이후 지역 = GrantOnUnlock */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "New Map")
	ENewMapFreeRule NewMapFreeRule = ENewMapFreeRule::GrantOnUnlock;

	/**
	 * true면 부순 금 간 벽이 지도에 남는다: 보관 지도로 재출정할 때 그 벽을 처음부터 통로로 짓는다.
	 * false면 출정마다 금 간 벽이 다시 막힌다(판매가의 벽 항목은 이번 출정에서 부순 벽만 센다).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Map Value")
	bool bKeepOpenedWallsInMap = true;

	/** true면 이미 들른 방에 다시 들어가도 OnRoomEnter를 보낸다. false면 출정마다 방당 1회 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Hook")
	bool bRoomEnterOnRevisit = false;

	/**
	 * 전투 잠금 (2026-11-30 사용자 결정). true면 적은 층을 지을 때 스폰하지 않고, 플레이어가 적이 배치된 칸 안으로
	 * LockInsetDistance 이상 들어오면 그 칸의 통로를 모두 문(DoorClass)으로 막은 뒤 적을 스폰한다.
	 * 칸의 적이 모두 죽으면 문이 열린다. 잠긴 동안에는 계단으로 층을 옮길 수 없다. false면 예전처럼 층을 지을 때 모두 스폰한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock")
	bool bLockCellsDuringCombat = true;

	/**
	 * 전투 해제를 세 프레임에 나눈다 (2026-12-13 사용자 요청, 첫 전투 해제 끊김).
	 * 1프레임: 문은 닫힌 채 새로 이웃이 될 칸을 보이게 한다 → 2프레임: 잠금 문·봉쇄 문을 연다 → 3프레임: 전투 후 발견물·표식을 놓는다.
	 * 끄면 예전처럼 한 프레임에 모두 한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (EditCondition = "bLockCellsDuringCombat"))
	bool bStaggerCombatUnlock = true;

	/**
	 * 전투 중 미리 보이기 (2026-12-13): 잠긴 칸이 열리면 보일 이웃 칸을, 잠금 문이 닫혀 있는 전투 동안 한 틱에 한 칸씩 미리 보이게 한다.
	 * 전투가 끝나는 순간 여러 칸을 한꺼번에 화면에 올리던 비용을 전투 중 여러 프레임에 나눈다. 필요할 때 짓기(bSpawnModulesOnDemand)일 때만.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (EditCondition = "bLockCellsDuringCombat"))
	bool bPreRevealDuringCombat = true;

	/** 잠금 문 클래스. 비우면 ADungeonDoorAct 기본 문 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (EditCondition = "bLockCellsDuringCombat"))
	TSoftClassPtr<ADungeonDoorAct> DoorClass;

	/** 플레이어가 칸의 네 변에서 모두 이 거리(cm) 이상 안쪽에 있어야 잠근다. 통로에 선 채 문에 끼지 않게 한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (ClampMin = "0", EditCondition = "bLockCellsDuringCombat"))
	float LockInsetDistance = 250.f;

	/**
	 * 미개방 칸 봉쇄 (2026-12-03 사용자 결정: 3인칭이 되며 통로 너머가 다 보였다). true면 모든 통로를 문(DoorClass)으로 막아 두고,
	 * 칸이 열리면(적 없는 칸은 들어간 순간, 적이 있는 칸은 전투를 끝낸 순간) 그 칸의 통로 문을 연다.
	 * 통로 하나는 양쪽 칸 중 하나라도 열려 있으면 열린다. false면 예전처럼 통로가 처음부터 열려 있다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock")
	bool bSealUnopenedCells = true;

	/**
	 * 칸 모듈을 필요할 때만 짓기 (2026-12-07 사용자 결정, M3-4). true면 층을 지을 때 모든 칸을 스폰하지 않고,
	 * 열린 칸 + 그 칸과 통로·금 간 벽으로 이어진 바로 옆 칸(= 눈에 보일 수 있는 칸)만 스폰한다. 칸이 열릴 때 새로 이웃이 된 칸을 짓는다.
	 * 칸에 딸린 액터(계단·귀환 지점·금 간 벽·적 없는 칸의 발견물·표식)도 그 칸을 지을 때 놓는다. 적은 그대로 전투 잠금 때 스폰한다.
	 * bSealUnopenedCells가 꺼져 있으면(통로 너머가 다 보이면) 이 값과 관계없이 모두 짓는다. 지형·시드·지도 기록은 그대로 한 번에 만든다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (EditCondition = "bSealUnopenedCells"))
	bool bSpawnModulesOnDemand = true;

	/**
	 * 필요할 때 짓기: 보이는 칸 바깥으로 이만큼(연결 단계 수) 더 미리 숨긴 채 지어 둔다. 문이 열리는 순간에는 숨김만 풀고,
	 * 새로 미리 지을 칸은 다음 틱부터 HiddenModuleSpawnsPerTick개씩 나눠 스폰해 한 프레임에 몰리지 않게 한다. 0이면 미리 짓지 않는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (ClampMin = "0", ClampMax = "4", EditCondition = "bSpawnModulesOnDemand"))
	int32 ModulePrebuildDepth = 1;

	/** 필요할 때 짓기: 숨긴 채 미리 지을 칸을 한 틱에 최대 몇 개 스폰할지. 0이면 한 번에 모두 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Lock", meta = (ClampMin = "0", EditCondition = "bSpawnModulesOnDemand"))
	int32 HiddenModuleSpawnsPerTick = 2;

	/**
	 * 오브젝트 풀 웜업 (2026-12-13 사용자 결정): 던전에 들어갈 때(로딩 화면 동안) 이 클래스들을 개수만큼 미리 만들어 풀에 둔다.
	 * 칸 모듈·문·계단·귀환 지점·금 간 벽·표식·성소·적 등 IPoolableIntf를 구현한 클래스만 쓰인다. 모자라면 쓰는 순간 새로 만들어 풀에 더한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool")
	TArray<FPoolWarmupEntry> PoolWarmup;

	/**
	 * 이펙트 예열 (2026-12-13 사용자 결정): 이 던전에서 쓰는 나이아가라(적 사망·타격·룬 효과·보스 연출 등).
	 * 웜업 끝에 로딩 화면 아래에서 카메라 앞에 한 번 띄워(UObjectPoolDS::EffectPrewarmFrames) 처음 그릴 때의 끊김을 미리 치른다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool")
	TArray<TSoftObjectPtr<UNiagaraSystem>> PrewarmEffects;

	/**
	 * 이 던전의 임시 룬 3지선다 후보 풀 (M2-1). 룬 성소(풀을 따로 지정하지 않은 것)와 전투 보상이 쓴다.
	 * 비우면 이 던전에서는 3지선다가 열리지 않는다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	TObjectPtr<URuneChoicePoolDA> RuneChoicePool;

	/**
	 * 한 출정(던전 레벨에 들어가서 나올 때까지) 동안 쓸 수 있는 3지선다 전체 리롤 횟수. 성소·전투 보상이 함께 쓴다.
	 * 리롤하면 지금 보이는 후보를 빼고 새로 뽑는다(URuneChoiceSubsys::RerollRuneChoice).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice", meta = (ClampMin = "0"))
	int32 RuneChoiceRerolls = 2;

	/**
	 * 전투 보상 3지선다 확률 (M2-4). 한 칸에 놓인 적 무리를 모두 처치하면(UEnemyEncounterSubsys "칸 정리")
	 * 이 확률로 URuneChoiceSubsys::RequestCombatRewardChoice를 부른다. 같은 칸은 출정마다 한 번만 판정한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice", meta = (ClampMin = "0", ClampMax = "1"))
	float CombatRewardChance = 0.5f;

	/** 켜면 방(bIsRoom) 칸을 정리했을 때만 전투 보상을 판정한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rune Choice")
	bool bCombatRewardRoomsOnly = false;

	/**
	 * 이 던전에서 적의 거리 조절 수치(AEnemyChar RetreatDistance·KeepDistance·OrbitDistance)에 곱하는 배율.
	 * 어려운 던전일수록 크게 두면 원거리 적이 더 일찍·더 멀리 물러나고 둘레형 적이 더 넓게 돈다. 1 = 적 BP 값 그대로.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float EnemyPositioningScale = 1.f;
};
