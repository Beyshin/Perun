import { useRef, useState, useMemo } from "react";
import { Canvas, useFrame } from "@react-three/fiber";
import { Float, Sparkles, Environment } from "@react-three/drei";
import * as THREE from "three";

const WEATHER_THEMES = {
    sunny: {
        label: "Słonecznie",
        bg: "from-sky-400/30 via-blue-500/20 to-amber-400/25",
    },
    cloudy: {
        label: "Pochmurno",
        bg: "from-slate-400/30 via-sky-500/20 to-slate-600/30",
    },
    rain: {
        label: "Deszczowo",
        bg: "from-slate-800/50 via-blue-900/40 to-indigo-950/50",
    },
    storm: {
        label: "Burza",
        bg: "from-purple-950/60 via-slate-900/50 to-amber-600/25",
    },
    snow: {
        label: "Śnieg",
        bg: "from-cyan-300/25 via-sky-400/20 to-indigo-500/25",
    },
    night: {
        label: "Bezchmurna noc",
        bg: "from-indigo-950/70 via-slate-950/60 to-purple-950/60",
    },
};

// Komponent pojedynczej chmury 3D złożonej z miękkich sfer
function Cloud3D({ position = [0, 0, 0], scale = 1, color = "#ffffff", speed = 1 }) {
    const groupRef = useRef();

    useFrame(({ clock }) => {
        if (!groupRef.current) return;
        const t = clock.getElapsedTime() * speed;
        groupRef.current.position.x = position[0] + Math.sin(t * 0.6) * 0.45;
        groupRef.current.position.y = position[1] + Math.cos(t * 0.8) * 0.1;
    });

    const puffs = [
        { pos: [0, 0, 0], r: 0.75 },
        { pos: [-0.65, -0.15, 0.1], r: 0.55 },
        { pos: [0.65, -0.15, 0.05], r: 0.6 },
        { pos: [-0.25, 0.35, -0.1], r: 0.55 },
        { pos: [0.3, 0.3, 0.1], r: 0.5 },
    ];

    return (
        <group ref={groupRef} position={position} scale={scale}>
            {puffs.map((p, i) => (
                <mesh key={i} position={p.pos} castShadow receiveShadow>
                    <sphereGeometry args={[p.r, 32, 32]} />
                    <meshStandardMaterial
                        color={color}
                        roughness={0.85}
                        metalness={0.05}
                    />
                </mesh>
            ))}
        </group>
    );
}

// Słońce 3D z obracającą się koroną promieni
function Sun3D({ position = [-2, 0.5, -0.5], scale = 1 }) {
    const sunRef = useRef();
    const raysRef = useRef();

    useFrame(({ clock }) => {
        const t = clock.getElapsedTime();
        if (sunRef.current) sunRef.current.rotation.y = t * 0.4;
        if (raysRef.current) raysRef.current.rotation.z = -t * 0.25;
    });

    return (
        <Float speed={2} rotationIntensity={0.2} floatIntensity={0.4}>
            <group position={position} scale={scale}>
                <mesh ref={sunRef}>
                    <sphereGeometry args={[0.9, 32, 32]} />
                    <meshStandardMaterial
                        color="#fde047"
                        emissive="#f59e0b"
                        emissiveIntensity={1.4}
                        roughness={0.2}
                    />
                </mesh>
                {/* Pierścień wokół słońca */}
                <mesh ref={raysRef}>
                    <torusGeometry args={[1.25, 0.04, 16, 64]} />
                    <meshStandardMaterial
                        color="#fef08a"
                        emissive="#facc15"
                        emissiveIntensity={1.2}
                    />
                </mesh>
                <pointLight color="#fde047" intensity={4} distance={12} />
            </group>
        </Float>
    );
}

