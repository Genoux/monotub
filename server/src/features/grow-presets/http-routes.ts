import type { Express, Request, Response } from "express";
import {
	bandEdges,
	colonizeNote,
	findPreset,
	freshAirNote,
	isPhase,
	type Phase,
	type Preset,
	phaseOf,
	presets,
} from "../../domain/monotub/presets";
import { monotubTopics } from "../../domain/monotub/topics";
import type { MonotubState } from "../../domain/monotub/types";

type GrowPresetHttpDeps = {
	getState: () => MonotubState;
	publish: (topic: string, message: string) => void;
};

// The box holds one set of band edges, so a phase switch sends that phase's numbers first.
const publishPhaseSettings = (
	publish: GrowPresetHttpDeps["publish"],
	preset: Preset,
	phase: Phase,
): void => {
	const settings = preset[phase];
	publish(monotubTopics.humidityBandsSet, bandEdges(settings.rh).join(","));
	if (settings.fae) {
		publish(monotubTopics.faeOnSecondsSet, String(settings.fae.on_s));
		publish(monotubTopics.faeOffSecondsSet, String(settings.fae.off_s));
	}
};

export const registerGrowPresetHttpRoutes = (
	app: Express,
	{ getState, publish }: GrowPresetHttpDeps,
): void => {
	app.get("/presets", (_req: Request, res: Response) => {
		res.json({ presets, fresh_air_note: freshAirNote, colonize_note: colonizeNote });
	});

	// Only the numbers AUTO runs on; turning AUTO on or off stays the owner's switch.
	app.post("/preset", (req: Request, res: Response) => {
		const preset = findPreset(String(req.body?.id ?? ""));
		if (!preset) {
			res.status(400).json({ error: "body.id must be a known preset" });
			return;
		}
		publishPhaseSettings(publish, preset, phaseOf(getState().status));
		publish(monotubTopics.presetSet, preset.id);
		res.json({ ok: true });
	});

	app.post("/phase", (req: Request, res: Response) => {
		const phase = req.body?.phase;
		if (!isPhase(phase)) {
			res.status(400).json({ error: "body.phase must be colonize or fruit" });
			return;
		}
		const preset = findPreset(getState().status?.preset);
		if (preset) publishPhaseSettings(publish, preset, phase);
		publish(monotubTopics.phaseSet, phase);
		res.json({ ok: true });
	});
};
