import { useHomeState } from "../../contexts/HomeStateContext.jsx";

export default function StateWidget() {
    const { state } = useHomeState();

    const isLightOn = state.light.state === "ON";
    const isLocked = state.lock.state === "LOCKED";

    return (
        <div className="grid grid-cols-1 gap-4 p-6 md:grid-cols-3">
            {/* Pogoda */}
            <div className="rounded-2xl border border-gray-200 bg-white/40 p-5 shadow-sm backdrop-blur-sm">
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-sm font-semibold uppercase tracking-wider text-gray-500">
                        Pogoda
                    </h3>
                    <span className="text-xs font-mono text-gray-400">
                        {state.weather.last_update_time}
                    </span>
                </div>

                <div className="flex items-baseline justify-between gap-4">
                    <div>
                        <p className="text-xs text-gray-500">Temperatura</p>
                        <p className="font-mono text-2xl font-bold text-gray-800 tabular-nums">
                            {state.weather.temperature !== null
                                ? `${state.weather.temperature}°C`
                                : "—"}
                        </p>
                    </div>
                    <div className="text-right">
                        <p className="text-xs text-gray-500">Wilgotność</p>
                        <p className="font-mono text-2xl font-bold text-blue-600 tabular-nums">
                            {state.weather.humidity !== null
                                ? `${state.weather.humidity}%`
                                : "—"}
                        </p>
                    </div>
                </div>
            </div>

            {/* LED */}
            <div className="rounded-2xl border border-gray-200 bg-white/40 p-5 shadow-sm backdrop-blur-sm">
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-sm font-semibold uppercase tracking-wider text-gray-500">
                        LED
                    </h3>
                    <span
                        className={`rounded-full px-2.5 py-0.5 text-xs font-semibold ${
                            isLightOn
                                ? "bg-emerald-100 text-emerald-700"
                                : "bg-gray-200 text-gray-600"
                        }`}
                    >
                        {state.light.state}
                    </span>
                </div>

                <div className="flex items-center justify-between">
                    <div>
                        <p className="text-xs text-gray-500">Tryb</p>
                        <p className="font-mono text-base font-semibold capitalize text-gray-800">
                            {state.light.type}
                        </p>
                        <p className="mt-1 font-mono text-xs text-gray-500 tabular-nums">
                            rgb({state.light.R}, {state.light.G}, {state.light.B})
                        </p>
                    </div>

                    <div
                        className="h-11 w-11 shrink-0 rounded-xl border border-black/10 shadow-inner transition-colors"
                        style={{
                            backgroundColor: `rgb(${state.light.R}, ${state.light.G}, ${state.light.B})`,
                        }}
                    />
                </div>
            </div>

            {/* Zamek */}
            <div className="rounded-2xl border border-gray-200 bg-white/40 p-5 shadow-sm backdrop-blur-sm">
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-sm font-semibold uppercase tracking-wider text-gray-500">
                        Zamek
                    </h3>
                    <span className="text-xs font-mono text-gray-400">
                        {state.lock.last_update_time}
                    </span>
                </div>

                <div className="flex items-center justify-between">
                    <p className="text-xs text-gray-500">Stan</p>
                    <span
                        className={`rounded-full px-3 py-1 text-xs font-semibold ${
                            isLocked
                                ? "bg-emerald-100 text-emerald-700"
                                : state.lock.state === "UNKNOWN"
                                    ? "bg-gray-200 text-gray-600"
                                    : "bg-amber-100 text-amber-700"
                        }`}
                    >
                        {state.lock.state}
                    </span>
                </div>
            </div>
        </div>
    );
}