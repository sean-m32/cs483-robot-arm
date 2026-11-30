import { useState, useEffect } from 'react'
// import heroImg from './assets/hero.png'
// import reactLogo from './assets/react.svg'
// import viteLogo from './assets/vite.svg'
// import './App.css'
// import * as ROSLIB from 'roslib';
// import type { RosLog } from './types/ros';
import { useRosbridge, type ConnStatus } from './connections/useRosBridge';
import { useCrow } from './connections/useCrow'
import { DEBUG_FEED_URL, RAW_FEED_URL, HEARTBEAT_MS } from './config';
// import { useFeedHealth } from './connections/useFeedHealth';

function StatusBadge({ label, status, detail }: { label: string; status: ConnStatus; detail?: string }) {
  const styles = {
    connected:    { pill: 'bg-emerald-400/15 border-emerald-400/50 text-emerald-100', dot: 'bg-emerald-400', word: 'Live' },
    connecting:   { pill: 'bg-amber-400/15 border-amber-400/50 text-amber-100',       dot: 'bg-amber-400',   word: 'Connecting' },
    disconnected: { pill: 'bg-zinc-400/15 border-zinc-400/40 text-zinc-200',          dot: 'bg-zinc-400',    word: 'Offline' },
  }[status];

  return (
    <span className={`flex justify-between items-center gap-2.5 rounded-full border px-4 py-1.5 text-sm font-medium ${styles.pill}`}>
      <span className={`h-2 w-2 rounded-full ${styles.dot}`} />
      {label}: {styles.word}
      {detail && <span className="opacity-70">{detail}</span>}
    </span>
  );
}

// this will need to be changed according to ranges.json in the ros folder
const COLORS = ['red', 'green', 'blue', 'yellow'] as const;
type Bucket = 'left' | 'right';
const SWATCH: Record<string, string> = {
  red: 'bg-red-500', green: 'bg-green-500', blue: 'bg-blue-500', yellow: 'bg-yellow-400',
};
//the default behavior of red -> left, everything else -> right
const DEFAULT_BUCKETS: Record<string, Bucket> = {
  red: 'left', green: 'right', blue: 'right', yellow: 'right',
};

