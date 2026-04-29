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
	
	// 캐릭터 자체 회전은 카메라가 아니라 이동 방향 기준으로 맞춘다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 400.f, 0.f);
	
	// 메시는 기본적으로 트랩/시야 판정에 필요한 최소 충돌만 허용한다.
	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);
	
	// 게임 시작 상태: 생존, 갑옷 보유, 래그돌 비활성.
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
	
	// EnhancedInput 기반 액션을 안전하게 바인딩한다.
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
	// Character BP에 스프링암이 1개 이상일 수 있으므로 전체를 순회한다.
	TArray<USpringArmComponent*> SpringArms;
	GetComponents<USpringArmComponent>(SpringArms);

	if (bEnableRagdollPolicy)
	{
		// 1) 최초 1회만 기존 스프링암 충돌 설정을 캐시한다.
		//    - 래그돌 중 중복 호출되어도 "원본값"만 유지하기 위함.
		//    - 나중에 복구 시 정확히 원래 값으로 되돌리기 위한 안전장치.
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

		// 2) 래그돌 전용 카메라 정책 적용.
		//    - ProbeChannel을 통일해 카메라 클리핑 기준 채널을 제어한다.
		//    - 옵션이 켜져 있으면 CollisionTest 자체를 꺼서 완전 관통 모드로 사용한다.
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

	// 3) 래그돌 종료 시 캐시해둔 원본 설정으로 복원.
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
	// 카메라 충돌에 사용될 수 있는 채널 집합.
	// 기본 ECC_Camera + 현재 스프링암들이 실제로 쓰는 ProbeChannel을 합쳐서 처리한다.
	// (프로젝트/블루프린트에 따라 ProbeChannel이 Visibility일 수 있으므로 안전하게 커버)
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
		// 래그돌 시작 시점의 Mesh/Capsule 응답값을 채널별로 저장해둔다.
		// 이후 해당 채널들을 Ignore로 덮어써도, 복구 시 원상복원이 가능하다.
		MeshProbeResponseCache.Empty();
		CapsuleProbeResponseCache.Empty();

		for (ECollisionChannel ProbeChannel : ProbeChannels)
		{
			MeshProbeResponseCache.Add(ProbeChannel, GetMesh()->GetCollisionResponseToChannel(ProbeChannel));
			CapsuleProbeResponseCache.Add(ProbeChannel, GetCapsuleComponent()->GetCollisionResponseToChannel(ProbeChannel));

			GetMesh()->SetCollisionResponseToChannel(ProbeChannel, ECR_Ignore);
			GetCapsuleComponent()->SetCollisionResponseToChannel(ProbeChannel, ECR_Ignore);
		}
		return;
	}

	// 복구 시에는 캐시해둔 "원래" 채널 응답으로 되돌린다.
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

	if (RagdollPhysicalAnimationProfileName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Physical Animation Profile 이름이 비어 있어 래그돌 프로필 적용을 건너뜁니다."));
		return;
	}

	if (GetMesh()->GetBoneIndex(RagdollPhysicalAnimationRootBone) == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("래그돌 루트 본(%s)을 찾지 못해 Physical Animation 적용을 건너뜁니다."), *RagdollPhysicalAnimationRootBone.ToString());
		return;
	}

	// 래그돌 중에만 지정 프로필을 적용한다.
	PhysicalAnimationComponent->ApplyPhysicalAnimationProfileBelow(
		RagdollPhysicalAnimationRootBone,
		RagdollPhysicalAnimationProfileName,
		true,
		true);
}

void AKnightCharacter::SetRespawnCollisionSetting()
{
	const bool bHasRootBone = IsValid(GetMesh()) && GetMesh()->GetBoneIndex(RagdollPhysicalAnimationRootBone) != INDEX_NONE;
 
	// 현재 래그돌 포즈의 골반 위치를 기준으로 캡슐을 재배치해 지면 관통을 줄인다.
	const FVector PelvisLocation = bHasRootBone
		? GetMesh()->GetSocketLocation(RagdollPhysicalAnimationRootBone)
		: GetMesh()->GetComponentLocation();

	FVector AdjustedLocation = PelvisLocation;
	AdjustedLocation.Z += GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	GetCapsuleComponent()->SetWorldLocation(AdjustedLocation);

	// 메쉬 물리를 끄고 캐릭터 기본 충돌/부착 상태로 복구한다.
	GetMesh()->SetSimulatePhysics(false);
	GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));

	GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -100.f), FRotator(0.f, -90.f, 0.f));

	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECollisionResponse::ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECollisionResponse::ECR_Block);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	// 래그돌 중 강제로 Ignore했던 자기 자신 카메라 응답을 원래 값으로 복원한다.
	ApplyRagdollSelfCameraIgnore(false);

	// 스프링암 래그돌 정책도 해제해 일반 플레이 카메라 정책으로 복귀한다.
	ApplyRagdollCameraCollisionPolicy(false);
}

