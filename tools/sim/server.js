// The phone's page on a PC, with the real logic and imaginary gates.
// Needs Linux or WSL with g++, and web/ already built. Run: npm start
import { execFileSync, spawn } from "node:child_process";
import { createReadStream, existsSync, mkdirSync } from "node:fs";
import { createServer } from "node:http";
import { createInterface } from "node:readline";
import { WebSocketServer } from "ws";

const port = 8080;
process.chdir(new URL("../..", import.meta.url).pathname);
const json = ".pio/test/ArduinoJson", program = ".pio/test/sim", data = ".pio/sim-data";
const run = (command, ...args) => execFileSync(command, args, { stdio: "inherit" });

mkdirSync(data, { recursive: true });
if (!existsSync(json)) run("git", "clone", "-q", "--depth", "1", "-b", "v7.4.2", "https://github.com/bblanchon/ArduinoJson", json);
run("sh", "-c", `g++ -std=c++17 -Ilib/core -isystem ${json}/src tools/sim/gate.cpp lib/core/*.cpp -o ${program}`);

const gate = spawn(program, [data], { stdio: ["pipe", "pipe", "inherit"] });
gate.on("exit", (code) => process.exit(code ?? 1));

const files = { "/": ["web/dist/index.html", "text/html"], "/runs.csv": [`${data}/runs.csv`, "text/csv"] };
const server = createServer((request, response) => {
  const [path, type] = files[request.url] ?? files["/"];
  response.writeHead(200, { "Content-Type": type, "Cache-Control": "no-cache" });
  createReadStream(path).pipe(response);
});

const phones = new WebSocketServer({ server, path: "/ws" });
phones.on("connection", (phone) => phone.on("message", (text) => gate.stdin.write(`${text}\n`)));
createInterface({ input: gate.stdout }).on("line", (line) => phones.clients.forEach((phone) => phone.send(line)));

server.listen(port, () => console.log(`http://localhost:${port}`));
