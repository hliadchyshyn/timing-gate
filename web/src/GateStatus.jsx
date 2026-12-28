import { Alert, AppBar, Box, Divider, Stack, Typography } from "@mui/material";
import { decimal } from "./format.js";
import { CheckCircleOutlinedIcon, ErrorOutlinedIcon, WifiOffIcon } from "./icons.jsx";

const LOW_BATTERY_MV = 3400;
const isLow = (gate) => gate.batteryMv > 0 && gate.batteryMv < LOW_BATTERY_MV;

function Gate({ name, gate, linked }) {
  const [Icon, color, text] = !linked
    ? [WifiOffIcon, "error", "Немає зв'язку"]
    : gate.blocked
      ? [ErrorOutlinedIcon, "warning", "Промінь перекрито"]
      : [CheckCircleOutlinedIcon, "success", "Промінь наведено"];
  return (
    <Stack direction="row" spacing={1} sx={{ flex: 1, minWidth: 0, p: 1.5 }}>
      <Icon color={color} />
      <Box sx={{ minWidth: 0 }}>
        <Typography variant="subtitle2" component="h2">
          {name}{linked && gate.batteryMv > 0 && `, ${decimal(gate.batteryMv / 1000, 2)} В`}
        </Typography>
        <Typography variant="body2">{text}</Typography>
      </Box>
    </Stack>
  );
}

function warnings({ start, finish }) {
  return [
    !start.online && "Стартові ворота не під'єднано. Перевірте, чи вони ввімкнені й у зоні зв'язку.",
    start.online && start.stuck && "Наведіть стартовий датчик на відбивач.",
    finish.stuck && "Наведіть фінішний датчик на відбивач.",
    start.online && isLow(start) && "Акумулятор стартових воріт майже сів.",
    isLow(finish) && "Акумулятор фінішних воріт майже сів.",
  ].filter(Boolean);
}

export function GateStatus({ online, gates }) {
  return (
    <AppBar position="sticky" color="inherit" elevation={0} sx={{ borderBottom: 1, borderColor: "divider", pt: "env(safe-area-inset-top)" }}>
      <Stack direction="row" divider={<Divider orientation="vertical" flexItem />} sx={{ width: 1, maxWidth: "sm", mx: "auto" }}>
        <Gate name="Старт" gate={gates?.start} linked={online && !!gates?.start.online} />
        <Gate name="Фініш" gate={gates?.finish} linked={online && !!gates} />
      </Stack>
      {!online && (
        <Alert severity="error">Під'єднайте телефон до Wi-Fi фінішних воріт, зазвичай це TimingGate.</Alert>
      )}
      {online && gates && warnings(gates).map((text) => <Alert key={text} severity="warning">{text}</Alert>)}
    </AppBar>
  );
}
