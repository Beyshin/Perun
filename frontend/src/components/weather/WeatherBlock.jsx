import {ArrowRight, Thermometer} from "lucide-react";
import {Link} from "react-router-dom";
import { useHomeState } from "../../contexts/HomeStateContext";


export default function WeatherBlock({type, value, Icon, color}) {

    const page = type == "Temperatura" ? "temperature" : "humidity";
    const { weatherTheme } = useHomeState()

    return (
        <div className={`bg-gradient-to-br ${weatherTheme.bg}  border border-gray-400/20 rounded-2xl p-5 xl:p-8 shadow-sm flex flex-col justify-between`}>
            <div className="flex items-center justify-between">
                <div>
                    <h2 className={`text-3xl xl:text-6xl font-bold ${weatherTheme.textColor}`}>{type}</h2>
                    <p className="text-4xl xl:text-5xl font-bold text-gray-300 mt-2 xl:mt-4">{value}</p>
                </div>
                <Icon size={100} className={`shrink-0 max-xl:size-16 opacity-80 ${color}`} />
            </div>
            <Link
                to={`/weather/${page}`}
                className={`mt-6 xl:mt-10 inline-flex items-center gap-2 text-base xl:text-xl font-semibold text-gray-800 bg-gradient-to-br ${weatherTheme.bgAdd} hover:bg-white/60 px-4 py-2.5 rounded-xl border border-gray/20 w-fit transition-all`}
            >
                Zobacz wykres i detale <ArrowRight size={16} />
            </Link>
        </div>
    );

}