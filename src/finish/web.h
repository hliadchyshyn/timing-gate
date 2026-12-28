#pragma once
#include <functional>
#include <string>

// The page for the phone at http://192.168.4.1, its WebSocket and the CSV file.
namespace web {
void begin();
void sendToAll(const std::string& text);
// Calls handle, on the caller's task, for each message that has come in.
void receive(const std::function<void(const std::string&)>& handle);
}  // namespace web
