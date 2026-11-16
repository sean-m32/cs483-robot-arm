// this is also based on the PROTOCOL.md file and the camera vision variables needed

export type RosLog = { level: number; name: string; msg: string; stamp: { sec: number; nanosec: number }; };

export type DetectedObject = {
  color: string;
  shape: string;
  pixel_x: number;
  pixel_y: number;
  box_x: number;
  box_y: number;
  box_width: number;
  box_height: number;
  depth_valid: boolean;
  depth_m: number;
  distance_m: number;
  position: { x: number; y: number; z: number };
  num_corners: number;
  fine_corners: number;
  aspect: number;
  circularity: number;
  solidity: number;
};

export type DetectedObjectArray = { objects: DetectedObject[] };