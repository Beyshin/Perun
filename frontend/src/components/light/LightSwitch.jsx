import {Lightbulb, LightbulbOff}  from "lucide-react";

export default function LightSwitch({RGB, type, switched, setSwitched}) {

    const switchLight = async () =>{
        try{
            const res = await fetch("/api/light", {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },

                body: JSON.stringify({
                    "state": switched ? "OFF" : "ON",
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
        <button onClick={switchLight} className={`p-2 w-full roomy:p-15 roomy:w-60 flex flex-row lg:flex-col short:flex-row short:p-1 items-center justify-center text-white rounded-lg transition-all duration-500 ${switched ? 'bg-green-400/80' : 'bg-red-500/80'}`}>
            <div>
                {switched ? <Lightbulb size={70} className="max-lg:size-10 short:size-7"/> : <LightbulbOff size={70} className="max-lg:size-10 short:size-7" />}
            </div>
            <div>
                    <p className="text-2xl lg:text-3xl font-semibold p-3 short:text-xl short:p-1.5">{switched ? "Zgaś" : "Zapal" }</p>
            </div>
        </button>
    )
}