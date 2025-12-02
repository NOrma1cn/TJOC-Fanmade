// Fill out your copyright notice in the Description page of Project Settings.


#include "BPC_EventManager.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UBPC_EventManager::UBPC_EventManager()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f; // Update screen display every 0.5 seconds
	
	// Debug logging disabled by default
	bEnableDebugLog = false;
}


// Called when the game starts
void UBPC_EventManager::BeginPlay()
{
	Super::BeginPlay();
	
	LogDebug(TEXT("Event Manager Component Initialized"));
}


// Called every frame
void UBPC_EventManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Display events on screen if enabled
	if (bShowEventsOnScreen)
	{
		int32 KeyIndex = -1;
		
		// Header
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(KeyIndex--, 0.6f, FColor::Yellow, 
				FString::Printf(TEXT("=== Event Manager (%d Events) ==="), EventQueue.Num()));
		}

		// Display each event
		for (const auto& Pair : EventQueue)
		{
			const FManagedEvent& Event = Pair.Value;
			
			FString Status;
			FColor Color = FColor::White;
			
			if (Event.bWaitingForCompletion)
			{
				Status = TEXT("[WAITING]");
				Color = FColor::Orange;
			}
			else if (Event.bIsPaused)
			{
				Status = TEXT("[PAUSED]");
				Color = FColor::Cyan;
			}
			else if (Event.bIsRunning)
			{
				Status = TEXT("[RUNNING]");
				Color = FColor::Green;
			}
			else
			{
				Status = TEXT("[STOPPED]");
				Color = FColor::Red;
			}
			
			// Get remaining time
			float RemainingTime = 0.0f;
			if (UWorld* World = GetWorld())
			{
				RemainingTime = World->GetTimerManager().GetTimerRemaining(Event.TimerHandle);
				if (RemainingTime < 0.0f)
					RemainingTime = 0.0f;
			}
			
			FString EventInfo = FString::Printf(
				TEXT("%s '%s': Next in %.1fs | Interval=%.1fs, Count=%d, Loop=%s, WaitComp=%s"),
				*Status,
				*Event.EventID.ToString(),
				RemainingTime,
				Event.Interval,
				Event.ExecutionCount,
				Event.bIsLooping ? TEXT("Y") : TEXT("N"),
				Event.bWaitForCompletion ? TEXT("Y") : TEXT("N")
			);
			
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(KeyIndex--, 0.6f, Color, EventInfo);
			}
		}
	}
}

// ========== Event Management Implementation ==========

