import {createContext, useContext, useEffect, useRef, useState} from "react";
import {useHomeState} from "./HomeStateContext.jsx";
import {data} from "react-router-dom";

const WSContext = createContext(null);

export function WSProvider({children}) {
    const [isConnected, setIsConnected] = useState(false);
    const wsRef = useRef(null);

    const {dispatch} = useHomeState();


    const sendMessage = (data) => {
        if (data !== null && wsRef.current?.readyState === WebSocket.OPEN) {
            //data is present and the state of socket is open
            wsRef.current.send(JSON.stringify(data));
        }else{
            console.warn("Payload not present or socket is closed.");
        }
    }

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
                    dispatch(msg);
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
        <WSContext.Provider value={{isConnected, sendMessage, wsRef}}>
            {children}
        </WSContext.Provider>
    );
}

export function useWebSocket() {
    const context = useContext(WSContext);
    if (!context) {
        throw new Error("hook called out of context");
    }
    return context;
}