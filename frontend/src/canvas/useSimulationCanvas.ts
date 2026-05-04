import { useEffect, useLayoutEffect, useRef } from 'react'
import { applySceneFromControls } from '../engine/applySceneFromControls'
import {
  createSimulationScene,
  MAX_OBSTACLE_COUNT,
  POINTER_PLACED_OBSTACLE_RADIUS,
  type SimulationScene,
} from '../engine/simulationScene'
import { stepVectorFieldSimulation } from '../engine/stepVectorFieldSimulation'
import {
  mergeVectorFieldConfig,
  NORMALIZED_VECTOR_FIELD_PRESET,
} from '../engine/vectorFieldNavigation'
import { randomDriftVelocity } from '../engine/obstacleMotion'
import { createObstacle } from '../models/obstacle'
import { Vector } from '../models/vector'
import type { SimulationRuntimePayload } from '../simulation/simulationRuntime'
import type { SavedObstacle } from '../simulation/scenePersistence'
import { layoutHiDpiCanvas, readCssCanvasSize } from '../utils/canvasHiDpi'
import { pointerToNormalizedCanvas } from '../utils/canvasPointer'
import { drawSimulationScene } from './drawSimulation'
import { initCppSimulation, type CppSimulationApi } from '../wasm/shipSim'

/**
 * Stable handle returned alongside the canvas refs.
 * Lets external code (e.g. save/load) read and write the live scene
 * without going through React state.
 */
export type SceneHandle = {
  /** Returns a snapshot of the current obstacles for serialisation. */
  getObstacles: () => Array<{ x: number; y: number; radius: number; vx: number; vy: number }>
  /** Returns a snapshot of each ship's live position and goal. */
  getShipPositions: () => Array<{ posX: number; posY: number; goalX: number; goalY: number }>
  /** Returns per-ship comparison metrics for UI panels. */
  getComparisonMetrics: () => Array<{ vfFuel: number; astarFuel: number }>
  /** Replaces the obstacle list with the provided saved obstacles. */
  loadObstacles: (obstacles: SavedObstacle[]) => void
}

/**
 * Hi-DPI canvas with a continuous multi-ship vector-field simulation loop.
 */
