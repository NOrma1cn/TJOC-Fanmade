# Event Manager 使用示例

本文档展示如何使用 `UBPC_EventManager` 组件。

## C++ 使用示例

### 1. 基础使用 - 添加简单事件

```cpp
// 在你的Actor类中
void AMyActor::BeginPlay()
{
    Super::BeginPlay();
    
    // 获取或创建EventManager组件
    UBPC_EventManager* EventManager = FindComponentByClass<UBPC_EventManager>();
    if (!EventManager)
    {
        EventManager = NewObject<UBPC_EventManager>(this);
        EventManager->RegisterComponent();
    }
    
    // 创建一个简单的委托
    FTimerDelegate Delegate;
    Delegate.BindUFunction(this, FName("OnTimerEvent"));
    
    // 添加事件：每2秒执行一次，循环执行
    EventManager->AddEvent(FName("MyTimer"), 2.0f, Delegate, true);
}

void AMyActor::OnTimerEvent()
{
    UE_LOG(LogTemp, Log, TEXT("Timer event executed!"));
}
```

### 2. 使用Lambda表达式

```cpp
void AMyActor::SetupEvents()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    // 使用Lambda表达式
    FTimerDelegate LambdaDelegate;
    LambdaDelegate.BindLambda([this]()
    {
        UE_LOG(LogTemp, Log, TEXT("Lambda timer executed!"));
        // 执行你的逻辑
    });
    
    // 添加事件：每1秒执行一次
    EventManager->AddEvent(FName("LambdaTimer"), 1.0f, LambdaDelegate, true);
}
```

### 3. 暂停和恢复事件

```cpp
void AMyActor::ControlEvents()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    // 暂停事件
    EventManager->PauseEvent(FName("MyTimer"));
    
    // 5秒后恢复
    FTimerHandle ResumeHandle;
    GetWorld()->GetTimerManager().SetTimer(ResumeHandle, [EventManager]()
    {
        EventManager->ResumeEvent(FName("MyTimer"));
    }, 5.0f, false);
}
```

### 4. 查询事件状态

```cpp
void AMyActor::CheckEventStatus()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    FName EventID = FName("MyTimer");
    
    // 检查事件是否存在
    if (EventManager->IsEventExists(EventID))
    {
        // 检查运行状态
        bool bIsRunning = EventManager->IsEventRunning(EventID);
        bool bIsPaused = EventManager->IsEventPaused(EventID);
        
        // 获取完整信息
        FManagedEvent EventInfo;
        if (EventManager->GetEventInfo(EventID, EventInfo))
        {
            UE_LOG(LogTemp, Log, TEXT("Event Execution Count: %d"), EventInfo.ExecutionCount);
        }
    }
}
```

### 5. 临时事件（执行一次）

```cpp
void AMyActor::AddOneTimeEvent()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    FTimerDelegate Delegate;
    Delegate.BindLambda([this]()
    {
        UE_LOG(LogTemp, Log, TEXT("One-time event executed!"));
    });
    
    // 添加事件：3秒后执行一次，不循环
    EventManager->AddEvent(FName("OneTimeEvent"), 3.0f, Delegate, false);
}
```

---

## 蓝图使用示例

### 1. 添加组件

1. 在你的Actor蓝图中，点击 "Add Component"
2. 搜索并添加 `BPC_EventManager`

### 2. 添加蓝图事件

![Blueprint Setup](blueprint_example.png)

**步骤：**
1. 在Event Graph中调用 `Add Event BP` 节点
2. 设置参数：
   - **Event ID**: 给事件起个名字（例如："MyEvent"）
   - **Interval**: 执行间隔（秒）
   - **Looping**: 是否循环

3. 监听事件执行：
   - 在组件上找到 `On Event Executed` 事件
   - 连接到你的逻辑节点
   - 通过 Event ID 判断是哪个事件被执行

### 3. 蓝图示例流程

```
Event BeginPlay
    ↓
Add Event BP
    - Event ID: "SpawnTimer"
    - Interval: 2.0
    - Looping: True
    ↓
On Event Executed (监听)
    ↓
Branch (判断 Event ID == "SpawnTimer")
    ↓ True
    执行你的逻辑（例如：生成敌人）
```

