import { Outlet } from "react-router-dom";
import {useEffect, useRef, useState, ViewTransition} from "react";
import Navbar from "../components/common/Navbar";
import {useHomeState} from "../contexts/HomeStateContext.jsx";

const backgrounds = {
    sunny: "/images/sunny.mp4",
    rainy: "/images/rainy.mp4",
    cold: "/images/cold.mp4",
};

export default function Layout() {
    const { state } = useHomeState();
    const weather = state.weather;

    const [overrideType, setOverrideType] = useState(null);
    const timerRef = useRef(null);
    const videoRefs = useRef({});

    const previewBackground = (type) => {
        if (timerRef.current) clearTimeout(timerRef.current);
        setOverrideType(type);
        timerRef.current = setTimeout(() => setOverrideType(null), 5000);
    };

    useEffect(() => {
        return () => {
            if (timerRef.current) clearTimeout(timerRef.current);
        };
    }, []);

    const realType =
        weather.humidity !== null && weather.humidity >= 75
            ? "rainy"
            : weather.temperature !== null && weather.temperature <= 10
                ? "cold"
                : "sunny";

    const activeType = overrideType ?? realType;

        useEffect(() => {
            const activeVideo = videoRefs.current[activeType];
            if (activeVideo) {
                activeVideo.currentTime = 0;
                activeVideo.play().catch(() => {});
            }
        }, [activeType]);

        const handleVideoEnded = (e) => {
            const video = e.target;
            video.currentTime = 0;
            video.play().catch(() => {});
        };

    return (
        <div className="relative min-h-screen w-full overflow-x-hidden font-sans">
            {Object.entries(backgrounds).map(([key, src]) => {
                const isActive = key === activeType;
                return (
                    <video
                        key={key}
                        ref={(el) => { videoRefs.current[key] = el; }}
                        autoPlay
                        onEnded={handleVideoEnded}
                        muted
                        playsInline
                        className={`fixed inset-0 w-full h-full object-cover z-0 transition-opacity duration-1000 ease-in-out ${
                            isActive ? "opacity-100" : "opacity-0 pointer-events-none"
                        }`}
                    >
                        <source src={src} type="video/mp4" />
                    </video>
                );
            })}

            <div
                className={`fixed inset-0 z-10 pointer-events-none transition-colors duration-1000 ease-in-out ${
                    activeType === "rainy" ? "bg-slate-950/45" : "bg-black/20"
                }`}
            />

            <Navbar weather={weather} />

            <ViewTransition>
                <main className="relative z-20 flex flex-col pt-24 lg:pt-35 px-4 lg:px-8 pb-20 lg:pb-10 w-full min-h-dvh">
                    <Outlet context={{weather}} />
                </main>
            </ViewTransition>

            <div className="fixed bottom-4 right-4 z-50 flex gap-2 bg-white/30 backdrop-blur-md p-2 rounded-xl border border-white/40 text-xs">
                <button onClick={() => previewBackground("sunny")} className="px-2 py-1 bg-yellow-400/80 rounded cursor-pointer">☀️</button>
                <button onClick={() => previewBackground("rainy")} className="px-2 py-1 bg-blue-400/80 text-white rounded cursor-pointer">🌧️</button>
                <button onClick={() => previewBackground("cold")} className="px-2 py-1 bg-cyan-200/80 rounded cursor-pointer">❄️</button>
            </div>
        </div>
    );
}