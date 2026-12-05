import {Lightbulb, LightbulbOff}  from "lucide-react";
import {useState} from "react";

export default function LightSwitch({RGB, type}) {

    const [switched, setSwitched] = useState(true);

    const switchLight = async () =>{
        try{
            const res = await fetch("/api/light", {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },

                body: JSON.stringify({
                    "state": switched ? "set_off" : "set_on",
                    "type": type,
                    "R": Number(RGB[0]),
                    "G": Number(RGB[1]),
                    "B": Number(RGB[2]),
                })
            });

            console.log(RGB, type);

            if(res.status === 200){
                console.log("light switched")
                setSwitched(!switched);
            }
        }catch(err){
            console.log("Error when switching lightbulb: " + err);
        }
    }

    return (
        <button onClick={switchLight} className={`p-6 w-30 flex flex-col items-center justify-center text-white rounded-lg transition-all duration-500 ${switched ? 'bg-green-400' : 'bg-red-500'}`}>
            <div>
                {switched ? <Lightbulb/> : <LightbulbOff />}
            </div>
            <div>
                    <p>{switched ? "Zgaś" : "Zapal" }</p>
            </div>
        </button>
    )
}