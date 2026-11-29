import {createContext, useContext, useEffect, useRef, useState} from "react";

const WSContext = createContext(null);


export function WSProvider({ children }) {
    const [isConnected, setIsConnected] = useState(false);
    const [lock, setLock] = useState("LOCKED");
    const wsRef = useRef(null);

    useEffect(() => {
        const connect = () => {
            const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
            const ws = new WebSocket(`${protocol}//${window.location.host}/ws`);
            wsRef.current = ws;

            ws.onopen = () => {
                setIsConnected(true);
            }

            ws.onmessage = (e) => {
                try{
                    const data = JSON.parse(e.data);
                    if(data.type === "LOCK_STATE"){
                        console.log("Received LOCK_STATE", data);
                    }
                }catch(e){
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
        <WSContext.Provider value={{ isConnected, lock }}>
            {children}
        </WSContext.Provider>
    );
}

export function useWebSocket() {
    const context = useContext(WSContext);
    if(!context){
        throw new Error("hook callowany poza contextem");
    }
    return context;
}