import { useHomeState } from "../../contexts/HomeStateContext.jsx";
import { Link } from "react-router-dom";
import { ArrowRight } from "lucide-react";

export default function StateWidget() {
    const { state, weatherTheme } = useHomeState();

    const isLightOn = state.light.state === "ON";
    const isLocked = state.lock.state === "LOCKED";

    return (
        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-4 lg:gap-6 xl:gap-26 xl:p-6 bg-gradient-to-br">
            {/* Pogoda */}
                <div className={`rounded-2xl border border-gray-500 bg-gradient-to-br ${weatherTheme.bg} p-5 shadow-sm backdrop-blur-sm xl:scale-120`}>
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-xl font-semibold uppercase tracking-wider text-white">
                        Pogoda
                    </h3>
                    <span className="text-xs font-mono text-gray-400">
                        {state.weather.last_update_time}
                    </span>
                </div>

                <div className="flex items-baseline justify-between gap-4">
                    <div>
                        <p className="text-xm font-semibold text-gray-300">Temperatura</p>
                        <p className="font-mono text-2xl font-bold text-gray-600 tabular-nums bg-gradient-to-r from-rose-500 to-red-800 bg-clip-text text-transparent">
                            {state.weather.temperature !== null
                                ? `${state.weather.temperature}°C`
                                : "—"}
                        </p>
                    </div>
                    <div className="text-right">
                        <p className="text-xm font-semibold text-gray-300">Wilgotność</p>
                        <p className="font-mono text-2xl font-bold text-blue-600 tabular-nums bg-gradient-to-r from-sky-400 to-blue-400 bg-clip-text text-transparent">
                            {state.weather.humidity !== null
                                ? `${state.weather.humidity}%`
                                : "—"}
                        </p>
                    </div>
                </div>
                <div className="mt-4 pt-3 border-t border-white/15 flex justify-end">
                    <Link
                        to="/weather"
                        className="inline-flex items-center gap-1.5 text-xs font-semibold text-white/90 hover:text-white transition-colors group">
                        Przejdź do szczegółów
                        <ArrowRight size={14} className="group-hover:translate-x-1 transition-transform" />
                    </Link>
                </div>
            </div>

            {/* LED */}
                <div className={`rounded-2xl border border-gray-500 bg-gradient-to-br ${weatherTheme.bg} p-5 shadow-sm backdrop-blur-sm xl:scale-120`}>
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-xl font-bold uppercase tracking-wider text-white">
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
                        <p className="text-xm font-semibold text-gray-300">Tryb</p>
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
                <div className={`sm:max-lg:col-span-2 rounded-2xl border border-gray-500 bg-gradient-to-br ${weatherTheme.bg} p-5 shadow-sm backdrop-blur-sm xl:scale-120`}>
                <div className="mb-4 flex items-center justify-between">
                    <h3 className="text-xl font-bold uppercase tracking-wider text-white">
                        Zamek
                    </h3>
                    <span className="text-xs font-mono text-gray-400">
                        {state.lock.last_update_time}
                    </span>
                </div>

                <div className="flex items-center justify-between">
                    <p className="text-xm font-semibold text-gray-300">Stan</p>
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