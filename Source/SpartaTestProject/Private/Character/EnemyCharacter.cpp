// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyCharacter.h"
#include "Components/CapsuleComponent.h"

#include "Controller/KnightAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Item/Item.h"
#include "MotionWarpingComponent.h"
#include "EngineUtils.h"
#include "Character/KnightCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Components/BoxComponent.h"

// Sets default values
AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));

	AttackSections.Add(TEXT("1"));
	AttackSections.Add(TEXT("2"));

	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
	}
}

// Called when the game starts or when spawned
void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	EnemyAIController = Cast<AKnightAIController>(GetController());
	TArray<AActor*> Outers;
	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), AKnightCharacter::StaticClass(), "Player", Outers);
	
	if (Outers.Num() > 0)
	{
		if (AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(Outers[0]))
		{
			KnightCharacter->OnResetPlayer.AddDynamic(this, &ThisClass::ResetState);
		}
	}
	
	FindNearestAggroVolume();

	if (AggroVolume)
	{
		AggroVolume->OnActorBeginOverlap.AddDynamic(this, &AEnemyCharacter::OnAggroVolumeActorBeginOverlap);
	}

	if (ItemClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnedItem = GetWorld()->SpawnActor<AItem>(ItemClass, GetActorTransform(), SpawnParams);

		if (SpawnedItem && GetMesh())
		{
			SpawnedItem->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("RightHandSocket"));
		}
	}
}

void AEnemyCharacter::FindNearestAggroVolume()
{
	AggroVolume = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	UClass* SearchClass = AggroVolumeClass ? AggroVolumeClass.Get() : AActor::StaticClass();
	for (TActorIterator<AActor> It(GetWorld(), SearchClass); It; ++It)
	{
		AActor* Candidate = *It;
		if (!Candidate)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			AggroVolume = Candidate;
		}
	}
}

void AEnemyCharacter::OnAggroVolumeActorBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (OtherActor->ActorHasTag("Player"))
	{
		StartChase(OtherActor);
	}
}

void AEnemyCharacter::ResetState()
{
	TargetActor = nullptr;
	bIsAttacking = false;
	bIsChasing = false;
	bIsAttackCooldown = false;
	SpawnedItem->GetBoxCollision()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	
	StopAnimMontage(HitMontage);
	GetWorldTimerManager().ClearTimer(AttackCooldownHandle);
    
	if (EnemyAIController)
	{
		EnemyAIController->StopMovement();
	}
}

void AEnemyCharacter::StartChase(AActor* InTarget)
{
	TargetActor = InTarget;
	bIsChasing = TargetActor != nullptr;
}

void AEnemyCharacter::TryAttackTarget()
{
	if (!TargetActor || bIsAttacking || bIsAttackCooldown || !HitMontage)
	{
		return;
	}

	FName SelectedSection = NAME_None;
	if (AttackSections.Num() > 0)
	{
		SelectedSection = AttackSections[FMath::RandRange(0, AttackSections.Num() - 1)];
	}

	bIsAttacking = true;

	if (MotionWarpingComponent)
	{
		USceneComponent* TargetRoot = TargetActor ? TargetActor->GetRootComponent() : nullptr;
		if (TargetRoot)
		{
			MotionWarpingComponent->AddOrUpdateWarpTargetFromComponent(
						  TEXT("AttackTarget"), 
						  TargetRoot, 
						  NAME_None, 
						  true 
					  );		
		}
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance)
	{
		AnimInstance->Montage_Play(HitMontage, 1.0f);
		AnimInstance->Montage_JumpToSection(SelectedSection, HitMontage);
		
		FOnMontageEnded MontageEndedDelegate;
		MontageEndedDelegate.BindUObject(this, &AEnemyCharacter::OnAttackMontageEnded);
		AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, HitMontage);
	}
	else
	{
		bIsAttacking = false;
	}
	
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
}

void AEnemyCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsAttacking = false;
	bIsAttackCooldown = true;

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}

	GetWorldTimerManager().SetTimer(AttackCooldownHandle, [this]()
	{
		bIsAttackCooldown = false;
	}, AttackCooldown, false);
}

// Called every frame
void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsChasing || !TargetActor)
	{
		return;
	}
	
	if (AKnightCharacter* KnightTarget = Cast<AKnightCharacter>(TargetActor))
	{
		if (KnightTarget->GetIsDead())
		{
			ResetState();
			return;
		}
	}
	
	if (bIsAttacking)
	{
		return;
	}

	const float DistanceToTarget = FVector::Dist(GetActorLocation(), TargetActor->GetActorLocation());
	
	const float EffectiveAttackRange = AttackRange + 20.0f;

	if (DistanceToTarget <= EffectiveAttackRange)
	{
		if (!bIsAttackCooldown)
		{
			if (EnemyAIController)
			{
				EnemyAIController->StopMovement();
			}
			TryAttackTarget();
		}
		else
		{
			if (EnemyAIController)
			{
				EnemyAIController->MoveToActor(TargetActor, AttackRange);
			}
		}
	}
	else
	{
		if (EnemyAIController && !bIsAttacking)
		{
			EnemyAIController->MoveToActor(TargetActor, AttackRange);
		}
	}
}

// Called to bind functionality to input
void AEnemyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
