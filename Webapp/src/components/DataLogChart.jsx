import { h } from "preact";
import { useMemo } from "preact/hooks";
import "./DataLogChart.css";
import { Line } from "react-chartjs-2";
import {
  Chart as ChartJS,
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend,
} from "chart.js";

ChartJS.register(
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend,
);

export function DataLogChart({ data }) {
  const { values, timestamp, dataInterval } = data;
  const totalItems = values.length;
  const chartData = {
    // Generate labels array by subtracting (i) intervals from the end timestamp for each value
    labels: values.map((_, i) => {
      const offset = (totalItems - 1 - i) * dataInterval * 1000; // Convert seconds to milliseconds
      const pointTime = new Date(timestamp - offset);

      // Return a readable string (e.g., "14:05:01")
      return pointTime.toLocaleTimeString([], {
        hour12: false,
        hour: "2-digit",
        minute: "2-digit",
        second: "2-digit",
      });
    }),
    datasets: [
      {
        label: "Readings",
        data: values,
        borderColor: "#3b82f6",
        tension: 0.2,
      },
    ],
  };

  return <Line data={chartData} options={{ responsive: true }} />;
}
