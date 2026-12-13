#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ObjectPoolDS.generated.h"

/** 웜업 한 줄: 이 클래스를 이만큼 미리 만들어 풀에 넣는다 (던전 정의 PoolWarmup) */
USTRUCT(BlueprintType)
struct FPoolWarmupEntry
{
	GENERATED_BODY()

	/** IPoolableIntf를 구현한 액터 클래스. 아니면 무시한다 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool")
	TSoftClassPtr<AActor> ActorClass;

	/** 미리 만들 개수(이미 풀에 있으면 모자란 만큼만) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "0"))
	int32 Count = 0;
};

/**
 * 오브젝트 풀 설정. 프로젝트 설정 > Game > Object Pool (Config/DefaultGame.ini의 [/Script/RA.ObjectPoolDS]).
 * UObjectPoolSubsys가 읽는다. 무엇을 몇 개 미리 만들지는 던전 정의(UDungeonDefinitionDA::PoolWarmup)에 둔다.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Object Pool"))
class RA_API UObjectPoolDS : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** 끄면 풀을 쓰지 않고 예전처럼 스폰·삭제한다(비교·문제 확인용) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pool")
	bool bEnablePooling = true;

	/** 풀에 넣은 액터를 둘 곳(월드 좌표). 격자·내비 범위 밖이어야 한다 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pool")
	FVector StorageLocation = FVector(0.f, 0.f, -100000.f);

	/**
	 * 나눠 웜업(WarmupAsync)에서 한 프레임에 액터를 만드는 시간 예산(ms). 이 시간을 넘으면 다음 프레임으로 미룬다(최소 한 개는 만든다).
	 * 클래스는 먼저 비동기로 불러온다. 0이면 한 프레임에 모두 만든다.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "0"))
	float WarmupFrameBudgetMs = 4.f;

	/**
	 * 이펙트 예열(2026-12-13 사용자 결정): 던전 정의 PrewarmEffects의 나이아가라를 로딩 화면 아래에서 카메라 앞에 한 번 띄워 둘 프레임 수.
	 * 처음 그릴 때 생기는 셰이더(PSO) 컴파일과 시스템 초기화를 플레이 중이 아니라 로딩 화면 동안 끝낸다.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "1"))
	int32 EffectPrewarmFrames = 4;

	/** 이펙트 예열 때 카메라 앞 몇 cm에 띄울지(화면 안에 들어와야 그려진다) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "0"))
	float EffectPrewarmDistance = 400.f;
};
