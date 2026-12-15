import {createContext, useContext, useEffect, useReducer, useState} from "react";
import { getWeatherTheme } from "../utils/weatherTheme";

const HomeStateContext = createContext(null);

const initialState = {
    lock: { state: "UNKNOWN", last_update_time: "never" },
    light: { state: "UNKNOWN", type: "SOLID", R: 0, G: 0, B: 0, last_update_time: "never" },
    weather: { temperature: null, humidity: null, last_update_time: "never" },
};

function homeReducer(state, action) {
    switch (action.type) {
        case "INIT_STATE":
            return { ...state, ...action.payload };

        case "LOCK_STATE":
            return { ...state, lock: { ...state.lock, ...action.payload } };

        case "LIGHT_STATE":
            return { ...state, light: { ...state.light, ...action.payload } };

        case "WEATHER_STATE":
            return { ...state, weather: { ...state.weather, ...action.payload } };

        default:
            console.warn("Unknown action:", action.type);
            return state;
    }
}

export function HomeStateProvider({ children }) {
    const [state, dispatch] = useReducer(homeReducer, initialState);

    useEffect(() => {
        console.log(state);
    }, [state]);

    const weatherTheme = getWeatherTheme(state.weather.temperature);

    return(
        <HomeStateContext.Provider value={{state, dispatch, weatherTheme}}>
            {children}
        </HomeStateContext.Provider>
    );
}


export function useHomeState() {
    const context = useContext(HomeStateContext);

    if(!context){
        throw new Error("Home state hook called out of context.")
    }
    return context;
}