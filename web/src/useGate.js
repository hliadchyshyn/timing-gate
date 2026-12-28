import { useCallback, useEffect, useRef, useState } from "react";

const RETRY_MIN_MS = 500, RETRY_MAX_MS = 5000;

// The WebSocket link to the finish gate. Reconnects by itself, for example
// after the phone was locked. onError gets messages meant for the user.
export function useGate(onError) {
  const [online, setOnline] = useState(false);
  const [status, setStatus] = useState(null);
  const [gates, setGates] = useState(null);
  const [history, setHistory] = useState(null);
  const socket = useRef(null);
  const report = useRef(onError);
  report.current = onError;

  const send = useCallback((message) => {
    if (socket.current?.readyState !== WebSocket.OPEN) {
      report.current("Немає зв'язку з фінішними воротами");
      return false;
    }
    socket.current.send(JSON.stringify(message));
    return true;
  }, []);

  useEffect(() => {
    let retry = RETRY_MIN_MS, timer, closed = false;
    const receive = {
      status: (m) => setStatus({ ...m, startedAt: performance.now() - (m.elapsedMs || 0) }),
      gates: setGates,
      history: (m) => setHistory(m.runs),
      error: (m) => report.current(m.text),
    };
    const connect = () => {
      const ws = new WebSocket(`ws://${location.host}/ws`);
      socket.current = ws;
      ws.onopen = () => {
        retry = RETRY_MIN_MS;
        setOnline(true);
        send({ do: "hello", epochMs: Date.now() });
      };
      ws.onmessage = (e) => {
        const m = JSON.parse(e.data);
        receive[m.type]?.(m);
      };
      ws.onclose = () => {
        if (closed) return;
        setOnline(false);
        timer = setTimeout(connect, retry);
        retry = Math.min(retry * 2, RETRY_MAX_MS);
      };
    };
    connect();
    return () => {
      closed = true;
      clearTimeout(timer);
      socket.current.close();
    };
  }, [send]);

  return { online, status, gates, history, send };
}
