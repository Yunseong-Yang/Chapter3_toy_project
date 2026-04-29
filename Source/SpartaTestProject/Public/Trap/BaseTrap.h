// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseTrap.generated.h"

class AKnightCharacter;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class SPARTATESTPROJECT_API ABaseTrap : public AActor
{
	GENERATED_BODY()

public:
	ABaseTrap();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION()
	virtual void OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	// Overlap/sweep hit can be unreliable; build a safer impact point for VFX.
	FHitResult CalculationHitPoint(UPrimitiveComponent* OverlappedComponent, UPrimitiveComponent* OtherComp, bool bFromSweep, const FHitResult& SweepResult) const;
	
	void CameraBlockCollision();
	void ApplyCameraIgnoreToTrapPrimitives();
	void RestoreCameraCollisionFromCache();
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;
	
	UPROPERTY(EditDefaultsOnly, Category = "Properties")
	float Force;

	// true면 갑옷 유무와 관계없이 즉사 정책을 사용합니다.
	UPROPERTY(EditAnywhere, Category = "Trap")
	bool bIsInstantKill;
	
	FTimerHandle CameraTimer;

	struct FTrapCameraCollisionCache
	{
		TWeakObjectPtr<UPrimitiveComponent> Component;
		ECollisionResponse PreviousCameraResponse = ECollisionResponse::ECR_Block;
	};

	// 최근에 이 트랩과 상호작용한 기사 캐릭터. 래그돌 상태 확인 기준으로 사용한다.
	TWeakObjectPtr<AKnightCharacter> LastOverlappedKnight;

	// BP에서 추가된 컴포넌트 포함, 카메라 응답을 되돌리기 위한 원본 캐시.
	TArray<FTrapCameraCollisionCache> CameraCollisionCaches;

	// 현재 트랩 컴포넌트들이 Camera 채널 Ignore 상태인지 추적한다.
	bool bIsCameraCollisionIgnored = false;

	// 래그돌이 끝났는지 확인하기 위해 CameraBlockCollision 재시도 시 사용하는 간격(초).
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	float CameraCollisionRetryInterval = 0.1f;
};
