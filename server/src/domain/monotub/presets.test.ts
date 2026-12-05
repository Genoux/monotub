import { describe, expect, test } from 'bun:test';
import { bandEdges, computeAlerts, presets, STAGES } from './presets';
import { createInitialState } from './state';

describe('presets', () => {
  test.each(presets.map((preset) => [preset.id, preset] as const))(
    '%s gives the firmware ordered band edges within 0-100 for every stage',
    (_id, preset) => {
      STAGES.forEach((stage) => {
        const edges = bandEdges(preset.stages[stage].rh);
        expect(edges).toEqual([...edges].sort((a, b) => a - b));
        expect(edges[0]).toBeGreaterThan(0);
        expect(edges[3]).toBeLessThanOrEqual(100);
      });
    },
  );

  test('fruiting stages carry a fresh-air timer and colonize does not', () => {
    presets.forEach((preset) => {
      expect(preset.stages.colonize.fae).toBeUndefined();
      expect(preset.stages.pin.fae?.on_s).toBeGreaterThan(0);
      expect(preset.stages.grow.fae?.on_s).toBeGreaterThan(0);
    });
  });

  test('every preset names its sources', () => {
    presets.forEach((preset) => expect(preset.sources.length).toBeGreaterThan(0));
  });
});

describe('computeAlerts', () => {
  const stateWith = (status: object) => ({
    ...createInitialState(),
    connected: 'online' as const,
    status: { fan: false, uptime_s: 1, rssi: -50, ...status },
  });

  test('warns when a colonizing tub dries out and the room is too warm', () => {
    const alerts = computeAlerts(
      stateWith({ mode: 'colonize', preset: 'lions-mane/colonize', current_band: 'too_dry', rh_dry_below: 85, temperature_c: 28 }),
    );
    expect(alerts).toHaveLength(2);
  });

  test('stays quiet in manual mode', () => {
    expect(computeAlerts(stateWith({ mode: 'manual', current_band: 'too_dry', temperature_c: 40 }))).toEqual([]);
  });
});
