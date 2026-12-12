#include "xwe/gameplay/MetaCatalog.h"
#include <cassert>
#include <filesystem>
#include <fstream>

int main() {
    const auto dir = std::filesystem::temp_directory_path() / "xwe_meta_catalog_smoke";
    std::filesystem::create_directories(dir);
    const auto file = dir / "sample.meta";
    {
        std::ofstream out(file);
        out << "<?xml version=\"1.0\"?>\n"
               "<meta kind=\"armor\" id=\"smoke_vest\">\n"
               " <slot>torso</slot><material>composite</material><quality>3</quality>\n"
               " <durability>120</durability><protection>0.34</protection>\n"
               " <mobilityPenalty>0.12</mobilityPenalty><weightKg>3.8</weightKg>\n"
               " <priceMultiplier>1.0</priceMultiplier>\n"
               "</meta>\n";
    }
    xwe::gameplay::MetaCatalog catalog;
    std::string error;
    assert(catalog.LoadDirectory(dir, &error));
    const auto* record = catalog.Find("armor", "smoke_vest");
    assert(record != nullptr);
    xwe::gameplay::ArmorConfig armor;
    assert(catalog.CreateArmor(*record, armor, &error));
    assert(armor.id == "smoke_vest");
    assert(armor.slot == xwe::gameplay::ArmorSlot::Torso);
    std::filesystem::remove_all(dir);
    return 0;
}
