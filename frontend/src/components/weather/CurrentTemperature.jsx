import { useEffect, useState } from "react";
import { Thermometer, ThermometerSnowflake, ThermometerSun } from "lucide-react";

export default function CurrentTemperature() {
    const [currentTemperature, setCurrentTemperature] = useState(null);
    const [theme, setTheme] = useState({
        bg: "from-gray-400/80 to-gray-600/80",
        icon: Thermometer
    });

    useEffect(() => {
        if (currentTemperature === null || currentTemperature === "") {
            setTheme({ bg: "from-slate-400/10 to-slate-600/10", icon: Thermometer });
        } else if (currentTemperature >= 30) {
            setTheme({ bg: "from-rose-500/10 to-red-600/10", icon: ThermometerSun });
        } else if (currentTemperature < 30 && currentTemperature >= 20) {
            setTheme({ bg: "from-orange-400/10 to-amber-500/10", icon: ThermometerSun });
        } else if (currentTemperature >= 10 && currentTemperature < 20) {
            setTheme({ bg: "from-emerald-400/10 to-teal-500/10", icon: Thermometer });
        } else {
            setTheme({ bg: "from-cyan-500/10 to-blue-600/10", icon: ThermometerSnowflake });
        }
    }, [currentTemperature]);

    const Icon = theme.icon;

    return (
        <div className={`relative flex flex-col justify-between w-[440px] h-80 p-8 rounded-[40px] border border-white/20 backdrop-blur-md shadow-2xl transition-all duration-700 bg-gradient-to-br ${theme.bg} text-white overflow-hidden`}>

            <div className="absolute -top-10 -right-10 w-40 h-40 bg-white/10 rounded-full blur-2xl"></div>
            <div className="absolute -bottom-10 -left-10 w-32 h-32 bg-black/10 rounded-full blur-2xl"></div>

            <div className="flex justify-between items-center relative z-10">
                <span className="font-semibold tracking-wider uppercase text-sm text-white/80">
                    Aktualna Temperatura
                </span>
                <Icon size={60} className="text-white/90" />
            </div>

            <div className="flex justify-center flex-col items-center flex-1 relative z-10">
                {currentTemperature === null || currentTemperature === "" ? (
                    <div className="text-5xl font-medium tracking-tight text-white/90">
                        Brak odczytu
                    </div>
                ) : (
                    <div className="flex items-start">
                        <span className="text-9xl font-bold tracking-tighter">
                            {currentTemperature}
                        </span>
                        <span className="text-5xl font-medium mt-2 ml-1 opacity-80">
                            °C
                        </span>
                    </div>
                )}

                <button onClick={async () => {
                    let rand_temp = Math.floor(Math.random() * 50);
                    setCurrentTemperature(rand_temp);
                }}> Test</button>
            </div>

        </div>
    );
}