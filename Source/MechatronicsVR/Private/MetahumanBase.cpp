// Fill out your copyright notice in the Description page of Project Settings.


#include "MetahumanBase.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

// Sets default values
AMetahumanBase::AMetahumanBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	//PrimaryActorTick.bCanEverTick = true;

}

void AMetahumanBase::PlayRecordedVoiceLine(USoundBase* VoiceLine)
{
	StopRecordedVoiceLine();
	if (!VoiceLine)
	{
		return;
	}

	// The voice comes from the instructor (attached to the mesh), as before TTS was added.
	USceneComponent* AttachTo = GetMesh() ? static_cast<USceneComponent*>(GetMesh()) : GetRootComponent();
	// bAutoDestroy = false so IsPlaying() can still be asked after the sound ends.
	RecordedVoiceAudio = UGameplayStatics::SpawnSoundAttached(VoiceLine, AttachTo, NAME_None, FVector::ZeroVector,
		EAttachLocation::KeepRelativeOffset, /*bStopWhenAttachedToDestroyed*/ true, 1.f, 1.f, 0.f,
		nullptr, nullptr, /*bAutoDestroy*/ false);

	UE_LOG(LogTemp, Log, TEXT("MetahumanBase: %s plays recorded line %s (%.1fs)"), *GetName(), *VoiceLine->GetName(),
		VoiceLine->GetDuration());
}

void AMetahumanBase::StopRecordedVoiceLine()
{
	if (RecordedVoiceAudio)
	{
		RecordedVoiceAudio->Stop();
		RecordedVoiceAudio->DestroyComponent();
		RecordedVoiceAudio = nullptr;
	}
}

bool AMetahumanBase::IsRecordedVoicePlaying() const
{
	return RecordedVoiceAudio && RecordedVoiceAudio->IsPlaying();
}

bool AMetahumanBase::UsesTextToSpeech() const
{
	// bUseTTS lives on the Blueprint (BP_Payton), so look it up by name.
	if (const FBoolProperty* UseTTS = FindFProperty<FBoolProperty>(GetClass(), TEXT("bUseTTS")))
	{
		return UseTTS->GetPropertyValue_InContainer(this);
	}
	return false;
}

void AMetahumanBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopRecordedVoiceLine();
	Super::EndPlay(EndPlayReason);
}
