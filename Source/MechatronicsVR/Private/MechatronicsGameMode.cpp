// Fill out your copyright notice in the Description page of Project Settings.


#include "MechatronicsGameMode.h"
#include "../Lesson/LessonManagerComponent.h"
#include "../Lesson/LessonUIManagerComponent.h"
#include "../Lesson/LessonDataAsset.h"
#include "AssemblyActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

#include "EngineUtils.h"

AMechatronicsGameMode::AMechatronicsGameMode()
{
	PrimaryActorTick.bCanEverTick = false;


	static ConstructorHelpers::FClassFinder<APawn> VRPawnBPClass(TEXT("/Game/VRTemplate/Blueprints/VRPawn"));
	if (VRPawnBPClass.Succeeded())
	{
		DefaultPawnClass = VRPawnBPClass.Class;
		UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: VR Pawn class set successfully"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode: Failed to find VR Pawn Blueprint at specified path"));
	}


	
	//create lesson system components
	LessonManager = CreateDefaultSubobject<ULessonManagerComponent>(TEXT("LessonManager"));
	UIManager = CreateDefaultSubobject<ULessonUIManagerComponent>(TEXT("UIManager"));
}

void AMechatronicsGameMode::BeginPlay()
{
	Super::BeginPlay();
	// Initialize lesson system
	InitializeLessonSystem();

	// Auto-start lesson if configured
	if (bAutoStartLesson && AutoStartLessonData)
	{
		UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: Auto-starting lesson"));
        
		// Small delay to ensure everything is fully loaded
		
		GetWorldTimerManager().SetTimer(LessonStartTimerHandle, [this]()
		{
			StartLesson(AutoStartLessonData);
		}, 0.5f, false);
	}
	
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("MechatronicsGameMode: No auto-start lesson configured"));
	}
	
}

void AMechatronicsGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsLessonActive())
	{
		StopLesson();
	}
	Super::EndPlay(EndPlayReason);
}

void AMechatronicsGameMode::InitializeLessonSystem()
{
	if(bLessonSystemInitialized)
	{
		UE_LOG(LogTemp, Warning, TEXT("MechatronicsGameMode: Lesson system already initialized"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: Initializing lesson system"));

	// Validate components exist
	if (!LessonManager)
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode: LessonManager is null"));
		return;
	}

	if (!UIManager)
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode: UIManager is null"));
		return;
	}

	LessonManager->SetUIManager(UIManager);

	// Chain lessons: when one finishes, HandleLessonCompleted starts its NextLesson
	LessonManager->OnLessonCompleted.AddDynamic(this, &AMechatronicsGameMode::HandleLessonCompleted);

	bLessonSystemInitialized = true;
	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: Lesson system initialized successfully"));
	
	
}



bool AMechatronicsGameMode::StartLesson(ULessonDataAsset* LessonData)
{
	if (!LessonData)
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode::StartLesson - Invalid Lesson Data Asset"));
		return false;
	}

	if (!bLessonSystemInitialized)
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode::StartLesson - Lesson system not initialized"));
		return false;
	}

	if (!LessonData->IsLessonValid())
	{
		TArray<FString> Errors = LessonData->GetValidationErrors();
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode::StartLesson - Lesson data is invalid:"));
		for (const FString& Error : Errors)
		{
			UE_LOG(LogTemp, Error, TEXT("  - %s"), *Error);
		}
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode::StartLesson - Starting lesson: %s"), *LessonData->LessonTitle);

	// Initialize lesson in LessonManager - it will find the assembly itself

	if (!LessonManager->InitializeLessonFromDataAsset(LessonData))
	{
		UE_LOG(LogTemp, Error, TEXT("MechatronicsGameMode::StartLesson - Failed to initialize lesson"));
		return false;
	}

	LessonManager->StartLesson();

	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode::StartLesson - Lesson started successfully"));
	return true;
}

void AMechatronicsGameMode::StopLesson()
{
	if (!LessonManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("MechatronicsGameMode::StopLesson - No lesson manager"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode::StopLesson - Stopping current lesson"));

	// A manual stop cancels any pending follow-up and must not start one
	GetWorldTimerManager().ClearTimer(NextLessonTimerHandle);
	bSuppressLessonChaining = true;
	LessonManager->EndLesson();
	bSuppressLessonChaining = false;
}

void AMechatronicsGameMode::HandleLessonCompleted(ULessonDataAsset* LessonData)
{
	if (bSuppressLessonChaining || !LessonData || !LessonData->NextLesson)
	{
		return;
	}

	ULessonDataAsset* Next = LessonData->NextLesson;
	UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: '%s' completed, starting '%s' in %.1fs"),
		*LessonData->LessonTitle, *Next->LessonTitle, LessonData->NextLessonDelaySeconds);

	// Always defer (even with a 0 delay): this runs inside the finishing step's completion
	// broadcast, and re-initializing the manager there would rebuild the steps mid-callback.
	GetWorldTimerManager().SetTimer(NextLessonTimerHandle, [this, Next]()
	{
		// With a lesson selector (BP_LessonSelectorManager) only one lesson level is loaded at a
		// time, so let it swap levels; it calls StartLesson once the new level is shown.
		if (RequestLessonFromSelector(Next))
		{
			return;
		}
		StartLesson(Next);
	}, FMath::Max(LessonData->NextLessonDelaySeconds, 0.01f), false);
}

bool AMechatronicsGameMode::RequestLessonFromSelector(ULessonDataAsset* LessonData)
{
	if (!LessonData || LessonData->SelectorLessonChoice <= 0)
	{
		return false;
	}

	static const FName RequestLessonName(TEXT("RequestLesson"));
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		UFunction* RequestLesson = It->FindFunction(RequestLessonName);
		if (!RequestLesson || RequestLesson->ParmsSize == 0)
		{
			continue;
		}

		// RequestLesson(E_LessonSelection LessonChoice): a single byte-sized enum parameter.
		TArray<uint8, TInlineAllocator<16>> Params;
		Params.SetNumZeroed(RequestLesson->ParmsSize);
		Params[0] = static_cast<uint8>(LessonData->SelectorLessonChoice);

		UE_LOG(LogTemp, Log, TEXT("MechatronicsGameMode: asking %s to load '%s' (choice %d)"),
			*It->GetName(), *LessonData->LessonTitle, LessonData->SelectorLessonChoice);
		It->ProcessEvent(RequestLesson, Params.GetData());
		return true;
	}
	return false;
}

bool AMechatronicsGameMode::IsLessonActive() const
{
	return LessonManager && LessonManager->IsLessonActive();
}

float AMechatronicsGameMode::GetLessonProgress() const
{
	if (!LessonManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("MechatronicsGameMode::GetLessonProgress - No lesson manager"));
		return 0.0f;
	}

	return LessonManager->GetLessonProgress();
}

