Squad AI Prototype (Unreal Engine 5.8)
A third-person gameplay prototype built with C++ and Blueprints demonstrating a coordinated enemy squad AI system using a C++ Group/Squad Manager, StateTree, EQS, NavMesh navigation, and Gameplay Ability System (GAS).

Key Features
1. Squad Manager (USquadManagerSubsystem — C++)
Tracks active squad members built on a shared BaseCharacter and shared target perception data.
Automatically groups enemies upon player detection via AIPerception (ReportTargetPerception).
Assigns combat roles (Support, Vanguard, Flanker) and formation slots so agents spread out and flank instead of stacking on a single point.
Dynamically re-distributes roles when a squad member dies or unregisters.
Includes a target-lost grace timer (3.0s) and generation tracking (Gen) for clean state transitions.

2. Enemy AI & Combat
Controller: AIC_SquadEnemy handling movement, obstacle avoidance, and navigation on the NavMesh.
Decision Making: ST_SquadEnemy (StateTree) handling idle/patrol states, target acquisition, formation movement, and combat engagement.
Combat: Melee combat between the player and enemies driven by Gameplay Abilities (GAS).

3. Level Spawner (B_ZombieSpawner)
Allows configuring enemy spawning on the test level using three synchronized arrays:
Enemy Class (class + optional SpawnDelay)
Points (spawn locations)
Rotations (spawn orientations)
Construction Script automatically resizes Points and Rotations to match Enemy Class length.
Includes editor preview actors and orientation arrows (Show Editor Preview), which are automatically cleaned up on Event BeginPlay.
Supports per-index spawn delays via SpawnWithDelay.

4. Debug Logs & Visualization
LogSquadManager output logs showing member registration/unregistration, role/assignment recalculations, target loss timers, and squad clears.
Standard UE AI/NavMesh/EQS debugging supported in PIE/Standalone (Gameplay Debugger, show Navigation).

Controls
WASD — Move
Mouse — Look
Mouse Wheel — Camera Zoom
LMB — Left-Hand Attack
RMB — Right-Hand Attack
Space — Jump

Level Setup (B_ZombieSpawner)
Place B_ZombieSpawner on the level.
Add entries to Enemy Class (placed at the top of the Details panel).
Adjust the auto-generated Points and Rotations elements for each slot.
Toggle Show Editor Preview to inspect placements in the editor.

Known Issues & Notes
Cold start ST_SquadEnemy: On a cold editor start, ST_SquadEnemy may require a manual Compile inside the asset before running PIE.
PIE teardown warnings: Exiting PIE may log harmless engine warnings from LogStateTree (StopLogic called after component tick is disabled during BeginTearingDown) and LogCrowdFollowing (RecastNavMesh unavailable during world teardown). These do not affect runtime behavior.
BP_PlayerCharacter dirty flag: The asset may occasionally appear as modified in Save Content after opening/PIE without manual edits.