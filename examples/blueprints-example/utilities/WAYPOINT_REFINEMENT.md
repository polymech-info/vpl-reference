# Waypoint Refinement System

## Overview

The waypoint refinement system provides **multi-pass, context-aware optimization** of link paths in the node editor. Each refinement pass can analyze the entire graph context (all nodes, links, obstacles) to make intelligent routing decisions.

## Architecture

### Multi-Pass Pipeline

```
Initial Waypoints (from routing strategy)
    ↓
[Pass 1: Link Fitting]           ← Align horizontal segments
    ↓
[Pass 2: Auto Collapse]          ← Remove unnecessary waypoints
    ↓
[Pass 3: Custom...]              ← User-defined passes
    ↓
Final Waypoints
```

Each pass:
- Receives waypoints from previous pass
- Has full access to routing context (container, links, obstacles, editor)
- Returns modified waypoints for next pass

### Routing Context

```cpp
struct RoutingContext {
    PinContext StartPin;           // Source pin
    PinContext EndPin;             // Target pin
    NodeContext StartNode;         // Source node bounds
    NodeContext EndNode;           // Target node bounds
    float Margin;                  // Clearance margin
    std::vector<Obstacle> Obstacles;  // Other nodes to avoid
    EditorContext* EditorContext;  // Editor state
    Container* Container;          // Active container (ALL nodes/links)
    
    // Refinement pipeline
    std::vector<WaypointRefinementPass> RefinementPasses;
};
```

## Configuration

**All features are configured in `pathfinding.cpp` (lines 9-12):**

```cpp
// Pathfinding feature flags (configure here)
#define WAYPOINT_DEBUG                // Enable debug logging
#define ENABLE_LINK_FITTING          // Align horizontal segments within 100 units
#define ENABLE_LINK_AUTO_COLLAPSE    // Collapse waypoints to straight when within 100 units
```

**To disable a feature**, comment it out:
```cpp
// #define ENABLE_LINK_FITTING          // Disabled
```

## Implemented Refinement Passes

### Pass 1: Link Fitting (ENABLE_LINK_FITTING)

**Purpose**: Align horizontal link segments that are close together

**Algorithm**:
1. Analyzes horizontal segments in current link
2. Queries ALL other links in container (context-aware!)
3. Groups segments within 100 units vertically
4. Aligns new link to existing link's Y (anchor-based, not averaging)

**Parameters**:
- `HORIZONTAL_ALIGNMENT_TOLERANCE`: 100.0f (line 1001)

**Visual Effect**:
```
Before:                    After:
Link1 ───── (Y=150)        Link1 ───── (Y=150)
Link2 ───── (Y=180)   →    Link2 ───── (Y=150)  ← aligned!
```

**Benefits**:
- Creates professional, aligned layouts
- Reduces visual clutter
- Easier to trace link paths

---

### Pass 2: Auto-Collapse (ENABLE_LINK_AUTO_COLLAPSE)

**Purpose**: Simplify links to straight lines when waypoints don't add value

**Algorithm**:
1. **Radius check**: If all waypoints fit in 100-unit bounding box → collapse
2. **Collinearity check**: If all waypoints lie on straight line (±5px) → collapse
3. Returns empty waypoints (triggers straight line mode)

**Parameters**:
- `COLLAPSE_RADIUS`: 100.0f (line 1225)
- `COLLINEAR_TOLERANCE`: 5.0f pixels (line 1274)

**Visual Effect**:
```
Before (guided with tight waypoints):
Pin1 ─→ WP1(10,10) ─→ WP2(15,15) ─→ Pin2

After (collapsed to straight):
Pin1 ──────────────────────────→ Pin2
```

**Benefits**:
- Reduces visual complexity for simple connections
- Improves performance (fewer waypoints to render)
- Automatically simplifies when nodes are moved closer

---

## Usage Examples

### Basic Usage (Auto-Enabled)

Refinement passes are **automatically applied** when:
- Creating new links
- Moving nodes (auto-adjustment)
- Switching to guided mode (Space key)

**No configuration needed** - just enable the defines!

### Custom Refinement Pass

