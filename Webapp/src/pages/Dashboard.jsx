import { useEffect, useMemo, useState } from "preact/hooks";
import { LevelGauge } from "../components/LevelGauge.jsx";
//import { HistoryChart } from "../components/HistoryChart.jsx";
import { DataLogChart } from "../components/DataLogChart.jsx";
import { fetchWaterLevel, fetchDataLog } from "../lib/api.js";
import "./Dashboard.css";

const MAX_HISTORY = 60;

export function Dashboard() {
  const [level, setLevel] = useState(0);
  const [datalog, setDatalog] = useState(null);
  const [history, setHistory] = useState([]);
  const [error, setError] = useState(null);
  const [lastUpdate, setLastUpdate] = useState(null);
  const [startTime, setStartTime] = useState(null);
  const [totalElapsed, setTotalElapsed] = useState(0);
  const [interval, setInterval] = useState(1);

  const status = useMemo(() => {
    if (error) return { text: `Error: ${error.message}`, kind: "error" };
    if (lastUpdate)
      return {
        text: `Last updated ${lastUpdate.toLocaleTimeString()}`,
        kind: "ok",
      };
    return { text: "Waiting for data…", kind: "pending" };
  }, [error, lastUpdate]);

  useEffect(() => {
    let mounted = true;
    let id;

    async function tick() {
      try {
        const { level: newLevel, timestamp: deltaMs } = await fetchWaterLevel();
        if (!mounted) return;
        let actualTime;
        if (startTime === null) {
          const now = new Date();
          setStartTime(now);
          setTotalElapsed(deltaMs);
          actualTime = new Date(/*now.getTime() +*/ deltaMs);
        } else {
          setTotalElapsed((prev) => {
            const newTotal = prev + deltaMs;
            actualTime = new Date(deltaMs /*startTime.getTime() + newTotal*/);
            return newTotal;
          });
        }
        setLevel(newLevel);
        setLastUpdate(actualTime);
        setError(null);
        /*
        setHistory((prev) => {
          const next = [...prev, { level: newLevel, timestamp: actualTime }];
          if (next.length > MAX_HISTORY)
            next.splice(0, next.length - MAX_HISTORY);
          return next;
        }); */
      } catch (err) {
        if (!mounted) return;
        setError(err);
      }

      try {
        const result = await fetchDataLog();
        if (!mounted) return;
        setDatalog(result);
        // console.log("Data log:", result);
      } catch (err) {
        if (!mounted) return;
        setError(err);
      }
    }

    tick();
    id = window.setInterval(tick, interval * 1000);

    return () => {
      mounted = false;
      if (id) window.clearInterval(id);
    };
  }, [interval]);

  return (
    <section class="dashboard">
      <header class="dashboard__header">
        <h1>Tank Level</h1>
        <div class={`dashboard__status dashboard__status--${status.kind}`}>
          {status.text}
        </div>
      </header>

      <div class="dashboard__grid">
        <div class="dashboard__panel">
          <h2>Current level</h2>
          <LevelGauge level={level} />
        </div>
        <div class="dashboard__panel">
          <h2>History</h2>
          {datalog && <DataLogChart data={datalog} />}
        </div>
      </div>
      <div class="dashboard__interval">
        <label>
          Refresh interval (Sec):
          <input
            type="number"
            value={interval}
            onChange={(e) => setInterval(Math.max(1, Number(e.target.value)))}
            min="1"
          />
        </label>
      </div>
    </section>
  );
}
