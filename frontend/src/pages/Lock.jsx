import UnlockWidget from "../components/lock/UnlockWidget.jsx";

export default function Lock(){

    return (
        <div className="flex flex-1 flex-col">
            <h1 className="text-3xl font-bold text-gray-800">Lock</h1>
            <div className="flex flex-1 flex-row">
                <UnlockWidget/>
            </div>
        </div>
    )
}