// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CollisionUtill.generated.h"

/**
 * 
 */
UCLASS()
class SPARTATESTPROJECT_API UCollisionUtill : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Overlap 상황에서 유효한 HitPoint(ImpactPoint)를 계산합니다.
	 * bFromSweep이 true이고 SweepResult가 유효하면 이를 반환하고,
	 * 그렇지 않으면 OverlappedComponent와 OtherComp를 기반으로 가장 가까운 지점을 계산합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Collision")
	static FHitResult CalculationHitPoint(UPrimitiveComponent* OverlappedComponent, UPrimitiveComponent* OtherComp, bool bFromSweep, const FHitResult& SweepResult);
};
