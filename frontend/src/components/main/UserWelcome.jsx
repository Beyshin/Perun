import {useEffect, useState} from "react";


export default function UserWelcome({firstname}) {
    const text = `Witaj, ${firstname}!`

    return (
        <h1 className="text-3xl sm:text-5xl lg:text-7xl text-center text-white drop-shadow-md mt-8 sm:mt-12 lg:mt-50">
            {text.split("").map((char, index) => (
                <span
                    key={index}
                    className="inline-block opacity-0 animate-[fade-in_0.4s_ease-out_forwards]"
                    style={{ animationDelay: `${index * 120}ms` }}
                >
          {char === " " ? "\u00A0" : char}
        </span>
            ))}
        </h1>
    )
}