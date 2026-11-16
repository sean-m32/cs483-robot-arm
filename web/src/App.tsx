// import { useEffect } from 'react'
// import heroImg from './assets/hero.png'
// import reactLogo from './assets/react.svg'
// import viteLogo from './assets/vite.svg'
// import './App.css'
// import * as ROSLIB from 'roslib';
// import type { RosLog } from './types/ros';
import { useRosbridge } from './connections/useRosBridge';
import { useCrow } from './connections/useCrow'


function App() {
  // const [count, setCount] = useState(0)
  
  const { status, detections, logs } = useRosbridge();
  const crow = useCrow();

  return (
    <main>
      <h1 className="text-3xl font-bold text-blue-500">hello</h1>
      <p>rosbridge: {status}, {detections.length} objects, and {logs.length} warnings</p>
      <p>
        crow: {crow.status}, arm: {crow.arm?.state}
      </p>
      <button className="bg-blue-500" onClick={() => crow.send({ type: 'home' })}>Home</button>
    </main>
  )
}

export default App
