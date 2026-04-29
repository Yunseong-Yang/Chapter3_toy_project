// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseTrap.h"
#include "RotationAxes.generated.h"

class USceneComponent;


USTRUCT(BlueprintType)
struct FRotationAxeData
{
	GENERATED_BODY()

	// 0~4 중 사용할 피벗 슬롯 인덱스입니다.
	UPROPERTY(EditDefaultsOnly, Category = "Axe", meta = (ClampMin = "0", ClampMax = "4", UIMin = "0", UIMax = "4"))
	int32 PivotIndex{0};
	
	// 최대 스윙 각도
	UPROPERTY(EditAnywhere, Category = "Swing Settings")
	float MaxSwingAngle{75.0f};

	// 스윙 속도
	UPROPERTY(EditAnywhere, Category = "Swing Settings")
	float SwingSpeed{2.0f};
	
	// 스윙 시작 타이밍
	UPROPERTY(EditAnywhere, Category = "Axe")
	float TimeOffset{0.0f};
};

UCLASS()
class SPARTATESTPROJECT_API ARotationAxes : public ABaseTrap
{
	GENERATED_BODY()

public:
	ARotationAxes();

	virtual void Tick(float DeltaTime) override;
protected:
	virtual void BeginPlay() override;
	virtual void OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	static constexpr int32 MaxPivotCount = 5;

	UPROPERTY(EditDefaultsOnly, Category = "Axe")
	TArray<FRotationAxeData> RotationAxes;

	// 생성자에서 미리 만든 피벗 슬롯(최대 5개)입니다.
	UPROPERTY(VisibleDefaultsOnly, Category = "Axe")
	TArray<TObjectPtr<USceneComponent>> PivotSlots;
	
	UPROPERTY(EditAnywhere, Category = "Axe")
	float RightVectorMultiplier{1.0f};
	
	UPROPERTY(EditAnywhere, Category = "Axe")
	float UpVectorMultiplier{1.0f};
	
};
