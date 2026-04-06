import { useEffect, useState } from "preact/hooks";
import {
  uploadFirmware,
  factoryReset,
  rebootSystem,
  fetchSystemStatus,
} from "../lib/api.js";
import "./System.css";

export function System() {
  const [file, setFile] = useState(null);
  const [progress, setProgress] = useState(0);
  const [status, setStatus] = useState(null);
  const [uploading, setUploading] = useState(false);
  const [resetting, setResetting] = useState(false);
  const [activeTab, setActiveTab] = useState("status");
  const [systemStatus, setSystemStatus] = useState(null);
  const [statusLoading, setStatusLoading] = useState(false);
  const [statusRefreshTrigger, setStatusRefreshTrigger] = useState(0);

  const onFile = (event) => {
    const next = event.target.files?.[0] ?? null;
    setFile(next);
    setStatus(null);
    setProgress(0);
  };

  const onSubmit = async (event) => {
    event.preventDefault();
    if (!file) return;
    setUploading(true);
    setStatus(null);
    try {
      await uploadFirmware(file, (fraction) => {
        setProgress(Math.round(fraction * 100));
      });
      setStatus({
        kind: "success",
        message: "Firmware upload complete. Device may reboot automatically.",
      });
    } catch (err) {
      setStatus({ kind: "error", message: err.message });
    } finally {
      setUploading(false);
    }
  };

  const onFactoryReset = async () => {
    if (
      !window.confirm(
        "Factory reset will erase all settings. Do you want to proceed?",
      )
    ) {
      return;
    }

    setResetting(true);
    setStatus(null);
    try {
      const textResponse = await factoryReset();
      setStatus({
        kind: "success",
        message: textResponse,
      });
    } catch (err) {
      setStatus({ kind: "error", message: err.message });
    } finally {
      setResetting(false);
    }
  };

  useEffect(() => {
    if (activeTab !== "status") return;
    let cancelled = false;

    async function loadStatus() {
      setStatusLoading(true);
      try {
        const data = await fetchSystemStatus();
        if (!cancelled) {
          setSystemStatus(data);
        }
      } catch (err) {
        if (!cancelled) {
          setSystemStatus({ error: err.message });
        }
      } finally {
        if (!cancelled) setStatusLoading(false);
      }
    }

    loadStatus();

    return () => {
      cancelled = true;
    };
  }, [activeTab, statusRefreshTrigger]);

  return (
    <section class="system">
      <h1>System</h1>
      <div class="system__tabs">
        <button
          type="button"
          class={activeTab === "firmware" ? "active" : ""}
          onClick={() => setActiveTab("firmware")}
        >
          Firmware Update
        </button>
        <button
          type="button"
          class={activeTab === "reboot" ? "active" : ""}
          onClick={() => setActiveTab("reboot")}
        >
          Reboot/Reset
        </button>
        <button
          type="button"
          class={activeTab === "status" ? "active" : ""}
          onClick={() => {
            setActiveTab("status");
            setStatusRefreshTrigger((prev) => prev + 1);
          }}
        >
          Status
        </button>
      </div>

      {activeTab === "firmware" && (
        <form class="firmware__form" onSubmit={onSubmit}>
          <label class="firmware__label">
            Select firmware file
            <input type="file" accept=".bin,.hex" onInput={onFile} />
          </label>
          <div class="firmware__actions">
            <button
              type="submit"
              class="button primary"
              disabled={!file || uploading || resetting}
            >
              {uploading ? "Uploading…" : "Upload firmware"}
            </button>
            {progress > 0 ? (
              <span class="firmware__progress">{progress}%</span>
            ) : null}
          </div>

          {status ? (
            <div class={`firmware__status firmware__status--${status.kind}`}>
              {status.message}
            </div>
          ) : null}
        </form>
      )}

      {activeTab === "reboot" && (
        <div class="system__reboot">
          <div class="system__actions">
            <button
              type="button"
              class="button primary"
              disabled={uploading || resetting}
              onClick={async () => {
                if (!window.confirm("Reboot device now?")) return;
                setStatus(null);
                try {
                  const textResponse = await rebootSystem();
                  setStatus({
                    kind: "success",
                    message: textResponse,
                  });
                } catch (err) {
                  setStatus({ kind: "error", message: err.message });
                }
              }}
            >
              Reboot
            </button>
            <button
              type="button"
              class="button secondary button--danger"
              disabled={uploading || resetting}
              onClick={onFactoryReset}
            >
              {resetting ? "Resetting…" : "Factory Reset"}
            </button>
          </div>

          {status ? (
            <div class={`firmware__status firmware__status--${status.kind}`}>
              {status.message}
            </div>
          ) : null}
        </div>
      )}

      {activeTab === "status" && (
        <div class="system__status">
          {statusLoading ? (
            <p>Loading system status…</p>
          ) : systemStatus ? (
            <pre>{JSON.stringify(systemStatus, null, 2)}</pre>
          ) : (
            <p>No system status available.</p>
          )}
        </div>
      )}
    </section>
  );
}
