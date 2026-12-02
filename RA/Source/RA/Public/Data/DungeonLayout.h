#pragma once

#include "CoreMinimal.h"
#include "DungeonLayout.generated.h"

/** 격자 칸의 역할. MapSeed가 정한다. */
UENUM(BlueprintType)
enum class EDungeonCellRole : uint8
{
	/** 쓰지 않는 칸 (격자 밖 영역) */
	None,
	/** 입구. 귀환 지점이며 적·발견물을 두지 않는다. */
	Entrance,
	/** 굽은 갱도 같은 통로 칸 */
	Corridor,
	/** 채굴실 같은 방 칸 */
	Chamber,
	/** 필수 표식(경계석 등)이 놓이는 칸. 입구에서 일반 통로로 항상 이어진다. */
	Required,
	/** 아래층 계단 칸. 마지막 층이 아니면 층마다 하나, 입구에서 먼 곳에 놓인다. */
	Exit
};

/** 이웃 칸과의 경계 종류 */
UENUM(BlueprintType)
enum class EDungeonEdge : uint8
{
	/** 막힌 벽 */
	Wall,
	/** 일반 통로 */
	Passage,
	/** 금 간 벽. 이미 일반 통로로 이어진 두 칸 사이에만 생긴다. (README 7.2) */
	CrackedWall
};

/** 격자 방향. 북 = +X, 동 = +Y (월드 기준) */
UENUM(BlueprintType)
enum class EDungeonDir : uint8
{
	North,
	East,
	South,
	West
};

/** 배치물 종류 */
UENUM(BlueprintType)
enum class EDungeonPlacementKind : uint8
{
	/** 표식 (MapSeed로 고정. 조사하면 지도 판매가가 오른다) */
	Mark,
	/** 적 (RunSeed) */
	Enemy,
	/** 발견물: 부산물 더미, 룬 성소 등 (RunSeed) */
	Discovery
};

/** 격자 한 칸 */
USTRUCT(BlueprintType)
struct RA_API FDungeonCell
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint Coord = FIntPoint::ZeroValue;

	/** None이면 쓰지 않는 칸 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	EDungeonCellRole Role = EDungeonCellRole::None;

	/** 방향별(EDungeonDir 순서) 경계 종류. 항상 4개다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<EDungeonEdge> Edges;

	/** UDungeonDefinitionDA::Modules의 인덱스. -1이면 기본 모듈 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 ModuleIndex = INDEX_NONE;

	/** 들어가면 룬 훅 OnRoomEnter를 보내는 방인지 (모듈 데이터에서 정한다) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	bool bIsRoom = false;

	/** 입구에서 일반 통로만으로 가는 최단 칸 수 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 DistanceFromEntrance = INDEX_NONE;

	/** 이 칸에 놓인 표식의 행 이름 (UDungeonDefinitionDA::MarkTable). 없으면 None */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FName MarkRowName;

	bool IsActive() const { return Role != EDungeonCellRole::None; }
	EDungeonEdge GetEdge(EDungeonDir Dir) const { return Edges.IsValidIndex((int32)Dir) ? Edges[(int32)Dir] : EDungeonEdge::Wall; }
};

/** 칸 안에 놓을 액터 하나 */
USTRUCT(BlueprintType)
struct RA_API FDungeonPlacement
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	EDungeonPlacementKind Kind = EDungeonPlacementKind::Enemy;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint Coord = FIntPoint::ZeroValue;

	/** 칸 중심에서의 수평 오프셋 (cm) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FVector2D LocalOffset = FVector2D::ZeroVector;

	/** 원본 데이터 테이블의 행 이름 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FName RowName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TSoftClassPtr<AActor> ActorClass;

	/** 적·발견물: 그 층 GeneratePlacements 결과에서의 번호(같은 층·RunSeed면 같다). 사용한 발견물을 이번 출정 동안 기억할 때 쓴다. 표식은 INDEX_NONE */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 PlacementIndex = INDEX_NONE;
};

/** 두 칸 사이 경계 하나 (Coord 칸의 Dir 쪽 변) */
USTRUCT(BlueprintType)
struct RA_API FDungeonEdgeKey
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint Coord = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	EDungeonDir Dir = EDungeonDir::North;
};

/** 한 층의 지도 기록. 칸과 표식은 서로 다른 것만 한 번씩 들어간다. (왕복해도 한 번만 계산) */
USTRUCT(BlueprintType)
struct RA_API FDungeonFloorRecord
{
	GENERATED_BODY()

	/** 들른 서로 다른 칸 (처음 들른 순서) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FIntPoint> VisitedCells;

	/** 조사를 마친 표식이 있는 칸 (조사한 순서). 표식 행 이름은 FDungeonCell::MarkRowName */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FIntPoint> SurveyedMarks;

