# Link Fitting - Horizontal Segment Alignment

## Overview

Link fitting is a **waypoint refinement pass** that automatically aligns horizontal link segments that are close together, creating a cleaner, more professional visual appearance in node graphs.

## Feature

When `ENABLE_LINK_FITTING` is defined (enabled by default), the system:

1. **Detects horizontal segments** in link paths (segments where Y is constant, X changes)
2. **Analyzes ALL links** in the container (context-aware!)
3. **Groups segments** that are within 100 units vertically (across multiple links)
4. **Aligns grouped segments** to their average Y coordinate

### Key Feature: Container-Aware Alignment

The refinement pass is **context-aware** and looks at ALL links in the scene, not just the current link being processed. This means:
- When you create a second link, it will align with the first link's segments
- Multiple parallel links automatically align to create clean, professional layouts
- The alignment happens automatically as you create/modify links

### Example

**Before Link Fitting:**
```
Int Node ─────────────┐  (Y = 150)
                      │
                      └──> Group Node
                           (Y = 180)
```

**After Link Fitting (when within 100 units):**
```
Int Node ─────────────┐  (Y = 165)
                      │
                      └──> Group Node
                           (Y = 165)
```

## Configuration

### Enable/Disable

Configure in `examples/blueprints-example/utilities/pathfinding.cpp` (lines 9-12):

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

## Parameters

### Alignment Tolerance

Defined in `pathfinding.cpp` line 1002:

```cpp
const float HORIZONTAL_ALIGNMENT_TOLERANCE = 100.0f; // Y-axis tolerance for alignment
```

**Adjust this value** to change how close segments must be to align:
- **Smaller** (e.g., 50.0f): Only very close segments align (stricter)
- **Larger** (e.g., 200.0f): More segments align (looser)

## Implementation Details

### Where It's Applied

Link fitting is automatically applied in three scenarios:

1. **New Link Creation** - When user drags a connection (line 2511)
2. **Auto-Adjustment** - When nodes move and waypoints regenerate (line 1386)
3. **Manual Guided Mode** - When user presses Space to switch to Guided mode (line 2087)

### Algorithm

The refinement pass:

1. Builds full path for current link: `[StartPin] → [Waypoints] → [EndPin]`
2. Identifies horizontal segments in current link (Y constant, X differs by >1 pixel)
3. **Queries ALL other links** in the container via `RootContainer::GetAllLinks()`
4. Identifies horizontal segments in all other links (waypoint-to-waypoint)
5. Groups segments within `HORIZONTAL_ALIGNMENT_TOLERANCE` (across ALL links)
6. Calculates average Y for each group
7. Applies alignment ONLY to current link's segments (preserves other links)
8. Extracts refined waypoints (excludes start/end)

### Performance

- **O(n²)** worst case for grouping (n = number of horizontal segments)
- **Minimal overhead**: Only processes horizontal segments
- **Fast in practice**: Most links have 0-2 horizontal segments

## Multi-Pass Architecture

Link fitting is implemented as the **first refinement pass** in the multi-pass waypoint pipeline:

```cpp
ctx.AddRefinementPass(PathFinding::RefinementPass_SmoothPath, nullptr, "Link Fitting");
auto waypoints = PathFinding::GenerateWaypoints(ctx);
```

Additional passes can be chained:

```cpp
ctx.AddRefinementPass(PathFinding::RefinementPass_SmoothPath, nullptr, "Link Fitting");
ctx.AddRefinementPass(PathFinding::RefinementPass_AvoidLinkIntersections, nullptr, "Avoid Crossings");
ctx.AddRefinementPass(PathFinding::RefinementPass_BundleParallelLinks, nullptr, "Bundle Links");
```

## Debug Mode

Enable debug logging with:

```cpp
#define WAYPOINT_DEBUG
```

This will print:
- Number of horizontal segments found
- Number of segments in each alignment group
- Target Y coordinate for alignment

## Auto-Collapse Feature

### ENABLE_LINK_AUTO_COLLAPSE

When enabled, automatically collapses guided links to straight lines when waypoints don't add significant routing value.

**Collapse Conditions:**

1. **Radius Check**: All waypoints fit within 100-unit bounding box
2. **Collinearity Check**: All waypoints lie on straight line (within 5 pixels)

**Example:**

```
Guided Link:  Pin1 ─→ WP1(10,10) ─→ WP2(15,15) ─→ Pin2
              (waypoints within 20 units)
              ↓
Collapsed:    Pin1 ────────────────────────────→ Pin2
              (straight line, no waypoints)
```

**Parameters:**
- **Collapse Radius**: 100.0f (line 1225)
- **Collinear Tolerance**: 5.0f pixels (line 1274)

## Future Enhancements

Potential improvements:

1. **Vertical segment alignment** (align segments at same X)
2. **Smart grid snapping** (align to multiples of grid size)
3. **Adaptive tolerance** (adjust based on zoom level)
4. **User preferences** (per-graph or per-link overrides)

## Related Files

- **Configuration**: `examples/blueprints-example/utilities/pathfinding.cpp` (lines 9-12)
- **Implementation**: `examples/blueprints-example/utilities/pathfinding.cpp` (lines 997, 1216)
- **Header**: `examples/blueprints-example/utilities/pathfinding.h` (lines 182, 201)
- **Usage**: `examples/blueprints-example/app-render.cpp` (lines 1384-1392, 2090-2098)

