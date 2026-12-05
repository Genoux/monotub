import presetFile from './presets.json';
import type { MonotubState } from './types';

export const STAGES = ['colonize', 'pin', 'grow'] as const;
export type Stage = (typeof STAGES)[number];

type Range = [number, number];

export type StageSettings = {
  rh: Range;
  temp_c: Range;
  fae?: { on_s: number; off_s: number };
};

export type Preset = {
  id: string;
  name: string;
  species: string;
  evidence: string;
  stages: Record<Stage, StageSettings>;
  notes: string[];
  sources: string[];
};

export const presets = presetFile.presets as Preset[];
export const freshAirNote = presetFile.fresh_air_note;

export const findPreset = (id: string): Preset | undefined =>
  presets.find((preset) => preset.id === id);

export const isStage = (value: unknown): value is Stage =>
  STAGES.includes(value as Stage);

export const stageMode = (stage: Stage): 'colonize' | 'fruit' =>
  stage === 'colonize' ? 'colonize' : 'fruit';

// The firmware's band model from a source's RH range: mist starts below the range,
// stops above it, and the fan vents above it; past wet_above it is too wet.
export const bandEdges = ([low, high]: Range): number[] => [
  low,
  Math.min(low + 1, high),
  high,
  Math.min(high + 4, 100),
];

export const presetLabel = (preset: Preset, stage: Stage): string =>
  `${preset.id}/${stage}`;

const parseLabel = (label: string | undefined) => {
  const [id, stage] = (label ?? '').split('/');
  const preset = findPreset(id ?? '');
  return preset && isStage(stage) ? { preset, stage } : null;
};

const formatRange = ([low, high]: Range, unit: string) => `${low}-${high}${unit}`;

const modeOf = (status: NonNullable<MonotubState['status']>) =>
  status.mode ?? (status.automation_enabled ? 'fruit' : 'manual');

export const activeStage = (status: MonotubState['status']) => {
  if (!status || modeOf(status) === 'manual') return null;
  return parseLabel(status.preset);
};

export const describeGrow = (status: MonotubState['status']) => {
  if (!status) return null;
  const mode = modeOf(status);
  const active = activeStage(status);
  const startedAt = status.phase_started_at;
  const day =
    mode !== 'manual' && startedAt ? Math.floor((Date.now() / 1000 - startedAt) / 86400) + 1 : null;
  return { mode, preset_name: active?.preset.name ?? null, stage: active?.stage ?? null, day };
};

export const computeAlerts = (state: MonotubState): string[] => {
  const status = state.status;
  if (state.connected !== 'online' || !status || modeOf(status) === 'manual') return [];

  const active = activeStage(status);
  const alerts: string[] = [];
  if (status.environment_ok === false) alerts.push('Sensor not reading');
  if (status.current_band === 'too_dry') {
    alerts.push(`RH below ${status.rh_dry_below}%: check the tub is not drying out`);
  }
  if (status.current_band === 'too_wet' && modeOf(status) === 'fruit') {
    alerts.push(`RH above ${status.rh_wet_above}%: check for pooling water`);
  }
  const temperature = status.temperature_c;
  if (active && temperature != null) {
    const [low, high] = active.preset.stages[active.stage].temp_c;
    if (temperature < low || temperature > high) {
      alerts.push(
        `${temperature.toFixed(1)} °C is outside ${formatRange([low, high], ' °C')} for ${active.preset.name} (${active.stage})`,
      );
    }
  }
  return alerts;
};
