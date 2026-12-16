import type {MeasuredNetplayTiming} from '../contracts/netplay-timing.mjs';
import {gameIdForProduct, isMultiplayerProductId, multiplayerConfigForProduct, multiplayerInputTimingPolicy} from '../contracts/product-catalog.mjs';

// Version 2 is for the visible diagnostic copy only. Keep the runtime event intact.
export function calibrationReportData(timing: MeasuredNetplayTiming, raw: Record<string, unknown>, userAgent: string) {
  if (timing.route === 'spectator') return;
  const calibration = raw.calibration as Record<string, unknown> | undefined;
  if (!calibration || !Array.isArray(calibration.players) || ![2,3].includes(calibration.players.length)) return;
  // TH09's original Wasm adapter omitted the product identifier.
  const game = calibration.game === undefined ? 'th09mp' : calibration.game;
  if (typeof game !== 'string' || !isMultiplayerProductId(game)) return;
  const policy = multiplayerInputTimingPolicy(multiplayerConfigForProduct(game));
  if (!policy.measuredStartup || (!policy.rollback && timing.adonisMode !== 1)) return;
  const players = calibration.players as Array<Record<string, unknown>>;
  if (!players.every((p, index) => p && p.player === index && Number.isInteger(p.p95Us) &&
    Number(p.p95Us) >= 1 && Number(p.p95Us) <= 1_000_000 && Number.isInteger(p.samples) &&
    Number(p.samples) >= 96 && Number(p.samples) <= 120 && p.lost === 120 - Number(p.samples))) return;
  const {adonisMode: timingMode, ...measurement} = timing;
  const method = calibration.method === 'adonis2-129-probes-16ms-tail200ms'
    ? 'startup-129-probes-16ms-tail200ms' : calibration.method;
  return {
    schema: `eagler-touhou/${gameIdForProduct(game)}-calibration-report/2`, game,
    ...measurement, timingMode, completedAt: calibration.completedAt, runtimeBuild: calibration.build,
    localPlayer: calibration.localPlayer,
    players: players.map(p => ({ player: p.player, p95Us: p.p95Us, samples: p.samples, lost: p.lost, minUs:p.minUs, maxUs:p.maxUs, meanUs:p.meanUs })),
    formula: 'B=max(1,ceil(floor(max(players.p95Us)/2)*60/1000000)); automatic hybrid P=min(configuredReserve,B-1), configuredReserve<=2; automatic D=B-P>=1',
    measurement: 'Startup input-channel RTT; arrival-triggered echo and high-resolution clock; frozen for this match',
    method, intervalMs: calibration.intervalMs, tailWaitMs: calibration.tailWaitMs,
    scope:calibration.scope,
    probes:calibration.probes,windowStart:calibration.windowStart,windowEnd:calibration.windowEnd,
    userAgent,
  };
}
