import {createContext, useContext, useState} from "react";

const HomeStateContext = createContext(null);


export function HomeStateProvider({ children }) {
    const [state, setState] = useState({
        lock:{
            state: "LOCKED"
        },
        light: {
            R: 0,
            G: 0,
            B: 0,
            type: "rainbow",
            state: "OFF"
        },
        weather: {
            temperature: 0.0,
            humidity: 0.0,
        }
    });

    return(
        <HomeStateContext.Provider value={{state, setState}}>
            {children}
        </HomeStateContext.Provider>
    )
}


export function useHomeState() {
    const context = useContext(HomeStateContext);

    if(!context){
        throw new Error("Home state hook called out of context.")
    }
    return context;
}