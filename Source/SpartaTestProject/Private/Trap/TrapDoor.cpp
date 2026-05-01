// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/TrapDoor.h"
#include "Character/KnightCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Utills/CollisionUtill.h"


ATrapDoor::ATrapDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// BaseTrap에서 RootComponent(SceneRoot)를 생성해두므로, 여기서는 회전 피벗만 추가로 만든다.
	PivotScene = CreateDefaultSubobject<USceneComponent>("PivotScene");
	PivotScene->SetupAttachment(RootComponent);
	
	// 크래시 원인: MainStaticMesh를 생성하지 않은 상태에서 SetupAttachment/SetRelativeLocation을 호출하고 있었다.
	// 반드시 CreateDefaultSubobject로 인스턴스를 만든 뒤에 접근해야 한다.
	MainStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>("MainStaticMesh");
	MainStaticMesh->SetupAttachment(PivotScene);
	// 피벗(Scene) 기준 X+100 오프셋으로 문짝 중심이 아닌 경첩 기준 회전을 만들기 위한 위치.
	MainStaticMesh->SetRelativeLocation(FVector(100.0f, 0.0f, 0.0f));
	
	TriggerBox = CreateDefaultSubobject<UBoxComponent>("TriggerBox");
	TriggerBox->SetupAttachment(MainStaticMesh);
	
	Force = 1500.0f;
	HorizontalMultiplier = 1.0f;
	VerticalMultiplier = 1.5f;
	bIsMoving = false;
	bIsStanding = false;
	CloseTime = 3.0f;
}

void ATrapDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (!bIsMoving) return;

	FRotator CurrentRotation = PivotScene->GetRelativeRotation();
	
	if (!CurrentRotation.Equals(TargetRotation, 0.1f))
	{
		FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetRotation, DeltaTime, 5.f);
		PivotScene->SetRelativeRotation(NewRotation, true);
	}
	else
	{
		PivotScene->SetRelativeRotation(TargetRotation, true);
		bIsMoving = false;
	}
}

void ATrapDoor::BeginPlay()
{
	Super::BeginPlay();
	
	OpenRotation = FRotator(90.f, 0.f, 0.f);
}

void ATrapDoor::OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnTrapOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	
	if (bIsMoving || bIsStanding) return;
	AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor);
	
	if (!IsValid(KnightCharacter) || KnightCharacter->GetIsRagdollActive()) return;
	
	OpenDoor();
	const FVector& LaunchDirection = (GetActorForwardVector() * HorizontalMultiplier + GetActorUpVector() * VerticalMultiplier).GetSafeNormal();
	const FVector& FinalImpulse = LaunchDirection * Force;
	const FHitResult ResolvedHit = UCollisionUtill::CalculationHitPoint(OverlappedComponent, OtherComp, bFromSweep, SweepResult);
	KnightCharacter->TakeDamageAndRagdoll(FinalImpulse, !bIsInstantKill, ResolvedHit);
	GetWorldTimerManager().SetTimer(CloseTimerHandle, this, &ATrapDoor::CloseDoor,
		CloseTime * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
	bIsStanding = true;
}

void ATrapDoor::OpenDoor()
{
	TargetRotation = OpenRotation;
	bIsMoving = true;
}

void ATrapDoor::CloseDoor() 
{
	TargetRotation = FRotator::ZeroRotator;
	bIsMoving = true;
	bIsStanding = false;
}
