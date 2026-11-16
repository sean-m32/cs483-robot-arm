// this is lwk based on the PROTOCOL.md file
export type ArmCommand =
    | { type: 'move'; x: number; y: number; z: number }
    | { type: 'home' }
    | { type: 'gripper'; open: boolean }
    | { type: 'estop' }
    | { type: 'heartbeat' }

export type ArmStatus = {
  type: 'status';
  state: 'idle' | 'moving' | 'stopped' | 'error';
  pose: { x: number; y: number; z: number };
  gripper: 'open' | 'closed';
};

export type ArmError = { type: 'error'; message: string };

export type ArmMessage = ArmStatus | ArmError;