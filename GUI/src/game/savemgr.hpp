// Multi-slot save management: listing, metadata, creating, deleting and importing saves.
#pragma once
#include <string>
#include "game.hpp"
#include "../ds/dynarray.hpp"

namespace gen {
namespace saves {

enum class Status { Ok, Missing, Corrupt, Incompatible };
struct Info {
    Status status = Status::Missing;
    std::string path, name, location, error;
    long long savedAt = 0;
    int playSeconds = 0, coins = 0, questsDone = 0, questsTotal = 0;
};

void setDirectory(const std::string& dir);        // default "saves"
const std::string& directory();
bool ensureDirectory();
Info inspect(const std::string& path);            // fully validates the file (loads it into a scratch Game)
void list(ds::DynArray<Info>& out);               // newest first (sorted with the project's quicksort)
std::string newSlotPath();                        // never returns the path of an existing save
bool remove(const std::string& path);             // deletes the save and its .bak/.tmp
int importLegacy(const std::string& legacyPath);  // copies an old single-file save into the folder once; returns 1 if imported
std::string formatPlaytime(int seconds);
std::string formatDate(long long unixTime);

}
}
