import { Home, Cloud, Lightbulb, LogOut, Lock, Settings} from "lucide-react";

import { Link } from "react-router-dom";
import WeatherWidget from "../weather/WeatherWidget.jsx";
import { useHomeState } from "../../contexts/HomeStateContext.jsx";

export default function Navbar({ weather }) {

    const temp = weather?.temperature ?? 24;
    const hum = weather?.humidity ?? 45;
    const { weatherTheme } = useHomeState()

    //const icon_color = "#101828";
    const icon_color = "#ffffff";

    const pagesList = [
        { id: 0, name: "Home", icon: Home, path: "/" },
        { id: 1, name: "Weather", icon: Cloud, path: "/weather" },
        { id: 2, name: "Light", icon: Lightbulb, path: "/light" },
        { id: 3, name: "Lock", icon: Lock, path: "/lock" },
    ];

    // bg-white/20 - check, bg-gradient-to-br ${weatherTheme.bg}
    return (
        <nav className={`fixed top-4 left-1/2 -translate-x-1/2 z-50 w-[95vw] h-16 lg:h-25 bg-white/20 max-lg:backdrop-blur-md border border-gray-300/50 rounded-xl flex flex-row px-4 lg:px-10 items-center justify-between shadow-sm`}>
            <ul className="h-full flex flex-row items-center gap-1 sm:gap-4 lg:gap-8 relative">
                {pagesList.map((page, index) => {
                    const Icon = page.icon;
                    return (
                        <li
                            className="flex justify-center items-center px-2 cursor-pointer"
                            key={index}
                        >
                            <Link to={page.path}>
                                <Icon
                                    className="max-lg:size-7 max-[360px]:size-6 hover:scale-120 transition-all duration-200"
                                    size={45}
                                    color={icon_color}
                                />
                            </Link>
                        </li>
                    );
                })}
            </ul>


            {/* Możliwość ustawienia na srodku navbara widgeta od pogody */}

            {/*<div className="absolute left-1/2 -translate-x-1/2">*/}
            {/*    <WeatherWidget temp={temp} hum={hum} />*/}
            {/*</div>*/}

             {/*Wstępnie tylko do podglądu*/}
            <div className="flex items-center gap-4 lg:gap-10">
                <Settings
                        className="max-lg:size-7 max-[360px]:size-6 hover:scale-120 duration-200 transition-all"
                        size={40}
                        color={icon_color}
                    />
                <div className="flex justify-center items-center cursor-pointer">
                    <LogOut
                        className="max-lg:size-7 max-[360px]:size-6 hover:scale-120 duration-200 transition-all"
                        size={40}
                        color={icon_color}
                    />
                </div>
            </div>
        </nav>
    );
}