void AKnightCharacter::TakeDamageAndRagdoll(const FVector& Impulse, bool bCanSurviveWithArmor, const FHitResult& ImpactHit)
{
	if (bIsDead) return;

	const bool bShouldDie = !bCanSurviveWithArmor || !bHasArmor;
	if (bCanSurviveWithArmor && bHasArmor)
	{
		// 생존 가능한 함정에 한해 갑옷을 1회 소모합니다.
		bHasArmor = false;
	}

	bIsDead = true;
	bIsRagdollActive = true;
	bBlockMovement = true;

	// 래그돌 복구 조건을 초기화한다.
	bRecoverDelayElapsed = false;
	bWaitingForRagdollGround = false;
	bPostLandingDelayActive = false;
	GetWorldTimerManager().ClearTimer(RagdollGroundCheckHandle);
	GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);

	// 1) 스프링암 정책 전환: 래그돌용 카메라 정책 활성화.
	ApplyRagdollCameraCollisionPolicy(true);
	
	// 2) 캐릭터 이동 제어를 끄고 래그돌 물리 제어로 전환.
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	ApplyRagdollPhysicalAnimation();
	GetMesh()->AddImpulse(Impulse, NAME_None, true);

	// 3) 캐릭터 자신(Mesh/Capsule)이 카메라 프로브를 막지 않도록 Ignore 적용.
	//    ProbeChannel이 Camera/Visibility 어느 경우든 동작하도록 집합 채널 기반으로 처리한다.
	ApplyRagdollSelfCameraIgnore(true);
	
	if (IsValid(HitSound))
	{
		UGameplayStatics::PlaySound2D(this, HitSound);
	}
	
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
		// 즉사 정책이거나 갑옷이 없으면 래그돌 후 사망 루트로 진입합니다.
		Die();
		return;
	}

	// 고정 지연이 끝나더라도 착지 전에는 복구하지 않는다.
	GetWorldTimerManager().SetTimer(RecoverHandle, this, &AKnightCharacter::OnRecoverDelayElapsed,
		RecoverTime * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
}

void AKnightCharacter::OnRecoverDelayElapsed()
{
	bRecoverDelayElapsed = true;

	// 이미 착지 상태면 추가 지연 없이 즉시 복구한다.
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

void AKnightCharacter::Die()
{
	// 즉사/사망 경로에서는 자동 기상 타이머를 취소하고 리스폰 타이머만 유지한다.
	if (IsValid(DeathSound))
	{
		UGameplayStatics::PlaySound2D(this, DeathSound);
	}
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
	
	OnDeathPanelVisible.Broadcast();
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), DeathDelayTime);
	
	GetWorldTimerManager().SetTimer(DeadHandle, this, &AKnightCharacter::RespawnPlayer,
	                                RespawnTime * UGameplayStatics::GetGlobalTimeDilation(GetWorld()), false);
	
}

void AKnightCharacter::RespawnPlayer()
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->StopAllMontages(0.0f);
	}
	
	// 레벨 내 PlayerStart 위치로 캐릭터를 재배치한다.
	if (AActor* PlayerStart = UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass()))
	{
		SetActorLocationAndRotation(PlayerStart->GetActorLocation(), PlayerStart->GetActorRotation());
	}
	
	// 트랩/충돌 판정이 정상 동작하도록 사망/래그돌 상태를 먼저 초기화한다.
	bIsDead = false;
	bIsRagdollActive = false;
	bBlockMovement = false;
	bWaitingForRagdollGround = false;
	bRecoverDelayElapsed = false;
	bPostLandingDelayActive = false;

	OnDeathScoreUpdated.Broadcast(++DeathScore);
	SetRespawnCollisionSetting();
	bHasArmor = true;

	GetWorldTimerManager().ClearTimer(PostLandingRecoverHandle);
}

