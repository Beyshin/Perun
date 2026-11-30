import UnlockWidget from "../components/lock/UnlockWidget.jsx";
import {useEffect, useState} from "react";

export default function Lock(){
    const [locked, setLocked] = useState(false);
    const [isUnlocking, setIsUnlocking] = useState(false);

    const unlock = async () =>{
        if(!locked || isUnlocking) return;

        console.log("unlock");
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
            console.log("unlock ok");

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
                console.log(data);
                if(data["state"] === "LOCKED"){
                    setLocked(true);
                }else{
                    setLocked(false);
                }

            }catch(e){
                console.error(e.message);
            }finally{

            }
        }

        fetchState();

    }, [])

    return (
        <div className="flex flex-1 flex-col">
            <h1 className="text-3xl font-bold text-gray-800">Lock</h1>
            <div className="flex flex-1 flex-row justify-center items-center">
                <UnlockWidget locked={locked} setLocked={setLocked} onUnlock={unlock}/>
            </div>
        </div>
    )
}