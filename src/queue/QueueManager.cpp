#include "QueueManager.h"
#include <LittleFS.h>
#include <ctype.h>

namespace {
void segPath(uint32_t seg, char* out, size_t n) {
    snprintf(out, n, "/queue/%06lu.jsonl", (unsigned long)seg);
}
size_t segSize(uint32_t seg) {
    char p[32];
    segPath(seg, p, sizeof(p));
    if (!LittleFS.exists(p)) return 0;
    File f = LittleFS.open(p, "r");
    return f ? f.size() : 0;
}
}  // namespace

bool QueueManager::begin() {
    _mutex = xSemaphoreCreateMutex();
    LittleFS.mkdir("/queue");
    File dir = LittleFS.open("/queue");
    if (!_mutex || !dir) return false;

    uint32_t minSeg = UINT32_MAX, maxSeg = 0;
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        const char* slash = strrchr(f.name(), '/');
        const char* name = slash ? slash + 1 : f.name();
        if (!isdigit((unsigned char)name[0])) continue;
        uint32_t seg = strtoul(name, nullptr, 10);
        minSeg = min(minSeg, seg);
        maxSeg = max(maxSeg, seg);
        _bytes += f.size();
    }

    unsigned long savedSeg = 1, savedOff = 0;
    File pos = LittleFS.open("/queue/pos", "r");
    if (pos) sscanf(pos.readString().c_str(), "%lu %lu", &savedSeg, &savedOff);

    if (maxSeg == 0) { _head = _tail = savedSeg; return true; }
    _head = minSeg;
    _tail = maxSeg;
    _offset = (savedSeg == _head) ? savedOff : 0;

    char p[32];
    segPath(_tail, p, sizeof(p));
    File last = LittleFS.open(p, "r");
    if (last && last.size() && last.seek(last.size() - 1) && last.read() != '\n') {
        last.close();
        File fix = LittleFS.open(p, "a");
        _bytes += fix.write('\n');
    }

    for (uint32_t s = _head; s <= _tail; s++) {
        segPath(s, p, sizeof(p));
        File f = LittleFS.open(p, "r");
        if (!f) continue;
        if (s == _head) f.seek(_offset);
        while (f.available()) if (f.read() == '\n') _count++;
    }
    return true;
}

bool QueueManager::push(const char* json, size_t len) {
    if (!_mutex || !len) return false;
    Lock lock(_mutex);
    if (_bytes + len + 1 > QUEUE_MAX_BYTES) { _full = true; _dropped++; return false; }

    size_t tailSize = segSize(_tail);
    if (tailSize && tailSize + len + 1 > QUEUE_SEGMENT_SIZE) _tail++;

    char p[32];
    segPath(_tail, p, sizeof(p));
    File f = LittleFS.open(p, "a");
    if (!f) { _dropped++; return false; }
    size_t written = f.write((const uint8_t*)json, len);
    written += f.write('\n');
    f.close();
    _bytes += written;
    if (written != len + 1) { _tail++; _dropped++; return false; }
    _count++;
    return true;
}

size_t QueueManager::peek(char* out, size_t cap) {
    if (!_mutex) return 0;
    Lock lock(_mutex);
    while (_head < _tail || _offset < segSize(_head)) {
        char p[32];
        segPath(_head, p, sizeof(p));
        File f = LittleFS.open(p, "r");
        if (!f) return 0;
        f.seek(_offset);
        size_t n = f.readBytesUntil('\n', out, cap - 1);
        f.close();
        out[n] = '\0';
        _lineBytes = n + 1;
        if (n > 1 && out[0] == '{' && out[n - 1] == '}') return n;
        quarantine(out, n);
        advance();
    }
    return 0;
}

void QueueManager::advance() {
    if (!_lineBytes) return;
    _offset += _lineBytes;
    _lineBytes = 0;
    if (_count) _count--;

    size_t size = segSize(_head);
    if (_offset >= size) {
        char p[32];
        segPath(_head, p, sizeof(p));
        LittleFS.remove(p);
        _bytes -= min(size, _bytes);
        if (_head == _tail) _tail++;
        _head++;
        _offset = 0;
        _full = false;
    }
    savePosition();
}

void QueueManager::savePosition() {
    File f = LittleFS.open("/queue/pos.tmp", "w");
    if (!f) return;
    f.printf("%lu %lu", (unsigned long)_head, (unsigned long)_offset);
    f.close();
    LittleFS.rename("/queue/pos.tmp", "/queue/pos");
}

void QueueManager::quarantine(const char* json, size_t len) {
    File f = LittleFS.open("/queue/rejected.jsonl", "a");
    if (!f || f.size() + len + 1 > REJECTED_MAX_BYTES) return;
    f.write((const uint8_t*)json, len);
    f.write('\n');
}

void QueueManager::ack() {
    Lock lock(_mutex);
    advance();
}

void QueueManager::reject(const char* json, size_t len) {
    Lock lock(_mutex);
    quarantine(json, len);
    advance();
}