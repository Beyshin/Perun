import {ChevronDown, ChevronUp} from "lucide-react";
import {useState} from "react";

export default function Scroll({size, color, onClick, type}) {

    return (
        <button onClick={onClick} className="flex flex-col mt-auto bg-white/20 border border-gray-300/50 rounded-full animate-bounce">
            {type === "down" ? <ChevronDown size={size} color={color} className="max-xl:size-12" /> : <ChevronUp size={size} color={color} className="max-xl:size-12" />}
        </button>
    )


}