import { h } from "preact";
import { useMemo } from "preact/hooks";
import "./HistoryChart.css";

export function HistoryChart({ data = [], maxPoints = 60 }) {
  const points = useMemo(() => {
    const copy = [...data].slice(-maxPoints);
    if (copy.length === 0) return { copy: [] };
    const levels = copy.map((d) => d.level);
    const min = Math.min(...levels, 0);
    const max = Math.max(...levels, 4095);
    return { copy, min, max };
  }, [data, maxPoints]);

  const width = 600;
  const height = 220;
  const padding = 24;

  if (!points.copy || points.copy.length === 0) {
    return (
      <div class="history-chart__empty">No history yet. Waiting for data…</div>
    );
  }

  const xStep = (width - padding * 2) / (points.copy.length - 1);
  const range = points.max - points.min || 1;

  const svgPoints = points.copy
    .map((item, index) => {
      const x = padding + index * xStep;
      const pct = (item.level - points.min) / range;
      const y = height - padding - pct * (height - padding * 2);
      return `${x},${y}`;
    })
    .join(" ");

  const gridLines = [0, 1024, 2048, 3072, 4095];

  return (
    <div class="history-chart">
      <div class="history-chart__header">
        <span>History (last {points.copy.length} samples)</span>
        <span class="history-chart__minmax">
          {Math.round(points.min)} - {Math.round(points.max)}
        </span>
      </div>
      <svg
        viewBox={`0 0 ${width} ${height}`}
        class="history-chart__svg"
        aria-label="Water level history"
      >
        {gridLines.map((value) => {
          const pct = (value - points.min) / range;
          const y = height - padding - pct * (height - padding * 2);
          return (
            <line
              key={value}
              x1={padding}
              y1={y}
              x2={width - padding}
              y2={y}
              class="history-chart__grid"
            />
          );
        })}
        <polyline
          points={svgPoints}
          class="history-chart__line"
          fill="none"
          stroke="var(--accent)"
          stroke-width="2"
        />
      </svg>
      <div class="history-chart__legend">
        <span>
          Latest: {Math.round(points.copy[points.copy.length - 1].level)}
        </span>
      </div>
    </div>
  );
}
