import {Lock, LockOpen} from "lucide-react";
export default function UnlockWidget({locked, onUnlock}) {

    return (
        <button onClick={onUnlock} className="flex justify-center items-center flex-col rounded-lg bg-white/30 p-50 w-fit h-fit">
            {locked ? <Lock size={80}/> : <LockOpen size={80}/>}
            <div>Otwórz</div>
        </button>
    )
}