bool UBPC_EventManager::AddEventWithTarget(FName EventID, float Interval, UObject* TargetObject, FName FunctionName, bool bLooping, bool bWaitForCompletion)
{
	// Check if target object is valid first
	if (!IsValid(TargetObject))
	{
		LogDebug(TEXT("Failed to add event: Invalid target object"));
		return false;
	}

	// Check if function exists on target object
	UFunction* Function = TargetObject->FindFunction(FunctionName);
	if (!Function)
	{
		LogDebug(FString::Printf(TEXT("Failed to add event: Function '%s' not found on target object"), *FunctionName.ToString()));
		return false;
	}

	// Auto-generate Event ID if not provided
	FName ActualEventID = EventID;
	if (ActualEventID == NAME_None)
	{
		// Use function name as base
		ActualEventID = FunctionName;
		
		// If it already exists, add suffix
		if (EventQueue.Contains(ActualEventID))
		{
			int32 Suffix = 1;
			FName TestName;
			do
			{
				TestName = FName(*FString::Printf(TEXT("%s_%d"), *FunctionName.ToString(), Suffix));
				Suffix++;
			} while (EventQueue.Contains(TestName));
			
			ActualEventID = TestName;
		}
		
		LogDebug(FString::Printf(TEXT("Auto-generated Event ID: '%s'"), *ActualEventID.ToString()));
	}
	// Check if event already exists with provided ID
	else if (EventQueue.Contains(ActualEventID))
	{
		LogDebug(FString::Printf(TEXT("Event '%s' already exists"), *ActualEventID.ToString()));
		return false;
	}

	// Create event structure
	FManagedEvent NewEvent;
	NewEvent.EventID = ActualEventID;
	NewEvent.Interval = FMath::Max(Interval, 0.01f); // Minimum interval 0.01 seconds
	NewEvent.bIsLooping = bLooping;
	NewEvent.bIsPaused = false;
	NewEvent.bIsRunning = true;
	NewEvent.ExecutionCount = 0;
	NewEvent.bWaitForCompletion = bWaitForCompletion;
	NewEvent.bWaitingForCompletion = false;

	// Store target object and function name
	NewEvent.TargetObject = TargetObject;
	NewEvent.TargetFunctionName = FunctionName;

	// Create delegate, bind to internal execution function (for wait logic)
	NewEvent.EventDelegate.BindUObject(this, &UBPC_EventManager::OnEventExecutedInternal, EventID);

	// Add event to queue
	EventQueue.Add(ActualEventID, NewEvent);

	// Start timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			EventQueue[ActualEventID].TimerHandle,
			NewEvent.EventDelegate,
			NewEvent.Interval,
			NewEvent.bIsLooping
		);

		LogDebug(FString::Printf(TEXT("Event '%s' added successfully targeting '%s::%s' (Interval: %.2fs, Looping: %s)"),
			*ActualEventID.ToString(), 
			*TargetObject->GetName(),
			*FunctionName.ToString(),
			Interval, 
			bLooping ? TEXT("Yes") : TEXT("No")));
		
		return true;
	}

	// If failed to get world, remove event
	EventQueue.Remove(ActualEventID);
	LogDebug(TEXT("Failed to add event: World not available"));
	return false;
}

bool UBPC_EventManager::AddEvent(FName EventID, float Interval, FTimerDelegate Delegate, bool bLooping, bool bWaitForCompletion)
{
	// Check if EventID is valid
	if (EventID == NAME_None)
	{
		LogDebug(TEXT("Failed to add event: Invalid EventID"));
		return false;
	}

	// Check if event already exists
	if (EventQueue.Contains(EventID))
	{
		LogDebug(FString::Printf(TEXT("Event '%s' already exists"), *EventID.ToString()));
		return false;
	}

	// Check if delegate is bound
	if (!Delegate.IsBound())
	{
		LogDebug(TEXT("Failed to add event: Delegate is not bound"));
		return false;
	}

	// Create event structure
	FManagedEvent NewEvent;
	NewEvent.EventID = EventID;
	NewEvent.Interval = FMath::Max(Interval, 0.01f); // Minimum interval 0.01 seconds
	NewEvent.bIsLooping = bLooping;
	NewEvent.bIsPaused = false;
	NewEvent.bIsRunning = true;
	NewEvent.ExecutionCount = 0;
	NewEvent.bWaitForCompletion = bWaitForCompletion;
	NewEvent.bWaitingForCompletion = false;
	NewEvent.EventDelegate = Delegate;

	// Add event to queue
	EventQueue.Add(EventID, NewEvent);

	// Start timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			EventQueue[EventID].TimerHandle,
			NewEvent.EventDelegate,
			NewEvent.Interval,
			NewEvent.bIsLooping
		);

		LogDebug(FString::Printf(TEXT("Event '%s' added successfully (Interval: %.2fs, Looping: %s)"),
			*EventID.ToString(), Interval, bLooping ? TEXT("Yes") : TEXT("No")));
		
		return true;
	}

	// If failed to get world, remove event
	EventQueue.Remove(EventID);
	LogDebug(TEXT("Failed to add event: World not available"));
	return false;
}