	/**
	 * 부순 금 간 벽. 층을 다시 지을 때 통로로 되살린다.
	 * 보관 지도로 재출정하면 던전 정의의 bKeepOpenedWallsInMap이 켜져 있을 때 이어받아 처음부터 통로로 짓는다.
	 * 같은 벽이 양쪽 칸 기준으로 두 번 들어갈 수 있으므로 셀 때는 FDungeonMapRecord::GetTotalOpenedWalls를 쓴다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FDungeonEdgeKey> OpenedWalls;

	/**
	 * 탐지 조명탄(M2-5)으로 드러낸 칸. 지도에 칸 윤곽과 표식 기호를 흐리게 그린다(방문한 칸과 구분).
	 * 판매가에는 들어가지 않는다(방문·조사만 센다). 보관 지도에도 남는다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FIntPoint> RevealedCells;

	bool IsVisited(const FIntPoint& Coord) const { return VisitedCells.Contains(Coord); }
	bool IsRevealed(const FIntPoint& Coord) const { return RevealedCells.Contains(Coord); }
	bool IsSurveyed(const FIntPoint& Coord) const { return SurveyedMarks.Contains(Coord); }
};

/**
 * 이번 출정의 지도 기록 (층별). 지도 판매가(README 7.3)와 지도 화면이 읽는다.
 * 판매가 = GetTotalVisitedCells() × 던전 정의 GoldPerVisitedCell + GetTotalSurveyedMarks() × GoldPerSurveyedMark
 *        + GetTotalOpenedWalls() × GoldPerOpenedWall (+ 의뢰 완료금)
 */
USTRUCT(BlueprintType)
struct RA_API FDungeonMapRecord
{
	GENERATED_BODY()

	/** 이 기록을 만든 지형의 MapSeed. 지도를 보관해 재출정할 때 이 값을 넘긴다. 층마다 이 값에서 층 시드를 갈라 쓴다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 MapSeed = 0;

	/** 층별 기록 (인덱스 = 층 번호, 0 = 1층) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FDungeonFloorRecord> Floors;

	/**
	 * 이 지도로 완료한 의뢰 ID ("Quest:DA_Quest_...", M3-1). 무사 귀환 정산(UExpeditionSubsys::FinishExpedition)이 넣는다.
	 * 지도 판매가의 의뢰 완료금 = 여기 있는 의뢰들의 UQuestDefinitionDA::RewardGold 합(UQuestSubsys::GetQuestRewardGold).
	 * 지도를 판매하면 함께 사라지므로 완료금은 한 번만 받는다. 의뢰 완료 기록 자체는 FTownState::CompletedQuests.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FPrimaryAssetId> CompletedQuests;

	int32 GetTotalVisitedCells() const;
	int32 GetTotalSurveyedMarks() const;

	/** 모든 층에서 부순 서로 다른 금 간 벽 수. 같은 벽을 양쪽 칸 기준으로 적은 기록은 하나로 센다. */
	int32 GetTotalOpenedWalls() const;
};

/**
 * 생성된 격자 지형. 같은 던전 정의와 같은 MapSeed면 항상 같은 값이 나온다.
 * Cells는 GridSize.X × GridSize.Y 크기이며 인덱스 = Y * GridSize.X + X 이다.
 */
USTRUCT(BlueprintType)
struct RA_API FDungeonLayout
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 MapSeed = 0;

	/** 층 번호 (0 = 1층) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	int32 FloorIndex = 0;

	/** 고른 격자 프리셋 행 이름 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FName PresetRowName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint GridSize = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint EntranceCoord = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FIntPoint> RequiredCoords;

	/** 아래층 계단 칸이 있는지 (마지막 층이면 false) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	bool bHasExit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint ExitCoord = FIntPoint::ZeroValue;

	/**
	 * 보스 칸이 있는지 (M3-1). 층 정의가 bIsBossFloor이고 BossClass가 있으면 GenerateLayout이 입구·계단 칸을 뺀 칸 중
	 * 입구에서 가장 먼 칸을 보스 칸으로 정한다. GeneratePlacements가 그 칸 중심에 보스 적 배치를 더한다.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	bool bHasBoss = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FIntPoint BossCoord = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FDungeonCell> Cells;

	/** 표식 배치 (MapSeed로 고정) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FDungeonPlacement> MarkPlacements;

	bool IsValid() const { return GridSize.X > 0 && GridSize.Y > 0 && Cells.Num() == GridSize.X * GridSize.Y; }
	bool IsInside(const FIntPoint& Coord) const { return Coord.X >= 0 && Coord.Y >= 0 && Coord.X < GridSize.X && Coord.Y < GridSize.Y; }
	int32 ToIndex(const FIntPoint& Coord) const { return Coord.Y * GridSize.X + Coord.X; }

	/** 격자 밖이면 nullptr */
	const FDungeonCell* FindCell(const FIntPoint& Coord) const;
	FDungeonCell* FindCell(const FIntPoint& Coord);

	/** 두 이웃 칸 사이의 경계를 양쪽 칸 모두에 기록한다. */
	void SetEdgeBoth(const FIntPoint& Coord, EDungeonDir Dir, EDungeonEdge Edge);

	/** 지형 비교용 문자열 (역할·경계·모듈). 같은 MapSeed면 같은 값이다. */
	FString ToSignatureString() const;

	/** 로그 확인용 격자 그림 */
	FString ToAsciiString() const;

	static FIntPoint DirOffset(EDungeonDir Dir);
	static EDungeonDir Opposite(EDungeonDir Dir);
};
