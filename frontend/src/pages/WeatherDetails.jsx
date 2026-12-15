import { useEffect, useState } from "react";
import { useParams, Link } from "react-router-dom";
import { ArrowLeft } from "lucide-react";
import Graph from "../components/common/Graph.jsx";
import LogTable from "../components/common/LogTable.jsx";
import { mockReadings } from "../components/weather/MockReadings.jsx";
import Loading from "../components/common/Loading.jsx";
import {formatReadings, formatDateOnly} from "../common/formatDate.js";
import {useHomeState} from "../contexts/HomeStateContext.jsx";


export default function WeatherDetails() {
    const { metric } = useParams();
    const isTemp = metric === "temperature";
    const [readings, setReadings] = useState(() => formatReadings(mockReadings));
    const [period, setPeriod] = useState("week");
    const [isLoading, setIsLoading] = useState(true);
    const { weatherTheme } = useHomeState()

    const {state} = useHomeState();

    const periodLabel = period === "day" ? "Ostatnie 24 godziny" : period === "week" ? "Ostatni tydzień" : period === "month" ? "Ostatni miesiąc" : "Ostatni rok";

    useEffect(() => {
        let cancelled = false;

        async function load() {
            try {
                const res = await fetch("/api/temperatures");
                if (!res.ok) throw new Error("Error fetching temperatures");
                const data = await res.json();
                if (!cancelled && Array.isArray(data) && data.length > 0) {
                    setReadings(formatReadings([...data].reverse()));
                }
            } catch {
                if (!cancelled) setReadings(formatReadings(mockReadings));
            } finally {
                if (!cancelled) setIsLoading(false);
            }
        }

        load();
        return () => { cancelled = true; };
    }, []);

    useEffect(() => {
        if (state.weather.temperature === null || state.weather.humidity === null) return;

        const newReading = {
            temperature: state.weather.temperature,
            humidity: state.weather.humidity,
            time: new Date().toISOString(),
        };

        setReadings((prev) => [...prev, ...formatReadings([newReading])]);
    }, [state.weather]);

    const days = period === "day" ? 1 : period === "week" ? 7 : period === "month" ? 30 : 365;

    const latestTime = readings.reduce((max, r) => {
        const t = new Date(r.time).getTime();
        return t > max ? t : max;
    }, 0);

    //cutoff w milisekundach
    const cutoff = latestTime - days * 24 * 60 * 60 * 1000;

    const filteredReadings = readings
        .filter((r) => new Date(r.time).getTime() >= cutoff)
        .sort((a, b) => new Date(a.time) - new Date(b.time));

const chartData = {
        labels: filteredReadings.map((r) =>
            period === "day"
                ? new Date(r.time).toLocaleTimeString("pl-PL", { hour: "2-digit", minute: "2-digit" })
                : formatDateOnly(r.time, period)
        ),
        datasets: [
            {
                label: isTemp ? "Temperatura (°C)" : "Wilgotność (%)",
                data: filteredReadings.map((r) => (isTemp ? r.temperature : r.humidity)),
                borderColor: isTemp ? "rgba(255, 99, 132, 1)" : "rgba(53, 162, 235, 1)",
                backgroundColor: isTemp ? "rgba(255, 99, 132, 0.5)" : "rgba(53, 162, 235, 0.5)",
            },
        ],
    };

    const tableCols = [
        isTemp
            ? { header: "Temperatura (°C)", accessor: "temperature" }
            : { header: "Wilgotność (%)", accessor: "humidity" },
        { header: "Czas", accessor: "timeFormatted" },
    ];


    if(isLoading) {
        return <Loading />;
    }

return (
        <div className="flex-1 flex flex-col gap-6 xl:gap-16">
            <div className="grid grid-cols-2 xl:grid-cols-3 items-center gap-3 xl:gap-4">
                <div className="justify-self-start">
                    <Link
                        to="/weather"
                        className={`inline-flex items-center gap-2 xl:gap-4 text-sm sm:text-lg xl:text-3xl font-semibold text-gray-800 bg-gradient-to-br ${weatherTheme.bgAdd} px-3 sm:px-5 xl:px-10 py-2 xl:py-3 rounded-xl border border-white/40 w-fit hover:bg-white/45 transition-all`}
                    >
                        <ArrowLeft size={60} className="shrink-0 max-xl:size-6" /> Powrót do pogody
                    </Link>
                </div>
                <h1 className="order-last col-span-2 xl:order-none xl:col-span-1 text-2xl sm:text-3xl xl:text-5xl font-bold text-gray-200 text-center">
                    {isTemp ? "Szczegóły temperatury" : "Szczegóły wilgotności"}
                </h1>

                <div className="justify-self-end max-w-full">
                    <select
                        value={period}
                        onChange={(e) => setPeriod(e.target.value)}
                        className={`bg-gradient-to-br ${weatherTheme.bgAdd} max-w-full text-sm sm:text-lg xl:text-3xl font-semibold text-gray-900 px-3 sm:px-5 xl:px-8 py-2.5 xl:py-4 rounded-xl border border-gray-500/40 outline-none cursor-pointer`}
                    >
                        <option value="day" className="bg-slate-100 text-gray-900">Ostatnie 24 godziny</option>
                        <option value="week" className="bg-slate-100 text-gray-900">Ostatni tydzień</option>
                        <option value="month" className="bg-slate-100 text-gray-900">Ostatni miesiąc</option>
                        <option value="year" className="bg-slate-100 text-gray-900">Ostatni rok</option>
                    </select>
                </div>
            </div>

            <div className="grid grid-cols-1 lg:grid-cols-1 gap-6 w-full">
                <div className="min-w-0">
                    <Graph type="line" title={periodLabel} data={chartData} />
                </div>
            </div>
            {/* <LogTable data={filteredReadings} columns={tableCols} /> */}
        </div>
    );
}