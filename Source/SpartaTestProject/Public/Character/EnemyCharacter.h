// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class AKnightAIController;
class UMotionWarpingComponent;
class UAnimMontage;
class AItem;
class AActor;

UCLASS()
class SPARTATESTPROJECT_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemyCharacter();

	virtual void Tick(float DeltaTime) override;
	
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	UFUNCTION(BlueprintCallable)
	AItem* GetSpawnedItem() const { return SpawnedItem; }
protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnAggroVolumeActorBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);
	UFUNCTION()
	void ResetState();

	void StartChase(AActor* InTarget);
	void TryAttackTarget();
	void FindNearestAggroVolume();

	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Item")
	TSubclassOf<AItem> ItemClass;

	UPROPERTY()
	TObjectPtr<AItem> SpawnedItem;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Aggro")
	TSubclassOf<AActor> AggroVolumeClass;

	UPROPERTY()
	TObjectPtr<AActor> AggroVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Combat")
	TObjectPtr<UAnimMontage> HitMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Combat")
	TArray<FName> AttackSections;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Combat")
	float AttackRange = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Combat")
	float AttackCooldown = 1.5f;

	UPROPERTY()
	TObjectPtr<AActor> TargetActor;

	bool bIsChasing = false;
	bool bIsAttacking = false;
	bool bIsAttackCooldown = false;

	FTimerHandle AttackCooldownHandle;

	UPROPERTY()
	TObjectPtr<AKnightAIController> EnemyAIController;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|MotionWarping")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;
};
