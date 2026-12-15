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
            // When the details don't fit on one screen, leave normal scrolling - otherwise part of the tiles is unreachable
            if (bottomRef.current && bottomRef.current.offsetHeight > window.innerHeight + 1) return;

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
            <div ref={topRef} className="relative scroll-mt-24 lg:scroll-mt-32 shrink-0 flex w-full flex-col items-center justify-center min-h-[calc(100dvh-11rem)] lg:min-h-[calc(100dvh-11.25rem)]">
                <Clock />
                <UserWelcome firstname={"Grzegorzu"}/>
                <div className="absolute bottom-0 right-0 lg:bottom-6 lg:right-6">
                    <Scroll size={80} color={"white"} onClick={scrollToBottom} type={"down"} />
                </div>
            </div>
            {/*Page 2 - details*/}
                <div
                    ref={bottomRef}
                    id="test"
                    className="relative shrink-0 w-full min-h-dvh flex flex-col items-center justify-center pt-24 lg:pt-32 pb-4 lg:pb-12 xl:px-6 gap-4 lg:gap-8"
                >
                <div className="grid grid-cols-1 md:grid-cols-[2fr_3fr] xl:grid-cols-[440px_640px] justify-center gap-4 lg:gap-6 w-full max-w-6xl">
                    <CurrentTemperature />
                    <WeatherAnimation />
                </div>

                <div className="w-full max-w-6xl">
                    <StateWigdet />
                </div>

                <div className="pt-4 roomy:pt-0 roomy:absolute roomy:bottom-10 roomy:right-6">
                    <Scroll size={80} color={"white"} onClick={scrollToTop} type={"up"} />
                </div>
            </div>
        </>
    );
}