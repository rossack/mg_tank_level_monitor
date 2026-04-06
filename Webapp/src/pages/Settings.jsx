import { useEffect, useState, useContext } from "preact/hooks";
import { fetchSettings, saveSettings, fetchWifiScan } from "../lib/api.js";
import { WifiContext } from "../lib/WifiContext.jsx";
import "./Settings.css";

const DEFAULTS = {
  wifiSsid: "",
  wifiPassword: "",
  logIntervalSeconds: 5,
  mqttEnabled: false,
  mqttBroker: "",
  mqttPort: 1883,
  publishIntervalSeconds: 0,
  stateTopic: "tele/Water_Tank/STATE",
  sensorTopic: "tele/Water_Tank/SENSOR",
  configTopic: "cmd/Water_Tank/CONFIG",
  mqttUser: "",
  mqttPassword: "",
};

export function Settings() {
  const [values, setValues] = useState(DEFAULTS);
  const [status, setStatus] = useState(null);
  const [busy, setBusy] = useState(false);
  const [showWifiPassword, setShowWifiPassword] = useState(false);
  const [showMqttPassword, setShowMqttPassword] = useState(false);
  const wifiContext = useContext(WifiContext);

  useEffect(() => {
    fetchSettings()
      .then((data) => setValues({ ...DEFAULTS, ...data }))
      .catch(() => {
        /* backend might not exist yet */
      });
  }, []);

  const update =
    (field, parse = (value) => value) =>
    (event) => {
      const value =
        event.target.type === "checkbox"
          ? event.target.checked
          : parse(event.target.value);
      const next = { ...values, [field]: value };
      setValues(next);
    };

  const save = async (event) => {
    event.preventDefault();
    setBusy(true);
    setStatus(null);
    try {
      await saveSettings(values);
      setStatus({ kind: "success", message: "Settings saved." });
    } catch (err) {
      setStatus({ kind: "error", message: err.message });
    } finally {
      setBusy(false);
    }
  };

  const handleScanWifi = async () => {
    if (!wifiContext) return;

    wifiContext.setScanning(true);
    wifiContext.setScanError(null);

    try {
      const result = await fetchWifiScan();
      wifiContext.setScans(result.scans);
      wifiContext.setLastScanTime(new Date());
      if (result.error) {
        wifiContext.setScanError(result.error);
      }
    } catch (err) {
      wifiContext.setScanError(err.message);
      wifiContext.setScans([]);
    } finally {
      wifiContext.setScanning(false);
    }
  };

  return (
    <section class="settings">
      <h1>Settings</h1>
      <form class="settings__form" onSubmit={save}>
        <fieldset disabled={busy} class="settings__fieldset">
          <legend>Wi‑Fi</legend>
          <label>
            SSID
            <input
              value={values.wifiSsid}
              onInput={update("wifiSsid")}
              placeholder="MyNetwork"
              required
            />
          </label>
          <label class="settings__passwordField">
            Password
            <div class="settings__passwordRow">
              <input
                type={showWifiPassword ? "text" : "password"}
                value={values.wifiPassword}
                onInput={update("wifiPassword")}
                placeholder="●●●●●●●●"
              />
              <button
                type="button"
                class="settings__passwordToggle"
                onClick={() => setShowWifiPassword((prev) => !prev)}
                aria-label={
                  showWifiPassword ? "Hide password" : "Show password"
                }
              >
                {showWifiPassword ? "🙈" : "👁️"}
              </button>
            </div>
          </label>
          <div class="settings__scanButton">
            <button
              type="button"
              class="button primary"
              onClick={handleScanWifi}
              disabled={wifiContext?.scanning}
            >
              {wifiContext?.scanning ? "Scanning…" : "Scan Wi-Fi"}
            </button>
          </div>

          {wifiContext?.scans && wifiContext.scans.length > 0 && (
            <div class="settings__wifiScans">
              <h3>Available Networks</h3>
              {wifiContext.lastScanTime && (
                <p class="settings__scanTime">
                  Last scan: {wifiContext.lastScanTime.toLocaleTimeString()}
                </p>
              )}
              <table id="scanTable">
                <thead>
                  <tr>
                    <th>SSID</th>
                    <th>dBm</th>
                    <th>Chan</th>
                  </tr>
                </thead>
                <tbody>
                  {wifiContext.scans.map((scan, idx) => (
                    <tr key={idx}>
                      <td>{scan.SSID}</td>
                      <td>{scan.RSSI}</td>
                      <td>{scan.chan}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          )}
          {wifiContext?.scanError && (
            <div class="settings__scanError">
              Error scanning: {wifiContext.scanError}
            </div>
          )}
        </fieldset>

        <fieldset disabled={busy} class="settings__fieldset">
          <legend>Logging</legend>
          <label>
            Log interval (seconds)
            <input
              type="number"
              min="1"
              value={values.logIntervalSeconds}
              //onInput={update("logIntervalSeconds")}
              onInput={update("logIntervalSeconds", Number)}
            />
          </label>
        </fieldset>

        <fieldset
          disabled={busy || !values.mqttEnabled}
          class="settings__fieldset"
        >
          <legend>
            <label class="settings__checkbox">
              <input
                type="checkbox"
                checked={values.mqttEnabled}
                onInput={update("mqttEnabled")}
              />
              Enable MQTT
            </label>
          </legend>
          <label>
            Broker host
            <input
              value={values.mqttBroker}
              onInput={update("mqttBroker")}
              placeholder="broker.example.com"
            />
          </label>
          <label>
            Port
            <input
              type="number"
              min="1"
              value={values.mqttPort}
              onInput={update("mqttPort", Number)}
            />
          </label>
          <label>
            Publish interval (seconds)
            <input
              type="number"
              min="0"
              value={values.publishIntervalSeconds}
              onInput={update("publishIntervalSeconds", Number)}
            />
          </label>
          <label>
            State topic
            <input
              value={values.stateTopic}
              onInput={update("stateTopic")}
              placeholder="tele/Water_Tank/STATE"
            />
          </label>
          <label>
            Sensor topic
            <input
              value={values.sensorTopic}
              onInput={update("sensorTopic")}
              placeholder="tele/Water_Tank/SENSOR"
            />
          </label>
          <label>
            Config topic
            <input
              value={values.configTopic}
              onInput={update("configTopic")}
              placeholder="cmd/Water_Tank/CONFIG"
            />
          </label>
          <label>
            Username
            <input value={values.mqttUser} onInput={update("mqttUser")} />
          </label>
          <label class="settings__passwordField">
            Password
            <div class="settings__passwordRow">
              <input
                type={showMqttPassword ? "text" : "password"}
                value={values.mqttPassword}
                onInput={update("mqttPassword")}
                placeholder="●●●●●●●●"
              />
              <button
                type="button"
                class="settings__passwordToggle"
                onClick={() => setShowMqttPassword((prev) => !prev)}
                aria-label={
                  showMqttPassword ? "Hide password" : "Show password"
                }
              >
                {showMqttPassword ? "🙈" : "👁️"}
              </button>
            </div>
          </label>
        </fieldset>

        <div class="settings__actions">
          <button type="submit" class="button primary" disabled={busy}>
            {busy ? "Saving…" : "Save settings"}
          </button>
          {status ? (
            <span class={`settings__status settings__status--${status.kind}`}>
              {status.message}
            </span>
          ) : null}
        </div>
      </form>
    </section>
  );
}
