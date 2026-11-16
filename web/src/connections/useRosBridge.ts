import { useEffect, useState } from 'react';
import * as ROSLIB from 'roslib';
import { ROSBRIDGE_URL } from '../config';
import type { RosLog, DetectedObject, DetectedObjectArray } from '../types/ros';

export type ConnStatus = 'connecting' | 'connected' | 'disconnected';

export function useRosbridge() {
  const [status, setStatus] = useState<ConnStatus>('connecting');
  const [detections, setDetections] = useState<DetectedObject[]>([]);
  const [logs, setLogs] = useState<RosLog[]>([]);
  const [lastUpdate, setLastUpdate] = useState<number | null>(null);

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
    if (msg.level >= 40) {
        console.error(msg.name, msg.msg);
    }else if (msg.level >= 30){
        // console.warn(msg.name, msg.msg);
        setLogs(prev => [msg, ...prev].slice(0, 50));
    }
    });

    const detectionsTopic = new ROSLIB.Topic<DetectedObjectArray>({
        ros,
        name: '/detections',
        messageType: 'color_shape_detector/msg/DetectedObjectArray',
    });
    detectionsTopic.subscribe((msg) => {
        setDetections(msg.objects);
        setLastUpdate(Date.now());
    });

    return () => {
        rosout.unsubscribe();
        detectionsTopic.unsubscribe();
        ros.close();
    };
  }, []);

  return { status, detections, logs, lastUpdate };
}