import { useEffect, useState } from "react";
import { Thermometer, ThermometerSnowflake, ThermometerSun } from "lucide-react";
import {useHomeState} from "../../contexts/HomeStateContext.jsx";

export default function CurrentTemperature() {
    const [theme, setTheme] = useState({
        bg: "from-gray-400/80 to-gray-600/80",
        icon: Thermometer
    });

    const {state} = useHomeState();

    useEffect(() => {
        if (state.weather.temperature === null || state.weather.temperature === "") {
            setTheme({ bg: "from-slate-400/30 to-slate-600/30", icon: Thermometer });
        } else if (state.weather.temperature >= 30) {
            setTheme({ bg: "from-amber-500/30 to-orange-600/30", icon: ThermometerSun });
        } else if (state.weather.temperature < 30 && state.weather.temperature >= 20) {
            setTheme({ bg: "from-gray-600/30 to-amber-500/30", icon: ThermometerSun });
        } else if (state.weather.temperature >= 10 && state.weather.temperature < 20) {
            setTheme({ bg: "from-gray-600/30 to-sky-700/30", icon: Thermometer });
        } else {
            setTheme({ bg: "from-cyan-500/30 to-blue-600/30", icon: ThermometerSnowflake });
        }
    }, [state.weather.temperature]);

    const Icon = theme.icon;

    return (
        <div className={`relative flex flex-col justify-between w-full h-52 md:h-64 xl:h-80 p-5 xl:p-8 rounded-3xl xl:rounded-[40px] border border-white/20 backdrop-blur-md shadow-2xl transition-all duration-700 bg-gradient-to-br ${theme.bg} text-white overflow-hidden`}>

            <div className="absolute -top-10 -right-10 w-40 h-40 bg-white/30 rounded-full blur-2xl"></div>
            <div className="absolute -bottom-10 -left-10 w-32 h-32 bg-black/30 rounded-full blur-2xl"></div>

            <div className="flex justify-between items-center relative z-10">
                <span className="font-bold tracking-wider uppercase text-base lg:text-lg xl:text-2xl text-white/80">
                    Aktualna Temperatura
                </span>
                <Icon size={80} className="shrink-0 max-xl:size-12 text-white/90" />
            </div>

            <div className="flex justify-center flex-col items-center flex-1 relative z-10">
                {state.weather.temperature === null || state.weather.temperature === "" ? (
                    <div className="text-3xl xl:text-5xl text-center font-medium tracking-tight text-white/90">
                        Brak odczytu
                    </div>
                ) : (
                    <div className="flex items-start">
                        <span className="text-7xl md:text-6xl lg:text-7xl xl:text-9xl font-bold tracking-tighter">
                            {state.weather.temperature}
                        </span>
                        <span className="text-3xl xl:text-5xl font-medium mt-2 ml-1 opacity-80">
                            °C
                        </span>
                    </div>
                )}
            </div>

        </div>
    );
}