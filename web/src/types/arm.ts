// this is lwk based on the PROTOCOL.md file
export type ArmCommand =
    | { type: 'move'; x: number; y: number; z: number }
    | { type: 'home' }
    | { type: 'gripper'; open: boolean }
    | { type: 'estop' }
    | { type: 'heartbeat' }
    | { type: 'sort'; x: number; y: number; z: number; color: string }

export type ArmStatus = {
  type: 'status';
  state: 'idle' | 'sorting' | 'moving' | 'stopped' | 'error';
  pose: { x: number; y: number; z: number };
  gripper: 'open' | 'closed';
};

export type ArmError = { type: 'error'; message: string };

export type ArmMessage = ArmStatus | ArmError;