export function useSimulationCanvas(
  getRuntimePayload: () => SimulationRuntimePayload,
) {
  const containerRef = useRef<HTMLDivElement>(null)
  const canvasRef = useRef<HTMLCanvasElement>(null)
  const sceneRef = useRef<SimulationScene | null>(null)
  const getPayloadRef = useRef(getRuntimePayload)
  const useCppBackend = new URLSearchParams(window.location.search).get('cpp') === '1'

  useEffect(() => {
    getPayloadRef.current = getRuntimePayload
  }, [getRuntimePayload])

  // Stable handle — created once, reads sceneRef at call time.
  const sceneHandleRef = useRef<SceneHandle>({
    getObstacles: () => {
      const scene = sceneRef.current
      if (!scene) return []
      return scene.obstacles.map((o) => ({
        x: o.position.x,
        y: o.position.y,
        radius: o.radius,
        vx: o.velocity.x,
        vy: o.velocity.y,
      }))
    },
    getShipPositions: () => {
      const scene = sceneRef.current
      if (!scene) return []
      return scene.ships.map((a) => ({
        posX: a.ship.position.x,
        posY: a.ship.position.y,
        goalX: a.goal.x,
        goalY: a.goal.y,
      }))
    },
    getComparisonMetrics: () => {
      const scene = sceneRef.current
      if (!scene) return []
      return scene.ships.map((a) => ({
        vfFuel: a.comparison.vfMetrics.fuelUsed,
        astarFuel: a.comparison.astarMetrics.fuelUsed,
      }))
    },
    loadObstacles: (obstacles: SavedObstacle[]) => {
      const scene = sceneRef.current
      if (!scene) return
      scene.obstacles.length = 0
      for (const o of obstacles) {
        scene.obstacles.push(
          createObstacle(
            Vector.of(o.x, o.y),
            o.radius,
            Vector.of(o.vx, o.vy),
          ),
        )
      }
    },
  })

  useLayoutEffect(() => {
    const container = containerRef.current
    const canvas = canvasRef.current
    if (!container || !canvas) return

    const ctx = canvas.getContext('2d', { alpha: false })
    if (!ctx) return

    const scene = createSimulationScene()
    sceneRef.current = scene

    let rafHandle = 0
    let lastTime = performance.now()
    let lastResetNonce = -1
    let lastGoalX = Number.NaN
    let lastGoalY = Number.NaN
    let cppApi: CppSimulationApi | null = null
    let cppReady = false
    let cppInitStarted = false

    const initCppIfNeeded = (width: number, height: number) => {
      if (!useCppBackend || cppInitStarted) return
      if (width === 0 || height === 0) return
      cppInitStarted = true
      initCppSimulation(width, height).then((api) => {
        cppApi = api
        cppReady = true
      })
    }

    const resize = () => {
      const { width, height } = readCssCanvasSize(container)
      layoutHiDpiCanvas(canvas, ctx, width, height)
    }

    const runFrame = (now: number) => {
      rafHandle = requestAnimationFrame(runFrame)
      const { width, height } = readCssCanvasSize(container)
      if (width === 0 || height === 0) return

      const rt = getPayloadRef.current()
      if (useCppBackend) {
        initCppIfNeeded(width, height)
        if (cppReady && cppApi) {
          if (rt.resetNonce !== lastResetNonce) {
            cppApi.init(width, height)
            lastResetNonce = rt.resetNonce
          }

          if (rt.ships[0]) {
            const goalX = rt.ships[0].goalX * width
            const goalY = rt.ships[0].goalY * height
            if (goalX !== lastGoalX || goalY !== lastGoalY) {
              cppApi.setDestination(goalX, goalY)
              lastGoalX = goalX
              lastGoalY = goalY
            }
          }

          cppApi.update()
          const ship = cppApi.getShip()
          const obstacles = cppApi.getObstacles()
          const path = cppApi.getPath()
          const minDim = Math.min(width, height)

          if (ship && scene.ships[0]) {
            const shipPos = Vector.of(ship.x / width, ship.y / height)
            scene.ships[0].ship.position = shipPos
            scene.ships[0].ship.velocity = Vector.of(ship.vx / width, ship.vy / height)
            scene.ships[0].ship.radius = ship.radius / minDim
            scene.ships[0].ship.pathHistory.push(shipPos)
            if (scene.ships[0].ship.pathHistory.length > 6000) {
              scene.ships[0].ship.pathHistory.splice(0, scene.ships[0].ship.pathHistory.length - 6000)
            }
          }

          if (obstacles.length !== scene.obstacles.length) {
            scene.obstacles.length = 0
            for (const o of obstacles) {
              scene.obstacles.push(
                createObstacle(
                  Vector.of(o.x / width, o.y / height),
                  o.radius / minDim,
                  Vector.of(o.vx / width, o.vy / height),
                ),
              )
            }
          } else {
            for (let i = 0; i < obstacles.length; i++) {
              const o = obstacles[i]
              scene.obstacles[i].position = Vector.of(o.x / width, o.y / height)
              scene.obstacles[i].velocity = Vector.of(o.vx / width, o.vy / height)
              scene.obstacles[i].radius = o.radius / minDim
            }
          }

          if (path.length > 0 && scene.ships[0]) {
            scene.ships[0].comparison.astarPath = path.map((p) =>
              Vector.of(p.x / width, p.y / height),
            )
            const last = path[path.length - 1]
            scene.ships[0].goal = Vector.of(last.x / width, last.y / height)
          }
        }
      } else {
        if (rt.resetNonce !== lastResetNonce) {
          applySceneFromControls(scene, rt)
          lastResetNonce = rt.resetNonce
        }

        // Live-update each ship's goal from the payload (no reset needed for goal drags).
        for (let i = 0; i < rt.ships.length && i < scene.ships.length; i++) {
          const cfg = rt.ships[i]
          scene.ships[i].goal = Vector.of(cfg.goalX, cfg.goalY).clampToUnitSquare()
        }

        const dt = Math.min((now - lastTime) / 1000, 0.05)
        lastTime = now

        stepVectorFieldSimulation(scene, dt, {
          running: rt.running,
          kAtt: rt.kAtt,
          kRep: rt.kRep,
          stepSize: rt.stepSize,
          obstaclesDrift: rt.obstaclesDrift,
          driftSpeedScale: rt.driftSpeedScale,
          currentsEnabled: rt.currentsEnabled,
          currentStrength: rt.currentStrength,
          currentPreset: rt.currentPreset,
          comparisonMode: rt.comparisonMode,
        })
      }

      const vectorFieldConfig = mergeVectorFieldConfig({
        ...NORMALIZED_VECTOR_FIELD_PRESET,
        kAtt: rt.kAtt,
        kRep: rt.kRep,
      })

      drawSimulationScene(ctx, width, height, scene, {
        showVectorField: rt.showVectorField,
        vectorFieldConfig,
        obstaclesDrift: rt.obstaclesDrift,
        currentsEnabled: rt.currentsEnabled,
        currentStrength: rt.currentStrength,
        currentPreset: rt.currentPreset,
        comparisonMode: rt.comparisonMode,
      })
    }

    const ro = new ResizeObserver(resize)
    ro.observe(container)
    resize()
    lastTime = performance.now()
    rafHandle = requestAnimationFrame(runFrame)

    const handlePointerDown = (event: PointerEvent) => {
      if (event.button !== 0) return
      const { x, y } = pointerToNormalizedCanvas(canvas, event.clientX, event.clientY)

      if (scene.obstacles.length >= MAX_OBSTACLE_COUNT) {
        console.warn('[obstacles] MAX_OBSTACLE_COUNT reached — click ignored', {
          limit: MAX_OBSTACLE_COUNT,
        })
        return
      }

      const newObstacle = createObstacle(
        Vector.of(x, y),
        POINTER_PLACED_OBSTACLE_RADIUS,
        randomDriftVelocity(),
      )
      scene.obstacles.push(newObstacle)

      console.log('[obstacles] added', {
        index: scene.obstacles.length - 1,
        x: +x.toFixed(4),
        y: +y.toFixed(4),
        radius: POINTER_PLACED_OBSTACLE_RADIUS,
        vx: +newObstacle.velocity.x.toFixed(6),
        vy: +newObstacle.velocity.y.toFixed(6),
      })
      console.log('[obstacles] full array (%d total):', scene.obstacles.length,
        scene.obstacles.map((o, i) => ({
          i,
          x: +o.position.x.toFixed(4),
          y: +o.position.y.toFixed(4),
          radius: o.radius,
        })),
      )
    }

    canvas.addEventListener('pointerdown', handlePointerDown)

    return () => {
      canvas.removeEventListener('pointerdown', handlePointerDown)
      cancelAnimationFrame(rafHandle)
      ro.disconnect()
      sceneRef.current = null
    }
  }, [])

  return { containerRef, canvasRef, sceneHandle: sceneHandleRef }
}
