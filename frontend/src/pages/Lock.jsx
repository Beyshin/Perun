import UnlockWidget from "../components/lock/UnlockWidget.jsx";
import {useEffect, useState} from "react";

export default function Lock(){
    const [locked, setLocked] = useState(true);
    const [isUnlocking, setIsUnlocking] = useState(false);

    const unlock = async () =>{
        if(!locked || isUnlocking) return;

        try{
            setIsUnlocking(true);

            const res = await fetch("/api/lock/unlock", {
                method: "POST",
            })

            if(!res.ok){
                const error = await res.text();
                if(error){
                    console.log(error)
                }
                throw new Error("Error unlocking");
            }

            setLocked(false);

            setTimeout(()=>{
                setLocked(true);
            }, 3000);
        }catch(e){
            console.log(e.message);
        }finally{
            setIsUnlocking(false);
        }
    }

    useEffect( ()=>{
        const fetchState = async () => {
            try{
                const res = await fetch("/api/lock/state");

                if (!res.ok){
                    const error = await res.text()
                    if(error){
                        console.log(error);
                    }
                    throw new Error("Error fetching lock state");
                }

                const data = await res.json();
                if(data["state"] === "LOCKED"){
                    setLocked(true);
                }else{
                    setLocked(false);
                }

            }catch(e){
                console.error(e.message);
            }finally{
                console.log("final")
            }
        }

        fetchState();

    }, [])

    return (
        <div className="flex flex-1 flex-col">
            <h1 className="text-3xl sm:text-4xl lg:text-5xl font-bold text-gray-100 text-center">Lock</h1>
            <div className="flex p-6 lg:p-10 short:p-2 flex-row justify-center items-center">
                <UnlockWidget locked={locked} setLocked={setLocked} onUnlock={unlock}/>
            </div>
        </div>
    )
}