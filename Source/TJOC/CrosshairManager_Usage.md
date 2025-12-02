# Crosshair Manager - Usage Guide

## Overview

The `BPC_CrosshairManager` component manages your crosshair UI based on detection state and mode (FPS vs Mouse).

---

## Quick Setup

### 1. Add Components to PlayerController

In your PlayerController blueprint:
- Add `BPC_DetectInteractable` component (if not already added)
- Add `BPC_CrosshairManager` component

### 2. Configure CrosshairManager

Select the `BPC_CrosshairManager` component:
- **Crosshair Widget Class**: Set to your crosshair UMG blueprint class
- **Auto Create Widget**: Leave checked (will auto-create on BeginPlay)

### 3. Create Function in Your UMG

In your crosshair UMG blueprint, create a function called **UpdateCrosshairState**:

**Function Signature:**
```
Function: UpdateCrosshairState
Inputs:
  - bHasInteractable (Boolean)
  - bIsMouseMode (Boolean)
```

**Implementation Example:**
```
UpdateCrosshairState
  ¡ý
Branch (Is Mouse Mode?)
  ©À©¤©¤ TRUE (Mouse Mode)
  ©¦   ©À©¤©¤ Set Visibility: Visible
  ©¦   ©¸©¤©¤ Branch (Has Interactable?)
  ©¦       ©À©¤©¤ TRUE: Play Animation "ScaleUp"
  ©¦       ©¸©¤©¤ FALSE: Play Animation "ScaleDown"
  ©¦
  ©¸©¤©¤ FALSE (FPS Mode)
      ©¸©¤©¤ Branch (Has Interactable?)
          ©À©¤©¤ TRUE: Play Animation "FadeIn"
          ©¸©¤©¤ FALSE: Play Animation "FadeOut"
```

---

## How It Works

### Automatic Binding

`BPC_CrosshairManager` automatically:
1. ? Finds `BPC_DetectInteractable` on the same actor
2. ? Binds to its `OnInteractableStateChanged` event
3. ? Creates and shows your crosshair widget
4. ? Calls `UpdateCrosshairState` when state changes

### Event Flow

```
DetectInteractable detects change
         ¡ý
OnInteractableStateChanged event fires
         ¡ý
CrosshairManager receives event
         ¡ý
Calls UpdateCrosshairState on your UMG
         ¡ý
Your UMG plays appropriate animation
```

---

## Switching Modes

### When Player Sits in Chair (Mouse Mode)

**Blueprint:**
```
OnSitInChair Event
  ¡ý
Get DetectInteractable Component
  ¡ý
Set: DetectByMouse = True
  ¡ý
Get CrosshairManager Component
  ¡ý
Call: SetMouseMode(True)
```

**C++:**
```cpp
void AMyPlayerController::OnSitInChair()
{
    if (auto* Detect = GetComponentByClass<UBPC_DetectInteractable>())
    {
        Detect->DetectByMouse = true;
    }
    
    if (auto* Crosshair = GetComponentByClass<UBPC_CrosshairManager>())
    {
        Crosshair->SetMouseMode(true);
    }
}
```

### When Player Stands Up (FPS Mode)

**Blueprint:**
```
OnStandUp Event
  ¡ý
Get DetectInteractable Component
  ¡ý
Set: DetectByMouse = False
  ¡ý
Get CrosshairManager Component
  ¡ý
Call: SetMouseMode(False)
```

---

## UMG Animation Examples

### Animation: FadeIn
- **Duration**: 0.2s
- **Opacity**: 0 ¡ú 1

### Animation: FadeOut
- **Duration**: 0.2s
- **Opacity**: 1 ¡ú 0

### Animation: ScaleUp
- **Duration**: 0.15s
- **Scale**: 1.0 ¡ú 1.2
- **Easing**: Ease Out

### Animation: ScaleDown
- **Duration**: 0.15s
- **Scale**: 1.2 ¡ú 1.0
- **Easing**: Ease In

---

## Advanced Features

### Manual Widget Creation

If you disable `Auto Create Widget`:

```
Event BeginPlay
  ¡ý
Get CrosshairManager Component
  ¡ý
Call: CreateCrosshairWidget
```

### Check Current State

```cpp
// C++
bool bIsMouseMode = CrosshairManager->IsMouseMode();
UUserWidget* Widget = CrosshairManager->GetCrosshairWidget();
```

### Custom Function Name

By default, it calls `UpdateCrosshairState`. To use a different function, modify `CallWidgetFunction` in the source.

---

## Troubleshooting

### Widget Not Showing

**Check:**
1. ? Is `Crosshair Widget Class` set?
2. ? Is `Auto Create Widget` enabled?
3. ? Check Output Log for errors

### Function Not Called

**Ensure:**
1. ? Function name is exactly `UpdateCrosshairState`
2. ? Function has correct inputs (bool, bool)
3. ? Function is in your UMG blueprint, not the component

### State Not Updating

**Verify:**
1. ? `BPC_DetectInteractable` is on the same actor
2. ? Check logs for "Bound to DetectInteractable component"
3. ? `DetectInteractable` is ticking

---

## Debug Logging

All actions are logged to Output Log with `[CrosshairManager]` prefix:

```
[CrosshairManager] Bound to DetectInteractable component
[CrosshairManager] Crosshair widget created and added to viewport
[CrosshairManager] Interactable state changed: TRUE
[CrosshairManager] Mouse mode changed: ENABLED
```

---

## Complete Example

**PlayerController Setup:**
```
EventBeginPlay
  ¡ý
(Already has both components)
  ¡ý
(Everything auto-initializes)

OnSitInChair
  ¡ý
Get Components
  ¡ý
Set DetectByMouse = True
Set MouseMode = True

OnStandUp
  ¡ý
Get Components
  ¡ý
Set DetectByMouse = False
Set MouseMode = False
```

**UMG Function (UpdateCrosshairState):**
```
Branch: Is Mouse Mode?
  ©À©¤©¤ TRUE
  ©¦   ©À©¤©¤ Set Visibility: Visible
  ©¦   ©¸©¤©¤ Branch: Has Interactable?
  ©¦       ©À©¤©¤ TRUE: Play "ScaleUp"
  ©¦       ©¸©¤©¤ FALSE: Play "ScaleDown"
  ©¸©¤©¤ FALSE
      ©¸©¤©¤ Branch: Has Interactable?
          ©À©¤©¤ TRUE: Play "FadeIn"
          ©¸©¤©¤ FALSE: Play "FadeOut"
```

That's it! The system handles everything else automatically. ?