bool UBPC_EventManager::RemoveEvent(FName EventID)
{
	if (!EventQueue.Contains(EventID))
	{
		LogDebug(FString::Printf(TEXT("Event '%s' does not exist"), *EventID.ToString()));
		return false;
	}

	// Clear timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EventQueue[EventID].TimerHandle);
	}

	// Remove from queue
	EventQueue.Remove(EventID);
	
	LogDebug(FString::Printf(TEXT("Event '%s' removed successfully"), *EventID.ToString()));
	return true;
}

bool UBPC_EventManager::PauseEvent(FName EventID)
{
	if (!EventQueue.Contains(EventID))
	{
		LogDebug(FString::Printf(TEXT("Event '%s' does not exist"), *EventID.ToString()));
		return false;
	}

	FManagedEvent& Event = EventQueue[EventID];
	
	if (Event.bIsPaused)
	{
		LogDebug(FString::Printf(TEXT("Event '%s' is already paused"), *EventID.ToString()));
		return false;
	}

	// Pause timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().PauseTimer(Event.TimerHandle);
		Event.bIsPaused = true;
		Event.bIsRunning = false;
		
		LogDebug(FString::Printf(TEXT("Event '%s' paused"), *EventID.ToString()));
		return true;
	}

	return false;
}

bool UBPC_EventManager::ResumeEvent(FName EventID)
{
	if (!EventQueue.Contains(EventID))
	{
		LogDebug(FString::Printf(TEXT("Event '%s' does not exist"), *EventID.ToString()));
		return false;
	}

	FManagedEvent& Event = EventQueue[EventID];
	
	if (!Event.bIsPaused)
	{
		LogDebug(FString::Printf(TEXT("Event '%s' is not paused"), *EventID.ToString()));
		return false;
	}

	// Resume timer
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().UnPauseTimer(Event.TimerHandle);
		Event.bIsPaused = false;
		Event.bIsRunning = true;
		
		LogDebug(FString::Printf(TEXT("Event '%s' resumed"), *EventID.ToString()));
		return true;
	}

	return false;
}

void UBPC_EventManager::ClearAllEvents()
{
	if (UWorld* World = GetWorld())
	{
		// Clear all timers
		for (auto& Pair : EventQueue)
		{
			World->GetTimerManager().ClearTimer(Pair.Value.TimerHandle);
		}
	}

	int32 Count = EventQueue.Num();
	EventQueue.Empty();
	
	LogDebug(FString::Printf(TEXT("All events cleared (%d events)"), Count));
}

void UBPC_EventManager::PauseAllEvents()
{
	if (UWorld* World = GetWorld())
	{
		int32 PausedCount = 0;
		for (auto& Pair : EventQueue)
		{
			if (!Pair.Value.bIsPaused)
			{
				World->GetTimerManager().PauseTimer(Pair.Value.TimerHandle);
				Pair.Value.bIsPaused = true;
				Pair.Value.bIsRunning = false;
				PausedCount++;
			}
		}
		
		LogDebug(FString::Printf(TEXT("All events paused (%d events)"), PausedCount));
	}
}

void UBPC_EventManager::ResumeAllEvents()
{
	if (UWorld* World = GetWorld())
	{
		int32 ResumedCount = 0;
		for (auto& Pair : EventQueue)
		{
			if (Pair.Value.bIsPaused)
			{
				World->GetTimerManager().UnPauseTimer(Pair.Value.TimerHandle);
				Pair.Value.bIsPaused = false;
				Pair.Value.bIsRunning = true;
				ResumedCount++;
			}
		}
		
		LogDebug(FString::Printf(TEXT("All events resumed (%d events)"), ResumedCount));
	}
}

// ========== Status Query Implementation ==========

bool UBPC_EventManager::IsEventExists(FName EventID) const
{
	return EventQueue.Contains(EventID);
}

bool UBPC_EventManager::IsEventRunning(FName EventID) const
{
	if (const FManagedEvent* Event = EventQueue.Find(EventID))
	{
		return Event->bIsRunning;
	}
	return false;
}

