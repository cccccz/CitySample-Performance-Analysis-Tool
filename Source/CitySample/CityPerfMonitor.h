#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h" 
#include "CityPerfMonitor.generated.h"

// Forward declaration for the console command class
struct IConsoleCommand;

/**
 * Global subsystem for performance monitoring.
 * Now uses Manual Console Command Registration for 100% reliability.
 */
UCLASS()
class CITYSAMPLE_API UCityPerfMonitor : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return true; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCityPerfMonitor, STATGROUP_Tickables); }

	// --- Functions (No longer strictly need UFUNCTION(Exec), but keeping it is fine) ---
	void ToggleCityStats();
	void ToggleCityRecord();

private:
	// --- State Variables ---
	bool bIsShowingStats = false;
	bool bIsRecording = false;

	// --- Data Storage ---
	TArray<FString> RecordedData;
	float RecordingStartTime = 0.0f;

	void SaveDataToDisk();

	// --- Console Command Handles (The "Receipts") ---
	IConsoleCommand* ToggleStatsCommand = nullptr;
	IConsoleCommand* ToggleRecordCommand = nullptr;
};