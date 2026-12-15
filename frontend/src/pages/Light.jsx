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
        <div className="flex-1 flex flex-col items-center gap-8">
            <h1 className={`text-6xl p-5 font-bold  text-center ${weatherTheme.textColor}`}>Light panel</h1>
            {/* <p className="mt-4 text-gray-600">Light panel</p> */}
            <LightSwitch RGB={RGB} type={type} switched={switched} setSwitched={setSwitched} />
            <div className="flex-1 flex flex-row gap-10 ">
                <LightWidget setRGB={setRGB} typeSetter={setType} type={type} rgb={RGB} />
                <LedStripPreview rgb={RGB} type={type} isOn={switched} />
                {/* <LogTable data={logs} columns={tableCols} /> */}
            </div>
        </div>
    )
}