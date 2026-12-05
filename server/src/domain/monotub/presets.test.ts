import { describe, expect, test } from 'bun:test';
import { bandEdges, computeAlerts, PHASES, presets } from './presets';
import { createInitialState } from './state';

describe('presets', () => {
  test('Default sends the firmware defaults (esp32/include/app/config.h)', () => {
    const fallback = presets.find((preset) => preset.id === 'default');
    expect(presets[0]).toBe(fallback!);
    PHASES.forEach((phase) => expect(bandEdges(fallback![phase].rh)).toEqual([85, 86, 88, 92]));
    expect(fallback!.fruit.fae).toEqual({ on_s: 15, off_s: 585 });
  });

  test.each(presets.map((preset) => [preset.id, preset] as const))(
    '%s gives the firmware ordered band edges within 0-100 for both phases',
    (_id, preset) => {
      PHASES.forEach((phase) => {
        const edges = bandEdges(preset[phase].rh);
        expect(edges).toEqual([...edges].sort((a, b) => a - b));
        expect(edges[0]).toBeGreaterThan(0);
        expect(edges[3]).toBeLessThanOrEqual(100);
      });
      expect(preset.fruit.fae.on_s).toBeGreaterThan(0);
      expect(preset.fruit.fae.off_s).toBeGreaterThan(0);
      expect(preset.colonize.fae).toBeUndefined();
    },
  );
});

describe('computeAlerts', () => {
  const stateWith = (status: object) => ({
    ...createInitialState(),
    connected: 'online' as const,
    status: { fan: false, uptime_s: 1, rssi: -50, ...status },
  });

  test('warns about a drying tub and a warm room while AUTO runs a preset', () => {
    const alerts = computeAlerts(
      stateWith({ automation_enabled: true, preset: 'lions-mane', current_band: 'too_dry', rh_dry_below: 88, temperature_c: 28 }),
    );
    expect(alerts).toHaveLength(2);
  });

  test('a wet colonizing tub is normal, a wet fruiting tub is not', () => {
    const wet = { automation_enabled: true, current_band: 'too_wet', rh_wet_above: 94 };
    expect(computeAlerts(stateWith({ ...wet, phase: 'colonize' }))).toEqual([]);
    expect(computeAlerts(stateWith({ ...wet, phase: 'fruit' }))).toHaveLength(1);
  });

  test('stays quiet with AUTO off', () => {
    expect(computeAlerts(stateWith({ automation_enabled: false, current_band: 'too_dry', temperature_c: 40 }))).toEqual([]);
  });
});
