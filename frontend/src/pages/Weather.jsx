import {useEffect, useState} from "react";
import { Link } from "react-router-dom"
import { Thermometer, Droplets, ArrowRight } from "lucide-react";
import { mockReadings } from "../components/weather/MockReadings.jsx";
import WeatherBlock from "../components/weather/WeatherBlock.jsx";
import Loading from "../components/common/Loading.jsx";
import {useHomeState} from "../contexts/HomeStateContext.jsx";

export default function Weather() {

    const {state, weatherTheme} = useHomeState();


    return (
        <div className="flex-1">
            <h1 className={`text-3xl sm:text-4xl xl:text-6xl font-bold m-2 text-color ${weatherTheme.textColor}`}>Stacja pogodowa</h1>
            <p className="mt-2 m-2 text-base sm:text-xl xl:text-3xl font-semibold text-gray-300">Aktualne pomiary — kliknij wybrany parametr, aby zobaczyć wykres i historię</p>

            <div className="grid grid-cols-1 md:grid-cols-2 gap-4 xl:gap-8 mt-6 xl:mt-8">
                <WeatherBlock type="Temperatura" value={state.weather.temperature + "°C"} Icon={Thermometer} color="text-red-500" />
                <WeatherBlock type="Wilogtność" value={state.weather.humidity + "%"} Icon={Droplets} color="text-blue-500"/>
            </div>
        </div>
    );
}