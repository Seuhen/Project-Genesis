#include "genesis/persistence/save.hpp"

#include "genesis/game/saved_game.hpp"

#include <charconv>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <string>

namespace genesis::persistence {
namespace {

using namespace game;
namespace fs = std::filesystem;
constexpr unsigned version = 3;
constexpr std::size_t byte_limit = 8192;

bool label(std::istream& input, std::string_view expected)
{
    std::string word;
    return (input >> word) && word == expected;
}

template <typename Integer>
bool number(std::istream& input, Integer& value)
{
    std::string word;
    if (!(input >> word)) {
        return false;
    }
    const auto end = word.data() + word.size();
    const auto result = std::from_chars(word.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

bool parse_state(std::istream& input, SavedGame& saved, unsigned read_version)
{
    if (!label(input, "world") || !number(input, saved.seed) || !number(input, saved.turn)
        || !number(input, saved.player.x) || !number(input, saved.player.y)
        || !label(input, "inventory") || !number(input, saved.item_count) || saved.item_count > SavedGame::item_limit) {
        return false;
    }
    for (std::size_t index = 0; index < saved.item_count; ++index) {
        int item;
        if (!number(input, item) || !number(input, saved.items[index].quantity)
            || (read_version == 1 && item > static_cast<int>(ItemId::StonePickaxe))) return false;
        saved.items[index].item = static_cast<ItemId>(item);
    }
    if (!label(input, "gear")) return false;
    for (auto& item : saved.gear) {
        int id;
        if (!number(input, id)) return false;
        if (read_version == 1 && (id < 0 || id > 22)) return false;
        item = read_version == 1 && id == 22 ? no_tool : static_cast<ItemId>(id);
    }
    if (!label(input, "skills")) return false;
    for (auto& xp : saved.xp) {
        if (!number(input, xp)) return false;
    }
    if (!label(input, "supplies") || !number(input, saved.supply_charges)
        || (read_version == 1 && saved.supply_charges > 4)
        || !label(input, "discoveries") || !number(input, saved.discovery_count)
        || saved.discovery_count > RecipeRegistry::capacity) {
        return false;
    }
    for (std::size_t index = 0; index < saved.discovery_count; ++index) {
        std::uint16_t id;
        if (!number(input, id)) return false;
        saved.discoveries[index] = static_cast<RecipeId>(id);
    }
    if (!label(input, "pending") || !number(input, saved.pending_count)
        || saved.pending_count > (read_version == 1 ? World::resource_capacity : World::adventure_resource_capacity)) {
        return false;
    }
    for (std::size_t index = 0; index < saved.pending_count; ++index) {
        auto& event = saved.pending[index];
        if (!number(input, event.position.x) || !number(input, event.position.y) || !number(input, event.turn)) {
            return false;
        }
        if (read_version >= 2) {
            unsigned region;
            if (!number(input, region) || region >= region_count) return false;
            event.region = static_cast<Region>(region);
        }
    }
    if (read_version >= 2) {
        unsigned mode, region, chapter, mined;
        if (!label(input, "adventure") || !number(input, mode) || mode > 1
            || !number(input, region) || region >= region_count
            || !number(input, saved.adventure.discovered) || !number(input, saved.adventure.inspected)
            || !number(input, chapter) || chapter > static_cast<unsigned>(Chapter::Complete)
            || !number(input, mined) || mined > 1) return false;
        saved.mode = static_cast<Mode>(mode);
        saved.adventure.region = static_cast<Region>(region);
        saved.adventure.chapter = static_cast<Chapter>(chapter);
        saved.adventure.mined_moonstone = mined != 0;
    }
    if (read_version >= 3) {
        if (!label(input, "economy") || !number(input, saved.coins) || !number(input, saved.lifetime_earned)
            || !number(input, saved.completed_contracts) || saved.coins < 0 || saved.lifetime_earned < 0) {
            return false;
        }
        saved.economy_present = true;
        if (!label(input, "market")) return false;
        for (auto& row : saved.market_stock) {
            for (auto& stock : row) {
                if (!number(input, stock)) return false;
            }
        }
    }
    std::string tail;
    if (!(input >> tail)) return false;
    if (tail == "catalogue" && read_version >= 3) {
        if (!number(input, saved.resource_catalogue) || !label(input, "end")) return false;
    } else if (tail != "end") {
        return false;
    }
    return (input >> std::ws).eof();
}

void write_state(std::ostream& out, const SavedGame& saved)
{
    out << "GENESIS " << version << "\nworld " << saved.seed << ' ' << saved.turn << ' '
        << saved.player.x << ' ' << saved.player.y << "\ninventory " << saved.item_count << '\n';
    for (std::size_t i = 0; i < saved.item_count; ++i) {
        out << static_cast<int>(saved.items[i].item) << ' ' << saved.items[i].quantity << '\n';
    }
    out << "gear";
    for (const auto item : saved.gear) out << ' ' << static_cast<int>(item);
    out << "\nskills";
    for (const auto xp : saved.xp) out << ' ' << xp;
    out << "\nsupplies " << saved.supply_charges << "\ndiscoveries " << saved.discovery_count;
    for (std::size_t i = 0; i < saved.discovery_count; ++i) {
        out << ' ' << static_cast<unsigned>(saved.discoveries[i]);
    }
    out << "\npending " << saved.pending_count << '\n';
    for (std::size_t i = 0; i < saved.pending_count; ++i) {
        const auto event = saved.pending[i];
        out << event.position.x << ' ' << event.position.y << ' ' << event.turn << ' ' << static_cast<unsigned>(event.region) << '\n';
    }
    out << "adventure " << static_cast<unsigned>(saved.mode) << ' ' << static_cast<unsigned>(saved.adventure.region)
        << ' ' << saved.adventure.discovered << ' ' << saved.adventure.inspected
        << ' ' << static_cast<unsigned>(saved.adventure.chapter) << ' ' << saved.adventure.mined_moonstone << '\n';
    out << "economy " << saved.coins << ' ' << saved.lifetime_earned << ' ' << saved.completed_contracts << "\nmarket";
    for (const auto& row : saved.market_stock) {
        for (const int stock : row) out << ' ' << stock;
    }
    out << "\ncatalogue " << saved.resource_catalogue << '\n';
    out << "end\n";
}

} // namespace

LoadResult load(const fs::path& path, bool promote_classic)
{
    std::error_code error;
    const auto exists = fs::exists(path, error);
    if (error) return {SaveStatus::IoError};
    if (!exists) return {SaveStatus::Missing};
    if (!fs::is_regular_file(path, error)) return {SaveStatus::IoError};
    std::ifstream file(path, std::ios::binary);
    if (!file) return {SaveStatus::IoError};
    char bytes[byte_limit + 1];
    file.read(bytes, sizeof(bytes));
    const auto size = static_cast<std::size_t>(file.gcount());
    if (file.bad() || (!file && !file.eof())) return {SaveStatus::IoError};
    if (size > byte_limit) return {SaveStatus::Invalid};
    std::istringstream input(std::string(bytes, size));
    unsigned read_version;
    if (!label(input, "GENESIS") || !number(input, read_version)) return {SaveStatus::Invalid};
    if (read_version != 1 && read_version != 2 && read_version != version) return {SaveStatus::Incompatible};
    SavedGame state;
    if (!parse_state(input, state, read_version)) return {SaveStatus::Invalid};
    try {
        auto game = Game::restore(state);
        if (game && promote_classic && state.mode == Mode::Classic) {
            state.mode = Mode::Adventure;
            game = Game::restore(state);
        }
        return game ? LoadResult{SaveStatus::Ok, std::move(game)} : LoadResult{SaveStatus::Invalid};
    } catch (const std::bad_alloc&) {
        return {SaveStatus::IoError};
    } catch (const std::runtime_error&) {
        return {SaveStatus::Invalid}; // A seed that cannot produce a valid world.
    }
}

SaveStatus save(const Game& game, const fs::path& path)
{
    std::error_code error;
    if (!path.parent_path().empty()) {
        fs::create_directories(path.parent_path(), error);
        if (error) return SaveStatus::IoError;
    }
    // A private staging directory keeps concurrent writers from sharing a temp file.
    // Rename in the same filesystem only after the complete file has been closed.
    std::random_device random;
    const auto staging = path.parent_path() / (".genesis-save-" + std::to_string(random()) + ".tmp");
    if (!fs::create_directory(staging, error)) return SaveStatus::IoError;
    const auto temporary = staging / "slot.tmp";
    std::ofstream output(temporary, std::ios::binary);
    write_state(output, game.snapshot());
    output.close();
    bool replaced = false;
    if (output) {
        fs::rename(temporary, path, error);
        replaced = !error;
    }
    fs::remove(temporary, error);
    fs::remove(staging, error);
    return replaced ? SaveStatus::Ok : SaveStatus::IoError;
}

} // namespace genesis::persistence
