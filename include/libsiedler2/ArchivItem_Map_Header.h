// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ArchivItem.h"
#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>

namespace libsiedler2 {
/// Connected area of land or water. S2 uses these areas, e.g. for ships
struct MapArea
{
    enum class Type : uint8_t
    {
        Unused = 0,
        Land = 1,
        Water = 2
    };
    Type type = Type::Unused;
    /// First point of the area, searching row by row from the top left
    uint16_t x = 0, y = 0;
    /// Number of points
    uint32_t size = 0;
};

/// Header of a map file.
/// The name and the author are stored as OEM (CP437), as in the file.
/// They are returned and set as UTF-8 instead of ANSI because ANSI cannot represent all OEM characters.
class ArchivItem_Map_Header : public ArchivItem
{
public:
    /// Maximum number of players supported in the map header
    static constexpr unsigned maxPlayers = 7; // S2 supports only 7 players

    /// Maximum number of characters that write() stores for the name or author.
    /// The file has space for one more, but S2 needs a null terminator there and may crash without it
    static constexpr unsigned maxTextLength = 19;

    /// The map file always contains this many areas, unused ones have the type Unused
    static constexpr unsigned maxAreas = 250;
    /// Value in MapLayer::Lakes for points that don't belong to an area
    static constexpr uint8_t neitherLandNorWater = 0xFE;

    ArchivItem_Map_Header();
    ~ArchivItem_Map_Header() override;
    RTTR_CLONEABLE(ArchivItem_Map_Header)

    /// lädt den Mapheader aus einer Datei.
    int load(std::istream& file);
    /// Write the header to a file.
    int write(std::ostream& file) const;

    /// Set the name from UTF-8. Characters that don't exist in OEM become a similar one or '?'
    void setName(const std::string& name) override;
    /// Return the name as UTF-8
    std::string getName() const override;

    uint16_t getWidth() const;
    void setWidth(uint16_t width);

    uint16_t getHeight() const;
    void setHeight(uint16_t height);

    uint8_t getGfxSet() const;
    void setGfxSet(uint8_t gfxset);

    uint8_t getNumPlayers() const;
    void setNumPlayers(uint8_t numPlayers);

    /// Return the author as UTF-8
    std::string getAuthor() const;
    /// Set the author from UTF-8. Characters that don't exist in OEM become a similar one or '?'
    void setAuthor(const std::string& author);

    void setPlayerHQ(uint32_t player, uint16_t x, uint16_t y);
    void getPlayerHQ(uint32_t player, uint16_t& x, uint16_t& y) const;

    /// Get an area by its index, which must be less than maxAreas.
    /// MapLayer::Lakes contains the index of the area for each point of the map, or neitherLandNorWater
    const MapArea& getArea(unsigned index) const;
    /// Set an area by its index, which must be less than maxAreas
    void setArea(unsigned index, const MapArea& area);

    /// Return whether the map is marked as invalid.
    /// The S2 editor marks maps in which it finds an error, but valid maps may be marked too
    bool isMarkedInvalid() const { return isInvalid != 0; }
    void setMarkedInvalid(bool invalid) { isInvalid = invalid ? 1 : 0; }

    bool hasExtraWord() const { return hasExtraWord_; }

private:
    uint16_t width = 0;
    uint16_t height = 0;
    uint8_t gfxset = 0;
    uint8_t numPlayers = 0;
    std::string author_; // OEM
    std::array<uint16_t, maxPlayers> playerHQx{}, playerHQy{};
    uint8_t isInvalid = 0;
    std::array<uint8_t, maxPlayers> playerFaces{};
    std::array<MapArea, maxAreas> areas{};
    bool hasExtraWord_ = false;
};
} // namespace libsiedler2
