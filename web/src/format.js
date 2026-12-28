// Hundredths, rounded the same way as formatTime() in lib/core/finish_gate.cpp.
export const formatTime = (ms) => (Math.round(ms / 10) / 100).toFixed(2);
export const formatRunning = (ms) => (Math.floor(ms / 100) / 10).toFixed(1);
export const decimal = (n, digits) => n.toFixed(digits).replace(".", ",");

export const MODES = { fly: "З ходу", beam: "Зі старту" };
export const describeRun = (r) => `${r.distance} м, ${MODES[r.mode].toLowerCase()}`;
