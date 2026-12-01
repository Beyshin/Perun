import {createContext, useContext, useEffect, useRef, useState} from "react";
import {useHomeState} from "./HomeStateContext.jsx";
import {data} from "react-router-dom";

const WSContext = createContext(null);

export function WSProvider({children}) {
    const [isConnected, setIsConnected] = useState(false);
    const wsRef = useRef(null);

    const {state, setState} = useHomeState();

    useEffect(() => {
        const connect = () => {
            const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
            const ws = new WebSocket(`${protocol}//${window.location.host}/ws`);
            wsRef.current = ws;

            ws.onopen = () => {
                setIsConnected(true);
            }

            ws.onmessage = (e) => {
                try {
                    //handle messages
                    const msg = JSON.parse(e.data);

                    switch (msg.type) {
                        case "INIT_STATE":
                            console.log("INIT_STATE");
                            console.log(msg["payload"])
                            break;
                        case "WEATHER_STATE":
                            console.log("WEATHER_STATE");
                            break;
                        case "LIGHT_STATE":
                            console.log("LIGHT_STATE");
                            break;
                        case "LOCK_STATE":
                            console.log("LOCK_STATE");
                            break;
                        default:
                            console.log(msg);
                    }
                } catch (e) {
                    console.error(e);
                }
            }

            ws.onclose = (e) => {
                setIsConnected(false);
            }

            ws.onerror = () => {
                ws.close();
            };
        };

        connect();

        return () => {
            wsRef.current?.close();
        }
    }, []);

    return (
        <WSContext.Provider value={{isConnected}}>
            {children}
        </WSContext.Provider>
    );
}

export function useWebSocket() {
    const context = useContext(WSContext);
    if (!context) {
        throw new Error("hook callowany poza contextem");
    }
    return context;
}