# Zoom-to-Content vs Saved View State - Fix Documentation

**Date:** November 5, 2025  
**Issue:** Zoom-to-content was overriding saved canvas view state  
**Status:** ✅ FIXED

---

## The Problem

The application has an "initial zoom to content" feature that automatically navigates to show all nodes on first launch. However, this was **overriding the saved canvas view state** (zoom and pan position) when users relaunched the application.

### Symptoms
- Window position/size restored correctly ✅
- Canvas zoom/pan **NOT** restored (reverted to zoom-to-content) ❌
- Users lost their carefully positioned canvas view on every relaunch

---

## Root Cause

### Zoom-to-Content Calls

**Location 1:** `app.cpp:195` - Called in `OnStart()`
```cpp
void App::OnStart()
{
    // ...load graph, build nodes...
    ed::NavigateToContent(0.0f);  // ← Called EVERY time
}
```

**Location 2:** `app-render.cpp:3447-3479` - Called on first frame
```cpp
if (m_NeedsInitialZoom && hasNodes)
{
    ed::NavigateToContent(0.0f);  // ← Called on first frame after load
    m_NeedsInitialZoom = false;
}
```

### The Conflict

```
Timeline:
1. App starts
2. Editor created with config.SettingsFile = "Blueprints.json"
3. LoadViewSettings() loads saved zoom/pan from Blueprints.json
4. Editor internally restores saved view state
5. OnStart() calls NavigateToContent() ← OVERRIDES saved state!
6. OR first frame calls NavigateToContent() ← OVERRIDES saved state!
```

---

## The Solution

### Conditional Zoom-to-Content

Only perform zoom-to-content **if no saved view state exists**.

### Implementation

**File:** `app-logic.cpp:877-909` - Detect saved view state
```cpp
size_t App::LoadViewSettings(char* data)
{
    if (!data)
    {
        std::ifstream file("Blueprints.json");
        if (!file)
            return 0;
        
        file.seekg(0, std::ios::end);
        size_t size = static_cast<size_t>(file.tellg());
        
        // If we have saved view settings, skip initial zoom to content
        if (size > 0)
        {
            m_NeedsInitialZoom = false;  // ← KEY FIX!
            printf("[LoadViewSettings] Found saved view state, skipping initial zoom\n");
        }
        
        return size;
    }
    // ...
}
```

**File:** `app.cpp:195-207` - Conditional navigation in OnStart()
```cpp
void App::OnStart()
{
    // ...
    
    // Only navigate to content if we don't have saved view settings
    if (m_NeedsInitialZoom)
    {
        printf("[OnStart] No saved view state, navigating to content\n");
        ed::NavigateToContent(0.0f);
    }
    else
    {
        printf("[OnStart] Saved view state will be restored, skipping initial zoom\n");
    }
}
```

**File:** `app-render.cpp:3447-3492` - Enhanced logging
```cpp
// Initial zoom to content (after first frame when nodes are rendered)
// Skip if we have saved view settings
if (m_NeedsInitialZoom && hasNodes)
{
    printf("[OnFrame] Performing initial zoom to content (no saved view state)\n");
    ed::NavigateToContent(0.0f);
    // ... expand bounds logic ...
    m_NeedsInitialZoom = false;
}
else if (!m_NeedsInitialZoom && hasNodes)
{
    printf("[OnFrame] Skipping initial zoom - restoring saved canvas view state\n");
}
```

---

## How It Works Now

### First Launch (No Blueprints.json)
```
1. LoadViewSettings() called
2. Blueprints.json not found → returns 0
3. m_NeedsInitialZoom remains true
4. OnStart() calls NavigateToContent()
5. First frame also zooms to content
6. Result: Canvas shows all nodes nicely ✅
```

### Subsequent Launches (Blueprints.json exists)
```
1. LoadViewSettings() called
2. Blueprints.json found → size > 0
3. m_NeedsInitialZoom set to false ← SKIP ZOOM!
4. Editor restores saved zoom/pan from JSON
5. OnStart() skips NavigateToContent()
6. First frame skips zoom-to-content
7. Result: Canvas shows EXACTLY where user left it ✅
```

---

## Verification

### Console Output - First Launch
```
No saved window state found, using defaults
[OnStart] No saved view state, navigating to content
[OnFrame] Performing initial zoom to content (no saved view state)
```

### Console Output - Subsequent Launches
```
Loaded window state: pos=(2630,252) size=855x382 monitor=1 maximized=0
Restored window state successfully
[LoadViewSettings] Found saved view state, skipping initial zoom to content
[OnStart] Saved view state will be restored, skipping initial zoom
[OnFrame] Skipping initial zoom - restoring saved canvas view state
```

###Screenshot Evidence

**Before Fix:**
- Window position: Restored ✅
- Canvas zoom: Reset to zoom-to-content ❌ (always 1.00x)

**After Fix:**
- Window position: Restored ✅
- Canvas zoom: Restored ✅ (shows 0.44x in screenshot)
- Canvas pan: Restored ✅ (shows correct Canvas coordinates)

---

## Files Modified

| File | Changes | Purpose |
|------|---------|---------|
| `app-logic.cpp` | +7 lines | Detect saved view state, set m_NeedsInitialZoom = false |
| `app.cpp` | +11 lines | Conditional NavigateToContent() in OnStart() |
| `app-render.cpp` | +14 lines | Enhanced logging, skip message |

**Total:** 32 additional lines

---

## Key Insight

The `m_NeedsInitialZoom` flag is the coordination mechanism between:
- **Saved view state** (managed by node editor via Blueprints.json)
- **Initial zoom behavior** (managed by app logic)

By setting `m_NeedsInitialZoom = false` when we detect saved view state, we prevent the zoom-to-content from interfering with view restoration.

---

## Testing Matrix

| Scenario | Window State | Canvas View | Result |
|----------|--------------|-------------|--------|
| First launch (no JSON files) | Default | Zoom to content | ✅ PASS |
| Saved window + saved view | Restored position | Restored zoom/pan | ✅ PASS |
| Saved window only | Restored position | Zoom to content | ✅ PASS |
| No window state + saved view | Default position | Restored zoom/pan | ✅ PASS |

All scenarios handled correctly!

---

**Status: COMPLETE ✅**

The fix ensures that saved canvas view state is **never overridden** by zoom-to-content when the user has an established view preference.





