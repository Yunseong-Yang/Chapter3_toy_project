// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/KnightCharacter.h"
#include "EnhancedInputComponent.h"
#include "Character/KnightPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/SpringArmComponent.h"
#include "Animation/AnimInstance.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "NiagaraFunctionLibrary.h"


AKnightCharacter::AKnightCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	PhysicalAnimationComponent = CreateDefaultSubobject<UPhysicalAnimationComponent>(TEXT("PhysicalAnimationComponent"));
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 400.f, 0.f);
	
	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);
	
	bHasArmor = true;
	bIsDead = false;
	RecoverTime = 3.0f;
	bIsRagdollActive = false;
	DeathScore = 0;
	RespawnTime = 5.0f;
}

void AKnightCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(PhysicalAnimationComponent))
	{
		PhysicalAnimationComponent->SetSkeletalMeshComponent(GetMesh());
	}
}

void AKnightCharacter::Move(const FInputActionValue& Value)
{
	if (bBlockMovement) return;

	const FVector2D MovementVector = Value.Get<FVector2D>();
	const FRotator Rotation = GetControlRotation();
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);
	
	const FVector ForwardVector = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightVector = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	
	AddMovementInput(ForwardVector, MovementVector.Y);
	AddMovementInput(RightVector, MovementVector.X);
}

void AKnightCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	
	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}

void AKnightCharacter::StartJump()
{
	if (bBlockMovement) return;
	Jump();
}

void AKnightCharacter::StopJump()
{
	if (bBlockMovement) return;
	StopJumping();
}

void AKnightCharacter::GetUpFinished()
{
	bBlockMovement = false;
}

void AKnightCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
}

void AKnightCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (AKnightPlayerController* PlayerController = CastChecked<AKnightPlayerController>(GetController()))
		{
			if (PlayerController->MoveAction)
			{
				EnhancedInputComponent->BindAction(PlayerController->MoveAction, ETriggerEvent::Triggered, this, &AKnightCharacter::Move);
			}
			if (PlayerController->LookAction)
			{
				EnhancedInputComponent->BindAction(PlayerController->LookAction, ETriggerEvent::Triggered, this, &AKnightCharacter::Look);
			}
			if (PlayerController->JumpAction)
			{
				EnhancedInputComponent->BindAction(PlayerController->JumpAction, ETriggerEvent::Started, this, &AKnightCharacter::StartJump);
				EnhancedInputComponent->BindAction(PlayerController->JumpAction, ETriggerEvent::Completed, this, &AKnightCharacter::StopJump);
			}
		}
	}
}

void AKnightCharacter::ApplyRagdollCameraCollisionPolicy(bool bEnableRagdollPolicy)
{
	TArray<USpringArmComponent*> SpringArms;
	GetComponents<USpringArmComponent>(SpringArms);

	if (bEnableRagdollPolicy)
	{
		if (!bSpringArmCollisionCached)
		{
			SpringArmCollisionCaches.Empty();
			for (USpringArmComponent* SpringArm : SpringArms)
			{
				if (!SpringArm) continue;

				FSpringArmCollisionCache Cache;
				Cache.SpringArm = SpringArm;
				Cache.bDoCollisionTest = SpringArm->bDoCollisionTest;
				Cache.ProbeChannel = SpringArm->ProbeChannel;
				SpringArmCollisionCaches.Add(Cache);
			}
			bSpringArmCollisionCached = true;
		}
		
		for (USpringArmComponent* SpringArm : SpringArms)
		{
			if (!SpringArm) continue;
			SpringArm->ProbeChannel = RagdollCameraProbeChannel;
			if (bDisableSpringArmCollisionTestWhileRagdoll)
			{
				SpringArm->bDoCollisionTest = false;
			}
		}
		return;
	}
	
	for (const FSpringArmCollisionCache& Cache : SpringArmCollisionCaches)
	{
		if (USpringArmComponent* SpringArm = Cache.SpringArm.Get())
		{
			SpringArm->bDoCollisionTest = Cache.bDoCollisionTest;
			SpringArm->ProbeChannel = Cache.ProbeChannel;
		}
	}
	SpringArmCollisionCaches.Empty();
	bSpringArmCollisionCached = false;
}

