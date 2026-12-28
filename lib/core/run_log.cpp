#include "run_log.h"

#include <algorithm>
#include <cstdlib>

namespace {

const char kHeader[] = "id,epoch,session,player,distance,runNo,timeMs,mode\n";
const char kPlayer[] = "1";  // one user; the column is there for whoever imports the file

std::string toLine(const Run& r) {
  std::string line;
  for (uint32_t n : {r.id, r.epoch, r.session}) line += std::to_string(n) + ",";
  line += std::string(kPlayer) + ",";
  for (uint32_t n : {uint32_t(r.distance), uint32_t(r.number), r.ms}) line += std::to_string(n) + ",";
  return line + toText(r.mode) + "\n";
}

bool fromLine(const std::string& line, Run& r) {
  uint32_t column[7];
  const char* p = line.c_str();
  for (uint32_t& value : column) {
    char* end;
    value = strtoul(p, &end, 10);
    if (end == p || *end != ',') return false;
    p = end + 1;
  }
  r.id = column[0];
  r.epoch = column[1];
  r.session = column[2];
  r.distance = uint16_t(column[4]);
  r.number = uint16_t(column[5]);
  r.ms = column[6];
  return r.id && fromText(p, r.mode);
}

}  // namespace

void RunLog::load() {
  std::string text;
  if (!files_.read(kPath, text) || text.empty()) {
    files_.replace(kPath, kHeader);
    return;
  }
  for (size_t from = 0, to; (to = text.find('\n', from)) != std::string::npos; from = to + 1) {
    Run run;
    if (!fromLine(text.substr(from, to - from), run)) continue;  // the header, or damaged
    nextId_ = std::max(nextId_, run.id + 1);
    runs_.push_back(run);
  }
}

bool RunLog::add(Run run) {
  run.id = nextId_++;
  run.number = 1;
  for (const Run& r : runs_)
    if (r.session == run.session) run.number = std::max<uint16_t>(run.number, r.number + 1);
  runs_.push_back(run);
  return files_.append(kPath, toLine(run));
}

bool RunLog::remove(uint32_t id) {
  std::vector<Run> kept;
  std::string text = kHeader;
  for (const Run& r : runs_) {
    if (r.id == id) continue;
    kept.push_back(r);
    text += toLine(r);
  }
  if (kept.size() == runs_.size() || !files_.replace(kPath, text)) return false;
  runs_ = std::move(kept);
  return true;
}
