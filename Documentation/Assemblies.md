# Assembly and Part Architecture

This document describes the implemented C++ assembly, snap, and part systems. Blueprint assets configure these classes for individual lessons.

## Main actors and components

- `APartActor` owns a physics mesh and the part-level grab, assembly, snap-validation, and visual behavior used by Blueprint part classes.
- `USnapPointComponent` identifies a connection location and carries compatibility metadata, including snap ID and compatible part or snap IDs. Compatibility is mutual: both points must accept one another. Snap validation also considers the points' world transforms and whether either point is already assembled.
- `USnapValidatorComponent` finds and validates candidate points. During an assembly step, target-class rules can constrain which part instances are eligible.
- `AAssemblyActor` owns base snap points and tracks member parts, logical connection records, expected part/connection counts, and assembly state. It broadcasts connection, disconnection, and state-change events.
- `UAssemblyComponent` provides additional assembly behavior on parts; exact configuration is supplied by each Blueprint.

## Connection flow

1. A student grabs and moves a part using the VR pawn's controller interaction and the part's grab component.
2. Snap validation searches for a nearby compatible snap point and computes a placement transform.
3. The part is moved to the candidate transform and `AAssemblyActor::ConnectParts` validates mutual compatibility and occupancy.
4. On success, the actor records the logical connection, marks both snap points assembled, updates assembly state and part membership, then broadcasts `OnPartsConnected`.

The current connection path does **not** create a physics constraint. Constraint creation and configuration helpers are present, but the call from `ConnectParts` is commented out. The connection record's constraint therefore remains null, and `CleanupInvalidConstraints()` removes records with missing constraints on the actor's next tick. Snap-point occupancy, part membership, and the connection event are updated first. Code that needs durable connection state must account for this cleanup behavior; `Connections`, `HasConnection`, and assembly progress are not persistent connection tracking in the current implementation.

## Assembly state and completion

`AAssemblyActor::IsFullyAssembled()` requires both expected counts **and** the current `FullyAssembled` state. `UpdateAssemblyState()` only assigns that state when `IsFullyAssembled()` returns true, creating a circular condition: the state cannot transition to `FullyAssembled` through this update path. In addition, connection cleanup can invalidate the record count because constraints are not created. Treat full-assembly checks and connection-based progress as nonfunctional until these code paths are corrected.

`UAssembleStep` configures an assembly actor class, target part classes, whether all targets must be present, whether targets must be connected, an optional minimum target count, and whether the assembly must be fully assembled. Targeting is class-based. If a lesson needs to distinguish visually similar pieces, use distinct Blueprint classes or another explicit step condition.

## Snap preview behavior

The active AssembleStep can enable outlines and placement arrows for target parts. Preview resolution runs continuously, preserves actor scale, and hides stale geometry when there is no valid target. When multiple unplaced parts contend for one target, the held part is preferred; otherwise actor name ordering determines the selected part. After a part snaps, another eligible part may resolve to the next open target.

## Part visual systems

- Electrical-flow arrows are generated on the part collision surface and can be configured for linear or circular motion, axis, direction, speed, mesh, size, and color. They visualize direction; they do not solve a circuit.
- `UMagneticFieldComponent` draws a configurable dipole-style field with instanced arrows. It is an educational approximation, not an electromagnetic solver.
- Motor spark instances can be emitted while a motorized part is active above its configured speed threshold and placed in an assembly. Emission and appearance are configurable per part.

## Authoring notes

- Pair snap points with matching compatibility settings and aligned relative placement transforms, then validate in the target level.
- Assign the correct assembly actor class on the lesson manager/step and ensure the level contains a matching actor instance.
- Configure expected counts to match the authored assembly. These counts drive full-assembly state and progress.
- Test connection, removal, reset, and lesson completion flows in Unreal because Blueprint assets and level setup are part of the runtime contract.

## Source locations

- [PartActor](../Source/MechatronicsVR/Public/PartActor.h)
- [SnapPointComponent](../Source/MechatronicsVR/Public/SnapPointComponent.h)
- [SnapValidatorComponent](../Source/MechatronicsVR/Public/SnapValidatorComponent.h)
- [AssemblyActor](../Source/MechatronicsVR/Public/AssemblyActor.h)
- [AssembleStep](../Source/MechatronicsVR/Lesson/AssembleStep.h)
onal visual aid, not a numerical circuit or finite-element field solver.onal visual aid, not a numerical circuit or finite-element field solver.