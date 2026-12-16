#include "savemgr.hpp"
#include "../ds/algo.hpp"
#include <filesystem>
#include <ctime>
#include <cstdio>

namespace fs = std::filesystem;

namespace gen {
namespace saves {

static std::string g_dir = "saves";
void setDirectory(const std::string& dir) { g_dir = dir; }
const std::string& directory() { return g_dir; }
bool ensureDirectory() { std::error_code ec; fs::create_directories(g_dir, ec); return !ec; }

Info inspect(const std::string& path) {
    Info in; in.path = path;
    Game scratch; std::string err;
    if (scratch.load(path, &err)) {
        in.status = Status::Ok; in.name = scratch.playerName; in.location = scratch.locationName();
        in.savedAt = scratch.lastSavedAt; in.playSeconds = (int)scratch.playSeconds; in.coins = scratch.p.coins;
        in.questsDone = scratch.questsDone(); in.questsTotal = scratch.questsTotal();
        return in;
    }
    in.error = err;
    switch (scratch.lastLoadStatus) {
        case LoadStatus::Missing: in.status = Status::Missing; break;
        case LoadStatus::Incompatible: in.status = Status::Incompatible; break;
        default: in.status = Status::Corrupt; break;
    }
    std::error_code ec; auto ft = fs::last_write_time(path, ec);
    if (!ec) { auto diff = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - ft).count(); in.savedAt = (long long)std::time(nullptr) - diff; }
    in.name = fs::path(path).stem().string();
    return in;
}

void list(ds::DynArray<Info>& out) {
    out.clear();
    std::error_code ec;
    if (!fs::exists(g_dir, ec)) return;
    for (const auto& e : fs::directory_iterator(g_dir, ec)) {
        if (!e.is_regular_file(ec)) continue;
        if (e.path().extension() != ".gen") continue;
        out.push_back(inspect(e.path().string()));
    }
    if (out.size() > 1) ds::quickSort(out.data(), 0, out.size() - 1, [](const Info& a, const Info& b) {
            bool ao = a.status == Status::Ok, bo = b.status == Status::Ok;
            if (ao != bo) return ao;                       // loadable saves first
            if (a.savedAt != b.savedAt) return a.savedAt > b.savedAt;
            return a.path.size() != b.path.size() ? a.path.size() > b.path.size() : a.path > b.path; });
}

std::string newSlotPath() {
    ensureDirectory();
    for (int i = 1; i < 100000; ++i) {
        std::string p = g_dir + "/slot_" + std::to_string(i) + ".gen";
        std::error_code ec;
        if (!fs::exists(p, ec) && !fs::exists(p + ".bak", ec)) return p;
    }
    return g_dir + "/slot_overflow.gen";
}

bool remove(const std::string& path) {
    std::error_code ec;
    bool ok = fs::remove(path, ec);
    fs::remove(path + ".bak", ec); fs::remove(path + ".tmp", ec);
    return ok;
}

int importLegacy(const std::string& legacyPath) {
    std::error_code ec;
    if (!fs::exists(legacyPath, ec)) return 0;
    ensureDirectory();
    std::string marker = g_dir + "/.legacy_imported";
    if (fs::exists(marker, ec)) return 0;
    std::string dest = newSlotPath();
    fs::copy_file(legacyPath, dest, fs::copy_options::none, ec);   // the original file is left untouched
    if (ec) return 0;
    FILE* f = std::fopen(marker.c_str(), "w"); if (f) { std::fputs("legacy save imported\n", f); std::fclose(f); }
    return 1;
}

std::string formatPlaytime(int s) {
    char b[32];
    if (s >= 3600) std::snprintf(b, sizeof b, "%dh %02dm", s / 3600, (s % 3600) / 60); else std::snprintf(b, sizeof b, "%dm %02ds", s / 60, s % 60);
    return b;
}
std::string formatDate(long long t) {
    if (t <= 0) return "unknown";
    std::time_t tt = (std::time_t)t; std::tm* lt = std::localtime(&tt);
    if (!lt) return "unknown";
    char b[40]; std::strftime(b, sizeof b, "%d %b %Y, %H:%M", lt);
    return b;
}

}
}
