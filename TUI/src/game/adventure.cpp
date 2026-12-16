#include "genesis/game/game.hpp"

#include <cstdlib>

namespace genesis::game {
namespace {

constexpr unsigned seals = site_bit(SiteId::WestSeal) | site_bit(SiteId::EastSeal);
constexpr unsigned outskirts = region_bit(Region::Elderwood) | region_bit(Region::Stonefall) | region_bit(Region::Silvermere);

int visited_outskirts(unsigned discovered) noexcept
{
    int count = 0;
    for (const auto region : {Region::Elderwood, Region::Stonefall, Region::Silvermere}) {
        count += (discovered & region_bit(region)) != 0;
    }
    return count;
}

} // namespace

std::string_view chapter_name(Chapter chapter) noexcept
{
    switch (chapter) {
    case Chapter::Newcomer: return "I. The Newcomer";
    case Chapter::BeyondWalls: return "II. Beyond the Walls";
    case Chapter::Discovery: return "III. The Art of Discovery";
    case Chapter::Echoes: return "IV. Echoes of the Forgotten";
    case Chapter::Complete: return "Heart of Bracken restored";
    }
    return "Unknown chapter";
}

Region Game::region() const noexcept
{
    return adventure_ ? adventure_->progress.region : Region::Brackenvale;
}

const Passage* Game::passage_at(Position tile) const noexcept
{
    return adventure_ ? find_passage(region(), tile) : nullptr;
}

const Site* Game::site_at(Position tile) const noexcept
{
    return adventure_ ? find_site(region(), tile) : nullptr;
}

bool Game::can_harvest(ResourceSpecies species) const noexcept
{
    if (species != ResourceSpecies::Moonstone && species != ResourceSpecies::IronOre) return true;
    const auto pick = equipped(ToolSlot::Pick);
    return pick == ItemId::StonePickaxe || pick == ItemId::IronPickaxe;
}

bool Game::can_use(const Passage& passage) const noexcept
{
    return passage.to != Region::Ruins
        || (adventure_ && adventure_->progress.chapter >= Chapter::Echoes
            && equipped(ToolSlot::Field) == ItemId::WayfinderLantern);
}

QuestObjective Game::objective() const noexcept
{
    if (!adventure_) return {"Follow the road and explore Brackenvale."};
    const auto& progress = adventure_->progress;
    switch (progress.chapter) {
    case Chapter::Newcomer:
        if (!(progress.inspected & site_bit(SiteId::Mira))) return {"Talk to Mira just north of the crossroads."};
        if (equipped(ToolSlot::Axe) == no_tool) return {"Craft and equip an axe. Pine and granite flank the road to the east."};
        return {"Show your equipped axe to Mira."};
    case Chapter::BeyondWalls:
        if ((progress.discovered & outskirts) != outskirts) {
            return {"Visit Elderwood (west), Stonefall (east), and Silvermere (south).",
                    visited_outskirts(progress.discovered), 3};
        }
        if (!progress.mined_moonstone) return {"Craft a Stone Pickaxe and mine Moonstone in Stonefall."};
        return {"Bring word of your survey to Elin at Silvermere."};
    case Chapter::Discovery:
        if (!known_recipe(RecipeId::WayfinderLantern)) return {"Experiment: one Mahogany Wood, one Moonstone, one Silverleaf."};
        if (equipped(ToolSlot::Field) != ItemId::WayfinderLantern) return {"Equip the Wayfinder Lantern from Inventory."};
        return {"Show Elin your lit lantern."};
    case Chapter::Echoes:
        if (region() != Region::Ruins) return {"Carry the lit lantern through Silvermere's eastern arch."};
        if ((progress.inspected & seals) != seals) {
            return {"Trace both carved seals in the flooded ruins.",
                    int(bool(progress.inspected & site_bit(SiteId::WestSeal)))
                    + int(bool(progress.inspected & site_bit(SiteId::EastSeal))), 2};
        }
        return {"Recover the Heart of Bracken in the eastern chamber."};
    case Chapter::Complete:
        return {"Adventure complete. Keep exploring with +1 yield on every harvest.", 1, 1};
    }
    return {};
}

std::optional<Interaction> Game::interact(Position target) noexcept
{
    const auto* site = site_at(target);
    if (!site || std::abs(player_.x - target.x) + std::abs(player_.y - target.y) > 1) return std::nullopt;
    auto& progress = adventure_->progress;
    const bool first = !(progress.inspected & site_bit(site->id));
    const auto reply = [site](std::string_view message, bool completed = false) {
        return Interaction{site->name, message, completed};
    };
    if (site->id == SiteId::Relic) {
        if (progress.chapter == Chapter::Complete) return reply("The Heart's light now travels with you.");
        if (progress.chapter != Chapter::Echoes || (progress.inspected & seals) != seals) {
            return reply("The relic is still sealed. Trace the west and east carvings before you return.");
        }
        progress.inspected |= site_bit(site->id);
        progress.chapter = Chapter::Complete;
        return reply("The Heart of Bracken answers the two seals. From now on, every harvest yields one extra unit.", true);
    }
    progress.inspected |= site_bit(site->id);
    switch (site->id) {
    case SiteId::Mira:
        if (progress.chapter == Chapter::Newcomer) {
            if (equipped(ToolSlot::Axe) != no_tool) {
                progress.chapter = Chapter::BeyondWalls;
                return reply("You're ready. Take the western road to Elderwood, the eastern road to Stonefall, and the south road to Silvermere. Elin will want your report.", true);
            }
            return reply("Welcome to Brackenvale. Gather pine and granite two tiles east of the crossroads. Craft a Stone Hatchet in the Workshop, equip it, then return to me.");
        }
        return reply(progress.chapter == Chapter::Complete ? "Brackenvale has its heart again. The roads are yours to wander."
            : "The western woods have oak for a pickaxe. The people beyond the gates know the land better than I do.");
    case SiteId::Rowan:
        return reply("Oak makes a strong pickaxe handle. Farther in, near the shrine, look for broad red mahogany canopies. Keep a piece of the red wood for Elin.");
    case SiteId::Tamsin:
        return reply("Moonstone glows violet in the far ledges. Equip a Stone Pickaxe made from two oak wood and two granite. A quarry wedge won't touch it.");
    case SiteId::Elin:
        if (progress.chapter == Chapter::BeyondWalls && (progress.discovered & outskirts) == outskirts && progress.mined_moonstone) {
            progress.chapter = Chapter::Discovery;
            return reply("You've walked the three roads and mined moonstone. The old lantern needs one moonstone, one silverleaf, and one mahogany wood. Try them at the Experiment Bench.", true);
        }
        if (progress.chapter == Chapter::Discovery && equipped(ToolSlot::Field) == ItemId::WayfinderLantern) {
            progress.chapter = Chapter::Echoes;
            return reply("The lantern is lit. Keep it equipped and take the boardwalk to the eastern arch. Find both carved seals before touching the Heart of Bracken.", true);
        }
        return reply(progress.chapter >= Chapter::Echoes ? "Follow the boardwalk east. Two seals guard the Heart of Bracken."
            : "Silverleaf grows along the boardwalk. Bring your news once you've visited all three outlying regions and mined moonstone.");
    case SiteId::ForestShrine: return reply("A carved lantern has a handle of red mahogany. One piece will do.");
    case SiteId::QuarrySign: return reply("The lens was cut from one piece of moonstone. An ordinary pickaxe will free it.");
    case SiteId::ShoreMarker: return reply("One silverleaf burns steadily without smoke. The arch responds only to a lit Wayfinder Lantern.");
    case SiteId::WestSeal: return reply(first ? "Your lantern reveals the first seal: 'From roots, the road begins.'"
                                             : "The west seal is already traced.");
    case SiteId::EastSeal: return reply(first ? "The second seal reads: 'The light returns to those who carry it.'"
                                             : "The east seal is already traced.");
    case SiteId::Workshop: return reply("The workshop is open to every traveller. Use the Workshop panel to craft in the field.");
    default: return std::nullopt;
    }
}

} // namespace genesis::game
