import {
  Button, Divider, FormControlLabel, FormHelperText, Slider, Stack, Switch, TextField, Typography,
} from "@mui/material";
import { useState } from "react";
import { decimal } from "./format.js";

export function SettingsScreen({ status, gates, send, notify }) {
  // A draft, so updates from the gate don't overwrite what is being typed.
  const [draft, setDraft] = useState(() => {
    const { session, distance, mode, ...settings } = status.config; // those belong to the run screen
    return settings;
  });
  const set = (key, value) => setDraft((d) => ({ ...d, [key]: value }));
  const text = (key, props) => <TextField required value={draft[key]} onChange={(e) => set(key, e.target.value)} {...props} />;
  const seconds = (key, label, min, max) => (
    <TextField required label={label} type="number" defaultValue={draft[key] / 1000}
      onChange={(e) => set(key, Math.round(e.target.value * 1000))}
      slotProps={{ htmlInput: { min, max, step: "any", inputMode: "decimal" } }} />
  );
  const save = (e) => {
    e.preventDefault();
    if (send({ do: "settings", values: draft })) notify("Збережено");
  };

  return (
    <Stack spacing={3} divider={<Divider />}>
      <Stack component="form" spacing={3} onSubmit={save}>
        <Typography variant="h6" component="h2">Забіг і датчики</Typography>
        {seconds("timeoutMs", "Скасувати забіг без фінішу через, с", 5, 120)}
        {seconds("pauseMs", "Пауза після фінішу, с", 0.5, 30)}
        <div>
          <Typography id="brightness">Яскравість дисплея</Typography>
          <Slider aria-labelledby="brightness" min={0} max={15} value={draft.brightness} onChange={(_, v) => set("brightness", v)} />
        </div>
        <div>
          <FormControlLabel label="Інвертувати датчики"
            control={<Switch checked={draft.invert} onChange={(e) => set("invert", e.target.checked)} />} />
          <FormHelperText>Увімкніть, якщо вільний промінь показано як перекритий</FormHelperText>
        </div>
        <Typography variant="h6" component="h2">Wi-Fi воріт</Typography>
        {text("ssid", { label: "Назва мережі", slotProps: { htmlInput: { maxLength: 32 } } })}
        {text("password", { label: "Пароль", helperText: "Від 8 символів. Зміни діють після перезапуску фінішних воріт",
          slotProps: { htmlInput: { minLength: 8, maxLength: 63 } } })}
        <Button type="submit" variant="contained">Зберегти</Button>
      </Stack>

      <Stack spacing={2}>
        <Typography variant="h6" component="h2">Перевірка без датчиків</Typography>
        <Typography variant="body2" color="textSecondary">
          Кнопки імітують перетин променя, як BOOT на платі. Такі забіги зберігаються, тож видаліть їх після перевірки.
        </Typography>
        <Stack direction="row" spacing={1}>
          <Button fullWidth variant="outlined" onClick={() => send({ do: "testStart" })}>Старт</Button>
          <Button fullWidth variant="outlined" onClick={() => send({ do: "testFinish" })}>Фініш</Button>
        </Stack>
        {gates?.start.online && (
          <Typography variant="body2" color="textSecondary">
            Похибка синхронізації годинників ±{decimal(gates.start.clockErrorUs / 1000, 2)} мс
          </Typography>
        )}
      </Stack>
    </Stack>
  );
}