function App() {
  const [buckets, setBuckets] = useState<Record<string, Bucket>>(DEFAULT_BUCKETS);
  const bucketFor = (color: string): Bucket => buckets[color] ?? 'right';
  const [termTab, setTermTab] = useState<'warnings' | 'arm'>('warnings');
  // const [count, setCount] = useState(0)
  
  const { status, detections, logs, lastUpdate, fps } = useRosbridge();
  const [now, setNow] = useState(0);
  useEffect(() => {
    const tick = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(tick);
  }, []);
  const cameraStatus: ConnStatus = lastUpdate && now - lastUpdate < 3000 ? 'connected' : 'disconnected';
  const lastSeen = lastUpdate ? `${Math.max(0, (now - lastUpdate) / 1000).toFixed(1)} s ago` : 'never';
  const [feed, setFeed] = useState<'contours' | 'raw'>('contours');
  const [mode, setMode] = useState<'manual' | 'sort'>('manual');
  const feedUrl = feed === 'contours' ? DEBUG_FEED_URL : RAW_FEED_URL;
  // const feedOk = useFeedHealth(); 
  const crow = useCrow();
  const offline = crow.status !== 'connected' || crow.arm?.state === 'stopped';
  const busy = crow.arm?.state === 'moving' || crow.arm?.state === 'sorting';
  const target = detections.find(d => d.depth_valid);
  const [x, setX] = useState('0')
  const [y, setY] = useState('-3');
  const [z, setZ] = useState('5');

  return (
    <main className='bg-[#500000] text-white min-h-screen py-3'>
      {/* this is going to be for the navbar */}
      <div className='bg-[#3A0000] mx-5 my-3 rounded-full border-3 border-[#5a2424]'>
        <div className='m-3 mx-5.5 flex flex-row gap-5 justify-between items-center'>
          <p className='items-left font-bold text-2xl'>Robotics Team</p>
          <div className='flex flex-row gap-7 '>
            <StatusBadge label="Vision" status={status} />
            <StatusBadge label="Arm" status={crow.status} />
            <StatusBadge
              label="Camera"
              status={cameraStatus}
              detail={cameraStatus === 'connected' ? `${fps.toFixed(1)} fps` : undefined}
            />
          </div>
          <button onClick={() => crow.send({ type: 'estop' })}
            className='bg-red-700 p-3 mr-4 rounded-2xl font-extrabold border-3 border-[#ffed4a] transition hover:bg-red-600 active:scale-95'>
            E-STOP
          </button>
        </div>
        
      </div>
      <div className='grid grid-cols-3 text-center gap-2'>

        {/* this is going to be the camera live feed */}
        <div className='bg-[#3A0000] m-4 rounded-2xl col-span-2 py-2 border-3 border-[#5a2424]'>
          <div className='flex flex-row gap-5 justify-between items-center mx-7 mt-2 mb-4'>
            <h1 className='font-light text-left text-lg'>LIVE FEED</h1>
            <div className='flex gap-1 rounded-full border border-[#8C3A3A] bg-[#2A0000] p-1'>
              <button onClick={() => setFeed('contours')}
                className={`rounded-full px-2 py-1 text-sm transition ease-in-out duration-375 hover:ease-in-out hover:duration-375 ${feed === 'contours' ? 'bg-[#6B1A1A] text-white' : 'text-[#D6C3C3] hover:text-white'}`}>
                Contours
              </button>
              <button onClick={() => setFeed('raw')}
                className={`rounded-full px-3 py-1 text-sm transition ease-in-out duration-375 hover:ease-in-out hover:duration-375 ${feed === 'raw' ? 'bg-[#6B1A1A] text-white' : 'text-[#D6C3C3] hover:text-white'}`}>
                Raw
              </button>
            </div>
          </div>
          <div className='relative mx-5 mb-5 aspect-video overflow-hidden rounded-2xl border border-dashed border-[#8C3A3A] bg-[#2A0000]'>
            {/* this is for camera feed placeholder */}
            <div className='absolute inset-0 flex flex-col items-center justify-center gap-1 text-[#D6C3C3]'>
              <p className='font-medium'>No feed to show</p>
              <p className='font-mono text-xs opacity-70'>
                waiting for {feed === 'contours' ? '/debug_image' : '/camera/color/image_raw'}
              </p>
            </div>
            <img src={feedUrl} key={feedUrl} alt="camera feed" className="absolute inset-0 h-full w-full object-contain" />
            {/* {!feedOk && (
              <div className="absolute inset-0 flex flex-col items-center justify-center bg-black/70">
                <p className="font-bold">Feed stalled</p>
                <p className="text-sm opacity-70">restart start-pi-services.sh</p>
              </div>
            )} */}
            {/* this is the little badge showing which file is being shown */}
            <span className='absolute right-4 top-3 flex items-center gap-2 rounded-md bg-black/50 px-2 py-1 font-mono text-xs text-[#D6C3C3]'>
              <span className={`h-2 w-2 rounded-full ${cameraStatus === 'connected' ? 'bg-[#35ff46]' : 'bg-zinc-500'}`} />
              {feed === 'contours' ? '/debug_image' : '/camera/color/image_raw'}
            </span>  
          </div>     
        </div>

        {/* this is going to be the arm control panel */}
        <div className='bg-[#3A0000] m-4 rounded-2xl col-span-1 py-2 border-3 border-[#5a2424]'>
          <div className='flex flex-row justify-between items-center'>
            <h1 className='font-light text-left text-lg mx-7 mt-2 mb-4'>ARM CONTROL</h1>
            <div className='flex gap-1 rounded-full border border-[#8C3A3A] bg-[#2A0000] p-1 mx-5'>
              <button onClick={() => setMode('manual')}
                className={`rounded-full px-2 py-1 text-sm transition ease-in-out duration-375 hover:ease-in-out hover:duration-375 ${mode === 'manual' ? 'bg-[#6B1A1A] text-white' : 'text-[#D6C3C3] hover:text-white'}`}> 
                Movement
              </button>
              <button onClick={() => setMode('sort')}
                className={`rounded-full px-2 py-1 text-sm transition ease-in-out duration-375 hover:ease-in-out hover:duration-375 ${mode === 'sort' ? 'bg-[#6B1A1A] text-white' : 'text-[#D6C3C3] hover:text-white'}`}>
                Sorting
              </button>
            </div>
          </div>
          
          
          <div className='flex flex-col gap-6 mx-7 mb-4 text-left font-extralight text-md'>           
            {mode === 'manual' ? (
              <div>
                <div >
                  <p className='my-2'>Current Pose:</p>
                  <div className='grid grid-cols-3 text-left gap-5'>
                    <div className='bg-[#2A0000] rounded-2xl py-2.5'>
                      <p className='px-4 text-white/60 text-sm'>X (in)</p>
                      <p className='px-4 text-3xl font-semibold'>{crow.arm ? crow.arm.pose.x.toFixed(2) : '—'}</p>
                    </div>
                    <div className='bg-[#2A0000] rounded-2xl py-2.5'>
                      <p className='px-4 text-white/60 text-sm'>Y (in)</p>
                      <p className='px-4 text-3xl font-semibold'>{crow.arm ? crow.arm.pose.y.toFixed(2) : '—'}</p>
                    </div>
                    <div className='bg-[#2A0000] rounded-2xl py-2.5'>
                      <p className='px-4 text-white/60 text-sm'>Z (in)</p>
                      <p className='px-4 text-3xl font-semibold'>{crow.arm ? crow.arm.pose.z.toFixed(2) : '—'}</p>
                    </div>
                  </div>
                </div>
                <p className='pt-3'>Target Position:</p>
                <p className='text-xs font-light text-white/50 pb-2'>Select each box to type desired coordinate position</p>
                <div className='grid grid-row-3 text-center gap-3'>
                  {/* <div className='grid grid-cols-3 text-left pt-2.5'>
                    <span className=' text-white/60'>X</span>
                    <span className=' text-white/60'>Y</span>
                    <span className=' text-white/60'>Z</span>
                  </div>
                  <div className='grid grid-cols-3 text-left gap-3'>
                    <p className='py-6 text-white/60 bg-[#6B1A1A] rounded-xl border-3 border-[#5a2424]'></p>
                    <p className='py-6 text-white/60 bg-[#6B1A1A] rounded-xl border-3 border-[#5a2424]'></p>
                    <p className='py-6 text-white/60 bg-[#6B1A1A] rounded-xl border-3 border-[#5a2424]'></p>
                  </div> */}
                  <div className='grid grid-cols-3 gap-3 text-left'>
                    <label className='flex flex-col gap-1 text-white/60 '>
                      X (inches)
                      <input type="number" step="0.5" value={x} onChange={(e) => setX(e.target.value)}
                        className='w-full rounded-xl border-3 border-[#5a2424] bg-[#6B1A1A] px-3 py-3 text-white [appearance:textfield] [&::-webkit-inner-spin-button]:appearance-none [&::-webkit-outer-spin-button]:appearance-none' />
                    </label>
                    <label className='flex flex-col gap-1 text-white/60'>
                      Y (inches)
                      <input type="number" step="0.5" value={y} onChange={(e) => setY(e.target.value)}
                        className='w-full rounded-xl border-3 border-[#5a2424] bg-[#6B1A1A] px-3 py-3 text-white [appearance:textfield] [&::-webkit-inner-spin-button]:appearance-none [&::-webkit-outer-spin-button]:appearance-none' />
                    </label>
                    <label className='flex flex-col gap-1 text-white/60'>
                      Z (inches)
                      <input type="number" step="0.5" value={z} onChange={(e) => setZ(e.target.value)}
                        className='w-full rounded-xl border-3 border-[#5a2424] bg-[#6B1A1A] px-3 py-3 text-white [appearance:textfield] [&::-webkit-inner-spin-button]:appearance-none [&::-webkit-outer-spin-button]:appearance-none' />
                    </label>
                  </div>
                  <button
                    disabled={offline}
                    onClick={() => crow.send({ type: 'move', x: Number(x), y: Number(y), z: Number(z) })}
                    className='bg-[#44aaad] text-black rounded-2xl py-2 text-xl font-semibold transition hover:bg-[#5CE1E6] disabled:opacity-40 disabled:cursor-not-allowed'>
                    Move to target
                  </button>
                  <div className='grid grid-cols-3 gap-3'>
                    <button disabled={offline} onClick={() => crow.send({ type: 'home' })}
                      className='bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl py-2.5 transition hover:bg-[#6B1A1A] disabled:opacity-40 disabled:cursor-not-allowed'>
                      Home
                    </button>
                    <button disabled={offline} onClick={() => crow.send({ type: 'gripper', open: true })}
                      className='bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl py-2.5 transition hover:bg-[#6B1A1A] disabled:opacity-40 disabled:cursor-not-allowed'>
                      Open Gripper
                    </button>
                    <button disabled={offline} onClick={() => crow.send({ type: 'gripper', open: false })}
                      className='bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl py-2.5 transition hover:bg-[#6B1A1A] disabled:opacity-40 disabled:cursor-not-allowed'>
                      Close Gripper
                    </button>
                  </div>
                  <div className='flex flex-row gap-5 justify-between items-center bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl'>
                    <p className='mx-4 my-2'>Gripper Status: </p>
                    <p className='mx-4 text-[#5CE1E6] font-bold uppercase'>{crow.arm?.gripper ?? '—'}</p>
                  </div>
                </div>
              </div>
            ) : (
              <div className='flex flex-col gap-3'>
                <p>Target Object:</p>
                <div className='bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl px-4 py-3'>
                  {target ? (
                    <>
                      <p className='text-xl font-semibold capitalize'>{target.color} {target.shape}</p>
                      <p className='text-sm text-white/60'>
                        → <span className='uppercase'>{bucketFor(target.color)}</span> bucket
                      </p>
                    </>
                  ) : (
                    <p className='text-white/50'>No valid object in view</p>
                  )}
                </div>

                {/*  this assigns the buckets and their colors*/}
                <p className='pt-1'>Bucket Assignment:</p>
                <p className='text-xs text-white/50 -mt-2'>Pick where each color gets sorted.</p>
                <div className='flex flex-col gap-2'>
                  {[...COLORS].map(c => (
                    <div key={c}
                      className={`flex justify-between items-center bg-[#2A0000] border-3 rounded-2xl px-4 py-1.5 ${target?.color === c ? 'border-[#5CE1E6]' : 'border-[#5a2424]'}`}>
                      <span className='flex items-center gap-2 capitalize'>
                        <span className={`h-3 w-3 rounded-full ${SWATCH[c] ?? 'bg-zinc-400'}`} />
                        {c}
                      </span>
                      <div className='flex gap-1 rounded-full border border-[#8C3A3A] bg-[#1a0000] p-1'>
                        {(['left', 'right'] as const).map(b => (
                          <button key={b} disabled={busy}
                            onClick={() => setBuckets(prev => ({ ...prev, [c]: b }))}
                            className={`rounded-full px-3 py-0.5 text-sm capitalize transition disabled:cursor-not-allowed ${buckets[c] === b ? 'bg-[#6B1A1A] text-white' : 'text-[#D6C3C3] hover:text-white'}`}>
                            {b}
                          </button>
                        ))}
                      </div>
                    </div>
                  ))}
                </div>
                <p className='text-xs text-white/50'>Press Home, wait ~3 s for a fresh detection, then Sort.</p>
                <div className='grid grid-cols-2 gap-3'>
                  <button disabled={offline || busy} onClick={() => crow.send({ type: 'home' })}
                    className='bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl py-2.5 transition hover:bg-[#6B1A1A] disabled:opacity-40 disabled:cursor-not-allowed'>
                    Home
                  </button>
                  <button disabled={offline || busy || !target}
                    onClick={() => target && crow.send({ type: 'sort', x: target.position.x, y: target.position.y, z: target.position.z, color: target.color, bucket: bucketFor(target.color) })}
                    className='bg-[#44aaad] text-black rounded-2xl py-2.5 text-xl font-semibold transition hover:bg-[#5CE1E6] disabled:opacity-40 disabled:cursor-not-allowed'>
                    Sort
                  </button>
                </div>
              </div>
            )}

            <div className='text-white/60 text-sm'>
              <p>Controls disable automatically when the arm link drops.</p>
              <p>E-STOP always stays live.</p>
            </div>
          </div>     
        </div>
      </div>

      {/* this is for the system details and any terminal warnings n such */}
      <div className='grid grid-cols-6 text-center gap-2'>
        <div className='col-span-2 bg-[#3A0000] m-4 rounded-2xl py-2 border-3 border-[#5a2424]'>
          <h1 className='font-light text-left text-lg mx-7 mt-2 mb-4'>SYSTEM INFO</h1>
          <div className='flex flex-row gap-5 justify-between items-center bg-[#2A0000] border-3 border-[#5a2424] rounded-2xl mx-4'>
            <p className='mx-4 my-2'>Arm State: </p>
            <p className={`mx-4 font-bold uppercase ${crow.arm?.state === 'stopped' ? 'text-[#ff0000]' : 'text-[#5CE1E6]'}`}>
              {crow.arm?.state ?? '—'}
            </p>
          </div>
          <div className='flex flex-row gap-5 justify-between items-center mx-4'>
            <p className='mx-4 my-2 text-white/70'>Last detection </p>
            <p className='mx-4 font-semibold'>{lastSeen ?? '—'}</p>
          </div>
          <div className='flex flex-row gap-5 justify-between items-center mx-4'>
            <p className='mx-4 my-2 text-white/70'>Objects in view </p>
            <p className='mx-4 font-semibold'>{detections.length}</p>
          </div>
          <div className='flex flex-row gap-5 justify-between items-center mx-4'>
            <p className='mx-4 my-2 text-white/70'>Heartbeat </p>
            <p className='mx-4 font-semibold'>{offline ? 'stopped' : `${HEARTBEAT_MS} ms`}</p>
          </div>
        </div>

        {/* I want to make this look like a VSCode terminal lol */}
        <div className='col-span-4 m-4 flex flex-col overflow-hidden rounded-2xl border-3 border-[#5a2424] bg-[#1a0000] text-left'>
          <div className='flex items-center gap-6 border-b border-[#5a2424] bg-[#2A0000] px-5 py-2 text-xs uppercase tracking-wider'>
            {/* tabs, VSCode style: active tab gets the underline */}
            <button onClick={() => setTermTab('warnings')}
              className={`uppercase tracking-wider pb-0.5 border-b-2 transition ${termTab === 'warnings' ? 'text-white border-[#5CE1E6]' : 'text-white/50 border-transparent hover:text-white'}`}>
              Terminal Output
            </button>
            <button onClick={() => setTermTab('arm')}
              className={`uppercase tracking-wider pb-0.5 border-b-2 transition ${termTab === 'arm' ? 'text-white border-[#5CE1E6]' : 'text-white/50 border-transparent hover:text-white'}`}>
              Arm Commands
            </button>
            <span className='ml-auto text-white/50'>
              {termTab === 'warnings' ? `${logs.length} warnings/errors` : `${crow.armLog.length} commands`}
            </span>
            {termTab === 'arm' && crow.armLog.length > 0 && (
              <button onClick={crow.clearArmLog} className='uppercase tracking-wider text-white/50 hover:text-white'>Clear</button>
            )}
          </div>

          {/* output */}
          <div className='flex h-56 flex-col-reverse overflow-y-auto px-5 py-3 font-mono text-xs leading-relaxed [scrollbar-width:thin] [scrollbar-color:#6B1A1A_transparent]'>
            {termTab === 'arm' ? (
              crow.armLog.length === 0 ? (
                <p className='text-white/40'>$ no arm commands yet.</p>
              ) : (
                crow.armLog.map((l, i) => (
                  <p key={i} className='whitespace-pre-wrap'>
                    <span className='text-white/40'>{new Date(l.time).toLocaleTimeString()} </span>
                    <span className={l.message.startsWith('ERROR') ? 'font-bold text-red-400' : 'text-[#5CE1E6]'}>
                      {l.message}
                    </span>
                  </p>
                ))
              )
            ) : logs.length === 0 ? (
              <p className='text-white/40'>$ no warnings. all systems good.</p>
            ) : (
              logs.map((l, i) => (
                <p key={i} className='whitespace-pre-wrap'>
                  <span className='text-white/40'>{new Date(l.stamp.sec * 1000).toLocaleTimeString()} </span>
                  <span className={l.level >= 40 ? 'font-bold text-red-400' : 'font-bold text-amber-300'}>
                    {l.level >= 50 ? '[FATAL]' : l.level >= 40 ? '[ERROR]' : '[WARN] '}
                  </span>
                  <span className='text-[#5CE1E6]'> {l.name}</span>
                  <span className='text-white/85'>: {l.msg}</span>
                </p>
              ))
            )}
          </div>
        </div>
      </div>


      {/* <p>rosbridge: {status}, {detections.length} objects, and {logs.length} warnings</p>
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
      <button className='bg-green-500 disabled:opacity-40 disabled:cursor-not-allowed' onClick={() => crow.send({ type: 'gripper', open: false })} disabled={crow.status !== 'connected'}>Close Gripper</button> */}
    </main>
  )
}

export default App