### 4. 控制事件

**暂停事件：**
```
某个触发条件
    ↓
Pause Event
    - Event ID: "SpawnTimer"
```

**恢复事件：**
```
某个触发条件
    ↓
Resume Event
    - Event ID: "SpawnTimer"
```

**移除事件：**
```
某个触发条件
    ↓
Remove Event
    - Event ID: "SpawnTimer"
```

### 5. 查询事件状态

**检查事件是否运行：**
```
某个地方需要检查
    ↓
Is Event Running
    - Event ID: "SpawnTimer"
    ↓
Branch
    - True: 事件正在运行
    - False: 事件未运行或已暂停
```

---

## 实际应用场景

### 场景1：敌人定时生成系统

```cpp
// C++版本
void AGameMode::SetupEnemySpawner()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    FTimerDelegate SpawnDelegate;
    SpawnDelegate.BindUObject(this, &AGameMode::SpawnEnemy);
    
    // 每5秒生成一个敌人
    EventManager->AddEvent(FName("EnemySpawner"), 5.0f, SpawnDelegate, true);
}

void AGameMode::SpawnEnemy()
{
    // 生成敌人逻辑
}
```

### 场景2：玩家技能冷却管理

```cpp
void APlayerCharacter::UseSkill()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    // 技能使用后，设置冷却
    FTimerDelegate CooldownDelegate;
    CooldownDelegate.BindLambda([this, EventManager]()
    {
        UE_LOG(LogTemp, Log, TEXT("Skill ready!"));
        // 移除冷却事件（因为只需要触发一次）
        EventManager->RemoveEvent(FName("SkillCooldown"));
    });
    
    // 10秒冷却时间，执行一次
    EventManager->AddEvent(FName("SkillCooldown"), 10.0f, CooldownDelegate, false);
}
```

### 场景3：游戏状态定时检查

```cpp
void AGameState::MonitorGameConditions()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    FTimerDelegate CheckDelegate;
    CheckDelegate.BindUObject(this, &AGameState::CheckWinCondition);
    
    // 每1秒检查一次胜利条件
    EventManager->AddEvent(FName("WinCheck"), 1.0f, CheckDelegate, true);
}

void AGameState::CheckWinCondition()
{
    // 检查胜利条件
    if (bPlayerWon)
    {
        // 停止检查
        UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
        EventManager->RemoveEvent(FName("WinCheck"));
    }
}
```

---

## 调试技巧

### 启用调试日志

在组件的Details面板中：
1. 找到 `Debug` 分类
2. 勾选 `Enable Debug Log`

这会在输出日志中显示所有事件的添加、执行、暂停等信息。

### 运行时监控

```cpp
void AMyActor::PrintAllEvents()
{
    UBPC_EventManager* EventManager = GetComponentByClass<UBPC_EventManager>();
    
    TArray<FName> EventIDs = EventManager->GetAllEventIDs();
    
    UE_LOG(LogTemp, Log, TEXT("Total Events: %d"), EventManager->GetEventCount());
    
    for (FName ID : EventIDs)
    {
        FManagedEvent EventInfo;
        if (EventManager->GetEventInfo(ID, EventInfo))
        {
            UE_LOG(LogTemp, Log, TEXT("Event: %s | Running: %s | Executions: %d"),
                *ID.ToString(),
                EventInfo.bIsRunning ? TEXT("Yes") : TEXT("No"),
                EventInfo.ExecutionCount);
        }
    }
}
```

---

## 注意事项

1. **事件ID唯一性**：每个事件必须有唯一的ID，重复添加会失败
2. **最小间隔**：系统强制最小间隔为0.01秒，避免性能问题
3. **世界有效性**：确保在有效的World对象存在时添加事件
4. **内存管理**：及时清除不需要的事件，避免内存占用
5. **线程安全**：所有操作都在游戏线程执行，无需担心线程安全

---

## 性能建议

- 避免设置过短的执行间隔（<0.1秒）
- 定期清理不需要的事件
- 使用暂停而不是移除+重新添加来临时停止事件
- 对于大量事件，考虑按需添加而不是全部预加载