// Księżyc 3D
function Moon3D({ position = [-2, 0.4, -0.3] }) {
    return (
        <Float speed={1.5} rotationIntensity={0.3} floatIntensity={0.4}>
            <group position={position}>
                <mesh>
                    <sphereGeometry args={[0.85, 32, 32]} />
                    <meshStandardMaterial
                        color="#e0e7ff"
                        emissive="#818cf8"
                        emissiveIntensity={0.6}
                        roughness={0.6}
                    />
                </mesh>
                <pointLight color="#a5b4fc" intensity={3} distance={10} />
            </group>
        </Float>
    );
}

// Cząsteczki deszczu lub śniegu w 3D
function Precipitation3D({ type }) {
    const count = type === "rain" ? 90 : 70;
    const meshRefs = useRef([]);

    const particles = useMemo(() => {
        return Array.from({ length: count }, () => ({
            x: (Math.random() - 0.5) * 8,
            y: (Math.random() - 0.5) * 4,
            z: (Math.random() - 0.5) * 2.5,
            speed: type === "rain" ? 4 + Math.random() * 2.5 : 0.8 + Math.random() * 0.8,
            offset: Math.random() * Math.PI * 2,
        }));
    }, [count, type]);

    useFrame(({ clock }, delta) => {
        const t = clock.getElapsedTime();
        particles.forEach((p, i) => {
            const mesh = meshRefs.current[i];
            if (!mesh) return;

            mesh.position.y -= p.speed * delta;
            if (type === "snow") {
                mesh.position.x = p.x + Math.sin(t * 1.5 + p.offset) * 0.25;
                mesh.rotation.x += delta;
                mesh.rotation.y += delta;
            }
            if (mesh.position.y < -2.2) {
                mesh.position.y = 2.2;
            }
        });
    });

    return (
        <group>
            {particles.map((p, i) => (
                <mesh
                    key={i}
                    ref={(el) => (meshRefs.current[i] = el)}
                    position={[p.x, p.y, p.z]}
                    rotation={type === "rain" ? [0, 0, -0.2] : [0, 0, 0]}
                >
                    {type === "rain" ? (
                        <>
                            <cylinderGeometry args={[0.015, 0.015, 0.35, 8]} />
                            <meshStandardMaterial color="#7dd3fc" emissive="#38bdf8" emissiveIntensity={0.6} />
                        </>
                    ) : (
                        <>
                            <octahedronGeometry args={[0.06, 0]} />
                            <meshStandardMaterial color="#ffffff" emissive="#e0f2fe" emissiveIntensity={0.5} />
                        </>
                    )}
                </mesh>
            ))}
        </group>
    );
}

// Błyskawica 3D do burzy
function Lightning3D() {
    const lightRef = useRef();
    const boltRef = useRef();

    useFrame(({ clock }) => {
        const t = clock.getElapsedTime() % 4;
        const flash = (t > 1.2 && t < 1.32) || (t > 1.4 && t < 1.48);
        if (lightRef.current) lightRef.current.intensity = flash ? 14 : 0;
        if (boltRef.current) boltRef.current.visible = flash;
    });

    return (
        <>
            <pointLight ref={lightRef} position={[0, 0.5, 1]} color="#fef08a" intensity={0} distance={15} />
            <mesh ref={boltRef} position={[0.2, -0.3, 0.3]} rotation={[0, 0, -0.25]} visible={false}>
                <coneGeometry args={[0.18, 1.4, 4]} />
                <meshStandardMaterial color="#fef08a" emissive="#facc15" emissiveIntensity={3} />
            </mesh>
        </>
    );
}

