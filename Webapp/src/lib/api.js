export async function fetchWaterLevel() {
  const res = await fetch("/api/level/get", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(`Failed to load level: ${res.status} ${res.statusText}`);
  }
  const data = await res.json();
  // Expecting { ADC: number, timestamp?: number }
  return {
    level: typeof data.ADC === "number" ? data.ADC : 0,
    timestamp: data.timestamp || 0,
  };
}

export async function fetchWifiScan() {
  const res = await fetch("/api/wifi_scan/get", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(
      `Failed to load wifi scan: ${res.status} ${res.statusText}`,
    );
  }

  const data = await res.json();
  // Expecting { scans:[{ SSID: string, RSSI: number, chan: number }], error?: string }
  const scans = Array.isArray(data.scans) ? data.scans : [];
  const error = typeof data.error === "string" ? data.error : null;

  return {
    scans,
    error,
  };
}
export async function fetchDataLog() {
  const res = await fetch("/api/datalog/get", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(`Failed to load datalog: ${res.status} ${res.statusText}`);
  }
  const data = await res.json();
  // Expecting {"DataIntSec":uint, "TimestampSec":ulong, "Values":[uints,...]}
  return {
    dataInterval: data.DataIntSec || 0,
    timestamp: data.timestamp || 0,
    values: Array.isArray(data.values) ? data.values : [],
  };
}

export async function fetchSettings() {
  const res = await fetch("/api/settings/get", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(`Failed to load settings: ${res.status} ${res.statusText}`);
  }
  return res.json();
}

export async function saveSettings(settings) {
  const res = await fetch("/api/settings/set", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(settings),
  });
  if (!res.ok) {
    throw new Error(`Failed to save settings: ${res.status} ${res.statusText}`);
  }
  return res.json();
}

export async function factoryReset() {
  const res = await fetch("/api/system/factory-reset", {
    method: "GET",
  });
  if (!res.ok) {
    throw new Error(`Factory reset failed: ${res.status} ${res.statusText}`);
  }
  return res.text();
}

export async function rebootSystem() {
  const res = await fetch("/api/system/reboot", {
    method: "GET",
  });
  if (!res.ok) {
    throw new Error(`Reboot failed: ${res.status} ${res.statusText}`);
  }
  return res.text();
}

export async function fetchSystemStatus() {
  const res = await fetch("/api/status/get", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(
      `Failed to load system status: ${res.status} ${res.statusText}`,
    );
  }
  return res.json();
}

export function uploadFirmware(file, onProgress) {
  return new Promise(async (resolve, reject) => {
    const CHUNK_SIZE = 2048;
    let offset = 0;
    const total = file.size;

    try {
      while (offset < total) {
        const chunk = file.slice(offset, offset + CHUNK_SIZE);
        const res = await fetch(
          `/api/firmware/upload?offset=${offset}&total=${total}&name=${encodeURIComponent(file.name)}`,
          {
            method: "POST",
            headers: { "Content-Type": "application/octet-stream" },
            body: chunk,
          },
        );
        if (!res.ok) {
          throw new Error(
            `Upload failed at offset ${offset}: ${res.status} ${res.statusText}`,
          );
        }
        offset += CHUNK_SIZE;
        if (onProgress) {
          onProgress(offset / total);
        }
      }

      // Send empty chunk to indicate EOF
      const eofRes = await fetch(
        `/api/firmware/upload?offset=${offset}&total=${total}&name=${encodeURIComponent(file.name)}`,
        {
          method: "POST",
          body: new Blob([]),
        },
      );
      if (!eofRes.ok) {
        throw new Error(
          `EOF signal failed: ${eofRes.status} ${eofRes.statusText}`,
        );
      }

      resolve("Firmware upload complete");
    } catch (err) {
      reject(err);
    }
  });
}
