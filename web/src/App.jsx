import {
  BottomNavigation, BottomNavigationAction, Button, Container, Dialog, DialogActions, DialogContent, DialogContentText,
  DialogTitle, Paper, Snackbar, Typography,
} from "@mui/material";
import { useEffect, useState } from "react";
import { GateStatus } from "./GateStatus.jsx";
import { HistoryScreen } from "./HistoryScreen.jsx";
import { RunScreen } from "./RunScreen.jsx";
import { SettingsScreen } from "./SettingsScreen.jsx";
import { useGate } from "./useGate.js";
import { HistoryIcon, SettingsIcon, TimerIcon } from "./icons.jsx";

const TABS = [
  { id: "run", label: "Забіг", icon: <TimerIcon />, Screen: RunScreen },
  { id: "history", label: "Історія", icon: <HistoryIcon />, Screen: HistoryScreen },
  { id: "settings", label: "Налаштування", icon: <SettingsIcon />, Screen: SettingsScreen },
];

function ConfirmDialog({ request, onClose }) {
  const [shown, setShown] = useState(request); // keeps the text while the dialog fades out
  if (request && request !== shown) setShown(request);
  return (
    <Dialog open={!!request} onClose={onClose}>
      <DialogTitle>{shown?.title}</DialogTitle>
      <DialogContent><DialogContentText>{shown?.text}</DialogContentText></DialogContent>
      <DialogActions>
        <Button onClick={onClose}>Скасувати</Button>
        <Button onClick={() => { request.run(); onClose(); }}>{shown?.action}</Button>
      </DialogActions>
    </Dialog>
  );
}

export function App() {
  const [tab, setTab] = useState("run");
  const [message, setMessage] = useState(null);
  const [request, setRequest] = useState(null);
  const notify = (text) => setMessage({ text, key: Date.now() });
  const gate = useGate(notify);
  const phase = gate.status?.phase;
  useEffect(() => { if (phase === "finished") navigator.vibrate?.(150); }, [phase]);

  const { Screen } = TABS.find((t) => t.id === tab);
  return (
    <>
      <GateStatus online={gate.online} gates={gate.gates} />
      <Container component="main" maxWidth="sm" sx={{ pt: 2, pb: "calc(88px + env(safe-area-inset-bottom))" }}>
        <Typography component="h1" sx={{ position: "absolute", width: "1px", height: "1px", overflow: "hidden", clipPath: "inset(50%)" }}>
          Хронометраж спринту
        </Typography>
        {gate.status && <Screen {...gate} notify={notify} confirm={setRequest} />}
      </Container>
      <Paper component="nav" square elevation={0} aria-label="Розділи"
        sx={{ position: "fixed", inset: "auto 0 0", zIndex: "appBar", borderTop: 1, borderColor: "divider", pb: "env(safe-area-inset-bottom)" }}>
        <BottomNavigation showLabels value={tab} onChange={(_, id) => { setTab(id); window.scrollTo(0, 0); }}>
          {TABS.map(({ id, label, icon }) => (
            <BottomNavigationAction key={id} value={id} label={label} icon={icon} aria-current={id === tab ? "page" : undefined} />
          ))}
        </BottomNavigation>
      </Paper>
      <ConfirmDialog request={request} onClose={() => setRequest(null)} />
      <Snackbar key={message?.key} open={!!message} message={message?.text} autoHideDuration={3500}
        onClose={(_, reason) => reason !== "clickaway" && setMessage(null)} sx={{ bottom: { xs: 80, sm: 80 } }} />
    </>
  );
}