// Główna scena 3D zależna od pogody
function WeatherScene({ weather }) {
    return (
        <>
            <ambientLight intensity={weather === "night" || weather === "storm" ? 0.35 : 0.75} />
            <directionalLight position={[4, 5, 4]} intensity={1.4} />
            <Environment preset="city" />

            {weather === "sunny" && (
                <>
                    <Sun3D position={[-1.8, 0.2, 0]} scale={1.15} />
                    <Cloud3D position={[1.8, -0.4, -0.5]} scale={0.75} speed={0.8} />
                    <Sparkles count={25} scale={6} size={2} speed={0.4} color="#fef08a" />
                </>
            )}

            {weather === "cloudy" && (
                <>
                    <Sun3D position={[-1.9, 0.45, -0.8]} scale={0.95} />
                    <Cloud3D position={[-1.1, -0.1, 0.2]} scale={1.05} speed={1} />
                    <Cloud3D position={[1.3, 0.25, -0.2]} scale={1.15} color="#f1f5f9" speed={0.7} />
                    <Cloud3D position={[2.6, -0.45, 0.3]} scale={0.85} color="#e2e8f0" speed={1.2} />
                </>
            )}

            {weather === "rain" && (
                <>
                    <Cloud3D position={[-1.4, 0.65, 0]} scale={1.15} color="#64748b" speed={0.8} />
                    <Cloud3D position={[0.6, 0.75, -0.2]} scale={1.25} color="#475569" speed={0.6} />
                    <Cloud3D position={[2.4, 0.55, 0.1]} scale={1.0} color="#64748b" speed={0.9} />
                    <Precipitation3D type="rain" />
                </>
            )}

            {weather === "storm" && (
                <>
                    <Cloud3D position={[-1.3, 0.65, 0]} scale={1.2} color="#334155" speed={1.1} />
                    <Cloud3D position={[0.7, 0.7, 0.1]} scale={1.3} color="#1e293b" speed={0.9} />
                    <Cloud3D position={[2.4, 0.5, -0.1]} scale={1.05} color="#334155" speed={1.2} />
                    <Precipitation3D type="rain" />
                    <Lightning3D />
                </>
            )}

            {weather === "snow" && (
                <>
                    <Cloud3D position={[-1.3, 0.65, 0]} scale={1.1} color="#e2e8f0" speed={0.7} />
                    <Cloud3D position={[1.2, 0.6, -0.1]} scale={1.2} color="#f8fafc" speed={0.6} />
                    <Precipitation3D type="snow" />
                </>
            )}

            {weather === "night" && (
                <>
                    <Moon3D position={[-1.8, 0.25, 0]} />
                    <Cloud3D position={[1.6, -0.3, -0.3]} scale={0.9} color="#312e81" speed={0.6} />
                    <Sparkles count={45} scale={7} size={2.2} speed={0.2} color="#c7d2fe" />
                </>
            )}
        </>
    );
}

export default function WeatherAnimation() {
    const [weather, setWeather] = useState("cloudy");
    const current = WEATHER_THEMES[weather];

    return (
        <div className={`relative flex flex-col justify-between h-80 w-160 p-4 rounded-[40px] border border-white/20 backdrop-blur-md shadow-2xl transition-all duration-700 bg-gradient-to-br ${current.bg} text-white overflow-hidden`}>
            
            {/* Scena 3D na pełne tło karty */}
            <div className="absolute inset-0 z-10 pointer-events-none">
                <Canvas camera={{ position: [0, 0, 5.2], fov: 42 }} dpr={[1, 2]}>
                    <WeatherScene weather={weather} />
                </Canvas>
            </div>

            {/* Górny opis stanu pogody */}
            <div className="flex justify-between items-center relative z-20">
                <span className="font-semibold tracking-widest uppercase text-base text-white/80">
                    Warunki atmosferyczne
                </span>
                <span className="px-4 py-1 rounded-full bg-white/15 border border-white/15 text-sm font-medium backdrop-blur-sm">
                    {current.label}
                </span>
            </div>

            {/* Przyciski do testowania różnych stanów 3D */}
            <div className="relative z-20 flex flex-wrap gap-2 justify-end">
                {Object.keys(WEATHER_THEMES).map((key) => (
                    <button
                        key={key}
                        onClick={() => setWeather(key)}
                        className={`px-3 py-1 text-xs font-medium uppercase tracking-wider rounded-full border transition cursor-pointer ${
                            weather === key
                                ? "bg-white text-slate-900 border-white"
                                : "bg-white/10 hover:bg-white/25 text-white border-white/20"
                        }`}
                    >
                        {WEATHER_THEMES[key].label}
                    </button>
                ))}
            </div>
        </div>
    );
}