void AKnightCharacter::ApplyRagdollSelfCameraIgnore(bool bEnableRagdollPolicy)
{
	TSet<ECollisionChannel> ProbeChannels;
	ProbeChannels.Add(ECC_Camera);

	TArray<USpringArmComponent*> SpringArms;
	GetComponents<USpringArmComponent>(SpringArms);
	for (USpringArmComponent* SpringArm : SpringArms)
	{
		if (SpringArm)
		{
			ProbeChannels.Add(SpringArm->ProbeChannel);
		}
	}

	if (bEnableRagdollPolicy)
	{
		MeshProbeResponseCache.Empty();
		CapsuleProbeResponseCache.Empty();

		for (ECollisionChannel ProbeChannel : ProbeChannels)
		{
			MeshProbeResponseCache.Add(ProbeChannel, GetMesh()->GetCollisionResponseToChannel(ProbeChannel));
			CapsuleProbeResponseCache.Add(ProbeChannel, GetCapsuleComponent()->GetCollisionResponseToChannel(ProbeChannel));

			GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		return;
	}
	
	for (const TPair<TEnumAsByte<ECollisionChannel>, ECollisionResponse>& Pair : MeshProbeResponseCache)
	{
		GetMesh()->SetCollisionResponseToChannel(Pair.Key, Pair.Value);
	}
	for (const TPair<TEnumAsByte<ECollisionChannel>, ECollisionResponse>& Pair : CapsuleProbeResponseCache)
	{
		GetCapsuleComponent()->SetCollisionResponseToChannel(Pair.Key, Pair.Value);
	}

	MeshProbeResponseCache.Empty();
	CapsuleProbeResponseCache.Empty();
}

void AKnightCharacter::ApplyRagdollPhysicalAnimation()
{
	if (!IsValid(PhysicalAnimationComponent) || !IsValid(GetMesh()))
	{
		return;
	}

	PhysicalAnimationComponent->ApplyPhysicalAnimationProfileBelow(
		RagdollPhysicalAnimationRootBone,
		RagdollPhysicalAnimationProfileName,
		true,
		true);
}

void AKnightCharacter::SetRespawnCollisionSetting(bool bAdjustCapsuleLocation)
{
	const bool bHasRootBone = IsValid(GetMesh()) && GetMesh()->GetBoneIndex(RagdollPhysicalAnimationRootBone) != INDEX_NONE;
 
	if (bAdjustCapsuleLocation)
	{
		const FVector PelvisLocation = bHasRootBone
			? GetMesh()->GetSocketLocation(RagdollPhysicalAnimationRootBone)
			: GetMesh()->GetComponentLocation();

		FVector AdjustedLocation = PelvisLocation;
		AdjustedLocation.Z += GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		GetCapsuleComponent()->SetWorldLocation(AdjustedLocation);
	}

	GetMesh()->SetSimulatePhysics(false);
	GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));
	GetMesh()->SetCollisionResponseToAllChannels(ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

	GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	
	GetMesh()->SetRelativeLocationAndRotation(
		FVector(0.f, 0.f, -100.f), 
		FRotator(0.f, -90.f, 0.f), 
		false, 
		nullptr, 
		ETeleportType::TeleportPhysics
	);

	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECollisionResponse::ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECollisionResponse::ECR_Block);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	ApplyRagdollSelfCameraIgnore(false);
	
	ApplyRagdollCameraCollisionPolicy(false);
}