bool UBPC_EventManager::IsEventPaused(FName EventID) const
{
	if (const FManagedEvent* Event = EventQueue.Find(EventID))
	{
		return Event->bIsPaused;
	}
	return false;
}

bool UBPC_EventManager::GetEventInfo(FName EventID, FManagedEvent& OutEventInfo) const
{
	if (const FManagedEvent* Event = EventQueue.Find(EventID))
	{
		OutEventInfo = *Event;
		return true;
	}
	return false;
}

TArray<FName> UBPC_EventManager::GetAllEventIDs() const
{
	TArray<FName> EventIDs;
	EventQueue.GetKeys(EventIDs);
	return EventIDs;
}

int32 UBPC_EventManager::GetEventCount() const
{
	return EventQueue.Num();
}

// ========== Internal Function Implementation ==========

void UBPC_EventManager::OnEventExecutedInternal(FName EventID)
{
	if (!EventQueue.Contains(EventID))
	{
		return;
	}

	FManagedEvent& Event = EventQueue[EventID];
	
	// Increment execution count
	Event.ExecutionCount++;
	
	LogDebug(FString::Printf(TEXT("Event '%s' executed (Count: %d)"), 
		*EventID.ToString(), Event.ExecutionCount));

	// Call target function if using AddEventWithTarget
	if (Event.TargetObject && Event.TargetFunctionName != NAME_None)
	{
		UFunction* Function = Event.TargetObject->FindFunction(Event.TargetFunctionName);
		if (Function)
		{
			Event.TargetObject->ProcessEvent(Function, nullptr);
			LogDebug(FString::Printf(TEXT("Called target function '%s' on '%s'"),
				*Event.TargetFunctionName.ToString(),
				*Event.TargetObject->GetName()));
		}
	}

	// Trigger Blueprint event
	OnEventExecuted.Broadcast(EventID);

	// [New Logic] If waiting for completion is required
	if (Event.bWaitForCompletion && Event.bIsLooping)
	{
		// Clear timer completely, wait for completion notification
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(Event.TimerHandle);
			Event.bWaitingForCompletion = true;
			Event.bIsRunning = false;
			
			LogDebug(FString::Printf(TEXT("Event '%s' waiting for completion notification (timer cleared)"), 
				*EventID.ToString()));
		}
	}
	// If not a looping event, mark as not running after one execution
	else if (!Event.bIsLooping)
	{
		Event.bIsRunning = false;
		LogDebug(FString::Printf(TEXT("Event '%s' completed (non-looping)"), *EventID.ToString()));
	}
}

void UBPC_EventManager::LogDebug(const FString& Message) const
{
	if (bEnableDebugLog)
	{
		UE_LOG(LogTemp, Log, TEXT("[EventManager] %s"), *Message);
	}
}

bool UBPC_EventManager::NotifyEventCompleted(FName EventID)
{
	if (!EventQueue.Contains(EventID))
	{
		LogDebug(FString::Printf(TEXT("Cannot notify: Event '%s' does not exist"), 
			*EventID.ToString()));
		return false;
	}

	FManagedEvent& Event = EventQueue[EventID];
	
	if (!Event.bWaitingForCompletion)
	{
		LogDebug(FString::Printf(TEXT("Event '%s' is not waiting for completion"), 
			*EventID.ToString()));
		return false;
	}

	// Restart timer from now
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			Event.TimerHandle,
			Event.EventDelegate,
			Event.Interval,
			Event.bIsLooping
		);
		
		Event.bWaitingForCompletion = false;
		Event.bIsRunning = true;
		
		LogDebug(FString::Printf(TEXT("Event '%s' completion notified, timer restarted"), 
			*EventID.ToString()));
		
		return true;
	}

	return false;
}

bool UBPC_EventManager::IsEventWaitingForCompletion(FName EventID) const
{
	if (const FManagedEvent* Event = EventQueue.Find(EventID))
	{
		return Event->bWaitingForCompletion;
	}
	return false;
}
