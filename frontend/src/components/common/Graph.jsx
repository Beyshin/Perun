import {Chart} from 'react-chartjs-2';

import {
    Chart as ChartJS,
    CategoryScale,
    LinearScale,
    PointElement,
    LineElement,
    Title,
    Tooltip,
    Legend,
} from 'chart.js';
import { useHomeState } from '../../contexts/HomeStateContext';

ChartJS.register(
    CategoryScale,
    LinearScale,
    PointElement,
    LineElement,
    Title,
    Tooltip,
    Legend
);


export default function Graph({type, data, title = ""}) {
    const { weatherTheme } = useHomeState()
    
    const options = {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
            title: {
                display: Boolean(title),
                text: title,
                color: '#111827',
                font: { size: 36, weight: 'bold' },
                padding: { bottom: 6 },
            },
            legend: {
                position: 'top',
                labels: { color: '#1f2937', font: { size: 30, weight: 'bold' } }
            },
            tooltip: {
                titleFont: { size: 32, weight: 'bold' },
                bodyFont: { size: 30, weight: 'bold' },
                padding: 14,
                cornerRadius: 12,
                displayColors: true,
                boxWidth: 20,
                boxHeight: 20,
                boxPadding: 5,
                backgroundColor: 'rgba(17, 24, 39, 0.85)',
    },
        },
        elements: {
        line: {
            borderWidth: 7,
            tension: 0.3,
        },
        point: {
            radius: 10,
            hoverRadius: 15,
        },
    },
        scales: {
            y: {
                beginAtZero: false,
                title: { display: true, text: 'Wartość', color: '#000000', font: { size: 40, weight: 'bold'}, },
                ticks: { color: '#1f2937', font: { size: 20, weight: 'bold'} },
                grid: { color: 'rgba(255, 255, 255, 0.25)' }
            },
            x: {
                title: { display: true, text: 'Czas', color: '#374151', font: { size: 40, weight: 'bold'} },
                ticks: { color: '#1f2937', font: { size: 20, weight: 'bold'} },
                grid: { color: 'rgba(255, 255, 255, 0.25)' }
            }
        }
    };

    return (
        <div className={`flex-1 min-w-[350px] sm:h-100 h-200 bg-gradient-to-br ${weatherTheme.bgGraph} backdrop-blur-md rounded-xl shadow-sm p-6 border border-white/40`}>
            <Chart type={type} data={data} options={options} />
        </div>
    );
}