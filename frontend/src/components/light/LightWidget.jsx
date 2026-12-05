import {useEffect, useRef, useState} from "react";
import {useWebSocket} from "../../contexts/WSContext.jsx";


export default function LightWidget({rgb, setRGB, typeSetter, type}) {
    const [red, green, blue] = rgb;
    const localType = type;

    const options = ["rainbow", "solid", "pulse"];
    const {sendMessage} = useWebSocket();

    useEffect(() => {
        setRGB([red, green, blue]);
    }, [red, green, blue])

    const lastSentRef = useRef(0);
    const timeoutRef = useRef(null);

    const stateChange = () => {
        console.log("stateChange");
        const delay = 80;
        const now = Date.now();

        if(timeoutRef.current) {
            clearTimeout(timeoutRef.current);
        }

        if(now - lastSentRef.current >= delay) {
            lastSentRef.current = now;
            sendMessage({type: "LIGHT_CHANGE", payload: {R: red, G: green, B: blue, type: localType}});
        }else{
            timeoutRef.current = setTimeout(stateChange, delay - (now - lastSentRef.current));
        }
    }

    return (
        <div className="mt-4 w-80 rounded-2xl border border-gray-200 bg-white/30 p-5 shadow-sm">
            <div className="mb-4 flex items-center justify-between">
                <div className="flex items-center gap-3">
                    <div
                        className="h-9 w-9 rounded-lg border border-black/10 shadow-inner transition-colors"
                        style={{ backgroundColor: `rgb(${red}, ${green}, ${blue})` }}
                    />
                    <div>
                        <h3 className="text-sm font-semibold text-gray-800">RGB Color</h3>
                        <p className="font-mono text-xs text-gray-500">
                            rgb({red}, {green}, {blue})
                        </p>
                    </div>
                </div>
                <div>
                    <select
                        className="rounded bg-gray-100 py-0.5 text-center font-mono text-m font-medium text-gray-700"
                        value={localType}
                        onChange={(e) => {
                            typeSetter(e.target.value)
                            stateChange();
                        }}>
                        {options.map((option) => (
                            <option key={option} value={option}>{option}</option>
                        ))}
                    </select>
                </div>
            </div>

            <div className="flex flex-col gap-3.5">
                <div className="flex items-center gap-3">
                    <label htmlFor="red" className="w-4 text-xs font-bold text-red-500"> R </label>
                    <input type="range" id="red" name="red" min="0" max="255" step="1" value={red}
                           onChange={(e) => {
                               setRGB([Number(e.target.value), green, blue]);
                               stateChange();
                           }}
                           className="h-2 flex-1 cursor-pointer appearance-none rounded-lg bg-red-100 accent-red-500"
                    />
                    <span className="w-9 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {red}
                    </span>
                </div>

                <div className="flex items-center gap-3">
                    <label htmlFor="green" className="w-4 text-xs font-bold text-green-600">G </label>
                    <input type="range" id="green" name="green" min="0" max="255" step="1" value={green}
                        onChange={(e) => {
                            setRGB([red, Number(e.target.value), blue])
                            stateChange();
                        }}
                        className="h-2 flex-1 cursor-pointer appearance-none rounded-lg bg-green-100 accent-green-600"
                    />
                    <span className="w-9 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {green}
                    </span>
                </div>

                <div className="flex items-center gap-3">
                    <label htmlFor="blue" className="w-4 text-xs font-bold text-blue-500"> B </label>
                    <input type="range" id="blue" name="blue" min="0" max="255" step="1" value={blue}
                        onChange={(e) => {
                            setRGB([red, green, Number(e.target.value)])
                            stateChange();
                        }}
                        className="h-2 flex-1 cursor-pointer appearance-none rounded-lg bg-blue-100 accent-blue-500"
                    />
                    <span className="w-9 rounded bg-gray-100 py-0.5 text-center font-mono text-xs font-medium text-gray-700 tabular-nums">
                        {blue}
                    </span>
                </div>
            </div>
        </div>
)

}