import { useEffect, useRef, useState } from 'react';
import * as ROSLIB from 'roslib';
import { ROSBRIDGE_URL } from '../config';
import type { RosLog, DetectedObject, DetectedObjectArray } from '../types/ros';

export type ConnStatus = 'connecting' | 'connected' | 'disconnected';

export function useRosbridge() {
  const [status, setStatus] = useState<ConnStatus>('connecting');
  const [detections, setDetections] = useState<DetectedObject[]>([]);
  const [logs, setLogs] = useState<RosLog[]>([]);
  const [lastUpdate, setLastUpdate] = useState<number | null>(null);
  const [fps, setFps] = useState(0);
  const stamps = useRef<number[]>([]);

  useEffect(() => {
    const ros = new ROSLIB.Ros({ url: ROSBRIDGE_URL });
    ros.on('connection', () => setStatus('connected'));
    ros.on('error', () => setStatus('disconnected'));
    ros.on('close', () => setStatus('disconnected'));

    const rosout = new ROSLIB.Topic<RosLog>({
        ros,
        name: '/rosout',
        messageType: 'rcl_interfaces/msg/Log',
    });
    rosout.subscribe((msg) => {
        if (msg.level >= 30) {
            setLogs(prev => [msg, ...prev].slice(0, 50));
        }
    });

    const detectionsTopic = new ROSLIB.Topic<DetectedObjectArray>({
        ros,
        name: '/detections',
        messageType: 'color_shape_detector/msg/DetectedObjectArray',
    });
    detectionsTopic.subscribe((msg) => {
        const t = Date.now();
        setDetections(msg.objects);
        setLastUpdate(t);

        stamps.current = [...stamps.current, t].slice(-10);
        const s = stamps.current;
        if (s.length >= 2) {
            setFps(((s.length - 1) * 1000) / (s[s.length - 1] - s[0]));
        }
    });

    return () => {
        rosout.unsubscribe();
        detectionsTopic.unsubscribe();
        ros.close();
    };
  }, []);

  return { status, detections, logs, lastUpdate, fps };
}