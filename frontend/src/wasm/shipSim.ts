type ShipSimModule = {
  cwrap: (name: string, returnType: string | null, argTypes: string[]) => (...args: number[]) => number | void
  HEAPF32: Float32Array
}

declare global {
  interface Window {
    Module?: ShipSimModule
    __shipSimReady?: boolean
  }
}

export type ShipData = {
  x: number
  y: number
  vx: number
  vy: number
  radius: number
}

export type ObstacleData = {
  x: number
  y: number
  vx: number
  vy: number
  radius: number
}

export type PathPoint = { x: number; y: number }

export type CppSimulationApi = {
  init: (width: number, height: number) => void
  update: () => void
  getShip: () => ShipData | null
  getObstacles: () => ObstacleData[]
  getPath: () => PathPoint[]
  setDestination: (x: number, y: number) => void
}

function waitForModule(): Promise<ShipSimModule> {
  return new Promise((resolve) => {
    let resolved = false

    const tryResolve = () => {
      if (resolved) return
      if (window.Module && window.Module.cwrap && window.Module.HEAPF32) {
        resolved = true
        resolve(window.Module)
      }
    }

    const attachInitHook = () => {
      if (!window.Module) return
      const mod = window.Module as ShipSimModule & { onRuntimeInitialized?: () => void }
      const prev = mod.onRuntimeInitialized
      if (prev && (prev as unknown as { __wrapped?: boolean }).__wrapped) return

      mod.onRuntimeInitialized = () => {
        if (prev) prev()
        window.__shipSimReady = true
        tryResolve()
      }
      ;(mod.onRuntimeInitialized as unknown as { __wrapped?: boolean }).__wrapped = true
    }

    const check = () => {
      tryResolve()
      if (!resolved) {
        attachInitHook()
        requestAnimationFrame(check)
      }
    }

    check()
  })
}

export async function initCppSimulation(width: number, height: number): Promise<CppSimulationApi> {
  const mod = await waitForModule()

  const init = mod.cwrap('init_simulation', null, ['number', 'number'])
  const update = mod.cwrap('update_simulation', null, [])
  const getShipPtr = mod.cwrap('get_ship', 'number', [])
  const getObstaclesPtr = mod.cwrap('get_obstacles', 'number', [])
  const getObstacleCount = mod.cwrap('get_obstacle_count', 'number', [])
  const getPathPtr = mod.cwrap('get_path', 'number', [])
  const getPathCount = mod.cwrap('get_path_count', 'number', [])
  const setDestination = mod.cwrap('set_destination', null, ['number', 'number'])

  init(width, height)

  const readShip = (): ShipData | null => {
    const ptr = getShipPtr() as number
    if (!ptr) return null
    const idx = ptr / 4
    return {
      x: mod.HEAPF32[idx + 0],
      y: mod.HEAPF32[idx + 1],
      vx: mod.HEAPF32[idx + 2],
      vy: mod.HEAPF32[idx + 3],
      radius: mod.HEAPF32[idx + 4],
    }
  }

  const readObstacles = (): ObstacleData[] => {
    const count = getObstacleCount() as number
    const ptr = getObstaclesPtr() as number
    if (!ptr || count <= 0) return []
    const idx = ptr / 4
    const items: ObstacleData[] = []
    for (let i = 0; i < count; i++) {
      const base = idx + i * 5
      items.push({
        x: mod.HEAPF32[base + 0],
        y: mod.HEAPF32[base + 1],
        vx: mod.HEAPF32[base + 2],
        vy: mod.HEAPF32[base + 3],
        radius: mod.HEAPF32[base + 4],
      })
    }
    return items
  }

  const readPath = (): PathPoint[] => {
    const count = getPathCount() as number
    const ptr = getPathPtr() as number
    if (!ptr || count <= 0) return []
    const idx = ptr / 4
    const points: PathPoint[] = []
    for (let i = 0; i < count; i++) {
      const base = idx + i * 2
      points.push({
        x: mod.HEAPF32[base + 0],
        y: mod.HEAPF32[base + 1],
      })
    }
    return points
  }

  return {
    init: (width: number, height: number) => init(width, height),
    update: () => update(),
    getShip: readShip,
    getObstacles: readObstacles,
    getPath: readPath,
    setDestination: (x: number, y: number) => setDestination(x, y),
  }
}
