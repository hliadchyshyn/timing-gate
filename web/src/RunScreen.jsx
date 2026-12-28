import {
  Box, Button, Chip, Dialog, DialogActions, DialogContent, DialogTitle, IconButton, List, ListItem, ListItemText,
  Stack, TextField, ToggleButton, ToggleButtonGroup, Typography,
} from "@mui/material";
import { useEffect, useRef, useState } from "react";
import { decimal, describeRun, formatRunning, formatTime, MODES } from "./format.js";
import { DeleteOutlinedIcon } from "./icons.jsx";

const DISTANCES = [10, 20, 30, 60];
const GATE_PLACE = {
  fly: "Стартові ворота стоять на початку відрізка, розгін до них 20–30 м.",
  beam: "Стартові ворота стоять за 0,5 м перед лінією старту.",
};

const phaseText = ({ phase, runs }) =>
  phase === "running" ? "Біжить" : phase === "finished" ? "Фініш" : runs.length ? "Можна бігти. Останній час:" : "Можна бігти";

function Clock({ status, variant }) {
  const ref = useRef(null);
  const { phase, startedAt, runs } = status;
  useEffect(() => {
    if (phase !== "running") return;
    let frame;
    const tick = () => {
      ref.current.textContent = formatRunning(performance.now() - startedAt);
      frame = requestAnimationFrame(tick);
    };
    tick();
    return () => cancelAnimationFrame(frame);
  }, [phase, startedAt]);
  // The key gives React a fresh node after the clock has written into this one.
  return (
    <Typography key={phase} ref={ref} variant={variant} component="div">
      {phase === "running" ? "" : formatTime(runs[0]?.ms ?? 0)}
    </Typography>
  );
}

function BigScreen({ status, open, onClose }) {
  return (
    <Dialog fullScreen open={open} onClose={onClose} slotProps={{ paper: { "aria-label": "Великий екран" } }}>
      <Stack spacing={2} sx={{ flex: 1, alignItems: "center", justifyContent: "center" }}>
        <Typography variant="h5" component="p">{phaseText(status)}</Typography>
        <Clock status={status} variant="h2" />
      </Stack>
      <DialogActions><Button onClick={onClose}>Закрити</Button></DialogActions>
    </Dialog>
  );
}

function DistancePicker({ distance, disabled, onChange }) {
  const [open, setOpen] = useState(false);
  const custom = !DISTANCES.includes(distance);
  const submit = (e) => {
    e.preventDefault();
    onChange(Number(new FormData(e.currentTarget).get("distance")));
    setOpen(false);
  };
  return (
    <>
      <ToggleButtonGroup value={custom ? "custom" : distance} disabled={disabled} aria-label="Дистанція"
        onChange={(_, v) => { if (typeof v === "number") onChange(v); }}>
        {DISTANCES.map((d) => <ToggleButton key={d} value={d}>{d} м</ToggleButton>)}
        <ToggleButton value="custom" onClick={() => setOpen(true)}>{custom ? `${distance} м` : "Інша"}</ToggleButton>
      </ToggleButtonGroup>
      <Dialog open={open} onClose={() => setOpen(false)} fullWidth maxWidth="xs">
        <form onSubmit={submit}>
          <DialogTitle>Дистанція</DialogTitle>
          <DialogContent>
            <TextField autoFocus required margin="dense" name="distance" label="Метри" type="number" defaultValue={distance}
              slotProps={{ htmlInput: { min: 1, max: 400, inputMode: "numeric" } }} />
          </DialogContent>
          <DialogActions>
            <Button onClick={() => setOpen(false)}>Скасувати</Button>
            <Button type="submit">Вибрати</Button>
          </DialogActions>
        </form>
      </Dialog>
    </>
  );
}

function RunList({ runs, bestId, onDelete }) {
  if (!runs.length) return <Typography color="textSecondary">Забігів ще немає</Typography>;
  return (
    <List disablePadding>
      {runs.map((run) => (
        <ListItem key={run.id} divider disableGutters secondaryAction={(
          <IconButton edge="end" aria-label={`Видалити забіг ${formatTime(run.ms)}`} onClick={() => onDelete(run)}>
            <DeleteOutlinedIcon />
          </IconButton>
        )}>
          <ListItemText primary={formatTime(run.ms)} secondary={describeRun(run)}
            slotProps={{ primary: { variant: "h5", component: "p", sx: { fontVariantNumeric: "tabular-nums" } } }} />
          {run.id === bestId && <Chip label="Найкращий" color="success" variant="outlined" size="small" sx={{ mr: 2 }} />}
        </ListItem>
      ))}
    </List>
  );
}

export function RunScreen({ status, send, confirm }) {
  const [big, setBig] = useState(false);
  const { distance, mode } = status.config;
  const running = status.phase === "running";
  const setup = (values) => send({ do: "setup", values });

  return (
    <Stack spacing={3}>
      <Stack spacing={2} sx={{ alignItems: "center", pt: 2 }}>
        <Typography role="status">{phaseText(status)}</Typography>
        <Clock status={status} variant="h1" />
        {running
          ? <Button fullWidth variant="contained" color="error" onClick={() => send({ do: "cancel" })}>Скасувати забіг</Button>
          : <Button fullWidth variant="outlined" onClick={() => setBig(true)}>Великий екран</Button>}
      </Stack>

      <Stack spacing={1.5}>
        <ToggleButtonGroup value={mode} disabled={running} aria-label="Режим"
          onChange={(_, chosen) => chosen && setup({ mode: chosen })}>
          {Object.entries(MODES).map(([id, label]) => <ToggleButton key={id} value={id}>{label}</ToggleButton>)}
        </ToggleButtonGroup>
        <DistancePicker distance={distance} disabled={running} onChange={(metres) => setup({ distance: metres })} />
        <Typography variant="body2" color="textSecondary">
          {GATE_PLACE[mode]} Фініш раніше ніж через {decimal(status.minimumMs / 1000, 1)} с не зараховується.
        </Typography>
      </Stack>

      <Box component="section">
        <Stack direction="row" sx={{ alignItems: "center", justifyContent: "space-between" }}>
          <Typography variant="h6" component="h2">Це тренування</Typography>
          <Button disabled={running} onClick={() => confirm({
            title: "Почати нове тренування?", text: "Поточні забіги лишаться в історії.", action: "Почати", run: () => send({ do: "session" }),
          })}>Нове тренування</Button>
        </Stack>
        <RunList runs={status.runs} bestId={status.bestId} onDelete={(run) => confirm({
          title: `Видалити забіг ${formatTime(run.ms)}?`, text: "Відновити його не можна.", action: "Видалити",
          run: () => send({ do: "delete", id: run.id }),
        })} />
      </Box>
      <BigScreen status={status} open={big} onClose={() => setBig(false)} />
    </Stack>
  );
}
