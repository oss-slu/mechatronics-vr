# MechatronicsVR Architecture

## Overview

MechatronicsVR is a Windows-focused virtual-reality training application built with Unreal Engine 5.7, C++, and Blueprint-authored content. Students manipulate physics-enabled mechatronics parts, connect compatible snap points, and follow step-by-step lessons in Unreal levels.

This document describes the current implementation; planned or incomplete capabilities are identified separately.

The [architecture diagrams](.github/modernize/assessment/engines/facts/architecture-diagram.md) show the application flow and component relationships.

## Runtime Architecture

### Level and lesson startup

`AMechatronicsGameMode` creates a `ULessonManagerComponent` and a `ULessonUIManagerComponent`. Its default pawn class is configured to the VR Template pawn Blueprint. A level can configure an `AutoStartLessonData` asset; when auto-start is enabled, the GameMode starts that lesson after a short delay.

`ULessonManagerComponent` initializes from the Data Asset's `StepDefinitions`. Each entry must supply a configured, instanced `ULessonStep` in `StepInstance`; the manager does not construct a step from `StepClass`. It binds to step-completion events, links the instances in order, and activates them. A step can complete from its own events or through manager polling when `bWantsTickWhileActive` is enabled. When configured to auto-advance, the manager waits for the transition delay before starting the next step.

### Lesson steps and presentation

The step base class provides lifecycle, reset, completion, and update events, with optional ticking. C++ step implementations in the project include:

- `UAssembleStep` — checks target part classes for presence/connections and can require full assembly or a minimum target count.
- `UFocusStep` — checks gaze angle, optional line of sight/distance, and focus duration.
- `UInteractionStep` — counts grabs, drops, proximity dwell, or manually reported interactions.
- `UQuizLessonStep` — manages questions, answer results, score, and an optional passing threshold (percentage units, default 70).
- `UMetahumanLessonStep` — plays configured voice-line audio and animation assets.

`ULessonUIManagerComponent` manages Unreal widget components and lesson UI presentation, including instructions, progress, and part highlighting. The level GameMode supplies the UI manager to the lesson manager.

### VR interaction and assembly

The VR pawn and motion-controller components provide tracked input. `UGrabComponent` handles grabbing and releasing parts; `UGrabRayCaster` supports controller-directed interaction. `APartActor` contains a physics-enabled mesh, grab component, assembly component, snap validator, and snap-preview behavior.

`USnapPointComponent` defines snap IDs and compatible parts or snap IDs. `USnapValidatorComponent` checks compatibility and, during an assembly step, can restrict valid connections to the step's target part classes. `AAssemblyActor` records parts and logical connections, updates its assembly state, and broadcasts connection and state-change events used by lesson steps.

### Part behavior and visual feedback

Part actors support configurable motor parameters and electrical-flow visualization. Electrical flow is represented by animated arrows rendered on the part mesh; direction can be linear or circular and can be reversed. This is a visual teaching aid, not an electrical-circuit simulation.

Snap previews provide ghost outlines and placement arrows. Assembly steps can enable previews for their target parts and clear them when the step stops.

Motorized parts can emit configurable moving spark mesh instances while the motor is active above a speed threshold and the part is placed in an assembly. The spark system applies tangential velocity and gravity, with lifetime and emission controlled by part properties.

`UMagneticFieldComponent` is an instanced mesh component that renders a configurable magnetic field as colored arrows. It calculates a dipole-like field, rebuilds its instances when properties change, and exposes world-wide enable/disable control for the current level.

The Unreal TextToSpeech plugin is enabled by the project descriptor, but the C++ Metahuman lesson step uses configured audio and animation assets. Do not treat TTS as the lesson step's active speech mechanism.

## Content and Technology

| Area | Current implementation |
|---|---|
| Engine | Unreal Engine 5.7 (`MechatronicsVR.uproject`) |
| Application code | C++ Unreal module with Blueprint integration |
| Input and VR | Enhanced Input and HeadMountedDisplay modules; OpenXR and OculusXR plugins enabled |
| User interface | Unreal Motion Graphics (UMG), Widget Components, and Blueprint-configured widgets |
| Lesson content | Unreal maps and Data Assets with instanced lesson steps |
| Interactive content | Blueprint actor assets, meshes, materials, audio, and other Unreal assets |
| Visual effects | Instanced cone/cube meshes for electrical, magnetic, and motor-spark feedback |
| Optional engine plugin | TextToSpeech is enabled; the C++ instructor step uses configured audio assets |
| External services | No required application database, cache, message broker, or web API |

