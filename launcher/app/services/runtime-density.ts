import type {RuntimeTimers, RuntimeWindow} from './runtime';

// SDL's high-density canvas is refreshed by a window resize. Moving between
// displays can change only DPR, without resize or a resolution media event.
export function watchRuntimeDensity(target: RuntimeWindow, current: () => boolean, timers: RuntimeTimers) {
  let density = target.devicePixelRatio;
  if (!target.core?.eagler_touch_configure || !target.dispatchEvent || !density) return;
  const timer = timers.setInterval(() => {
    if (!current()) {
      timers.clearInterval(timer);
      return;
    }
    const next = target.devicePixelRatio;
    if (!next || next === density) return;
    density = next;
    target.dispatchEvent?.(new Event('resize'));
  }, 250);
  return () => timers.clearInterval(timer);
}
