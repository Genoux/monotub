import presetFile from './presets.json';
import type { MonotubState } from './types';

type Range = [number, number];

export const PHASES = ['colonize', 'fruit'] as const;
export type Phase = (typeof PHASES)[number];

export type PhaseSettings = {
  rh: Range;
  temp_c?: Range;
  fae?: { on_s: number; off_s: number };
};

export type Preset = {
  id: string;
  name: string;
  species?: string;
  colonize: PhaseSettings;
  fruit: PhaseSettings & { fae: { on_s: number; off_s: number } };
  notes: string[];
};

export const presets = presetFile.presets as Preset[];
export const freshAirNote = presetFile.fresh_air_note;
export const colonizeNote = presetFile.colonize_note;

export const isPhase = (value: unknown): value is Phase => PHASES.includes(value as Phase);

export const phaseOf = (status: MonotubState['status']): Phase =>
  status?.phase === 'colonize' ? 'colonize' : 'fruit';

export const findPreset = (id: string | undefined): Preset | undefined =>
  presets.find((preset) => preset.id === id);

// The firmware's band model from a source's RH range: mist starts below the range,
// stops above it, and the fan vents above it; past wet_above it is too wet.
export const bandEdges = ([low, high]: Range): number[] => [
  low,
  Math.min(low + 1, high),
  high,
  Math.min(high + 4, 100),
];

export const describeGrow = (status: MonotubState['status']) => {
  if (!status) return null;
  return {
    auto: status.automation_enabled === true,
    phase: phaseOf(status),
    preset_name: findPreset(status.preset)?.name ?? null,
  };
};

const formatRange = ([low, high]: Range, unit: string) => `${low}-${high}${unit}`;

export const computeAlerts = (state: MonotubState): string[] => {
  const status = state.status;
  if (state.connected !== 'online' || !status?.automation_enabled) return [];

  const alerts: string[] = [];
  if (status.environment_ok === false) alerts.push('Sensor not reading');
  if (status.current_band === 'too_dry') {
    alerts.push(`RH below ${status.rh_dry_below}%: check the tub is not drying out`);
  }
  const phase = phaseOf(status);
  if (status.current_band === 'too_wet' && phase === 'fruit') {
    alerts.push(`RH above ${status.rh_wet_above}%: check for pooling water`);
  }
  const preset = findPreset(status.preset);
  const temperature = status.temperature_c;
  const range = preset?.[phase].temp_c;
  if (preset && range && temperature != null) {
    if (temperature < range[0] || temperature > range[1]) {
      alerts.push(`${temperature.toFixed(1)} °C is outside ${formatRange(range, ' °C')} for ${preset.name} (${phase})`);
    }
  }
  return alerts;
};
