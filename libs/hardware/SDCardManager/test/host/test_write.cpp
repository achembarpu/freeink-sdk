#include <SDCardManager.h>

#include <cassert>
#include <cstdio>
#include <string>

class Sink : public Print {
 public:
  size_t write(const uint8_t* bytes, size_t count) override {
    data.append(reinterpret_cast<const char*>(bytes), count);
    return count;
  }
  std::string data;
};

void reset() {
  fakeSd::filesMode = true;
  fakeSd::files = {{"/state", "previous"}, {"/state.bak", "unrelated backup"}};
  fakeSd::mutation = fakeSd::cutAfter = fakeSd::failMutation = fakeSd::openWriters = 0;
  fakeSd::fileSyncFails = fakeSd::fileCloseFails = false;
  fakeSd::maxPrint = std::numeric_limits<size_t>::max();
  fakeSd::renameFailures.clear();
  fakeSd::removeFailures.clear();
}

int main() {
  SDCardManager card;
  assert(card.begin());
  reset();
  assert(card.writeFile("/state", "replacement"));
  assert(fakeSd::files.at("/state") == "replacement");
  assert(fakeSd::files.at("/state.bak") == "unrelated backup");

  for (int failure = 0; failure < 3; ++failure) {
    reset();
    fakeSd::fileCloseFails = failure == 0;
    fakeSd::fileSyncFails = failure == 1;
    if (failure == 2) fakeSd::maxPrint = 3;
    assert(!card.writeFile("/state", "replacement"));
    assert(fakeSd::openWriters == 0);
    assert(fakeSd::files.at("/state") == "previous");
    assert(fakeSd::files.at("/state.bak") == "unrelated backup");
  }

  reset();
  fakeSd::files.erase("/state");
  assert(card.readFile("/state") == "");
  char buffer[32];
  assert(card.readFileToBuffer("/state", buffer, sizeof(buffer)) == 0);
  Sink sink;
  assert(!card.readFileToStream("/state", sink));
  assert(sink.data.empty());
  assert(fakeSd::files.at("/state.bak") == "unrelated backup");
  std::puts("PASS: checked writes and exact-path reads preserve unrelated backups");
}
