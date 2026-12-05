use serde::Deserialize;
use std::time::Duration;
use tauri::menu::MenuItem;
use tauri::tray::TrayIcon;
use tauri::Wry;

const PANEL_URL: &str = "https://monotub.tail2e56f0.ts.net";
const POLL_INTERVAL: Duration = Duration::from_secs(10);

#[derive(Deserialize)]
struct Snapshot {
    connected: Option<String>,
    status: Option<Status>,
    grow: Option<Grow>,
    #[serde(default)]
    alerts: Vec<String>,
}

#[derive(Deserialize)]
struct Grow {
    mode: String,
    preset_name: Option<String>,
    stage: Option<String>,
    day: Option<u32>,
}

#[derive(Deserialize)]
struct Status {
    humidity_percent: Option<f64>,
    temperature_c: Option<f64>,
    current_band: Option<String>,
    fan: bool,
    mist: bool,
}

pub struct StatusRows {
    pub readings: MenuItem<Wry>,
    pub phase: MenuItem<Wry>,
    pub activity: MenuItem<Wry>,
}

struct StatusText {
    readings: String,
    phase: String,
    activity: String,
}

fn band_label(band: &str) -> &str {
    match band {
        "too_dry" => "dry",
        "too_wet" => "wet",
        other => other,
    }
}

fn on_off(on: bool) -> &'static str {
    if on {
        "on"
    } else {
        "off"
    }
}

fn describe_phase(grow: Option<&Grow>) -> String {
    let Some(grow) = grow else {
        return String::new();
    };
    if grow.mode == "manual" {
        return "manual".into();
    }
    [
        grow.preset_name.clone(),
        Some(grow.stage.clone().unwrap_or_else(|| grow.mode.clone())),
        grow.day.map(|day| format!("day {day}")),
    ]
    .into_iter()
    .flatten()
    .collect::<Vec<_>>()
    .join(" · ")
}

fn describe(snapshot: &Snapshot) -> StatusText {
    let Some(status) = snapshot
        .status
        .as_ref()
        .filter(|_| snapshot.connected.as_deref() == Some("online"))
    else {
        return StatusText {
            readings: "Monotub offline".into(),
            phase: String::new(),
            activity: "No data from the box".into(),
        };
    };
    let humidity = status
        .humidity_percent
        .map_or("--".into(), |value| format!("{value:.1}%"));
    let temperature = status
        .temperature_c
        .map_or("--".into(), |value| format!("{value:.1} °C"));
    let band = status.current_band.as_deref().map_or("--", band_label);
    let activity = match snapshot.alerts.first() {
        Some(alert) => format!("⚠ {alert}"),
        None => format!(
            "{band} · fan {} · mist {}",
            on_off(status.fan),
            on_off(status.mist)
        ),
    };
    StatusText {
        readings: format!("RH {humidity} · {temperature}"),
        phase: describe_phase(snapshot.grow.as_ref()),
        activity,
    }
}

async fn fetch(client: &reqwest::Client) -> reqwest::Result<Snapshot> {
    client
        .get(format!("{PANEL_URL}/state"))
        .send()
        .await?
        .error_for_status()?
        .json()
        .await
}

pub fn spawn_polling(rows: StatusRows, tray: TrayIcon<Wry>) {
    tauri::async_runtime::spawn(async move {
        let client = reqwest::Client::builder()
            .timeout(Duration::from_secs(5))
            .build()
            .expect("tls backend available");
        loop {
            let text = match fetch(&client).await {
                Ok(snapshot) => describe(&snapshot),
                Err(_) => StatusText {
                    readings: "Panel unreachable".into(),
                    phase: String::new(),
                    activity: "Check the tailnet".into(),
                },
            };
            let _ = rows.readings.set_text(&text.readings);
            let _ = rows.phase.set_text(&text.phase);
            let _ = rows.activity.set_text(&text.activity);
            let tooltip = [&text.readings, &text.phase, &text.activity]
                .into_iter()
                .filter(|line| !line.is_empty())
                .map(String::as_str)
                .collect::<Vec<_>>()
                .join("\n");
            let _ = tray.set_tooltip(Some(tooltip));
            tokio::time::sleep(POLL_INTERVAL).await;
        }
    });
}