The project includes a DC motor asset collection under `Content/DCMotorAssets`, including battery, horseshoe magnet, stator, and test-map content. Runtime lesson and assembly state is held in memory; authored maps, Data Assets, and other content are stored as Unreal project assets.

## Runtime Flow

1. Unreal loads a level and selects its configured GameMode.
2. The GameMode initializes the lesson and UI manager components.
3. If configured, the GameMode starts its lesson Data Asset.
4. The lesson manager activates the first configured step and updates lesson UI.
5. The student uses VR controls to manipulate parts and interact with the assembly.
6. Snap validation checks compatible points and current assembly-step targets.
7. The assembly actor records valid logical connections and broadcasts state events.
8. The active step checks its completion condition; the lesson manager updates progress and advances or completes the lesson.
9. Part ticks update previews, electrical-flow arrows, magnetic-field instances when attached, and motor sparks while an assembled motor is running.

## Current Limitations and Design Considerations

- **Logical connections are not guaranteed physical joints.** Physics-constraint creation methods exist in `AAssemblyActor`, but `ConnectParts` currently has the constraint-creation call commented out. It records the connection and updates assembly state without creating that constraint.
- **The connection record is cleaned up immediately.** `AAssemblyActor::Tick` currently treats a null or invalid physics constraint as broken and removes connection records on the next tick. Snap-point assembly flags and the assembly's part list remain updated, so lesson-specific code should use snap state or `OnPartsConnected` and avoid relying on `Connections` for persistent completion checks.
- **Full-assembly state has a circular check.** `IsFullyAssembled()` requires the state to already be `FullyAssembled`, while `UpdateAssemblyState()` only assigns that state when `IsFullyAssembled()` is true. The state therefore cannot be reached through this update path; full-assembly completion checks should be treated as nonfunctional until corrected.
- **Assembly-step targeting is class-based.** `UAssembleStep::TargetPartClasses` requires one or more matching instances per configured class; it has no named-instance targeting. Separate sibling Blueprint classes can distinguish two similarly shaped target parts.
- **Lesson progress is not persisted to disk.** `UMechatronicsGameInstance` has save/load entry points, but `SaveLessonProgress` and `LoadLessonProgress` are placeholders.
- **Cross-level lesson navigation needs validation.** Lesson-library and level-loading APIs exist on the GameInstance, but the current `LoadNextLesson` implementation uses the previous-lesson guard and previous index. Do not rely on it for next-lesson navigation until corrected.
- **Asset configuration is part of the runtime contract.** Each lesson level must use a GameMode whose lesson Data Asset and assembly references match that level's content.
- **Electrical-flow arrows are illustrative.** They do not calculate current, voltage, or circuit connectivity.
- **Magnetic-field arrows are visual approximations.** `UMagneticFieldComponent` produces an educational dipole-style field, not a complete finite-element or circuit-electromagnetic simulation.

## Key Source Locations

- GameMode and level lesson startup: [MechatronicsGameMode](Source/MechatronicsVR/Private/MechatronicsGameMode.cpp)
- Lesson sequencing and step activation: [LessonManagerComponent](Source/MechatronicsVR/Lesson/LessonManagerComponent.cpp)
- Lesson step data: [LessonTypes](Source/MechatronicsVR/Lesson/LessonTypes.h) and [LessonDataAsset](Source/MechatronicsVR/Lesson/LessonDataAsset.h)
- Parts and visual behavior: [PartActor](Source/MechatronicsVR/Public/PartActor.h) and [PartActor implementation](Source/MechatronicsVR/Private/PartActor.cpp)
- Snap compatibility: [SnapPointComponent](Source/MechatronicsVR/Public/SnapPointComponent.h) and [SnapValidatorComponent](Source/MechatronicsVR/Private/SnapValidatorComponent.cpp)
- Assembly state and connections: [AssemblyActor](Source/MechatronicsVR/Private/AssemblyActor.cpp)
- Magnetic-field visualization: [MagneticFieldComponent](Source/MechatronicsVR/Private/MagneticFieldComponent.cpp)
- Motor sparks and part visuals: [PartActor implementation](Source/MechatronicsVR/Private/PartActor.cpp)
- Cross-level lesson state: [MechatronicsGameInstance](Source/MechatronicsVR/Private/MechatronicsGameInstance.cpp)
