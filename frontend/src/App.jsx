import './App.css'
import {BrowserRouter, Routes, Route} from "react-router-dom";
import Layout from "./pages/Layout.jsx";
import Home from "./pages/Home.jsx"
import Light from "./pages/Light.jsx";
import Weather from "./pages/Weather.jsx"
import WeatherDetails from "./pages/WeatherDetails.jsx";
import Lock from "./pages/Lock.jsx"
import {WSProvider} from "./contexts/WSContext.jsx";
import {HomeStateProvider} from "./contexts/HomeStateContext.jsx";

function App() {

  return (
      <HomeStateProvider>
          <WSProvider>
            <BrowserRouter>
                <Routes>
                    <Route path="/" element={<Layout/>}>
                        <Route index element={<Home/>} />
                        <Route path="/weather" element={<Weather/>} />
                        <Route path="/light" element={<Light/>} />
                        <Route path="weather/:metric" element={<WeatherDetails />} />
                        <Route path="/lock" element={<Lock/>} />
                    </Route>
                </Routes>
            </BrowserRouter>
          </WSProvider>
      </HomeStateProvider>
  )
}

export default App
