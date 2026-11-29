import {Lock} from "lucide-react";
import {useState} from "react";
export default function UnlockWidget() {
    const [isLocked, setIsLocked] = useState(true);
    const [isUnlocking, setIsUnlocking] = useState(false);

    const unlock = async () =>{
        if(!isLocked || isUnlocking) return;

        console.log("unlock");
        try{
            //TODO: fetch do servera z POST'em o unlock'a po mqtt
            setIsLocked(false);
            setIsUnlocking(true);

            setTimeout(()=>{
                setIsLocked(true);
            }, 3000);
        }catch(e){
            console.log("error unlock");
        }finally{
            setIsUnlocking(false);
        }
    }


    return (
        <div onClick={unlock} className="flex justify-center items-center flex-col rounded-lg bg-white/30 p-12 w-fit h-fit">
            <Lock></Lock>
            <div>Otwórz</div>
            <div>Zamkniety: {isLocked === true ? "tak" : "nie"}</div>
        </div>
    )
}