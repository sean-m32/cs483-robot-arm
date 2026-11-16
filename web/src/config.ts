const host = window.location.hostname;
export const ROSBRIDGE_URL = `ws://${host}:9090`;
export const CROW_URL = `ws://${host}:18080/robot-control`
export const CAMERA_URL = `http://${host}:8080/stream?topic=/debug_image&type=mjpeg`