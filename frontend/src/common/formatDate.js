function formatReadings(list) {
    return list.map((r) => ({
        ...r,
        timeFormatted: new Date(r.time).toLocaleTimeString("pl-PL", {
            day: "2-digit",
            month: "2-digit",
            hour: "2-digit",
            minute: "2-digit",
        }),
    }));
}


function formatDateOnly(isoTime, period) {
     return new Date(isoTime).toLocaleDateString("pl-PL", {
         day: "2-digit",
         month: "2-digit",
         ...(period === "year" ? {year: "2-digit"} : {}),
     });
}



export {formatReadings, formatDateOnly};