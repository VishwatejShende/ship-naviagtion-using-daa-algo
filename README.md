# Ship Navigation Simulation (C++ Backend + React Frontend)

This project is a real-time ship navigation simulation with a high-performance C++ backend compiled to WebAssembly and a React + TypeScript frontend. The UI preserves all existing functionality (dynamic obstacles, vector field navigation, A* comparison, and rich controls), while the C++ backend provides an optional accelerated simulation path.

## Features

- Real-time 2D simulation on an HTML canvas.
- Dynamic obstacles with drift.
- Vector field navigation with configurable current presets.
- A* comparison overlay for route analysis.
- Multiple ships with independent goals.
- Optional C++ backend (WASM) for simulation updates.

## Architecture

- **Frontend (React + Vite):** Handles UI, controls, and rendering.
- **Backend (C++):** Implements vector field, A*, spatial partitioning, and simulation loop.
- **Bridge (WASM):** C++ is compiled to WebAssembly and loaded into the browser.

## Data Structures and Algorithms (C++)

- **A* Pathfinding** for optimal routing.
- **Quadtree** for spatial partitioning and efficient collision checks.
- **Segment Tree** for fast path segment analysis.
- **Dynamic Programming** for fuel optimization along the computed path.
- **Vector Field** for ocean current simulation.

## Project Structure

- `frontend/` - React app (UI + rendering)
- `backend/` - C++ engine (CMake + source)
- `PROGRESS.md` - Work status and checklist

## Build and Run

### 1) Build the C++ backend to WASM

Open a terminal (cmd is fine) and run:

```bat
cd C:\Users\VishwatejLOQ\emsdk
emsdk_env.bat
cd C:\Users\VishwatejLOQ\Downloads\DAA_CP\DAA_CP\ship_cpp_project\backend\build
C:\Users\VishwatejLOQ\emsdk\upstream\emscripten\emcmake.bat "C:\Program Files\CMake\bin\cmake.exe" ..
C:\Users\VishwatejLOQ\emsdk\upstream\emscripten\emmake.bat make
```

This produces:
- `backend/build/ShipSim.js`
- `backend/build/ShipSim.wasm`

They are already copied to `frontend/public/`.

### 2) Run the frontend

```bat
cd C:\Users\VishwatejLOQ\Downloads\DAA_CP\DAA_CP\ship_cpp_project\frontend
npm install
npm run dev
```

Open the URL shown by Vite.

### 3) Enable C++ backend (optional)

By default the UI runs the original TypeScript simulation. To use the C++ backend:

```
http://localhost:5173/?cpp=1
```

This switches the canvas updates to the WASM simulation while keeping the same UI.

## Notes

- The TypeScript simulation is the default to preserve all current features.
- The C++ backend is integrated as an optional runtime mode.
