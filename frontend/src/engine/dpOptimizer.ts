import { Vector } from '../models/vector'

type CurrentField = (position: Vector) => Vector

type DpMetrics = {
  fuel: number
  time: number
  length: number
  smoothnessHeading: number
  smoothnessSpeed: number
}

type DpResult = {
  speeds: number[]
  metrics: DpMetrics
}

const DEFAULT_SPEEDS = [1, 2, 3]

export function computeFuelCost(
  from: Vector,
  to: Vector,
  speed: number,
  currentAt: CurrentField,
): number {
  const displacement = to.subtract(from)
  const distance = displacement.magnitude()
  if (distance === 0) return 0
  const dir = displacement.normalize()

  const current = currentAt(from)
  const dot = dir.x * current.x + dir.y * current.y
  const effectiveSpeed = speed - dot

  return distance * (1 + effectiveSpeed * effectiveSpeed)
}

function computeHeadingSmoothness(path: readonly Vector[]): number {
  if (path.length < 3) return 0
  let total = 0
  for (let i = 2; i < path.length; i++) {
    const a = path[i - 1].subtract(path[i - 2])
    const b = path[i].subtract(path[i - 1])
    const aLen = a.magnitude()
    const bLen = b.magnitude()
    if (aLen === 0 || bLen === 0) continue
    const cos = (a.x * b.x + a.y * b.y) / (aLen * bLen)
    const clamped = Math.max(-1, Math.min(1, cos))
    total += Math.acos(clamped)
  }
  return total
}

function computeSpeedSmoothness(speeds: readonly number[]): number {
  if (speeds.length < 2) return 0
  let total = 0
  for (let i = 1; i < speeds.length; i++) {
    total += Math.abs(speeds[i] - speeds[i - 1])
  }
  return total
}

export function calculateOptimalSpeedWithMetrics(
  path: readonly Vector[],
  currentAt: CurrentField = () => new Vector(0, 0),
  candidateSpeeds: readonly number[] = DEFAULT_SPEEDS,
): DpResult {
  const n = path.length
  if (n < 2) {
    return {
      speeds: [],
      metrics: {
        fuel: 0,
        time: 0,
        length: 0,
        smoothnessHeading: 0,
        smoothnessSpeed: 0,
      },
    }
  }

  const dp = new Array<number>(n).fill(Number.POSITIVE_INFINITY)
  const prev = new Array<number>(n).fill(-1)
  const speedChoice = new Array<number>(n).fill(0)

  dp[0] = 0

  for (let i = 1; i < n; i++) {
    for (let j = 0; j < i; j++) {
      for (const speed of candidateSpeeds) {
        const cost = computeFuelCost(path[j], path[i], speed, currentAt)
        if (Number.isFinite(dp[j]) && dp[j] + cost < dp[i]) {
          dp[i] = dp[j] + cost
          prev[i] = j
          speedChoice[i] = speed
        }
      }
    }
  }

  const speeds: number[] = []
  let current = n - 1
  while (current > 0) {
    const p = prev[current]
    if (p < 0) break
    for (let k = p; k < current; k++) {
      speeds.push(speedChoice[current])
    }
    current = p
  }
  speeds.reverse()

  let fuel = 0
  let time = 0
  let length = 0
  for (let i = 1; i < path.length; i++) {
    const from = path[i - 1]
    const to = path[i]
    const distance = to.subtract(from).magnitude()
    const speed = speeds[i - 1] ?? 0
    length += distance
    if (speed > 0) time += distance / speed
    fuel += computeFuelCost(from, to, speed, currentAt)
  }

  return {
    speeds,
    metrics: {
      fuel,
      time,
      length,
      smoothnessHeading: computeHeadingSmoothness(path),
      smoothnessSpeed: computeSpeedSmoothness(speeds),
    },
  }
}
