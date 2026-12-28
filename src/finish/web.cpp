#include "web.h"

#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

#include <mutex>
#include <vector>

#include "run_log.h"

// web/dist/index.html.gz, put in flash by the linker (see platformio.ini).
extern const uint8_t pageStart[] asm("_binary_web_dist_index_html_gz_start");
extern const uint8_t pageEnd[] asm("_binary_web_dist_index_html_gz_end");

namespace web {
namespace {

constexpr size_t kMaxWaiting = 16;

AsyncWebServer server(80);
AsyncWebSocket socket("/ws");
std::mutex waitingLock;  // the server runs on its own task
std::vector<std::string> waiting;

void onSocketEvent(AsyncWebSocket*, AsyncWebSocketClient*, AwsEventType event, void* arg, uint8_t* data, size_t size) {
  if (event != WS_EVT_DATA) return;
  const auto* frame = static_cast<const AwsFrameInfo*>(arg);
  // The page's messages are short, so each comes in one piece.
  const bool whole = frame->final && frame->index == 0 && frame->len == size;
  if (!whole || frame->opcode != WS_TEXT) return;
  std::lock_guard<std::mutex> guard(waitingLock);
  if (waiting.size() < kMaxWaiting) waiting.emplace_back(reinterpret_cast<const char*>(data), size);
}

void sendPage(AsyncWebServerRequest* request) {
  AsyncWebServerResponse* response = request->beginResponse(200, "text/html", pageStart, pageEnd - pageStart);
  response->addHeader("Content-Encoding", "gzip");
  response->addHeader("Cache-Control", "no-cache");
  request->send(response);
}

}  // namespace

void begin() {
  socket.onEvent(onSocketEvent);
  server.addHandler(&socket);
  server.on("/", HTTP_GET, sendPage);
  server.on("/runs.csv", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send(LittleFS, RunLog::kPath, "text/csv", true);
  });
  server.onNotFound([](AsyncWebServerRequest* request) { request->redirect("/"); });
  server.begin();
}

void sendToAll(const std::string& text) { socket.textAll(text.data(), text.size()); }

void receive(const std::function<void(const std::string&)>& handle) {
  std::vector<std::string> messages;
  {
    std::lock_guard<std::mutex> guard(waitingLock);
    messages.swap(waiting);
  }
  for (const std::string& message : messages) handle(message);
  socket.cleanupClients();
}

}  // namespace web
