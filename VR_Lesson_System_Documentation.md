# VR Lesson System: Steps and Runtime Data

This reference describes the current C++ lesson-step implementation. Lesson Data Assets configure **instanced step objects**; they do not serialize a generic step enum plus a shared bag of per-step fields.

## Runtime model

`ULessonDataAsset` stores lesson metadata, an associated level name, `StepDefinitions`, required part classes, expected counts, and lesson settings. Each `FLessonStepData` contains an instanced `ULessonStep` and a `StepClass` field. The current `ULessonManagerComponent::InitializeLessonFromDataAsset()` consumes configured `StepInstance` objects and binds to their completion delegates; `CreateStepFromData()` also returns the configured instance directly. A missing instance is not constructed from `StepClass` by this flow.

The manager links step instances through `PreviousStep` and `NextStep`, provides world context, and activates them in order. A step can complete by broadcasting `OnStepCompleted`, or by manager polling when `bWantsTickWhileActive` is enabled. The manager itself ticks at a 0.1 second interval. Automatic progression can wait for `StepTransitionDelay`; the manager also exposes manual navigation, reset, and debug skip behavior.

`ULessonStep` provides start, completion, reset, update, active ticking, optional completion polling, and lifecycle delegates. Subclasses can do setup/teardown in their lifecycle hooks and expose state to Blueprint. The class is Blueprint-extensible, though not every concrete step is necessarily usable as a Blueprint-authored subclass.

## Implemented steps

### `UAssembleStep`

Configures an assembly actor class and target part classes. Criteria include requiring all targets to be present, requiring target connections, requiring full assembly, and a minimum target count. It listens for assembly events and can optionally poll. It also controls highlights and snap previews for target parts. Target matching is by class, including derived classes; it does not identify a specific named instance.

Full-assembly checks depend on `AAssemblyActor::IsFullyAssembled()`. In the current connection implementation, physics-constraint creation is disabled while cleanup removes connection records without a valid constraint. Verify full-assembly gates against current runtime behavior before using them as lesson requirements.

### `UFocusStep`

Checks gaze angle to a configured target, optional line of sight, optional maximum distance, and minimum focus duration. Focus can be required continuously; its step tick accumulates or resets focus according to the configured behavior.

### `UInteractionStep`

Supports `Grab`, `Drop`, `Proximity`, and `Manual` interaction types, with a required count. Proximity uses configurable radius, dwell time, continuity, and maximum distance. Blueprint code can report a manual interaction through `ReportInteraction()`.

### `UQuizLessonStep`

Owns an array of questions with answer choices; each choice marks whether it is correct. `SubmitAnswer()` records results and updates score/state. The passing-score option and threshold are configurable. The threshold is expressed as a percentage value (default `70.f`), not a fraction between zero and one. Quiz state values are `WaitingToStart`, `ShowingQuestion`, `ShowingResults`, and `Completed`.

### `UMetahumanLessonStep`

Provides a voice line (`USoundBase`) and matching animation (`UAnimSequence`) and exposes `PlayVoiceLine()`. It uses the project's Metahuman base/presenter behavior. The TextToSpeech plugin is enabled in the project descriptor, but this step's declared voice assets are recorded audio/animation assets; do not assume that this step is a general TTS service.

## Shared lesson types

`ELessonStepType` remains declared with Assemble, Focus, Interaction, Quiz, and Metahuman values, but `FLessonStepData` no longer uses it to construct steps. Its runtime fields are:

| Field | Purpose |
|---|---|
| `StepInstance` | Instanced, preconfigured `ULessonStep` consumed by the manager. |
| `StepClass` | Class metadata exposed to authoring; current manager initialization does not instantiate it when `StepInstance` is null. |

Quiz structs (`FQuizChoice`, `FQuizQuestion`, and `FQuizQuestionResult`) and `EQuizState` are declared in `QuizLessonStep.h`, rather than a separate `QuizTypes` module/header.

## Lifecycle and progression

```text
Level GameMode
  -> InitializeLessonFromDataAsset(Data Asset)
       -> collect configured StepInstance objects
       -> bind each OnStepCompleted delegate
       -> link PreviousStep / NextStep
  -> StartLesson()
       -> activate current step and update lesson UI
       -> step lifecycle events and optional step ticking
       -> completion delegate or enabled completion polling
       -> transition delay (if configured)
       -> next step, or lesson-completed event
```

Completion polling only runs for a current step that sets `bWantsTickWhileActive`; event-driven step implementations can complete directly. `bAutoAdvanceSteps` controls automatic completion handling. The UI manager receives step/instruction/progress updates from the lesson manager.

## Authoring checklist

1. Create/configure a `ULessonDataAsset` for the level and fill its metadata and `StepDefinitions`.
2. Add configured instanced step objects to `StepInstance`; setting only `StepClass` is insufficient for the current initialization path.
3. Configure step-specific target references and criteria, including a level actor/assembly reference where required.
4. Assign the lesson Data Asset and UI setup through the level's GameMode/Blueprint configuration.
5. For AssembleSteps, align target classes, assembly actor class, expected counts, and snap compatibility. Validate full-assembly criteria in play because connection records are currently cleaned up when their physics constraint is null.
6. Test the configured level in Unreal. This document describes C++ behavior; Blueprint assets, widget setup, and map references remain part of the runtime contract.

## Source locations

- [LessonTypes](Source/MechatronicsVR/Lesson/LessonTypes.h)
- [LessonDataAsset](Source/MechatronicsVR/Lesson/LessonDataAsset.h)
- [LessonStep](Source/MechatronicsVR/Lesson/LessonStep.h)
- [LessonManagerComponent](Source/MechatronicsVR/Lesson/LessonManagerComponent.cpp)
- [AssembleStep](Source/MechatronicsVR/Lesson/AssembleStep.h)
- [FocusStep](Source/MechatronicsVR/Lesson/FocusStep.h)
- [InteractionStep](Source/MechatronicsVR/Lesson/InteractionStep.h)
- [QuizLessonStep](Source/MechatronicsVR/Lesson/QuizLessonStep.h)
- [MetahumanLessonStep](Source/MechatronicsVR/Lesson/MetahumanLessonStep.h)
