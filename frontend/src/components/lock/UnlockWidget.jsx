import {Lock, LockOpen} from "lucide-react";
export default function UnlockWidget({locked, onUnlock}) {

    return (
        <button onClick={onUnlock} className="flex justify-center items-center flex-col rounded-lg bg-white/30 p-12 w-fit h-fit">
            {locked ? <Lock size={40}/> : <LockOpen size={40}/>}
            <div>Otwórz</div>
        </button>
    )
}