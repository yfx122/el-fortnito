#pragma once
#include <cstdint>

// 44.10 (CL 61568780) -- verified against the 2026-12-17 public dump.
// Lines marked [44.00] were not in the 44.10 dump and are still build-sensitive:
// check them with the runtime chain dump after every patch before trusting them.

namespace offsets {

	inline uintptr_t Gengine = 0x1C755308;                // global: GEngine
	inline uintptr_t GWorld = 0x1C753820;                  // global: UWorld (preferred when it validates)
	inline uintptr_t GameViewport = 0xB70;                 // UEngine::GameViewport
    inline uintptr_t World = 0x78;                         // UGameViewportClient::World

	inline uintptr_t LocalPlayers = 0x38;                  // UGameInstance::LocalPlayers (TArray<ULocalPlayer*>)
	inline uintptr_t PlayerController = 0x30;              // ULocalPlayer::PlayerController
	inline uintptr_t PlayerCameraManager = 0x330;          // [44.00] APlayerController::PlayerCameraManager
	inline uintptr_t ControlRotation = 0x2f0;              // [44.00] APlayerController::ControlRotation (FRotator, 3 doubles)
	inline uintptr_t AcknowledgedPawn = 0x320;             // APlayerController::AcknowledgedPawn
	inline uintptr_t PlayerState = 0x298;                  // APawn::PlayerState
	inline uintptr_t TeamIndex = 0x1001;                   // AFortPlayerStateAthena::TeamIndex (uint8)
	inline uintptr_t ServerWorldTime = 0x2B0;              // AGameStateBase::ServerWorldTimeSecondsDelta (float)

	inline uintptr_t OwningGameInstance = 0x250;           // UWorld::OwningGameInstance
	inline uintptr_t GameState = 0x1d8;                    // UWorld::GameState
	inline uintptr_t Levels = 0x1f0;                       // UWorld::Levels (TArray<ULevel*>)
	inline uintptr_t Actors = 0x40;                        // ULevel::Actors (TArray<AActor*>)
	inline uintptr_t PlayerArray = 0x290;                  // AGameStateBase::PlayerArray (TArray<APlayerState*>)

	inline uintptr_t RootComponent = 0x1b0;                // AActor::RootComponent
	inline uintptr_t PawnPrivate = 0x2f0;                  // APlayerState::PawnPrivate
	inline uintptr_t Mesh = 0x2f8;                         // ACharacter::Mesh (USkeletalMeshComponent*)
	inline uintptr_t Dying = 0x738;                        // AFortPlayerPawn::bIsDying (bit 1 of byte at 0x738)
	inline uintptr_t PlayedDying = 0x739;                  // [44.00] AFortPlayerPawn::bPlayedDying (bit 0)
	inline uintptr_t IsBot = 0x282;                        // APlayerState::bIsABot (bit 3 of byte at 0x282)
	inline uintptr_t BoneArray = 0x660;                    // USkinnedMeshComponent::BoneArray (TArray<FTransform>)
	inline uintptr_t BoneCache = 0x670;                    // USkinnedMeshComponent::BoneArray cache pointer
	inline uintptr_t CharacterMovement = 0x300;            // [44.00] ACharacter::CharacterMovement
	inline uintptr_t Velocity = 0xD0;                      // [44.00] UMovementComponent::Velocity
	inline uintptr_t Acceleration = 0x328;                 // [44.00] UCharacterMovementComponent::Acceleration
	inline uintptr_t GravityScale = 0x198;                 // [44.00] UCharacterMovementComponent::GravityScale
	inline uintptr_t MovementMode = 0x231;                 // [44.00] UCharacterMovementComponent::MovementMode
	inline uintptr_t MaxWalkSpeed = 0x278;                 // [44.00] UCharacterMovementComponent::MaxWalkSpeed
	inline uintptr_t BrakingDecelerationWalking = 0x2A0;   // [44.00]
	inline uintptr_t BrakingDecelerationFalling = 0x2A4;   // [44.00]
	inline uintptr_t CompressedPing = 0x280;               // [44.00] APlayerState::CompressedPing (uint8 x4 = ms)
	inline uintptr_t WeaponStatHandle = 0x128;             // [44.00] UFortWeaponItemDefinition::WeaponStatHandle
	inline uintptr_t WeaponProjectileVelocity = 0x4A0;     // [44.00] FFortRangedWeaponStats::ProjectileVelocity

	inline uintptr_t ComponentToWorld = 0x1E0;             // USceneComponent::ComponentToWorld (FTransform)
	inline uintptr_t RelativeLocation = 0x138;             // USceneComponent::RelativeLocation (FVector)
	inline uintptr_t RelativeRotation = 0x150;             // [44.00] USceneComponent::RelativeRotation (FRotator)
	inline uintptr_t LastRenderTime = 0x32C;               // USkinnedMeshComponent::LastRenderTime
	inline uintptr_t WorldTime = 0x1A0;                     // [44.00] unused legacy

	// Visibility check v2: current time / tolerance read from the mesh's render ctx.
	inline uintptr_t MeshRenderCtx = 0xA8;                 // [44.00] mesh + 0xA8 -> render ctx pointer
	inline uintptr_t RenderCtxWorldTime = 0x7B8;           // [44.00] render ctx + 0x7B8 (double)
	inline uintptr_t RenderCtxMinTolerance = 0x7DC;        // [44.00] render ctx + 0x7DC (float)
	inline uintptr_t RenderFlag = 0x338;                    // [44.00] mesh + 0x338 (uint8, bit 0)

	// UWorld::DefaultPhysicsVolume (0x170) + 0x20: TArray<world_cached_view_info>.
	// Probed at runtime when this is stale.
	inline uintptr_t CachedViewInfo = 0x190;               // [44.00]

	inline uintptr_t CurrentVehicle = 0x2DB8;              // [44.00] AFortPlayerPawn::CurrentVehicle
	inline uintptr_t CurrentWeapon = 0x9F8;                // AFortPawn::CurrentWeapon
	inline uintptr_t WeaponData = 0x6C0;                   // AFortWeapon::WeaponData
	inline uintptr_t ProjectileSpeed = 0x2608;             // AFortWeapon::ProjectileSpeed (float, cm/s)
	inline uintptr_t ProjectileGravity = 0x260C;           // AFortWeapon::ProjectileGravity (float)

	// Mouse input aimbot (APlayerController / UPlayerInput)
	inline uintptr_t PlayerInput = 0x3F0;                  // [44.00] APlayerController::PlayerInput
	inline uintptr_t InvertedAxis = 0x1A0;                 // [44.00] UPlayerInput::InvertedAxis
	inline uintptr_t InputYawScale = 0x4D0;                // [44.00] APlayerController::InputYawScale
}
