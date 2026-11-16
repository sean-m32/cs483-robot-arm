import { useState } from 'react'
// import heroImg from './assets/hero.png'
// import reactLogo from './assets/react.svg'
// import viteLogo from './assets/vite.svg'
// import './App.css'
// import * as ROSLIB from 'roslib';
// import type { RosLog } from './types/ros';
import { useRosbridge } from './connections/useRosBridge';
import { useCrow } from './connections/useCrow'
import { CAMERA_URL } from './config';


function App() {
  // const [count, setCount] = useState(0)
  
  const { status, detections, logs } = useRosbridge();
  const crow = useCrow();
  const [x, setX] = useState('0.10');
  const [y, setY] = useState('0.00');
  const [z, setZ] = useState('0.15');

  return (
    <main>
      {/* <h1 className="text-3xl font-bold text-blue-500">hello</h1> */}
      <p>rosbridge: {status}, {detections.length} objects, and {logs.length} warnings</p>
      <p>
        crow: {crow.status}, arm: {crow.arm?.state}
      </p>
      <button className='bg-blue-500 disabled:opacity-40 disabled:cursor-not-allowed' onClick={() => crow.send({ type: 'home' })} disabled={crow.status !== 'connected'}>Home</button>
      <button className='bg-red-600' onClick={() => crow.send({ type: 'estop' })}>E-STOP</button>
      <img src={CAMERA_URL} alt="camera feed" className="w-full max-w-2xl" />
      {crow.lastError && <p>Error: {crow.lastError}</p>}
      <ul>
        {detections.map((d, i) => (
          <li key={i}>
            {d.color} {d.shape}: {d.depth_valid ? `${d.distance_m.toFixed(2)} m` : 'no depth'}
          </li>
        ))}
      </ul>

      {crow.arm && (
        <p>
          Arm: {crow.arm.state}, pose ({crow.arm.pose.x.toFixed(2)}, {crow.arm.pose.y.toFixed(2)}, {crow.arm.pose.z.toFixed(2)}), gripper {crow.arm.gripper}
        </p>
      )}
      <label>x (m) <input type="number" step="0.01" value={x} onChange={(e) => setX(e.target.value)} /></label>
      <label>y (m)<input type="number" step="0.01" value={y} onChange={(e) => setY(e.target.value)} /></label>
      <label>z (m)<input type="number" step="0.01" value={z} onChange={(e) => setZ(e.target.value)} /></label>
      <button className='bg-purple-400 disabled:opacity-40 disabled:cursor-not-allowed' onClick={() => crow.send({ type: 'move', x: Number(x), y: Number(y), z: Number(z) })} disabled={crow.status !== 'connected'}>
        Move
      </button>
      <button className='bg-pink-500 disabled:opacity-40 disabled:cursor-not-allowed' onClick={() => crow.send({ type: 'gripper', open: true })} disabled={crow.status !== 'connected'}>Open Gripper</button>
      <button className='bg-green-500 disabled:opacity-40 disabled:cursor-not-allowed' onClick={() => crow.send({ type: 'gripper', open: false })} disabled={crow.status !== 'connected'}>Close Gripper</button>
    </main>
  )
}

export default App
