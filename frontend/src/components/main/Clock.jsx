import { useEffect, useState, useRef } from "react";

// export default function Clock() {
//     const [now, setNow] = useState(() => new Date());

//     useEffect(() => {
//         const timer = setInterval(() => {
//             setNow(new Date());
//         }, 1000);

//         return () => clearInterval(timer);
//     }, []);

//     const time = now.toLocaleTimeString("pl-PL", {
//         hour: "2-digit",
//         minute: "2-digit",
//         //second: "2-digit",
//     });

//     return (
//         <p className="text-[10vw] font-bold tracking-wider text-white tabular-nums drop-shadow-md">
//             {time}
//         </p>
//     );
// }

// SOME TESTS

function AnimatedDigit({ value }) {
    const prevRef = useRef(value);
    const [anim, setAnim] = useState(null);

    useEffect(() => {
        if (prevRef.current !== value) {
            setAnim({ from: prevRef.current, to: value, key: Date.now() });
            prevRef.current = value;
        }
    }, [value]);

    return (
        <span className="relative inline-block overflow-hidden h-[1.1em] leading-[1.1em] align-bottom">
            <span className="invisible">{value}</span>

            {anim ? (
                <span key={anim.key} className="absolute inset-0">
                    <span className="absolute inset-0 flex items-center justify-center animate-[slideOutUp_0.45s_cubic-bezier(0.22,1,0.36,1)_forwards]">
                        {anim.from}
                    </span>
                    <span className="absolute inset-0 flex items-center justify-center animate-[slideInUp_0.45s_cubic-bezier(0.22,1,0.36,1)_forwards]">
                        {anim.to}
                    </span>
                </span>
            ) : (
                <span className="absolute inset-0 flex items-center justify-center">
                    {value}
                </span>
            )}
        </span>
    );
}

export default function Clock() {
    const [now, setNow] = useState(() => new Date());

    useEffect(() => {
        const timer = setInterval(() => {
            setNow(new Date());
        }, 1000);

        return () => clearInterval(timer);
    }, []);

    const hours = String(now.getHours()).padStart(2, "0");
    const minutes = String(now.getMinutes()).padStart(2, "0");

    return (
        <>
            <style>{`
                @keyframes slideOutUp {
                    0%   { transform: translateY(0%); opacity: 1; }
                    100% { transform: translateY(-100%); opacity: 0; }
                }
                @keyframes slideInUp {
                    0%   { transform: translateY(100%); opacity: 0; }
                    100% { transform: translateY(0%); opacity: 1; }
                }
            `}</style>

            <p className="inline-flex items-center text-[min(24vw,30dvh)] lg:text-[10vw] font-bold tracking-wider text-white tabular-nums drop-shadow-md select-none">
                <AnimatedDigit value={hours[0]} />
                <AnimatedDigit value={hours[1]} />
                <span className="mx-1 -translate-y-[0.06em]">:</span>
                <AnimatedDigit value={minutes[0]} />
                <AnimatedDigit value={minutes[1]} />
            </p>
        </>
    );
}