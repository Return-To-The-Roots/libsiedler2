// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ArchivItem_Map_Header.h"
#include "ErrorCodes.h"
#include "fileFormatHelpers.h"
#include "oem.h"
#include "libendian/EndianIStreamAdapter.h"
#include "libendian/EndianOStreamAdapter.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

/** @class libsiedler2::ArchivItem_Map_Header
 *
 *  Klasse für einen Mapheader.
 */

const char VALID_ID[11] = "WORLD_V1.0";
/// Size of the name and of the author in the file, including the null terminator
constexpr unsigned textFieldSize = libsiedler2::ArchivItem_Map_Header::maxTextLength + 1;

libsiedler2::ArchivItem_Map_Header::ArchivItem_Map_Header() : ArchivItem(BobType::MapHeader) {}

libsiedler2::ArchivItem_Map_Header::~ArchivItem_Map_Header() = default;

/**
 *  lädt den Mapheader aus einer Datei.
 *
 *  @param[in] file Dateihandle der Datei
 *
 *  @return liefert Null bei Erfolg, ungleich Null bei Fehler
 */
int libsiedler2::ArchivItem_Map_Header::load(std::istream& file)
{
    if(!file)
        return ErrorCode::FILE_NOT_ACCESSIBLE;

    std::array<char, 10> id;

    libendian::EndianIStreamAdapter<false, std::istream&> fs(file);
    // Signatur einlesen
    fs >> id;

    // und prüfen
    if(!fs || !isChunk(id, VALID_ID))
        return ErrorCode::WRONG_HEADER;

    // Read name. Either 20B + width/height (2B each) or up to 24B in files where the name overwrote the size
    // Ignore it for now and come back later
    long namePos = fs.getPosition();
    fs.setPositionRel(textFieldSize);
    uint16_t posWidth, posHeight;
    fs >> posWidth >> posHeight;

    fs >> gfxset >> numPlayers;

    // The null terminator is missing if all 20 bytes are used
    std::array<char, textFieldSize + 1> author;
    fs.readRaw(author.data(), textFieldSize);
    author.back() = '\0';
    this->author_ = author.data();

    fs >> playerHQx >> playerHQy;

    fs >> isInvalid; // This should be checked, but it seems some editors wrongly leave it set

    fs >> playerFaces;
    for(MapArea& area : areas)
    {
        uint8_t type = 0;
        fs >> type >> area.x >> area.y >> area.size;
        area.type = static_cast<MapArea::Type>(type);
    }

    uint16_t headerSig;
    fs >> headerSig;
    if(headerSig == 0) // On the map "Das Dreieck" there are 2 extra bytes here. This is a bug in the map!
    {
        fs >> headerSig;
        hasExtraWord_ = true;
    } else
        hasExtraWord_ = false;
    if(headerSig != 0x2711)
        return ErrorCode::WRONG_FORMAT;

    uint32_t unknown; // Might be switch for int16_t or long header blocks in WORLD#.DAT files
    fs >> unknown;

    fs >> width >> height;

    // What name format do we have?
    size_t nameLen;
    if(width == posWidth && height == posHeight)
        nameLen = textFieldSize;
    else
        nameLen = 24;
    long curPos = fs.getPosition();
    fs.setPosition(namePos);
    // The null terminator may be missing, so add one
    std::array<char, 25> name;
    fs.readRaw(name.data(), nameLen);
    name[nameLen] = '\0';
    fs.setPosition(curPos);

    ArchivItem::setName(name.data());

    return (!file) ? ErrorCode::UNEXPECTED_EOF : ErrorCode::NONE;
}

/**
 *  schreibt den Mapheader in eine Datei.
 *
 *  @param[in] file Dateihandle der Datei
 *
 *  @return liefert Null bei Erfolg, ungleich Null bei Fehler
 */
int libsiedler2::ArchivItem_Map_Header::write(std::ostream& file) const
{
    if(!file)
        return ErrorCode::FILE_NOT_ACCESSIBLE;

    libendian::EndianOStreamAdapter<false, std::ostream&> fs(file);
    // Signatur
    std::array<char, 10> id;
    setChunkId(id, VALID_ID);
    fs << id;

    const std::string oemName = ArchivItem::getName().substr(0, maxTextLength);
    std::array<char, textFieldSize> name{};
    std::copy(oemName.begin(), oemName.end(), name.begin());
    // Size used by S2 for unlimited play
    fs << name << width << height;

    fs << gfxset << numPlayers;

    const std::string oemAuthor = author_.substr(0, maxTextLength);
    std::array<char, textFieldSize> author{};
    std::copy(oemAuthor.begin(), oemAuthor.end(), author.begin());
    fs << author << playerHQx << playerHQy;

    fs << isInvalid; // This should be checked, but it seems some editors wrongly leave it set

    fs << playerFaces;
    for(const MapArea& area : areas)
        fs << static_cast<uint8_t>(area.type) << area.x << area.y << area.size;

    // Header sig
    fs << uint16_t(0x2711) << uint32_t(0);

    // Breite einlesen
    fs << width;

    // Höhe einlesen
    fs << height;

    return (!file) ? ErrorCode::UNEXPECTED_EOF : ErrorCode::NONE;
}

