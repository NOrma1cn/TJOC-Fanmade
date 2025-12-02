# 异步完成监听功能 - 使用示例

## 概述

异步完成监听允许事件在执行后等待手动通知才继续下一轮循环，适用于动画、资源加载、网络请求等异步操作。

---

## C++ 使用示例

### 基础使用流程

```cpp
// 1. 在Actor中保存EventManager引用
UPROPERTY()
UBPC_EventManager* EventManager;

void AMyActor::BeginPlay()
{
    Super::BeginPlay();
    
    EventManager = GetComponentByClass<UBPC_EventManager>();
    
    // 创建委托
    FTimerDelegate Delegate;
    Delegate.BindUObject(this, &AMyActor::OnAsyncEvent);
    
    // 添加事件，最后一个参数true表示需要等待完成通知
    EventManager->AddEvent(
        FName("AsyncEvent"), 
        5.0f,           // 间隔5秒
        Delegate, 
        true,           // 循环执行
        true            // ? 等待完成通知
    );
}

// 2. 事件执行函数
void AMyActor::OnAsyncEvent()
{
    UE_LOG(LogTemp, Log, TEXT("Async event started"));
    
    // 开始异步操作（例如播放动画）
    PlayMyAnimation();
    
    // ?? 注意：不要在这里调用 NotifyEventCompleted
    // 等动画真正完成后再调用
}

// 3. 异步操作完成的回调
void AMyActor::OnAnimationFinished()
{
    UE_LOG(LogTemp, Log, TEXT("Animation finished!"));
    
    // ? 通知事件管理器：异步操作完成，可以继续下一轮了
    EventManager->NotifyEventCompleted(FName("AsyncEvent"));
}
```

---

## 蓝图使用示例

### 完整流程

```
┌─────────────────────────────────────┐
│ Event BeginPlay                     │
└──────────────┬──────────────────────┘
               ↓
┌─────────────────────────────────────┐
│ Add Event BP                        │
│  - Event ID: "LoadResources"        │
│  - Interval: 3.0                    │
│  - Looping: True                    │
│  - Wait For Completion: True ?     │
└──────────────┬──────────────────────┘
               ↓
┌─────────────────────────────────────┐
│ On Event Executed (监听)            │
└──────────────┬──────────────────────┘
               ↓
┌─────────────────────────────────────┐
│ Branch (Event ID == "LoadResources")│
└──────────────┬──────────────────────┘
               ↓ True
┌─────────────────────────────────────┐
│ 开始异步加载资源                    │
│ (Load Asset Async)                  │
└──────────────┬──────────────────────┘
               ↓
          (等待加载完成)
               ↓
┌─────────────────────────────────────┐
│ On Loaded (异步加载完成回调)       │
└──────────────┬──────────────────────┘
               ↓
┌─────────────────────────────────────┐
│ Notify Event Completed ?           │
│  - Event ID: "LoadResources"        │
└─────────────────────────────────────┘
```

---

## 实际应用场景

### 场景1：动画序列播放

```cpp
void ACharacter::SetupAnimationLoop()
{
    FTimerDelegate Delegate;
    Delegate.BindUObject(this, &ACharacter::PlayNextAnimation);
    
    // 每隔一段时间播放动画，但要等上一个动画完成
    EventManager->AddEvent(FName("AnimLoop"), 0.5f, Delegate, true, true);
}

void ACharacter::PlayNextAnimation()
{
    // 播放动画
    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
    AnimInstance->Montage_Play(MyMontage);
    
    // 绑定动画完成回调
    AnimInstance->Montage_SetEndDelegate(
        FOnMontageEnded::CreateUObject(this, &ACharacter::OnAnimationComplete),
        MyMontage
    );
}

void ACharacter::OnAnimationComplete(UAnimMontage* Montage, bool bInterrupted)
{
    if (!bInterrupted)
    {
        // 动画正常完成，通知事件管理器
        EventManager->NotifyEventCompleted(FName("AnimLoop"));
    }
}
```

### 场景2：资源加载管理

```cpp
void AGameMode::SetupResourceLoader()
{
    FTimerDelegate Delegate;
    Delegate.BindUObject(this, &AGameMode::LoadNextResource);
    
    // 每10秒加载一批资源，等待加载完成后再继续
    EventManager->AddEvent(FName("ResourceLoader"), 10.0f, Delegate, true, true);
}

void AGameMode::LoadNextResource()
{
    // 异步加载资源
    FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();
    
    StreamableManager.RequestAsyncLoad(
        AssetsToLoad,
        FStreamableDelegate::CreateUObject(this, &AGameMode::OnResourcesLoaded)
    );
}

void AGameMode::OnResourcesLoaded()
{
    UE_LOG(LogTemp, Log, TEXT("Resources loaded successfully"));
    
    // 通知完成
    EventManager->NotifyEventCompleted(FName("ResourceLoader"));
}
```

### 场景3：网络请求轮询

```cpp
void AOnlineManager::SetupStatusCheck()
{
    FTimerDelegate Delegate;
    Delegate.BindLambda([this]() {
        CheckServerStatus();
    });
    
    // 每30秒检查服务器状态，等待响应
    EventManager->AddEvent(FName("ServerCheck"), 30.0f, Delegate, true, true);
}

void AOnlineManager::CheckServerStatus()
{
    // 发送HTTP请求
    TSharedRef<IHttpRequest> Request = FHttpModule::Get().CreateRequest();
    Request->OnProcessRequestComplete().BindUObject(
        this, &AOnlineManager::OnStatusReceived
    );
    Request->SetURL("https://api.example.com/status");
    Request->ProcessRequest();
}

void AOnlineManager::OnStatusReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess)
{
    if (bSuccess)
    {
        // 处理响应
        ProcessServerStatus(Response->GetContentAsString());
    }
    
    // 通知完成（无论成功与否都要通知）
    EventManager->NotifyEventCompleted(FName("ServerCheck"));
}
```