```cpp
// Define custom pass
std::vector<ImVec2> MyCustomPass(
    const std::vector<ImVec2>& waypoints,
    const RoutingContext& ctx,
    void* userData)
{
    // Access all links in scene
    if (ctx.Container)
    {
        auto* root = ctx.Container->GetRootContainer();
        auto allLinks = root->GetAllLinks();
        
        // Your custom logic here
        // - Detect link crossings
        // - Bundle parallel links
        // - Apply custom constraints
    }
    
    return modifiedWaypoints;
}

// Add to pipeline
ctx.AddRefinementPass(MyCustomPass, myData, "My Custom Pass");
```

### Chaining Multiple Passes

```cpp
// Order matters! Each pass processes output of previous pass
ctx.AddRefinementPass(RefinementPass_SmoothPath, nullptr, "Link Fitting");
ctx.AddRefinementPass(MyBundlingPass, bundleData, "Bundle Links");
ctx.AddRefinementPass(RefinementPass_AutoCollapse, nullptr, "Auto Collapse");

auto waypoints = PathFinding::GenerateWaypoints(ctx);
```

## Debug Output

With `WAYPOINT_DEBUG` enabled, you'll see:

```
[GenerateWaypoints] Applying refinement pass 1/2: Link Fitting (waypoints before: 2)
[RefinementPass_SmoothPath] Found 4 horizontal segments (current + other links)
[RefinementPass_SmoothPath] Aligning 2 horizontal segments to Y=150.0
  - Segment 0: Y=180.0 (current link: YES)
  - Segment 1: Y=150.0 (current link: no)
[GenerateWaypoints] Refinement pass 1 complete (waypoints after: 2)

[GenerateWaypoints] Applying refinement pass 2/2: Auto Collapse (waypoints before: 2)
[RefinementPass_AutoCollapse] Keeping 2 waypoints (max dimension: 450.0 > 100.0)
[GenerateWaypoints] Refinement pass 2 complete (waypoints after: 2)
```

## Performance

### Link Fitting
- **O(L × S²)** where L = links, S = horizontal segments per link
- Typical: 10 links × 2 segments = ~40 comparisons
- Fast in practice (< 1ms)

### Auto-Collapse
- **O(W)** where W = waypoints in current link
- Minimal overhead (bounding box + collinearity check)
- Negligible cost (< 0.1ms)

## Feature Interactions

### Combined Effect

When **both** features are enabled:

1. **Link Fitting** aligns horizontal segments across multiple links
2. **Auto-Collapse** then checks if aligned waypoints are redundant
3. If aligned waypoints become collinear → collapse to straight

**Example Scenario:**
```
Step 1: Create Link1 with waypoints at Y=100, Y=500
Step 2: Create Link2 (initially Y=120, Y=480)
Step 3: Link Fitting aligns Link2 to Y=100, Y=500
Step 4: Auto-Collapse checks if waypoints needed
        If nodes close → collapses to straight!
```

## Tuning Guide

### Make Fitting More Aggressive
```cpp
const float HORIZONTAL_ALIGNMENT_TOLERANCE = 200.0f;  // Was 100.0f
```
→ Aligns segments up to 200 units apart

### Make Collapse More Conservative  
```cpp
const float COLLAPSE_RADIUS = 50.0f;  // Was 100.0f
```
→ Only collapses very tight waypoints

### Disable Collinearity Check
```cpp
// Comment out collinearity check (lines 1263-1312)
// if (inputWaypoints.size() >= 2) { ... }
```
→ Only use radius-based collapse

## Troubleshooting

### "Links not aligning"
- Ensure `ENABLE_LINK_FITTING` is defined
- Check debug output for horizontal segment detection
- Verify segments are within 100 units (increase tolerance if needed)

### "Links collapsing when they shouldn't"
- Reduce `COLLAPSE_RADIUS` (try 50.0f)
- Increase `COLLINEAR_TOLERANCE` (try 10.0f)
- Disable `ENABLE_LINK_AUTO_COLLAPSE`

### "Debug output not showing"
- Ensure `WAYPOINT_DEBUG` is defined
- Check console/terminal output

## Related Files

- **Configuration & Implementation**: `utilities/pathfinding.cpp`
- **API & Types**: `utilities/pathfinding.h`
- **Usage**: `app-render.cpp` (3 locations)
- **Documentation**: `LINK_FITTING.md` (this file)

