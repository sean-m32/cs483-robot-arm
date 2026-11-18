const host = window.location.hostname;
export const ROSBRIDGE_URL = `ws://${host}:9090`;
export const CROW_URL = `ws://${host}:18080/robot-control`
// export const CAMERA_URL = `http://${host}:8080/stream?topic=/debug_image&type=mjpeg`
// const stream = (topic: string) =>
//   `http://${host}:8080/stream?topic=${topic}&type=mjpeg`;
const stream = (topic: string) =>
  `http://${host}:8080/stream?topic=${topic}&type=mjpeg&width=960&height=540&quality=60`;

export const DEBUG_FEED_URL = stream('/debug_image');
export const RAW_FEED_URL = stream('/camera/color/image_raw');
export const HEARTBEAT_MS = 250;
// export const SNAPSHOT_URL = 'http://localhost:8080/snapshot?topic=/debug_image';