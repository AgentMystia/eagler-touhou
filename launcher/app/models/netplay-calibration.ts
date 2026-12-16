import type {Translate, UiMessageKey} from '../i18n';
import {parseMeasuredNetplayTiming} from '../../src/contracts/netplay-timing.mts';
import {calibrationReportData} from '../../src/launcher/calibration-report-data.mts';

export interface CalibrationSnapshot {
  epoch: number;
  connection: Readonly<Record<string, unknown>> | null;
  report: Readonly<Record<string, unknown>> | null;
  reportText: string | null;
}
export interface CalibrationOptions {
  epoch?: number;
  userAgent: string;
  now?: () => number;
  timers: Pick<Window, 'setTimeout' | 'clearTimeout'>;
}
/** Instance-scoped extraction of original netplay-calibration-{connection,report}.
 * The host feeds only its authenticated runtime-info subscription and epoch. */
export function createNetplayCalibration(options: CalibrationOptions) {
  const now = options.now ?? Date.now, listeners = new Set<() => void>();
  let epoch = options.epoch ?? 0, disposed = false, timer: number | null = null;
  let connection: Readonly<Record<string, unknown>> | null = null;
  let report: Readonly<Record<string, unknown>> | null = null, reportText: string | null = null;
  let snapshot: Readonly<CalibrationSnapshot> = Object.freeze({epoch, connection, report, reportText});
  function publish() {
    if (disposed) return;
    snapshot = Object.freeze({epoch, connection, report, reportText});
    for (const listener of listeners) listener();
  }
  function clearTimer() {if (timer !== null) options.timers.clearTimeout(timer); timer = null;}
  function dismiss() {clearTimer(); connection = null; publish();}
  function record(value: unknown, sourceEpoch: number) {
    if (disposed || sourceEpoch !== epoch || !value || typeof value !== 'object') return;
    const raw = value as Record<string, unknown>;
    if (raw.phase === 'closed') {dismiss(); return;}
    const timing = parseMeasuredNetplayTiming(raw);
    if (raw.phase === 'ready') {
      if (!timing || raw.route === 'spectator') return;
      clearTimer(); connection = Object.freeze({...raw});
      const ownedEpoch = epoch;
      timer = options.timers.setTimeout(() => {timer = null; if (!disposed && epoch === ownedEpoch) {connection = null; publish();}}, 8000);
    } else if (['waiting', 'stabilizing', 'measuring', 'negotiating', 'retrying', 'suspended', 'unavailable'].includes(String(raw.phase))) {
      clearTimer(); connection = Object.freeze({...raw});
    } else return;
    const data = timing && calibrationReportData(timing, raw, options.userAgent);
    if (data) report = Object.freeze(data);
    publish();
  }
  return {
    getSnapshot: () => snapshot,
    subscribe(listener: () => void) {listeners.add(listener); return () => {listeners.delete(listener);};},
    record, dismiss,
    reset(nextEpoch: number) {if (disposed) return; clearTimer(); epoch = nextEpoch; connection = null; report = null; reportText = null; publish();},
    openReport(currentNetwork: string) {
      if (disposed || !report) return;
      reportText = JSON.stringify({...report, copiedAt: new Date(now()).toISOString(), liveNetworkDisplay: currentNetwork}, null, 2); publish();
    },
    closeReport() {if (reportText === null || disposed) return; reportText = null; publish();},
    dispose() {disposed = true; clearTimer(); listeners.clear();},
  };
}
export type NetplayCalibration = ReturnType<typeof createNetplayCalibration>;

/** Connection copy is rendered from the current locale, outside protocol state. */
export function calibrationConnectionCopy(progress: Readonly<Record<string, unknown>>, t: Translate) {
  const phase = String(progress.phase);
  const titles: Record<string, UiMessageKey> = {ready: 'calibration.ready', unavailable: 'calibration.unavailable', suspended: 'calibration.suspended', retrying: 'calibration.retrying', waiting: 'calibration.waiting', stabilizing: 'calibration.stabilizing', negotiating: 'calibration.negotiating'};
  const summary = phase === 'unavailable' ? t(Number(progress.reason) === 8 ? 'calibration.delayHigh' : 'calibration.failed')
    : phase === 'suspended' ? t('calibration.keepOpen')
    : phase === 'retrying' ? t('calibration.attempt', {attempt: progress.attempt ?? 1, maximum: progress.maxAttempts ?? 4})
    : phase === 'stabilizing' ? t('calibration.waitSecond')
    : phase === 'waiting' ? t('calibration.waitChannels')
    : phase === 'negotiating' ? t('calibration.waitConfirm')
    : t('calibration.probes', {probes: progress.probes ?? 0, replies: progress.replies ?? 0});
  return {title: t(titles[phase] ?? 'calibration.measuring'), summary,
    delay: t('calibration.delay', {frames: progress.inputDelay}),
    rollback: t('calibration.rollback', {state: t(Number(progress.adonisMode) === 2 ? 'calibration.on' : 'calibration.off')}),
    columns: [t('calibration.player'), t('calibration.latency'), t('calibration.maximum')],
    note: t('calibration.note'), dismiss: t('calibration.dismiss'), returnToRoom: t('netplay.return')};
}
