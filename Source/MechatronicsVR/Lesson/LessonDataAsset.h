// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LessonTypes.h"
#include "LessonDataAsset.generated.h"

class AAssemblyActor;

/**
 *
 */
UCLASS(BlueprintType, Category = "Lesson System")
class MECHATRONICSVR_API ULessonDataAsset : public UDataAsset
{
	GENERATED_BODY()


public:

	// LESSON METADATA
	ULessonDataAsset();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson Info")
	FString LessonTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson Info", meta = (MultiLine = true))
	FString LessonDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson Info")
	FName AssociatedLevelName;

	// === LESSON CONTENT ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson Content")
	TArray<FLessonStepData> StepDefinitions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson Content")
	TArray<TSubclassOf<APartActor>> RequiredParts;

	// === VALIDATION DATA ===

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Validation")
	int32 ExpectedPartCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Validation") 
	int32 ExpectedConnectionCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	bool bAllowFreePlayAfterCompletion = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	float LessonTimeoutMinutes = 0.0f; // 0 = no timeout

	// === LESSON SEQUENCING ===

	/**
	 * Lesson to start automatically once this one is completed (null = the sequence ends here).
	 * Handled by AMechatronicsGameMode, so both lessons must be playable in the same level.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sequencing")
	TObjectPtr<ULessonDataAsset> NextLesson;

	/** Seconds to wait after this lesson completes before NextLesson starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sequencing", meta = (ClampMin = "0.0"))
	float NextLessonDelaySeconds = 3.0f;

	/**
	 * Optional: the assembly this lesson's AssembleSteps work on. When set it replaces the
	 * LessonManager's AssemblyActorClass for this lesson, so lessons that share a level
	 * (and a GameMode) can each use a different assembly. Null = use the manager's class.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sequencing")
	TSubclassOf<AAssemblyActor> AssemblyActorClassOverride;

	/**
	 * This lesson's value in the level's lesson selector (E_LessonSelection: 1 = DC motor,
	 * 2 = Electromagnetic; 0 = not selectable). When a lesson chains into this one and the level
	 * has a lesson selector, the GameMode asks the selector to RequestLesson(this value), so the
	 * lesson's own level instance is loaded before it starts.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sequencing", meta = (ClampMin = "0", ClampMax = "255"))
	int32 SelectorLessonChoice = 0;
public:
	// validation functions
	UFUNCTION(BlueprintCallable, Category = "Lesson Validation" )
	bool IsLessonValid() const;

	UFUNCTION(BlueprintPure, Category = "Lesson")
	int32 GetStepCount() const { return StepDefinitions.Num(); }

	UFUNCTION(BlueprintPure, Category = "Lesson")
	bool HasValidLevel() const;

	UFUNCTION(BlueprintCallable, Category = "Lesson")
	TArray<FString> GetValidationErrors() const;

	// === STEP ACCESS ===
    
	UFUNCTION(BlueprintPure, Category = "Lesson")
	bool IsValidStepIndex(int32 StepIndex) const;

	UFUNCTION(BlueprintPure, Category = "Lesson")
	FLessonStepData GetStepData(int32 StepIndex) const;

};