void AKnightCharacter::TakeDamageAndRagdoll(const FVector& Impulse, bool bCanSurviveWithArmor, const FHitResult& ImpactHit, bool bIsDeadZone)
{
	const bool bWasAlreadyDead = bIsDead; 

	const bool bShouldDie = !bCanSurviveWithArmor || !bHasArmor;
	if (bCanSurviveWithArmor && bHasArmor && !bIsDead)
	{
		bHasArmor = false;
	}

	bIsDead = true;
	bIsRagdollActive = true;
	bBlockMovement = true;
	
	bRecoverDelayElapsed = false;
	bWaitingForRagdollGround = false;
	bPostLandingDelayActive = false;
	
	if (!bWasAlreadyDead)
	{
		GetWorldTimerManager().ClearTimer(RagdollGroundCheckHandle);
		GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);
	}
	
	ApplyRagdollCameraCollisionPolicy(true);
	
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	// 래그돌 메쉬가 바닥을 뚫지 않도록 모든 채널을 Block으로 설정한 뒤 필요한 것만 Ignore/Overlap 처리
	GetMesh()->SetCollisionResponseToAllChannels(ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// 래그돌 메쉬가 Trigger(WorldDynamic) 채널을 오버랩하도록 명시적으로 설정
	GetMesh()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	
	GetMesh()->SetSimulatePhysics(true);
	ApplyRagdollPhysicalAnimation();
	GetMesh()->AddImpulse(Impulse, NAME_None, true);

	ApplyRagdollSelfCameraIgnore(true);
	
	
	if (IsValid(SplashEffect) && ImpactHit.GetActor())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			SplashEffect,
			ImpactHit.ImpactPoint
			);
	}
	
	if (bShouldDie)
	{
		if (bIsDeadZone)
		{
			bool bPreviouslyHidden = IsValid(GetMesh()) && !GetMesh()->IsVisible();

			GetMesh()->SetVisibility(false);
			
			Die(bPreviouslyHidden);
		}
		else
		{
			Die(bWasAlreadyDead);
		}
		return;
	}
	
	if (!bWasAlreadyDead && IsValid(HitSound))
	{
		UGameplayStatics::PlaySound2D(this, HitSound);
	}

	// 고정 지연이 끝나더라도 착지 전에는 복구 X
	if (!bWasAlreadyDead)
	{
		GetWorldTimerManager().SetTimer(RecoverHandle, this, &AKnightCharacter::OnRecoverDelayElapsed,
			RecoverTime * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
	}
}

void AKnightCharacter::OnRecoverDelayElapsed()
{
	bRecoverDelayElapsed = true;

	// 이미 착지 상태면 추가 지연 없이 즉시 복구
	if (IsRagdollGrounded())
	{
		RecoverFromRagdoll();
		return;
	}

	TryRecoverFromRagdoll();
}

void AKnightCharacter::OnPostLandingDelayElapsed()
{
	bPostLandingDelayActive = false;

	if (!bIsRagdollActive || !bRecoverDelayElapsed)
	{
		return;
	}

	if (IsRagdollGrounded())
	{
		RecoverFromRagdoll();
		return;
	}

	// 지연 중 다시 공중에 뜬 경우, 착지 감지를 다시 시작한다.
	bWaitingForRagdollGround = false;
	TryRecoverFromRagdoll();
}

void AKnightCharacter::TryRecoverFromRagdoll()
{
	if (!bIsRagdollActive)
	{
		return;
	}

	if (!bRecoverDelayElapsed)
	{
		return;
	}

	if (IsRagdollGrounded())
	{
		GetWorldTimerManager().ClearTimer(RagdollGroundCheckHandle);
		bWaitingForRagdollGround = false;

		// 지연 이후에 착지했으면 추가 1초 대기 후 복구한다.
		if (!bPostLandingDelayActive)
		{
			bPostLandingDelayActive = true;
			GetWorldTimerManager().SetTimer(PostLandingRecoverHandle, this, &AKnightCharacter::OnPostLandingDelayElapsed,
				RagdollPostLandingDelay * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
		}
		return;
	}

	// 아직 착지하지 않았으면 짧은 간격으로 폴링한다.
	if (!bWaitingForRagdollGround)
	{
		bWaitingForRagdollGround = true;
		GetWorldTimerManager().SetTimer(RagdollGroundCheckHandle, this, &AKnightCharacter::TryRecoverFromRagdoll,
			RagdollGroundCheckInterval * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), true);
	}
}

