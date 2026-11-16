import { useCallback, useEffect, useRef, useState } from 'react';
import { CROW_URL, HEARTBEAT_MS } from '../config';
import type { ArmCommand, ArmMessage, ArmStatus } from '../types/arm';
import type { ConnStatus } from './useRosBridge';

export function useCrow() {
  const wsRef = useRef<WebSocket | null>(null);
  const [status, setStatus] = useState<ConnStatus>('connecting');
  const [arm, setArm] = useState<ArmStatus | null>(null);
  const [lastError, setLastError] = useState<string | null>(null);

  useEffect(() => {
    const ws = new WebSocket(CROW_URL);
    wsRef.current = ws;

    ws.onopen = () => setStatus('connected');
    ws.onclose = () => { setStatus('disconnected'); setArm(null); };
    ws.onerror = () => setStatus('disconnected');

    ws.onmessage = (e) => {
      const msg = JSON.parse(e.data) as ArmMessage;
      if (msg.type == 'status'){
        setArm(msg);
      }
      if (msg.type == 'error'){
        setLastError(msg.message);
      }
    };

    const heartbeat = setInterval(() => {
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ type: 'heartbeat' }));
      }
    }, HEARTBEAT_MS);

    return () => {
      clearInterval(heartbeat);
      ws.close(1000, 'ui closed successfully');
    };
  }, []);

  const send = useCallback((cmd: ArmCommand) => {
    const ws = wsRef.current;
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify(cmd));
    }
  }, []);

  return { status, arm, lastError, send };
}