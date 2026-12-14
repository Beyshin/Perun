import Clock from "../components/main/Clock.jsx";
import UserWelcome from "../components/main/UserWelcome.jsx";
import WeatherWidget from "../components/weather/WeatherWidget.jsx";
import Scroll from "../components/main/Scroll.jsx";
import {useEffect, useRef} from "react";
import WeatherBlock from "../components/weather/WeatherBlock.jsx";
import {Droplets, Thermometer} from "lucide-react";
import CurrentTemperature from "../components/weather/CurrentTemperature.jsx";
import StateWigdet from "../components/common/StateWidget.jsx";
import WeatherAnimation from "../components/weather/WeatherAnimation.jsx";

export default function Home() {

    const bottomRef = useRef(null);
    const topRef = useRef(null);
    const isScrolling = useRef(false);

    const scrollToBottom = () => {
        bottomRef.current?.scrollIntoView({behavior: "smooth"});
    }

    const scrollToTop = () => {
        topRef.current?.scrollIntoView({behavior: "smooth"});
    }


    // Whole window is monitoring the mouse wheel which will add smothness to the home page
    useEffect(() => {
        const handleWheel = (e) => {
            e.preventDefault();

            if (isScrolling.current) return;

            if (Math.abs(e.deltaY) < 10) return;

            isScrolling.current = true;

            if (e.deltaY > 0) {
                scrollToBottom();
            } else {
                scrollToTop();
            }
            setTimeout(() => {
                isScrolling.current = false;
            }, 700);
        };
        window.addEventListener("wheel", handleWheel, { passive: false });

        return () => {
            window.removeEventListener("wheel", handleWheel);
        };
    }, []);

    return (
        <>
            {/*Page 1 - home*/}
            <div ref={topRef} className="relative scroll-mt-32 flex-1 flex w-full flex-col items-center justify-center h-full">
                <Clock />
                <UserWelcome firstname={"Adam"}/>
                <div className="absolute bottom-6 right-6">
                    <Scroll size={80} color={"white"} onClick={scrollToBottom} type={"down"} />
                </div>
            </div>
            {/*Page 2 - details*/}
            <div ref={bottomRef} id="test" className="relative flex-1 w-full h-screen flex flex-col items-center justify-center">
                <div className="absolute top-44 left-6 right-6 flex flex-row gap-6">
                    <CurrentTemperature />
                    <WeatherAnimation />
                    {/* <CurrentTemperature /> */}
                </div>
                <div className="absolute bottom-16 right-6">
                    <Scroll size={80} color={"white"} onClick={scrollToTop} type={"up"} />
                </div>
                <div className="flex flex-row items-center justify-center w-full h-4/5 mt-auto gap-6">
                    {/* <WeatherWidget temp={24} hum={24}/> */}
                    <WeatherBlock type="Temperatura" value={24 + "°C"} Icon={Thermometer} color="text-red-500" />
                    <WeatherBlock type="Wilogtność" value={24 + "%"} Icon={Droplets} color="text-blue-500"/>
                    <StateWigdet/>
                </div>
            </div>
        </>
    );
}