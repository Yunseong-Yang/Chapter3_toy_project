// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KnightCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeathScoreUpdated, int32, Score);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDeathPanelVisible);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FResetPlayer);

struct FInputActionValue;
struct FHitResult;
class USpringArmComponent;
class UPhysicalAnimationComponent;
class UNiagaraSystem;

UCLASS()
class SPARTATESTPROJECT_API AKnightCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AKnightCharacter();

	// GetUpFinished Notify 콜백
	UFUNCTION(BlueprintCallable)
	void GetUpFinished();

	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	// bCanSurviveWithArmor=true면 갑옷이 있을 때 1회 생존, false면 갑옷과 무관하게 즉사 처리
	// bIsDeadZone 파라미터 추가
	void TakeDamageAndRagdoll(const FVector& Impulse, bool bCanSurviveWithArmor, const FHitResult& ImpactHit, bool bIsDeadZone = false);
	void SetRespawnCollisionSetting(bool bAdjustCapsuleLocation = true);

	bool GetHasArmor() const { return bHasArmor; }
	void SetHasArmor(bool bNewHasArmor) { bHasArmor = bNewHasArmor; }
	bool GetIsRagdollActive() const { return bIsRagdollActive; }
	bool GetIsDead() const { return bIsDead; }
	float GetRecoverTime() const { return RecoverTime; }
	void Die(bool bIsAlreadyDead = false);
	
	FDeathScoreUpdated OnDeathScoreUpdated;
	FDeathPanelVisible OnDeathPanelVisible;
	FResetPlayer OnResetPlayer;
protected:
	virtual void BeginPlay() override;

private:
	// Move/Jump 입력 차단 플래그
	bool bBlockMovement = false;


	void StartJump();
	void StopJump();

	// 고정 지연 완료 시점과 착지 여부를 함께 만족할 때만 복구를 시도한다.
	void OnRecoverDelayElapsed();
	void OnPostLandingDelayElapsed();
	void TryRecoverFromRagdoll();
	bool IsRagdollGrounded() const;

	// 스프링암의 래그돌 전환 전 값을 저장해두는 캐시.
	// 래그돌 종료 후 정확히 원래 ProbeChannel / bDoCollisionTest로 복원하기 위해 사용한다.
	struct FSpringArmCollisionCache
	{
		TWeakObjectPtr<USpringArmComponent> SpringArm;
		bool bDoCollisionTest = true;
		ECollisionChannel ProbeChannel = ECC_Camera;
	};

	// 스프링암 자체의 카메라 충돌 정책(ProbeChannel, CollisionTest On/Off)을
	// 래그돌 전용 값으로 전환/복원한다.
	void ApplyRagdollCameraCollisionPolicy(bool bEnableRagdollPolicy);

	// 캐릭터 자신의 Mesh/Capsule이 카메라를 막지 않도록,
	// ECC_Camera + 현재 스프링암 ProbeChannel에 대해 Ignore를 적용/복원한다.
	void ApplyRagdollSelfCameraIgnore(bool bEnableRagdollPolicy);

	// 래그돌 진입 시 Physical Animation 프로필을 적용한다.
	void ApplyRagdollPhysicalAnimation();

	UFUNCTION()
	void Move(const FInputActionValue& Value);

	UFUNCTION()
	void Look(const FInputActionValue& Value);
	
	void RecoverFromRagdoll();
	void RespawnPlayer();
	
	UPROPERTY(VisibleAnywhere, Category = "State")
	bool bHasArmor;
	
	UPROPERTY(EditAnywhere, Category = "State")
	float RecoverTime;
	
	UPROPERTY(EditAnywhere, Category = "State")
	float DeathDelayTime;
	
	UPROPERTY(EditAnywhere, Category = "State")
	float RespawnTime;
	
	UPROPERTY()
	float CurrentWorldTime;

	// 래그돌 복구 대기 중 착지 판정을 위한 바닥 체크 거리.
	UPROPERTY(EditDefaultsOnly, Category = "State")
	float RagdollGroundCheckDistance{30.f};

	// 래그돌 복구 대기 중 바닥 체크 폴링 간격.
	UPROPERTY(EditDefaultsOnly, Category = "State")
	float RagdollGroundCheckInterval{0.1f};

	// 착지 후 복구까지 추가로 대기할 시간(지연 이후 착지에만 적용).
	UPROPERTY(EditDefaultsOnly, Category = "State")
	float RagdollPostLandingDelay{1.0f};

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<UAnimMontage> GetUpBackMontage;

	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<UAnimMontage> GetUpFrontMontage;

	UPROPERTY(VisibleAnywhere, Category = "Animation|Ragdoll")
	TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimationComponent;

	// Physical Asset에 생성한 래그돌용 Physical Animation Profile 이름.
	UPROPERTY(EditDefaultsOnly, Category = "Animation|Ragdoll")
	FName RagdollPhysicalAnimationProfileName = TEXT("ActivateRagdoll");

	// 프로필 적용 시작 기준 본. 현재 스켈레톤 구조 기준으로 Hips를 기본값으로 사용한다.
	UPROPERTY(EditDefaultsOnly, Category = "Animation|Ragdoll")
	FName RagdollPhysicalAnimationRootBone = TEXT("Hips");
	
	UPROPERTY(EditAnywhere, Category = "Camera|Ragdoll")
	TEnumAsByte<ECollisionChannel> RagdollCameraProbeChannel = ECC_Camera;

	// true면 래그돌 동안 SpringArm 충돌 테스트 자체를 끈다.
	// 완전 관통 모드가 필요할 때 사용한다.
	UPROPERTY(EditAnywhere, Category = "Camera|Ragdoll")
	bool bDisableSpringArmCollisionTestWhileRagdoll = false;
	
	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* HitSound;
	
	UPROPERTY(EditAnywhere, Category = "Audio")
	USoundBase* DeathSound;
	
	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> SplashEffect;

	TArray<FSpringArmCollisionCache> SpringArmCollisionCaches;

	// Mesh/Capsule의 채널별 원래 응답값 캐시.
	// 래그돌 중 Ignore로 덮어쓴 뒤, 복구 시 정확히 원상복원하기 위해 사용한다.
	TMap<TEnumAsByte<ECollisionChannel>, ECollisionResponse> MeshProbeResponseCache;
	TMap<TEnumAsByte<ECollisionChannel>, ECollisionResponse> CapsuleProbeResponseCache;

	bool bSpringArmCollisionCached = false;

	bool bIsDead;
	bool bIsRagdollActive;
	int32 DeathScore;
	
	FTimerHandle RecoverHandle;
	FTimerHandle DeadHandle;
	FTimerHandle RagdollGroundCheckHandle;
	FTimerHandle PostLandingRecoverHandle;

	bool bRecoverDelayElapsed = false;
	bool bWaitingForRagdollGround = false;
	bool bPostLandingDelayActive = false;
};
