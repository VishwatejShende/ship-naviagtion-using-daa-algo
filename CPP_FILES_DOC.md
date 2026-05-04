# C++ Source Files Overview

This document explains each .cpp file in the backend and its role in the project.

## backend/src/main.cpp
- Purpose: Exposes the simulation to JavaScript via Emscripten bindings.
- Key behavior:
  - Owns a global `std::unique_ptr<Simulation>`.
  - Exports `init_simulation`, `update_simulation`, and getters for ship, obstacles, and path.
  - Exports `set_destination` to update the ship goal.
- Why it matters: This is the C++/WASM bridge used by the frontend runtime.

## backend/src/simulation.cpp
- Purpose: Core simulation loop and state management.
- Key behavior:
  - Initializes ship, obstacles, vector field, and quadtree bounds.
  - `update()` advances obstacle motion, rebuilds the quadtree, recomputes the A* path periodically, steers the ship toward the path, applies current forces, clamps velocity, and checks collisions.
  - Provides getters for rendering and other systems.
- Why it matters: All runtime physics, path recomputation, and collision checks live here.

## backend/src/astar.cpp
- Purpose: Implements A* pathfinding over a simple gridless space.
- Key behavior:
  - Uses a priority queue with `fCost` to select next node.
  - Generates neighbors in 8 directions with a step of 10 units.
  - Avoids obstacles by a radius check.
  - Stops when close to the goal (within 10 units).
  - Frees all allocated nodes at the end.
- Why it matters: Provides the path that the ship follows in the simulation.

## backend/src/dp_optimizer.cpp
- Purpose: Computes a simplified optimal speed profile along a path.
- Key behavior:
  - `fuel_cost()` estimates energy cost considering ocean current direction.
  - Dynamic programming selects speeds from {1.0, 2.0, 3.0} to minimize total cost.
  - Returns a per-segment speed plan.
- Why it matters: Demonstrates optimization logic for energy-aware navigation.

## backend/src/quadtree.cpp
- Purpose: Spatial indexing for obstacles.
- Key behavior:
  - Splits into four children when too many obstacles in a node.
  - `insert()` stores obstacles or pushes them into children if they fit.
  - `retrieve()` collects nearby obstacles for collision checking.
- Why it matters: Reduces collision checks by querying only local obstacles.

## backend/src/segment_tree.cpp
- Purpose: Range max query utility.
- Key behavior:
  - Builds a max segment tree from a list of floats.
  - `query(start, end)` returns the max value in the range.
- Why it matters: Infrastructure for querying path segment metrics (e.g., danger) efficiently.

## backend/src/vector_field.cpp
- Purpose: Defines ocean currents as a flow field.
- Key behavior:
  - Builds a grid of vectors based on an angle function across columns.
  - `getForceAt()` returns the current vector at a position.
  - `update()` is a placeholder for time-varying currents.
- Why it matters: Supplies environmental forces used by the simulation and cost model.

## backend/src/command.cpp
- Purpose: Example command pattern action.
- Key behavior:
  - `AddObstacleCommand` calls `Simulation::addObstacle` in `execute()`.
  - `undo()` is a stub (no real removal yet).
- Why it matters: Foundation for undo/redo functionality in the simulation.

## backend/src/models/vector.cpp
- Purpose: Translation unit for the Vector model.
- Key behavior:
  - Only includes the header; all logic is inline in the header.
- Why it matters: Keeps a separate compilation unit for the model type.

## backend/src/models/ship.cpp
- Purpose: Translation unit for the Ship model.
- Key behavior:
  - Only includes the header; all logic is inline in the header.
- Why it matters: Keeps a separate compilation unit for the model type.

## backend/src/models/obstacle.cpp
- Purpose: Translation unit for the Obstacle model.
- Key behavior:
  - Only includes the header; all logic is inline in the header.
- Why it matters: Keeps a separate compilation unit for the model type.

## Notes on inter-file flow
- `main.cpp` drives the WASM entry points and calls into `Simulation`.
- `Simulation` uses `AStar` for pathfinding, `VectorField` for currents, and `Quadtree` for collision queries.
- `DPOptimizer` and `SegmentTree` are utilities that can be hooked into path evaluation or planning logic.
