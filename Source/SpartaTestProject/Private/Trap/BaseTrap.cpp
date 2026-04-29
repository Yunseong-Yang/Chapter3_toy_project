// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/BaseTrap.h"

#include "Character/KnightCharacter.h"
#include "Components/PrimitiveComponent.h"
#include "Components/ShapeComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ABaseTrap::ABaseTrap()
{
	PrimaryActorTick.bCanEverTick = false;
	
	SceneRoot = CreateDefaultSubobject<USceneComponent>("RootScene");
	SetRootComponent(SceneRoot);
	
	Force = 0.0f;
	bIsInstantKill = false;
}

void ABaseTrap::BeginPlay()
{
	Super::BeginPlay();
	
	TArray<UShapeComponent*> CollisionComponents;
	GetComponents<UShapeComponent>(CollisionComponents);

	for (UShapeComponent* ShapeComponent : CollisionComponents)
	{
		if (ShapeComponent)
		{
			ShapeComponent->OnComponentBeginOverlap.AddDynamic(this, &ABaseTrap::OnTrapOverlap);
		}
	}
}

void ABaseTrap::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(CameraTimer);
	RestoreCameraCollisionFromCache();
	Super::EndPlay(EndPlayReason);
}

void ABaseTrap::ApplyCameraIgnoreToTrapPrimitives()
{
	if (bIsCameraCollisionIgnored)
	{
		return;
	}

	CameraCollisionCaches.Empty();

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents<UPrimitiveComponent>(PrimitiveComponents);

	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent || PrimitiveComponent->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		FTrapCameraCollisionCache Cache;
		Cache.Component = PrimitiveComponent;
		Cache.PreviousCameraResponse = PrimitiveComponent->GetCollisionResponseToChannel(ECC_Camera);
		CameraCollisionCaches.Add(Cache);

		PrimitiveComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	bIsCameraCollisionIgnored = true;
}

void ABaseTrap::RestoreCameraCollisionFromCache()
{
	if (!bIsCameraCollisionIgnored)
	{
		return;
	}

	for (const FTrapCameraCollisionCache& Cache : CameraCollisionCaches)
	{
		if (UPrimitiveComponent* PrimitiveComponent = Cache.Component.Get())
		{
			PrimitiveComponent->SetCollisionResponseToChannel(ECC_Camera, Cache.PreviousCameraResponse);
		}
	}

	CameraCollisionCaches.Empty();
	bIsCameraCollisionIgnored = false;
}

void ABaseTrap::OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 트랩과 플레이어가 맞닿는 순간, 카메라가 트랩 표면에 달라붙는 현상을 줄이기 위해
	// BP에서 추가된 컴포넌트 포함 전체 Primitive의 Camera 응답을 Ignore로 내린다.
	ApplyCameraIgnoreToTrapPrimitives();
	
	if (AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor))
	{
		if (KnightCharacter->GetIsDead())
		{
			return;
		}
		// 어떤 플레이어 상태(래그돌 여부)를 기준으로 복원할지 기억한다.
		LastOverlappedKnight = KnightCharacter;

		// 기본 복원 시점은 RecoverTime이다.
		// 다만 실제 복원 함수(CameraBlockCollision) 내부에서 래그돌이면 재시도하도록 처리한다.
		GetWorldTimerManager().SetTimer(CameraTimer, this, &ABaseTrap::CameraBlockCollision,
			KnightCharacter->GetRecoverTime() * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
	}
}

void ABaseTrap::CameraBlockCollision()
{
	if (LastOverlappedKnight.IsValid() && LastOverlappedKnight->GetIsRagdollActive())
	{
		// 아직 래그돌 상태라면 트랩 카메라 충돌을 복원하지 않는다.
		// 여기서 Block으로 되돌리면 래그돌 상태 카메라가 트랩에 다시 걸리기 때문이다.
		GetWorldTimerManager().SetTimer(CameraTimer, this, &ABaseTrap::CameraBlockCollision,
			CameraCollisionRetryInterval * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
		return;
	}

	// 래그돌이 끝났거나 유효한 캐릭터 참조가 없으면 캐시된 원래 응답으로 복원한다.
	RestoreCameraCollisionFromCache();
	LastOverlappedKnight = nullptr;
}

FHitResult ABaseTrap::CalculationHitPoint(UPrimitiveComponent* OverlappedComponent, UPrimitiveComponent* OtherComp, bool bFromSweep, const FHitResult& SweepResult) const
{
	FHitResult CalculatedHit = SweepResult;

	if (bFromSweep && !CalculatedHit.ImpactPoint.IsNearlyZero())
	{
		return CalculatedHit;
	}

	if (OtherComp)
	{
		// 왠만하면 캐릭터의 중심을 반환
		const FVector ReferenceLocation = OverlappedComponent ? OverlappedComponent->GetComponentLocation() : OtherComp->GetComponentLocation();
		FVector ClosestPoint;
		// 캐릭터의 중심으로부터 가까운 함정의 충돌체 지점이 어디인가? -> ClosestPoint에 삽입
		const float DistanceToSurface = OtherComp->GetClosestPointOnCollision(ReferenceLocation, ClosestPoint);
		// 성공했다면 HitResult 업데이트
		if (DistanceToSurface >= 0.0f)
		{
			CalculatedHit.ImpactPoint = ClosestPoint;
			CalculatedHit.Location = ClosestPoint;
			const FVector ComputedNormal = (ReferenceLocation - ClosestPoint).GetSafeNormal();
			CalculatedHit.ImpactNormal = ComputedNormal;
			CalculatedHit.Normal = ComputedNormal;
			return CalculatedHit;
		}

		CalculatedHit.ImpactPoint = OtherComp->GetComponentLocation();
		CalculatedHit.Location = CalculatedHit.ImpactPoint;
	}
	else if (OverlappedComponent)
	{
		CalculatedHit.ImpactPoint = OverlappedComponent->GetComponentLocation();
		CalculatedHit.Location = CalculatedHit.ImpactPoint;
	}

	return CalculatedHit;
}
