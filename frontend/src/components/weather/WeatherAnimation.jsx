import { useRef, useState, useMemo } from "react";
import { Canvas, useFrame } from "@react-three/fiber";
import { Float, Sparkles, Environment } from "@react-three/drei";
import * as THREE from "three";

const WEATHER_THEMES = {
    sunny: {
        label: "Słonecznie",
        bg: "from-amber-500/20 to-orange-600/20",
    },
    cloudy: {
        label: "Pochmurno",
        bg: "from-gray-600/30 to-amber-500/30",
    },
    rain: {
        label: "Deszczowo",
        bg: "from-gray-600/30 to-sky-700/30",
    },
    night: {
        label: "Bezchmurna noc",
        bg: "from-cyan-500/30 to-blue-600/30",
    },
};

// Komponent pojedynczej chmury 3D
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

// Słońce 3D
function Sun3D({ position = [-2, 0.5, -0.5], scale = 1 }) {
    const sunRef = useRef();

    useFrame(({ clock }) => {
        const t = clock.getElapsedTime();
        if (sunRef.current) sunRef.current.rotation.y = t * 0.4;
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

// Krople deszczu w 3D
function Rain3D() {
    const count = 90;
    const meshRefs = useRef([]);

    const particles = useMemo(() => {
        return Array.from({ length: count }, () => ({
            x: (Math.random() - 0.5) * 8,
            y: (Math.random() - 0.5) * 4,
            z: (Math.random() - 0.5) * 2.5,
            speed: 4 + Math.random() * 2.5,
        }));
    }, [count]);

    useFrame((_, delta) => {
        particles.forEach((p, i) => {
            const mesh = meshRefs.current[i];
            if (!mesh) return;

            mesh.position.y -= p.speed * delta;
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
                    rotation={[0, 0, -0.2]}
                >
                    <cylinderGeometry args={[0.015, 0.015, 0.35, 8]} />
                    <meshStandardMaterial color="#7dd3fc" emissive="#38bdf8" emissiveIntensity={0.6} />
                </mesh>
            ))}
        </group>
    );
}

// Główna scena 3D zależna od pogody
function WeatherScene({ weather }) {
    return (
        <>
            <ambientLight intensity={weather === "night" ? 0.35 : 0.75} />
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
                    <Rain3D />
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
        <div className={`relative flex flex-col justify-between w-full h-52 md:h-64 xl:h-80 p-4 rounded-3xl xl:rounded-[40px] border border-white/20 backdrop-blur-md shadow-2xl transition-all duration-700 bg-gradient-to-br ${current.bg} text-white overflow-hidden`}>
            
            <div className="absolute inset-0 z-10 pointer-events-none">
                <Canvas camera={{ position: [0, 0, 5.2], fov: 42 }} dpr={[1, 2]}>
                    <WeatherScene weather={weather} />
                </Canvas>
            </div>

            <div className="flex justify-between items-center gap-3 relative z-20">
                <span className="font-bold tracking-wider xl:tracking-widest uppercase text-xs sm:text-sm lg:text-base xl:text-xl text-white/80">
                    Warunki atmosferyczne
                </span>
                <span className="shrink-0 px-3 xl:px-4 py-1 rounded-full bg-white/15 border border-white/15 text-xs xl:text-sm font-medium backdrop-blur-sm">
                    {current.label}
                </span>
            </div>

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