void libsiedler2::ArchivItem_Map_Header::setName(const std::string& name)
{
    ArchivItem::setName(Utf8ToOem(name));
}

std::string libsiedler2::ArchivItem_Map_Header::getName() const
{
    return OemToUtf8(ArchivItem::getName());
}

/**
 *  liefert die Breite der Map.
 */
uint16_t libsiedler2::ArchivItem_Map_Header::getWidth() const
{
    return width;
}

/**
 *  setzt die Breite der Map.
 *
 *  @param[in] width Breite der Map
 */
void libsiedler2::ArchivItem_Map_Header::setWidth(uint16_t width)
{
    this->width = width;
}

/**
 *  liefert die Höhe der Map.
 */
uint16_t libsiedler2::ArchivItem_Map_Header::getHeight() const
{
    return height;
}

/**
 *  setzt die Höhe der Map.
 *
 *  @param[in] height Höhe der Map
 */
void libsiedler2::ArchivItem_Map_Header::setHeight(uint16_t height)
{
    this->height = height;
}

/**
 *  liefert das GfxSet der Map.
 */
uint8_t libsiedler2::ArchivItem_Map_Header::getGfxSet() const
{
    return gfxset;
}

/**
 *  setzt das GfxSet der Map.
 *
 *  @param[in] gfxset GfxSet der Map
 */
void libsiedler2::ArchivItem_Map_Header::setGfxSet(uint8_t gfxset)
{
    this->gfxset = gfxset;
}

/**
 *  liefert die Spielerzahl der Map.
 */
uint8_t libsiedler2::ArchivItem_Map_Header::getNumPlayers() const
{
    return numPlayers;
}

/**
 *  setzt die Spielerzahl der Map.
 *
 *  @param[in] player Spielerzahl der Map
 */
void libsiedler2::ArchivItem_Map_Header::setNumPlayers(uint8_t numPlayers)
{
    this->numPlayers = numPlayers;
}

/**
 *  liefert den Autor der Map.
 */
std::string libsiedler2::ArchivItem_Map_Header::getAuthor() const
{
    return OemToUtf8(author_);
}

/**
 *  setzt den Autor der Map.
 *
 *  @param[in] author Autor der Map
 */
void libsiedler2::ArchivItem_Map_Header::setAuthor(const std::string& author)
{
    this->author_ = Utf8ToOem(author);
}

/**
 * Sets position of the headquarter for the specified player.
 *
 * @param player player number (0-6)
 * @param x x-coordinate of the headquarter
 * @param y y-coordinate of the headquarter
 */
void libsiedler2::ArchivItem_Map_Header::setPlayerHQ(const uint32_t player, const uint16_t x, const uint16_t y)
{
    if(player >= playerHQx.size())
        throw std::range_error("Only " + std::to_string(maxPlayers) + " players allowed!");
    playerHQx[player] = x;
    playerHQy[player] = y;
}

/**
 * Gets position of the headquarter for the specified player.
 *
 * @param player player number (0-6)
 * @param[out] x x-coordinate of the headquarter
 * @param[out] y y-coordinate of the headquarter
 */
void libsiedler2::ArchivItem_Map_Header::getPlayerHQ(const uint32_t player, uint16_t& x, uint16_t& y) const
{
    if(player >= playerHQx.size())
        throw std::range_error("Only " + std::to_string(maxPlayers) + " players allowed!");
    x = playerHQx[player];
    y = playerHQy[player];
}

const libsiedler2::MapArea& libsiedler2::ArchivItem_Map_Header::getArea(const unsigned index) const
{
    if(index >= areas.size())
        throw std::range_error("Only " + std::to_string(maxAreas) + " areas allowed!");
    return areas[index];
}

void libsiedler2::ArchivItem_Map_Header::setArea(const unsigned index, const MapArea& area)
{
    if(index >= areas.size())
        throw std::range_error("Only " + std::to_string(maxAreas) + " areas allowed!");
    areas[index] = area;
}
