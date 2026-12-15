import {DoorClosed, DoorClosedLocked, DoorOpen, Lock, LockOpen} from "lucide-react";
import { useHomeState } from "../../contexts/HomeStateContext";

export default function UnlockWidget({locked, onUnlock}) {
    
    const { weatherTheme } = useHomeState();
    return (
        <button onClick={onUnlock} className={`flex justify-center items-center flex-col rounded-lg bg-gradient-to-br ${weatherTheme.bg} p-30 w-fit h-fit border border-gray-500 `}>
            {locked ? <DoorClosedLocked size={300} className="text-gray-800"/> : <DoorOpen size={300} className="text-gray-800"/>}
            <div className="font-bold text-gray-300 text-5xl">Otwórz</div>
        </button>
    )
}