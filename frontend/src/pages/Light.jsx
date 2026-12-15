import {useEffect, useState} from "react";

import LightSwitch from "../components/light/LightSwitch.jsx";
import LogTable from "../components/common/LogTable.jsx";
import LightWidget from "../components/light/LightWidget.jsx";
import LedStripPreview from "../components/light/LedStripPreview.jsx";
import Loading from "../components/common/Loading.jsx";
import {useHomeState} from "../contexts/HomeStateContext.jsx";

export default function Light() {
    const {state, weatherTheme } = useHomeState();
    const [logs, setLogs] = useState([]);
    const [RGB, setRGB] = useState([state.light.R,state.light.G,state.light.B]);
    const [type, setType] = useState("rainbow");
    const [switched, setSwitched] = useState(true);
    const tableCols = [
        {header: "Czas", accessor: "time"},
        {header: "Stan", accessor: "state"},
    ]
    const [isLoading, setIsLoading] = useState(true);

    useEffect(() => {
        setRGB([
            Number(state.light.R),
            Number(state.light.G),
            Number(state.light.B)
        ]);

        if (state.light.type) {
            setType(state.light.type.toLowerCase());
        }
    }, [state.light.R, state.light.G, state.light.B, state.light.type]);



    useEffect(() => {
       const fetchData = async () => {
           try{
               setIsLoading(true);
               const res = await fetch("/api/light", {
                   method: "GET",
               });

               const data = await res.json();
               setLogs(data);
           }catch(err){
               console.log(err);
           }
           setIsLoading(false);
       }
       fetchData();
    }, []);


    if (isLoading) {
        return <Loading />;
    }

    return (
        <div className="flex-1 flex flex-col items-center gap-4 roomy:gap-8">
            <h1 className={`text-3xl sm:text-4xl roomy:text-6xl roomy:p-5 short:sr-only font-bold  text-center ${weatherTheme.textColor}`}>Light panel</h1>
            {/* <p className="mt-4 text-gray-600">Light panel</p> */}
            {/* Całość ma się mieścić na ekranie bez przewijania, niezależnie od rozmiaru okna */}
            <div className="grid w-full max-w-[956px] grid-cols-1 gap-4 lg:grid-cols-[15rem_minmax(0,1fr)] short:gap-2 short:sm:grid-cols-2 roomy:w-auto roomy:max-w-none roomy:grid-cols-[25rem_auto] roomy:gap-x-10 roomy:gap-y-12">
                <div className="flex min-w-0 roomy:col-span-2 roomy:justify-center">
                    <LightSwitch RGB={RGB} type={type} switched={switched} setSwitched={setSwitched} />
                </div>
                <div className="min-w-0 short:sm:col-start-2 short:sm:row-start-1 short:sm:row-span-2">
                    <LightWidget setRGB={setRGB} typeSetter={setType} type={type} rgb={RGB} />
                </div>
                <div className="min-w-0 lg:col-span-2 short:lg:col-span-1 roomy:col-span-1">
                    <LedStripPreview rgb={RGB} type={type} isOn={switched} />
                </div>
                {/* <LogTable data={logs} columns={tableCols} /> */}
            </div>
        </div>
    )
}