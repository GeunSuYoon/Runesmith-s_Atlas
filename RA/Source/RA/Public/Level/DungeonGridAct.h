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

protected:
	virtual void BeginPlay() override;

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
#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};