---

## 状态查询

### 检查是否正在等待

```cpp
void AMyActor::CheckEventStatus()
{
    FName EventID = FName("AsyncEvent");
    
    // 检查事件是否存在
    if (EventManager->IsEventExists(EventID))
    {
        // 检查是否正在等待完成
        if (EventManager->IsEventWaitingForCompletion(EventID))
        {
            UE_LOG(LogTemp, Warning, TEXT("Event is waiting for completion!"));
        }
        
        // 获取完整信息
        FManagedEvent EventInfo;
        if (EventManager->GetEventInfo(EventID, EventInfo))
        {
            UE_LOG(LogTemp, Log, TEXT("Wait For Completion: %s"), 
                EventInfo.bWaitForCompletion ? TEXT("Yes") : TEXT("No"));
            UE_LOG(LogTemp, Log, TEXT("Waiting For Completion: %s"), 
                EventInfo.bWaitingForCompletion ? TEXT("Yes") : TEXT("No"));
        }
    }
}
```

### 蓝图状态查询

```
某个Tick或事件
    ↓
Is Event Waiting For Completion
    - Event ID: "AsyncEvent"
    ↓
Branch
    - True: 显示"正在等待..."UI
    - False: 隐藏等待UI
```

---

## 调试技巧

### 启用调试日志

```cpp
// C++
EventManager->bEnableDebugLog = true;

// 或在蓝图的 Details 面板中勾选 "Enable Debug Log"
```

### 日志输出示例

```
[EventManager] Event 'AsyncEvent' added successfully (Interval: 5.00s, Looping: Yes)
[EventManager] Event 'AsyncEvent' executed (Count: 1)
[EventManager] Event 'AsyncEvent' waiting for completion notification
[EventManager] Event 'AsyncEvent' completion notified, resuming
[EventManager] Event 'AsyncEvent' executed (Count: 2)
[EventManager] Event 'AsyncEvent' waiting for completion notification
...
```

---

## ?? 重要注意事项

### 1. 必须调用完成通知

> [!CAUTION]
> 如果启用了 `bWaitForCompletion = true`，**必须**在异步操作完成后调用 `NotifyEventCompleted()`，否则事件会永久暂停！

**错误示例：**
```cpp
// ? 忘记调用 NotifyEventCompleted
void AMyActor::OnAsyncEvent()
{
    PlayAnimation();
    // 动画播放后忘记通知 -> 事件永久暂停！
}
```

**正确示例：**
```cpp
// ? 在异步操作完成回调中通知
void AMyActor::OnAnimationFinished()
{
    EventManager->NotifyEventCompleted(FName("Event"));
}
```

### 2. 处理失败情况

即使异步操作失败，也应该调用 `NotifyEventCompleted`：

```cpp
void AMyActor::OnRequestFailed()
{
    UE_LOG(LogTemp, Error, TEXT("Request failed!"));
    
    // ? 即使失败也要通知，否则事件会卡住
    EventManager->NotifyEventCompleted(FName("NetworkEvent"));
}
```

### 3. 一次性事件不需要等待

一次性事件（`bLooping = false`）会自动完成，设置 `bWaitForCompletion` 无效：

```cpp
// 一次性事件，bWaitForCompletion 会被忽略
EventManager->AddEvent(FName("OneTime"), 3.0f, Delegate, false, true);
// 执行一次后自动完成，不会等待
```

---

## 对比：普通模式 vs 等待完成模式

### 普通模式（不等待）

```
时间轴: 0s -------- 5s -------- 10s ------- 15s
事件:   执行(0.2s)   执行(0.2s)  执行(0.2s)   执行(0.2s)
        ↓           ↓          ↓           ↓
间隔:   |--5.0s--|  |--5.0s--| |--5.0s--|

说明: 无论函数执行多久，都按固定5秒间隔触发
```

### 等待完成模式

```
时间轴: 0s -------- 5s ------------ 12s ----------- 19s
事件:   执行(开始)   | (等待中...)   执行(开始)      | (等待中...)
        ↓           |               ↓              |
        播放2秒动画  |               播放2秒动画    |
        ↓           |               ↓              |
        等待5秒     |               等待5秒        |
        ↓           |               ↓              |
        完成通知----|               完成通知--------|
        (7秒后)                     (7秒后)

说明: 执行后暂停，等通知后才恢复定时器，实际间隔 = 设定间隔 + 异步操作时间
```

---

## 最佳实践

### ? 推荐做法

1. **异步操作完成时立即通知**
```cpp
void OnCompleted()
{
    EventManager->NotifyEventCompleted(EventID);
}
```

2. **失败处理中也要通知**
```cpp
void OnFailed()
{
    HandleError();
    EventManager->NotifyEventCompleted(EventID); // 不要忘记！
}
```

3. **使用调试日志验证流程**
```cpp
EventManager->bEnableDebugLog = true;
// 观察日志确认等待和恢复正常工作
```

### ? 避免的做法

1. **忘记调用通知** - 会导致事件永久暂停
2. **在同步函数中使用等待** - 浪费资源，应该用普通模式
3. **多次调用通知** - 虽然不会出错，但会产生警告日志

---

希望这个功能能帮助您更好地管理异步操作！
