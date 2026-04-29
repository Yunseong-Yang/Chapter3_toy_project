// Project Settings의 Description 페이지에 저작권 문구를 작성하세요.


#include "Game/KnightBGMSubsystem.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

void UKnightBGMSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// 새 게임 인스턴스 생명주기를 위해 런타임 상태를 초기화한다.
	CurrentBGMComponent = nullptr;
	CurrentBGMSound = nullptr;
	CurrentVolumeMultiplier = 1.0f;
}

void UKnightBGMSubsystem::Deinitialize()
{
	StopBGM();
	Super::Deinitialize();
}

void UKnightBGMSubsystem::PlayBGM(USoundBase* NewBGM, float VolumeMultiplier)
{
	if (NewBGM == nullptr) return;

	// 최초 호출은 BeginPlay에서 온다고 가정하며, 이후 호출은 현재 BGM을 교체할 수 있다.
	// 기존 재생을 완전히 정리한 뒤 새 BGM 정보를 설정한다.
	StopBGM();
	CurrentBGMSound = NewBGM;
	CurrentVolumeMultiplier = VolumeMultiplier;
	CurrentBGMComponent = UGameplayStatics::SpawnSound2D(this, CurrentBGMSound.Get(), CurrentVolumeMultiplier);

	if (CurrentBGMComponent)
	{
		CurrentBGMComponent->OnAudioFinishedNative.AddUObject(this, &UKnightBGMSubsystem::BGMFinished);
	}
}

void UKnightBGMSubsystem::StopBGM()
{
	// Stop 이후 자동 재트리거가 발생하지 않도록 대상 사운드를 비운다.
	CurrentBGMSound = nullptr;

	if (CurrentBGMComponent)
	{
		CurrentBGMComponent->OnAudioFinishedNative.RemoveAll(this);

		if (CurrentBGMComponent->IsPlaying())
		{
			CurrentBGMComponent->Stop();
		}

		CurrentBGMComponent = nullptr;
	}
}

void UKnightBGMSubsystem::BGMFinished(UAudioComponent* FinishedAudioComponent)
{
	if (FinishedAudioComponent == nullptr || FinishedAudioComponent != CurrentBGMComponent)
	{
		return;
	}

	CurrentBGMComponent->OnAudioFinishedNative.RemoveAll(this);
	CurrentBGMComponent = nullptr;

	if (CurrentBGMSound == nullptr)
	{
		// 유효한 사운드가 없으면 의도적으로 루프를 종료한다.
		return;
	}

	// 자연 종료 시 같은 MetaSound를 다시 생성해 내부 Shuffle가 다음 트랙을 고르게 한다.
	CurrentBGMComponent = UGameplayStatics::SpawnSound2D(this, CurrentBGMSound.Get(), CurrentVolumeMultiplier);
	if (CurrentBGMComponent)
	{
		CurrentBGMComponent->OnAudioFinishedNative.AddUObject(this, &UKnightBGMSubsystem::BGMFinished);
	}
}

