import Clock from "../components/main/Clock.jsx";
import UserWelcome from "../components/main/UserWelcome.jsx";
import WeatherWidget from "../components/weather/WeatherWidget.jsx";
import Scroll from "../components/main/Scroll.jsx";
import {useRef} from "react";
import WeatherBlock from "../components/weather/WeatherBlock.jsx";
import {Droplets, Thermometer} from "lucide-react";
import CurrentTemperature from "../components/weather/CurrentTemperature.jsx";
import StateWigdet from "../components/common/StateWidget.jsx";

export default function Home() {

    const bottomRef = useRef(null);
    const topRef = useRef(null);

    const scrollToBottom = () => {
        bottomRef.current?.scrollIntoView({behavior: "smooth"});
    }

    const scrollToTop = () => {
        topRef.current?.scrollIntoView({behavior: "smooth"});
    }

    return (
        <>
            <div ref={topRef} className="scroll-mt-32 flex-1 flex w-full flex-col items-center justify-center h-full">
                <Clock />
                <UserWelcome firstname={"Adam"}/>
                <Scroll size={90} color={"white"} onClick={scrollToBottom} type={"down"} />
            </div>
            <div ref={bottomRef} id="test" className="flex-1 w-full h-screen flex flex-col items-center justify-center">
                <div className="mt-52">
                    <Scroll size={90} color={"white"} onClick={scrollToTop} type={"up"} />
                </div>
                <div className="flex flex-row items-center justify-center w-full h-4/5 mt-auto gap-6">
                    <WeatherWidget temp={24} hum={24}/>
                    <WeatherBlock type="Temperatura" value={24 + "°C"} Icon={Thermometer} color="text-red-500" />
                    <WeatherBlock type="Wilogtność" value={24 + "%"} Icon={Droplets} color="text-blue-500"/>
                    <CurrentTemperature/>
                    <StateWigdet/>
                </div>
            </div>
        </>
    );
}