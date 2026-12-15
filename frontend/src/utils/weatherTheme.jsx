import { Thermometer, ThermometerSnowflake, ThermometerSun } from "lucide-react";

export function getWeatherTheme(temperature) {
    if (temperature === null || temperature === "" || temperature === undefined) {
        return { bg: "from-slate-400/30 to-slate-600/30", icon: Thermometer, textColor: "text-gray-900", bgAdd: "from-gray-600/30 to-sky-700/30", bgGraph: "from-gray-600/30 to-sky-700/30" };
    }
    if (temperature >= 30) {
        return { bg: "from-amber-500/30 to-orange-600/30", icon: ThermometerSun, textColor: "text-gray-100", bgAdd: "from-gray-600/30 to-sky-700/30", bgGraph: "from-gray-600/30 to-sky-700/30" };
    }
    if (temperature >= 20) {
        return { bg: "from-gray-600/30 to-amber-500/30", icon: ThermometerSun, textColor: "text-gray-100", bgAdd: "from-gray-100/50 to-amber-400/50", bgGraph: "from-gray-100/30 to-amber-400/40" };
    }
    if (temperature >= 10) {
        return { bg: "from-gray-600/30 to-sky-700/30", icon: Thermometer, textColor: "text-gray-100", bgAdd: "from-gray-100/50 to-sky-300/50", bgGraph: "from-gray-100/30 to-sky-300/40" };
    }
    return { bg: "from-cyan-500/30 to-blue-600/30", icon: ThermometerSnowflake, textColor: "text-gray-100", bgAdd: "from-gray-600/30 to-sky-700/30", bgGraph: "from-gray-600/30 to-sky-700/30" };
}