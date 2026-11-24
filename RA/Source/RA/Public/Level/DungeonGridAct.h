#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DungeonGridAct.generated.h"

class UDungeonDefinitionDA;
class UBillboardComponent;

/**
 * 던전 레벨에 하나 놓는 생성 지점. BeginPlay에서 UDungeonSubsys::BuildDungeon을 부른다.
 * 액터 위치가 (0,0) 칸 중심(바닥 윗면)이고, 북(+X)·동(+Y) 방향으로 칸이 놓인다.
 * 지도를 들고 재출정할 때(M1-4)는 거점에서 정한 시드를 넘겨 BuildDungeon을 직접 부르거나 MapSeed를 바꾼다.
 */
UCLASS()
class RA_API ADungeonGridAct : public AActor
{
	GENERATED_BODY()

public:
	ADungeonGridAct();

	/** 현재 설정으로 던전을 (다시) 만든다. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	bool BuildDungeon();

	// ---- 에디터 미리보기 (Play 없이 지형 확인) ----
	// 미리보기 액터는 Transient라 레벨에 저장되지 않고, Play를 시작하면 지운다.
	// 적·발견물(RunSeed)은 미리보기하지 않는다.

	/** 현재 MapSeedOverride(0이면 던전 정의의 MapSeed, 그것도 0이면 무작위)로 지형을 에디터에 그린다. */
	UFUNCTION(CallInEditor, Category = "Dungeon|Preview")
	void PreviewDungeon();

	/** 무작위 시드를 MapSeedOverride에 넣고 미리보기한다. 마음에 들면 그대로 저장하면 된다. */
	UFUNCTION(CallInEditor, Category = "Dungeon|Preview")
	void PreviewRandomSeed();

	UFUNCTION(CallInEditor, Category = "Dungeon|Preview")
	void ClearPreview();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostEditMove(bool bFinished) override;
#endif
	virtual void Destroyed() override;

protected:
	virtual void BeginPlay() override;

	/** 미리보기가 떠 있을 때 MapSeedOverride·Dungeon을 바꾸거나 액터를 옮기면 바로 다시 그린다. */
	UPROPERTY(EditAnywhere, Category = "Dungeon|Preview")
	bool bAutoRefreshPreview = true;

	/** 미리보기할 층 (0 = 1층) */
	UPROPERTY(EditAnywhere, Category = "Dungeon|Preview", meta = (ClampMin = "0"))
	int32 PreviewFloor = 0;

	/** 마지막 미리보기의 MapSeed·프리셋·지형 CRC. Play 로그의 값과 같으면 같은 지형이다. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Dungeon|Preview")
	FString PreviewInfo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	TObjectPtr<UDungeonDefinitionDA> Dungeon;

	/** 0이 아니면 던전 정의의 MapSeed 대신 이 지형을 쓴다. (테스트·지도 재출정용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 MapSeedOverride = 0;

	/** 0이면 출정마다 무작위 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 RunSeed = 0;

	UPROPERTY(EditAnywhere, Category = "Dungeon")
	bool bBuildOnBeginPlay = true;

	/** 만든 뒤 플레이어 폰을 입구 칸으로 옮긴다. */
	UPROPERTY(EditAnywhere, Category = "Dungeon")
	bool bMovePlayerToEntrance = true;

private:
	/** 월드에 남은 미리보기 액터(태그로 찾는다)를 모두 지운다. */
	void DestroyPreviewActors();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> PreviewActors;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};
