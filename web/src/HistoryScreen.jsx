import { Button, List, ListItem, ListItemText, ListSubheader, Stack, Typography } from "@mui/material";
import { useEffect } from "react";
import { describeRun, formatTime } from "./format.js";

const formatDate = (epoch) =>
  epoch ? new Date(epoch * 1000).toLocaleDateString("uk", { day: "numeric", month: "long", year: "numeric" }) : "Без дати";

export function HistoryScreen({ status, history, send }) {
  useEffect(() => { send({ do: "history" }); }, [send, status.runs]);

  const groups = Object.entries(Object.groupBy(history ?? [], (run) => `${formatDate(run.epoch)}: ${describeRun(run)}`));
  return (
    <Stack spacing={2}>
      <Button variant="outlined" href="/runs.csv" download>Завантажити CSV</Button>
      {history && !groups.length && <Typography color="textSecondary">Забігів ще немає</Typography>}
      {groups.map(([title, runs]) => (
        <List key={title} disablePadding subheader={<ListSubheader disableGutters disableSticky>{title}</ListSubheader>}>
          {runs.map((run) => (
            <ListItem key={run.id} divider disableGutters>
              <ListItemText primary={formatTime(run.ms)} sx={{ fontVariantNumeric: "tabular-nums" }} />
              <Typography variant="body2" color="textSecondary">Забіг {run.number}</Typography>
            </ListItem>
          ))}
        </List>
      ))}
    </Stack>
  );
}
