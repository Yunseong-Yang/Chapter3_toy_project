// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/RotationAxes.h"
#include "Character/KnightCharacter.h"
#include "Components/SceneComponent.h"
#include "Utills/CollisionUtill.h"


ARotationAxes::ARotationAxes()
{
	PrimaryActorTick.bCanEverTick = true;

	PivotSlots.Reserve(MaxPivotCount);
	for (int32 PivotIndex = 0; PivotIndex < MaxPivotCount; ++PivotIndex)
	{
		const FName PivotName(*FString::Printf(TEXT("Pivot%d"), PivotIndex + 1));
		USceneComponent* NewPivot = CreateDefaultSubobject<USceneComponent>(PivotName);

		if (RootComponent)
		{
			NewPivot->SetupAttachment(RootComponent);
		}
		else
		{
			RootComponent = NewPivot;
		}

		PivotSlots.Add(NewPivot);
	}
}

void ARotationAxes::BeginPlay()
{
	Super::BeginPlay();
}

void ARotationAxes::OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnTrapOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	
	AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor);
	
	if (!IsValid(KnightCharacter) || KnightCharacter->GetIsRagdollActive()) return;
	
	const FVector& PushDirection = (GetActorRightVector() * RightVectorMultiplier + GetActorUpVector() * UpVectorMultiplier).GetSafeNormal();
	const FVector& FinalImpulse = PushDirection * Force;
	const FHitResult ResolvedHit = UCollisionUtill::CalculationHitPoint(OverlappedComponent, OtherComp, bFromSweep, SweepResult);
	KnightCharacter->TakeDamageAndRagdoll(FinalImpulse, !bIsInstantKill, ResolvedHit);
}

void ARotationAxes::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	const float CurrentTime = GetWorld()->GetTimeSeconds();

	// 배열에 등록된 모든 도끼를 순회하며 회전시킵니다.
	for (const FRotationAxeData& AxeData : RotationAxes)
	{
		if (!PivotSlots.IsValidIndex(AxeData.PivotIndex))
		{
			continue;
		}

		USceneComponent* PivotComponent = PivotSlots[AxeData.PivotIndex];
		if (IsValid(PivotComponent))
		{
			// 도끼 개별 오프셋을 더해서 사인 그래프 계산
			const float CurrentAngle = FMath::Sin((CurrentTime + AxeData.TimeOffset) * AxeData.SwingSpeed) * AxeData.MaxSwingAngle;
			
			const FRotator NewRotation = FRotator(CurrentAngle, 0.0f, 0.0f);
			PivotComponent->SetRelativeRotation(NewRotation, true);
		}
	}
}
