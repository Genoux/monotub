import type { Express, Request, Response } from "express";
import {
	bandEdges,
	findPreset,
	freshAirNote,
	isStage,
	presetLabel,
	presets,
	stageMode,
} from "../../domain/monotub/presets";
import { monotubTopics } from "../../domain/monotub/topics";
import type { GrowMode } from "../../domain/monotub/types";

type GrowPresetHttpDeps = {
	publish: (topic: string, message: string) => void;
};

const GROW_MODES: GrowMode[] = ["manual", "colonize", "fruit"];

export const registerGrowPresetHttpRoutes = (
	app: Express,
	{ publish }: GrowPresetHttpDeps,
): void => {
	app.get("/presets", (_req: Request, res: Response) => {
		res.json({ presets, fresh_air_note: freshAirNote });
	});

	// Settings go out before the mode so the box never runs a stage on the previous stage's numbers.
	app.post("/preset", (req: Request, res: Response) => {
		const preset = findPreset(String(req.body?.id ?? ""));
		const stage = req.body?.stage;
		if (!preset || !isStage(stage)) {
			res.status(400).json({ error: "body needs a known id and stage (colonize|pin|grow)" });
			return;
		}
		const settings = preset.stages[stage];
		publish(monotubTopics.humidityBandsSet, bandEdges(settings.rh).join(","));
		if (settings.fae) {
			publish(monotubTopics.faeOnSecondsSet, String(settings.fae.on_s));
			publish(monotubTopics.faeOffSecondsSet, String(settings.fae.off_s));
		}
		publish(monotubTopics.presetSet, presetLabel(preset, stage));
		publish(monotubTopics.modeSet, stageMode(stage));
		res.json({ ok: true });
	});

	app.post("/mode", (req: Request, res: Response) => {
		const mode = req.body?.mode;
		if (!GROW_MODES.includes(mode)) {
			res.status(400).json({ error: "body.mode must be manual, colonize or fruit" });
			return;
		}
		publish(monotubTopics.modeSet, mode);
		res.json({ ok: true });
	});
};
