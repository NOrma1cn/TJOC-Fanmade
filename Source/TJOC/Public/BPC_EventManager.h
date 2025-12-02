// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BPC_EventManager.generated.h"

// Blueprint event signature for when an event is completed
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEventCompletedSignature, FName, EventID);

// Managed event structure
USTRUCT(BlueprintType)
struct FManagedEvent
{
	GENERATED_BODY()

	// Unique event identifier
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName EventID;

	// Unreal timer handle
	FTimerHandle TimerHandle;

	// Execution interval in seconds
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	float Interval;

	// Whether to loop
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bIsLooping;

	// Whether paused
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bIsPaused;

	// Whether currently running
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bIsRunning;

	// Whether to wait for completion notification
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bWaitForCompletion;

	// Whether waiting for completion
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bWaitingForCompletion;

	// Execution count
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	int32 ExecutionCount;

	// Delegate for executing the actual function
	FTimerDelegate EventDelegate;

	// Target object and function name (for AddEventWithTarget)
	UPROPERTY()
	UObject* TargetObject = nullptr;
	
	FName TargetFunctionName = NAME_None;

	// Default constructor
	FManagedEvent()
		: EventID(NAME_None)
		, Interval(1.0f)
		, bIsLooping(false)
		, bIsPaused(false)
		, bIsRunning(false)
		, bWaitForCompletion(false)
		, bWaitingForCompletion(false)
		, ExecutionCount(0)
	{
	}
};

/**
 * Event Manager Component
 * Manages timed event execution with pause, resume, and loop support
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TJOC_API UBPC_EventManager : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UBPC_EventManager();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ========== Event Management ==========

	/**
	 * Add a new event with specific target object and function name
	 * @param EventID Unique event identifier
	 * @param Interval Execution interval in seconds
	 * @param TargetObject Target object to call function on
	 * @param FunctionName Name of the UFUNCTION to call (must be UFUNCTION marked)
	 * @param bLooping Whether to loop execution
	 * @param bWaitForCompletion Whether to wait for completion notification (for async operations)
	 * @return Whether successfully added
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool AddEventWithTarget(FName EventID, float Interval, UObject* TargetObject, FName FunctionName, bool bLooping = true, bool bWaitForCompletion = false);

	/**
	 * Add a new event (C++ version, uses delegate)
	 * @param EventID Unique event identifier
	 * @param Interval Execution interval in seconds
	 * @param Delegate Delegate to execute
	 * @param bLooping Whether to loop execution
	 * @param bWaitForCompletion Whether to wait for completion notification (for async operations)
	 * @return Whether successfully added
	 */
	bool AddEvent(FName EventID, float Interval, FTimerDelegate Delegate, bool bLooping = true, bool bWaitForCompletion = false);

	/**
	 * Remove specified event
	 * @param EventID Event identifier
	 * @return Whether successfully removed
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool RemoveEvent(FName EventID);

	/**
	 * Pause specified event
	 * @param EventID Event identifier
	 * @return Whether successfully paused
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool PauseEvent(FName EventID);

	/**
	 * Resume specified event
	 * @param EventID Event identifier
	 * @return Whether successfully resumed
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool ResumeEvent(FName EventID);

	/**
	 * Clear all events
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	void ClearAllEvents();

	/**
	 * Pause all events
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	void PauseAllEvents();

	/**
	 * Resume all events
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	void ResumeAllEvents();

	// ========== Async Completion Notification ==========

	/**
	 * Notify that event execution has completed
	 * Used to notify the component that async function has finished and can continue to next cycle
	 * @param EventID Event identifier
	 * @return Whether successfully notified
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool NotifyEventCompleted(FName EventID);

	// ========== Status Queries ==========

	/**
	 * Check if event exists
	 * @param EventID Event identifier
	 * @return Whether exists
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	bool IsEventExists(FName EventID) const;

	/**
	 * Check if event is running
	 * @param EventID Event identifier
	 * @return Whether running
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	bool IsEventRunning(FName EventID) const;

	/**
	 * Check if event is paused
	 * @param EventID Event identifier
	 * @return Whether paused
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	bool IsEventPaused(FName EventID) const;

	/**
	 * Check if event is waiting for completion notification
	 * @param EventID Event identifier
	 * @return Whether waiting
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	bool IsEventWaitingForCompletion(FName EventID) const;

	/**
	 * Get event information
	 * @param EventID Event identifier
	 * @param OutEventInfo Output event information
	 * @return Whether successfully retrieved
	 */
	UFUNCTION(BlueprintCallable, Category = "Event Manager")
	bool GetEventInfo(FName EventID, FManagedEvent& OutEventInfo) const;

	/**
	 * Get all event ID list
	 * @return Event ID array
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	TArray<FName> GetAllEventIDs() const;

	/**
	 * Get current active event count
	 * @return Event count
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event Manager")
	int32 GetEventCount() const;

	// ========== Blueprint Events ==========

	/**
	 * Triggered when event executes (Blueprint event)
	 * Can listen to this event in Blueprint to execute specific logic
	 */
	UPROPERTY(BlueprintAssignable, Category = "Event Manager")
	FEventCompletedSignature OnEventExecuted;

	// ========== Debug Options ==========

	/**
	 * Whether to enable debug logging
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event Manager|Debug")
	bool bEnableDebugLog;

	/**
	 * Whether to display event status on screen
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event Manager|Debug")
	bool bShowEventsOnScreen = false;

private:
	// Event queue (using Map for fast lookup by ID)
	UPROPERTY()
	TMap<FName, FManagedEvent> EventQueue;

	/**
	 * Internal event execution callback (for Blueprint events)
	 * @param EventID Event identifier
	 */
	void OnEventExecutedInternal(FName EventID);

	/**
	 * Debug logging helper function
	 */
	void LogDebug(const FString& Message) const;
};