bool AKnightCharacter::IsRagdollGrounded() const
{
	if (!GetWorld() || !IsValid(GetMesh()))
	{
		return false;
	}

	const bool bHasRootBone = GetMesh()->GetBoneIndex(RagdollPhysicalAnimationRootBone) != INDEX_NONE;
	const FVector Start = bHasRootBone
		? GetMesh()->GetSocketLocation(RagdollPhysicalAnimationRootBone)
		: GetMesh()->GetComponentLocation();
	const FVector End = Start - FVector(0.0f, 0.0f, RagdollGroundCheckDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RagdollGroundCheck), false, this);
	FHitResult Hit;
	return GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams) && Hit.bBlockingHit;
}

void AKnightCharacter::RecoverFromRagdoll()
{
	bIsDead = false;
	bIsRagdollActive = false;

	// 복구가 시작되면 더 이상 폴링하지 않는다.
	GetWorldTimerManager().ClearTimer(RagdollGroundCheckHandle);
	GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);
	bWaitingForRagdollGround = false;
	bRecoverDelayElapsed = false;
	bPostLandingDelayActive = false;
	
	// 골반이 하늘을 보는지 여부로 앞기상/뒤기상 몽타주를 선택한다.
	const bool bHasRootBone = IsValid(GetMesh()) && GetMesh()->GetBoneIndex(RagdollPhysicalAnimationRootBone) != INDEX_NONE;
	const FVector RootForward = bHasRootBone
		? GetMesh()->GetSocketRotation(RagdollPhysicalAnimationRootBone).Quaternion().GetForwardVector()
		: GetActorForwardVector();
	const bool bIsFaceUp = FVector::DotProduct(RootForward, FVector::UpVector) > 0.0f;
	
	SetRespawnCollisionSetting();

	if (UAnimMontage* MontageToPlay = bIsFaceUp ? GetUpBackMontage : GetUpFrontMontage)
	{
		PlayAnimMontage(MontageToPlay);
	}
}

void AKnightCharacter::Die(bool bIsAlreadyDead)
{
	if (!bIsAlreadyDead)
	{
		if (IsValid(DeathSound))
		{
			UGameplayStatics::PlaySound2D(this, DeathSound);
		}

		OnDeathPanelVisible.Broadcast();
	}

	GetWorldTimerManager().ClearTimer(DeadHandle);
	GetWorldTimerManager().ClearTimer(RecoverHandle);
	GetWorldTimerManager().ClearTimer(RagdollGroundCheckHandle);
	GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);
	bWaitingForRagdollGround = false;
	bRecoverDelayElapsed = false;
	bPostLandingDelayActive = false;

	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->StopAllMontages(0.0f);
	}

	float AdjustedRespawnTime = RespawnTime;

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), DeathDelayTime);

	GetWorldTimerManager().SetTimer(DeadHandle, this, &AKnightCharacter::RespawnPlayer,
									AdjustedRespawnTime * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
}

void AKnightCharacter::RespawnPlayer()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	GetMesh()->SetVisibility(true);
	
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->StopAllMontages(0.0f);
	}
	
	// 상태 변수 초기화
	bIsDead = false;
	bIsRagdollActive = false;
	bBlockMovement = false;
	bWaitingForRagdollGround = false;
	bRecoverDelayElapsed = false;
	bPostLandingDelayActive = false;
	bHasArmor = true;
	
	GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);

	// ⭐ 1. 충돌이 꺼져있는(안전한) 상태에서 시작 지점으로 먼저 순간이동합니다.
	if (AActor* PlayerStart = UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass()))
	{
		SetActorLocationAndRotation(
			PlayerStart->GetActorLocation(), 
			PlayerStart->GetActorRotation(), 
			false, 
			nullptr, 
			ETeleportType::TeleportPhysics
		);
	}

	// ⭐ 2. 안전한 시작 지점에 도착했으므로, 뼈대를 맞추고 충돌을 켭니다.
	SetRespawnCollisionSetting(false);

	// 모든 초기화가 끝난 후 UI 등을 갱신합니다.
	OnResetPlayer.Broadcast();
	OnDeathScoreUpdated.Broadcast(++DeathScore);
}

