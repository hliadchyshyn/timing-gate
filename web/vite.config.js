import react from "@vitejs/plugin-react";
import { defineConfig } from "vite";
import { viteSingleFile } from "vite-plugin-singlefile";

// One self-contained file: the gate serves it from flash, without internet.
export default defineConfig({ plugins: [react(), viteSingleFile()] });
