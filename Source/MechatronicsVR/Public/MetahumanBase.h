// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MetahumanBase.generated.h"

class UAudioComponent;
class USoundBase;

UCLASS()
class MECHATRONICSVR_API AMetahumanBase : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMetahumanBase();

	/** Exposed BP Function */
	UFUNCTION(BlueprintImplementableEvent, Category = "Metahuman Events")
	void TriggerVoiceLine(USoundBase* VoiceLine, UAnimSequence* VoiceAnimation);

	/**
	 * Plays a recorded voice line attached to this instructor, stopping any line still playing.
	 * Used when the Blueprint's bUseTTS is off: the recording is the voice, the subtitle
	 * track only drives captions.
	 * @param VoiceLine Recorded line to play; null just stops the current one.
	 */
	UFUNCTION(BlueprintCallable, Category = "Metahuman Voice")
	void PlayRecordedVoiceLine(USoundBase* VoiceLine);

	/** Stops the recorded voice line, if one is playing. */
	UFUNCTION(BlueprintCallable, Category = "Metahuman Voice")
	void StopRecordedVoiceLine();

	/** True while a recorded voice line started by PlayRecordedVoiceLine is still playing. */
	UFUNCTION(BlueprintPure, Category = "Metahuman Voice")
	bool IsRecordedVoicePlaying() const;

	/**
	 * Whether this instructor speaks with text-to-speech instead of recordings.
	 * Reads the Blueprint variable bUseTTS (BP_Payton); classes without it count as "no TTS".
	 */
	bool UsesTextToSpeech() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Audio component of the recorded line currently playing (null when none). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Metahuman Voice")
	TObjectPtr<UAudioComponent> RecordedVoiceAudio;
};
