// Fill out your copyright notice in the Description page of Project Settings.


#include "Utills/CollisionUtill.h"
#include "Components/PrimitiveComponent.h"

FHitResult UCollisionUtill::CalculationHitPoint(UPrimitiveComponent* OverlappedComponent, UPrimitiveComponent* OtherComp, bool bFromSweep, const FHitResult& SweepResult)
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
