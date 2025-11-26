#include "CityPerfMonitor.h"
#include "Engine/Engine.h" 
#include "RHIStats.h" 
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h" // Required for registering commands manually

void UCityPerfMonitor::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// --- Manual Console Command Registration ---
	// This bypasses the standard input routing and guarantees the command works globally.

	ToggleStatsCommand = IConsoleManager::Get().RegisterConsoleCommand(
		TEXT("ToggleCityStats"),
		TEXT("Show/Hide City Performance Monitor UI"),
		FConsoleCommandDelegate::CreateUObject(this, &UCityPerfMonitor::ToggleCityStats),
		ECVF_Default
	);

	ToggleRecordCommand = IConsoleManager::Get().RegisterConsoleCommand(
		TEXT("ToggleCityRecord"),
		TEXT("Start/Stop CSV Recording"),
		FConsoleCommandDelegate::CreateUObject(this, &UCityPerfMonitor::ToggleCityRecord),
		ECVF_Default
	);

	UE_LOG(LogTemp, Warning, TEXT(">>> CityPerfMonitor Ready. Commands 'ToggleCityStats' & 'ToggleCityRecord' registered manually. <<<"));
}

void UCityPerfMonitor::Deinitialize()
{
	// --- Cleanup Commands ---
	// If we don't unregister, the engine might crash when trying to call a dead object.
	if (ToggleStatsCommand)
	{
		IConsoleManager::Get().UnregisterConsoleObject(ToggleStatsCommand);
		ToggleStatsCommand = nullptr;
	}

	if (ToggleRecordCommand)
	{
		IConsoleManager::Get().UnregisterConsoleObject(ToggleRecordCommand);
		ToggleRecordCommand = nullptr;
	}

	if (bIsRecording)
	{
		ToggleCityRecord();
	}
	Super::Deinitialize();
}

void UCityPerfMonitor::Tick(float DeltaTime)
{
	// 1. Fetch Data
	float CurrentFPS = 1.0f / DeltaTime;
	int32 DrawCalls = GNumDrawCallsRHI[0];
	int32 Prims = GNumPrimitivesDrawnRHI[0];

	// 2. On-Screen Display
	if (bIsShowingStats && GEngine)
	{
		FString DebugMsg = FString::Printf(
			TEXT("[CityMonitor] FPS: %.0f | DrawCalls: %d | Tris: %.2f M %s"),
			CurrentFPS,
			DrawCalls,
			Prims / 1000000.0f,
			bIsRecording ? TEXT("(REC)") : TEXT("")
		);

		FColor TextColor = (CurrentFPS > 30.0f) ? FColor::Green : FColor::Red;
		GEngine->AddOnScreenDebugMessage(1, 0.0f, TextColor, DebugMsg);
	}

	// 3. CSV Recording
	if (bIsRecording)
	{
		float TimeSinceStart = FPlatformTime::Seconds() - RecordingStartTime;
		FString DataLine = FString::Printf(TEXT("%.3f,%.2f,%d,%.2f"), TimeSinceStart, CurrentFPS, DrawCalls, Prims / 1000000.0f);
		RecordedData.Add(DataLine);
	}
}

void UCityPerfMonitor::ToggleCityStats()
{
	bIsShowingStats = !bIsShowingStats;
	// Print to screen as well so you know it worked even if UI is hidden
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow,
			FString::Printf(TEXT("CityMonitor UI: %s"), bIsShowingStats ? TEXT("ON") : TEXT("OFF")));
	}
}

void UCityPerfMonitor::ToggleCityRecord()
{
	bIsRecording = !bIsRecording;

	if (bIsRecording)
	{
		RecordedData.Empty();
		RecordedData.Add(TEXT("Time,FPS,DrawCalls,Triangles(M)"));
		RecordingStartTime = FPlatformTime::Seconds();
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT(">>> RECORDING STARTED <<<"));
	}
	else
	{
		SaveDataToDisk();
	}
}

void UCityPerfMonitor::SaveDataToDisk()
{
	FString FileName = FString::Printf(TEXT("PerfData_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FString SaveDirectory = FPaths::ProjectSavedDir() + TEXT("CityMonitor/");
	FString FullPath = SaveDirectory + FileName;

	bool bSuccess = FFileHelper::SaveStringArrayToFile(RecordedData, *FullPath);

	if (bSuccess)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Cyan, FString::Printf(TEXT("SAVED: %s"), *FileName));
	}
	else
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("FAILED TO SAVE CSV!"));
	}
}