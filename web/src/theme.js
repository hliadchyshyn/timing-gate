import { createTheme } from "@mui/material/styles";
import { ukUA } from "@mui/material/locale";

// Tokens in three layers. Screens use only semantic names (palette, typography,
// spacing); raw values appear nowhere but here.

// 1. Primitive
const color = {
  white: "#ffffff", black: "#000000",
  gray50: "#f5f5f5", gray300: "#c4c4c4", gray600: "#595959", gray800: "#2b2b2b", gray900: "#161616",
  blue700: "#0b57a4", blue200: "#a3cdf7",
  green800: "#1b6e2e", green300: "#7fd08f",
  amber900: "#8a4b00", amber300: "#ffc266",
  red700: "#b3261e", red200: "#ffb4ab",
};
const touchTarget = 48;

// 2. Semantic
const light = {
  primary: { main: color.blue700 }, success: { main: color.green800 },
  warning: { main: color.amber900 }, error: { main: color.red700 },
  background: { default: color.white, paper: color.white },
  text: { primary: color.black, secondary: color.gray600 }, divider: color.gray300,
};
const dark = {
  primary: { main: color.blue200 }, success: { main: color.green300 },
  warning: { main: color.amber300 }, error: { main: color.red200 },
  background: { default: color.gray900, paper: color.gray900 },
  text: { primary: color.gray50, secondary: color.gray300 }, divider: color.gray800,
};

const digits = { fontWeight: 500, lineHeight: 1, fontVariantNumeric: "tabular-nums" };

// 3. Component
export const theme = createTheme(
  {
    cssVariables: true,
    colorSchemes: { light: { palette: light }, dark: { palette: dark } }, // follows the phone
    typography: {
      // The phone's own font: there is no internet to load one from.
      fontFamily: 'Roboto, system-ui, "Segoe UI", sans-serif',
      button: { textTransform: "none" },
      h1: { ...digits, fontSize: "min(30vw, 10rem)" },
      h2: { ...digits, fontSize: "min(36vw, 70vh)" },
      h6: { fontSize: "1rem" },
    },
    components: {
      MuiButton: { defaultProps: { disableElevation: true }, styleOverrides: { root: { minHeight: touchTarget } } },
      MuiIconButton: { styleOverrides: { root: { minWidth: touchTarget, minHeight: touchTarget } } },
      MuiToggleButton: { styleOverrides: { root: ({ theme: t }) => ({ minHeight: touchTarget, color: t.vars.palette.text.primary }) } },
      MuiToggleButtonGroup: { defaultProps: { exclusive: true, fullWidth: true, color: "primary" } },
      MuiTextField: { defaultProps: { fullWidth: true } },
      MuiAlert: { styleOverrides: { root: { borderRadius: 0 } } },
    },
  },
  ukUA,
);
