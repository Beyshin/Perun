import {useEffect, useRef, useState} from "react";
import {useWebSocket} from "../../contexts/WSContext.jsx";
import { useHomeState } from "../../contexts/HomeStateContext.jsx";


export default function LightWidget({rgb, setRGB, typeSetter, type}) {
    const [red, green, blue] = rgb;
    const localType = type;

    const { weatherTheme } = useHomeState();

    const options = ["rainbow", "solid", "pulse"];
    const {sendMessage} = useWebSocket();

    useEffect(() => {
        setRGB([red, green, blue]);
    }, [red, green, blue])

    const lastSentRef = useRef(0);
    const timeoutRef = useRef(null);
    const pendingPayloadRef = useRef(null);

    const flush = () => {
        timeoutRef.current = null;
        lastSentRef.current = Date.now();
        sendMessage({type: "LIGHT_CHANGE", payload: pendingPayloadRef.current});
    }

    const stateChange = (payload) => {
        console.log("stateChange");
        const delay = 10;
        pendingPayloadRef.current = payload;

        if(timeoutRef.current) {
            clearTimeout(timeoutRef.current);
            timeoutRef.current = null;
        }

        const elapsed = Date.now() - lastSentRef.current;
        if(elapsed >= delay) {
            flush();
        }else{
            timeoutRef.current = setTimeout(flush, delay - elapsed);
        }
    }

    return (
        <div className={`h-full w-full rounded-2xl border border-gray-500 bg-gradient-to-br ${weatherTheme.bg}  p-5 short:p-3 shadow-sm`}>
            <div className="mb-4 short:mb-2 flex items-center justify-between gap-3">
                <div className="flex items-center gap-3">
                    <div
                        className="h-9 w-9 shrink-0 rounded-lg border border-black/10 shadow-inner transition-colors"
                        style={{ backgroundColor: `rgb(${red}, ${green}, ${blue})` }}
                    />
                    <div>
                        <h3 className="text-lg sm:text-2xl short:text-base font-semibold text-gray-100">RGB Color</h3>
                        <p className="font-mono text-sm sm:text-2xl short:text-xs font-semibold text-gray-400">
                            rgb({red}, {green}, {blue})
                        </p>
                    </div>
                </div>
                <div>
                    <select
                        className="rounded bg-gray-100 py-0.5 text-center font-mono text-m font-medium text-gray-700"
                        value={localType}
                        onChange={(e) => {
                            const newType = e.target.value
                            typeSetter(newType)
                            stateChange({R: red, G: green, B: blue, type: newType});
                        }}>
                        {options.map((option) => (
                            <option key={option} value={option}>{option}</option>
                        ))}
                    </select>
                </div>
            </div>

            <div className="flex flex-col gap-3.5 short:gap-2">
                <div className="flex items-center gap-3">
                    <label htmlFor="red" className="w-4 text-2xl short:text-lg font-semibold text-red-500"> R </label>
                    <input type="range" id="red" name="red" min="0" max="255" step="1" value={red}
                           onChange={(e) => {
                                const newRed = Number(e.target.value)
                               setRGB([newRed, green, blue]);
                               stateChange({R: newRed, G: green, B: blue, type: localType});
                           }}
                           className="h-2 min-w-0 flex-1 cursor-pointer appearance-none rounded-lg bg-red-100 accent-red-500"
                    />
                    <span className="w-9 shrink-0 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {red}
                    </span>
                </div>

                <div className="flex items-center gap-3">
                    <label htmlFor="green" className="w-4 text-2xl short:text-lg font-semibold text-green-600">G </label>
                    <input type="range" id="green" name="green" min="0" max="255" step="1" value={green}
                        onChange={(e) => {
                            const newGreen = Number(e.target.value)
                            setRGB([red, newGreen, blue])
                            stateChange({R: red, G: newGreen, B: blue, type: localType});
                        }}
                        className="h-2 min-w-0 flex-1 cursor-pointer appearance-none rounded-lg bg-green-100 accent-green-600"
                    />
                    <span className="w-9 shrink-0 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {green}
                    </span>
                </div>

                <div className="flex items-center gap-3">
                    <label htmlFor="blue" className="w-4 text-2xl short:text-lg font-semibold text-blue-500"> B </label>
                    <input type="range" id="blue" name="blue" min="0" max="255" step="1" value={blue}
                        onChange={(e) => {
                            const newBlue = Number(e.target.value)
                            setRGB([red, green, newBlue])
                            stateChange({R: red, G: green, B: newBlue, type: localType});
                        }}
                        className="h-2 min-w-0 flex-1 cursor-pointer appearance-none rounded-lg bg-blue-100 accent-blue-500"
                    />
                    <span className="w-9 shrink-0 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {blue}
                    </span>
                </div>
            </div>
        </div>
)

}