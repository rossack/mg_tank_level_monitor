import { h } from "preact";
import { useEffect, useRef } from "preact/hooks";
import { JustGage } from "justgage";
import "./LevelGauge.css";

export function LevelGauge({ level = 0 }) {
  const gaugeRef = useRef(null);
  const containerRef = useRef(null);

  const clamped = Math.max(0, Math.min(100, (level / 4095) * 100));

  useEffect(() => {
    if (containerRef.current && !gaugeRef.current) {
      gaugeRef.current = new JustGage({
        id: containerRef.current.id,
        value: clamped,
        min: 0,
        max: 100,
        label: "% Full",
        gaugeWidthScale: 0.85,
        gaugeColor: "#e0e0e0",
        levelColors: ["#fc031c", "#bafc03", "#03fcfc"],
        startAnimationTime: 700,
        startAnimationType: ">",
        refreshAnimationTime: 700,
        refreshAnimationType: "bounce",
      });
    }

    return () => {
      if (gaugeRef.current) {
        // JustGage doesn't have a destroy method, but we can remove the element
        //if (containerRef.current) {
        //containerRef.current.innerHTML = "";
        //}
        gaugeRef.current.destroy();
        gaugeRef.current = null;
      }
    };
  }, []);

  useEffect(() => {
    if (gaugeRef.current) {
      gaugeRef.current.refresh(clamped);
    }
  }, [clamped]);

  return (
    <div
      class="gauge"
      aria-label={`Water level ${Math.round(clamped)} percent`}
    >
      <div
        id={`gauge-${Math.random().toString(36).substr(2, 9)}`}
        ref={containerRef}
        class="gauge__container"
      />
    </div>
  );
}
