import {useEffect, useRef} from "react";
import { useHomeState } from "../../contexts/HomeStateContext";

const LED_COUNT = 15;
const FRAME_MS = 20;
const RAINBOW_DELTA = Math.floor(255 / LED_COUNT);
const PULSE_BPM = 25;
const PULSE_MIN = 15;
const PULSE_MAX = 76;

const OFF_COLOR = "rgb(55, 55, 60)";

function rainbowColor(hue) {
    return `hsl(${(hue % 256) * 360 / 256}, 100%, 50%)`;
}

function pulseFactor(timeMs) {
    const phase = (timeMs / 60000) * PULSE_BPM * 2 * Math.PI;
    const brightness = PULSE_MIN + (PULSE_MAX - PULSE_MIN) * (Math.sin(phase) + 1) / 2;
    return brightness / PULSE_MAX;
}

function paintLed(el, color, intensity) {
    el.style.backgroundColor = color;
    el.style.opacity = String(0.25 + 0.75 * intensity);
    el.style.boxShadow = intensity > 0
        ? `0 0 ${4 + 10 * intensity}px ${1 + 3 * intensity}px ${color}`
        : "none";
}

export default function LedStripPreview({rgb, type, isOn}) {
    const ledRefs = useRef([]);
    const [red, green, blue] = rgb;
    const { weatherTheme } = useHomeState()

    useEffect(() => {
        const leds = ledRefs.current;

        if (!isOn) {
            leds.forEach((el) => el && paintLed(el, OFF_COLOR, 0));
            return;
        }

        const solid = `rgb(${red}, ${green}, ${blue})`;

        if (type !== "rainbow" && type !== "pulse") {
            leds.forEach((el) => el && paintLed(el, solid, 1));
            return;
        }

        let frameId;
        let lastFrame = 0;
        let rainbowOffset = 0;

        const tick = (now) => {
            if (now - lastFrame >= FRAME_MS) {
                lastFrame = now;
                if (type === "rainbow") {
                    leds.forEach((el, i) => el && paintLed(el, rainbowColor(rainbowOffset + i * RAINBOW_DELTA), 1));
                    rainbowOffset = (rainbowOffset + 1) % 256;
                } else {
                    const factor = pulseFactor(now);
                    leds.forEach((el) => el && paintLed(el, solid, factor));
                }
            }
            frameId = requestAnimationFrame(tick);
        };
        frameId = requestAnimationFrame(tick);

        return () => cancelAnimationFrame(frameId);
    }, [red, green, blue, type, isOn]);

    return (
        <div className={`h-full w-full overflow-hidden rounded-2xl border border-gray-500 bg-gradient-to-br ${weatherTheme.bg}  p-4 lg:p-5 short:p-3 shadow-sm`}>
            <h3 className="mb-4 short:hidden text-lg sm:text-2xl font-semibold text-gray-100">Podgląd paska LED</h3>
            <div className="flex items-center">
                {/* Kontroler */}
                <div className="relative flex h-16 w-24 lg:h-32 lg:w-40 roomy:h-50 roomy:w-50 short:h-12 short:w-20 shrink-0 flex-col items-center justify-center rounded-lg border border-gray-700 bg-gray-800 shadow-md">
                    <span className="font-mono text-lg lg:text-3xl roomy:text-[40px] short:text-base font-bold text-gray-300">ESP32</span>
                    <span className="font-mono text-xs lg:text-base roomy:text-[20px] short:text-xs text-gray-500">{isOn ? type : "off"}</span>
                    <span
                        className={`absolute right-1.5 top-1.5 h-2.5 w-2.5 lg:h-4 lg:w-4 roomy:h-5 roomy:w-5 short:h-2 short:w-2 rounded-full ${isOn ? "bg-green-400 shadow-[0_0_4px_1px] shadow-green-400" : "bg-red-500"}`}
                    />
                </div>

                {/* Przewód */}
                <div className="h-1 w-3 lg:w-6 short:w-3 shrink-0 bg-gray-600" />

                {/* Pasek */}
                <div className="flex min-w-0 flex-1 roomy:flex-none items-center justify-center gap-0.5 sm:gap-2 lg:gap-4 short:gap-0.5 short:sm:gap-1 rounded-md border border-gray-300 bg-gray-900 p-2 sm:p-4 lg:p-6 short:p-2">
                    {Array.from({length: LED_COUNT}, (_, i) => (
                        <div
                            key={i}
                            ref={(el) => { ledRefs.current[i] = el; }}
                            className="min-w-0 flex-1 max-w-7 roomy:flex-none roomy:w-7 aspect-square rounded-sm"
                            style={{backgroundColor: OFF_COLOR}}
                        />
                    ))}
                </div>
            </div>
        </div>
    );
}
