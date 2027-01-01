// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "cmpFiles.h"
#include "test/config.h"
#include "libsiedler2/Archiv.h"
#include "libsiedler2/ArchivItem_Map.h"
#include "libsiedler2/ArchivItem_Map_Header.h"
#include "libsiedler2/ErrorCodes.h"
#include "libsiedler2/libsiedler2.h"
#include "libsiedler2/oem.h"
#include "s25util/tmpFile.h"
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace bfs = boost::filesystem;

BOOST_AUTO_TEST_SUITE(Maps)

BOOST_AUTO_TEST_CASE(ReadWriteSWD)
{
    const bfs::path mapPath = libsiedler2::test::inputPath / "map.SWD";
    const bfs::path mapOutPath = libsiedler2::test::outputPath / "outMap.SWD";
    BOOST_TEST_REQUIRE(bfs::exists(mapPath));
    libsiedler2::Archiv act;
    BOOST_TEST_REQUIRE(libsiedler2::load(mapPath, act) == 0);
    BOOST_TEST_REQUIRE(libsiedler2::write(mapOutPath, act) == 0);
    BOOST_TEST(testFilesEqual(mapOutPath, mapPath));
}

BOOST_AUTO_TEST_CASE(ReadWriteWLD)
{
    const bfs::path mapPath = libsiedler2::test::inputPath / "map.wld";
    const bfs::path mapOutPath = libsiedler2::test::outputPath / "outMap.wld";
    BOOST_TEST_REQUIRE(bfs::exists(mapPath));
    libsiedler2::Archiv act;
    BOOST_TEST_REQUIRE(libsiedler2::load(mapPath, act) == 0);
    BOOST_TEST_REQUIRE(libsiedler2::write(mapOutPath, act) == 0);
    BOOST_TEST(testFilesEqual(mapOutPath, mapPath));
}

BOOST_AUTO_TEST_CASE(ReadFaultyWLD)
{
    // Copy of map.wld but has an extra word and a name without a null terminator
    const bfs::path mapPath = libsiedler2::test::inputPath / "faultyMap.wld";
    const bfs::path mapOutPath = libsiedler2::test::outputPath / "faultyMap.wld";
    const bfs::path okMapPath = libsiedler2::test::inputPath / "map.wld";
    BOOST_TEST_REQUIRE(bfs::exists(mapPath));
    libsiedler2::Archiv act;
    BOOST_TEST_REQUIRE(libsiedler2::load(mapPath, act) == 0);
    BOOST_TEST_REQUIRE(libsiedler2::write(mapOutPath, act) == 0);
    BOOST_TEST(testFilesEqual(mapOutPath, okMapPath));
}

BOOST_AUTO_TEST_CASE(ReadMapAreas)
{
    libsiedler2::Archiv act;
    BOOST_TEST_REQUIRE(libsiedler2::load(libsiedler2::test::inputPath / "map.SWD", act) == 0);
    const auto* map = dynamic_cast<const libsiedler2::ArchivItem_Map*>(act[0]);
    BOOST_TEST_REQUIRE(map);
    BOOST_TEST((map->getHeader().getArea(0).type == libsiedler2::MapArea::Type::Water));
    const libsiedler2::MapArea& area = map->getHeader().getArea(1);
    BOOST_TEST((area.type == libsiedler2::MapArea::Type::Land));
    BOOST_TEST(area.x == 5);
    BOOST_TEST(area.y == 4);
    BOOST_TEST(area.size == 1011u);
}

BOOST_AUTO_TEST_CASE(ReadMapWithoutEndMarker)
{
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(32);
    header.setHeight(32);
    libsiedler2::ArchivItem_Map map;
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    map.extraInfo = {{1, 2, 3}, {4, 5, 6}};
    std::stringstream fullFile;
    BOOST_TEST_REQUIRE(map.write(fullFile) == 0);
    const std::string content = fullFile.str();

    // Missing: only the end marker, also a part of the last animal, the whole list
    for(const auto& [missingBytes, numAnimals] : {std::pair(1u, 2u), std::pair(2u, 1u), std::pair(11u, 0u)})
    {
        std::istringstream file(content.substr(0, content.size() - missingBytes));
        libsiedler2::ArchivItem_Map loadedMap;
        BOOST_TEST(loadedMap.load(file, false) == libsiedler2::ErrorCode::UNEXPECTED_EOF);
        BOOST_TEST(loadedMap.extraInfo.size() == numAnimals);
    }
}

BOOST_AUTO_TEST_CASE(ReusedMapHasNoOldAnimals)
{
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(32);
    header.setHeight(32);
    libsiedler2::ArchivItem_Map map;
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    map.extraInfo = {{1, 2, 3}};
    std::stringstream file;
    BOOST_TEST_REQUIRE(map.write(file) == 0);

    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    BOOST_TEST(map.extraInfo.empty());

    BOOST_TEST_REQUIRE(map.load(file, false) == 0);
    BOOST_TEST_REQUIRE(map.extraInfo.size() == 1u);
    file.seekg(0);
    BOOST_TEST_REQUIRE(map.load(file, true) == 0);
    BOOST_TEST(map.extraInfo.empty());

    map.extraInfo = {{1, 2, 3}};
    std::istringstream emptyFile;
    BOOST_TEST(map.load(emptyFile, false) != 0);
    BOOST_TEST(map.extraInfo.empty());
}

BOOST_AUTO_TEST_CASE(CreateAndModifyMap)
{
    libsiedler2::ArchivItem_Map map;
    libsiedler2::ArchivItem_Map_Header header;
    header.setName("TestName");
    header.setAuthor("FooAuthor");
    header.setWidth(32);
    header.setHeight(42);
    header.setGfxSet(3);
    header.setNumPlayers(4);
    header.setPlayerHQ(0, 1, 2);
    header.setPlayerHQ(1, 6, 8);
    header.setPlayerHQ(2, 13, 17);
    header.setPlayerHQ(3, 23, 47);
    header.setMarkedInvalid(true);
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    using libsiedler2::MapLayer;
    for(unsigned i = 0; i <= static_cast<unsigned>(MapLayer::Lakes); ++i)
        BOOST_TEST_REQUIRE(map.hasLayer(static_cast<MapLayer>(i)));
    constexpr auto maxAreas = libsiedler2::ArchivItem_Map_Header::maxAreas;
    map.getHeader().setArea(maxAreas - 1, {libsiedler2::MapArea::Type::Water, 0x123, 0x234, 0x12345678});
    BOOST_CHECK_THROW(map.getHeader().getArea(maxAreas), std::range_error);
    BOOST_CHECK_THROW(map.getHeader().setArea(maxAreas, {}), std::range_error);
    map.setMapDataAt(MapLayer::Altitude, 10, 5);
    map.setMapDataAt(MapLayer::Altitude, 13, 17, 42);
    map.setMapDataAt(MapLayer::Resources, 11, 7);
    map.setMapDataAt(MapLayer::Resources, 19, 23, 24);
    map.extraInfo = {{1, 2, 3}};

    TmpFile tmpMap(".wld");
    BOOST_TEST_REQUIRE(map.write(tmpMap.getStream()) == 0);
    tmpMap.close();
    libsiedler2::Archiv act;
    BOOST_TEST_REQUIRE(libsiedler2::load(tmpMap.filePath, act) == 0);
    const auto* newMap = dynamic_cast<const libsiedler2::ArchivItem_Map*>(act[0]);
    BOOST_TEST_REQUIRE(newMap);
    BOOST_TEST(newMap->getHeader().isMarkedInvalid());
    BOOST_TEST((newMap->getHeader().getArea(0).type == libsiedler2::MapArea::Type::Unused));
    const libsiedler2::MapArea& area = newMap->getHeader().getArea(maxAreas - 1);
    BOOST_TEST((area.type == libsiedler2::MapArea::Type::Water));
    BOOST_TEST(area.x == 0x123);
    BOOST_TEST(area.y == 0x234);
    BOOST_TEST(area.size == 0x12345678u);
    BOOST_TEST(newMap->getMapDataAt(MapLayer::Altitude, 10) == 5);
    BOOST_TEST(newMap->getMapDataAt(MapLayer::Altitude, 13, 17) == 42);
    BOOST_TEST(newMap->getMapDataAt(MapLayer::Resources, 11) == 7);
    BOOST_TEST(newMap->getMapDataAt(MapLayer::Resources, 19, 23) == 24);

    map.getHeader().setMarkedInvalid(false);
    BOOST_TEST(!map.getHeader().isMarkedInvalid());

    // Also test cloning
    auto clonedMapItem = clone(act[0]);
    BOOST_TEST_REQUIRE(!!clonedMapItem);
    const auto* clonedMap = dynamic_cast<const libsiedler2::ArchivItem_Map*>(clonedMapItem.get());
    BOOST_TEST_REQUIRE(clonedMap);
    TmpFile tmpMap2(".wld");
    BOOST_TEST_REQUIRE(clonedMap->write(tmpMap2.getStream()) == 0);
    tmpMap2.close();
    BOOST_TEST(testFilesEqual(tmpMap.filePath, tmpMap2.filePath));
}

BOOST_AUTO_TEST_CASE(NameAndAuthorAreUtf8)
{
    constexpr size_t namePos = 10;
    constexpr size_t authorPos = 36;
    constexpr auto maxTextLength = libsiedler2::ArchivItem_Map_Header::maxTextLength;
    constexpr auto textFieldSize = maxTextLength + 1;
    const std::string sizeField = "\x20\x01\x40\x03";

    const auto writeHeader = [](const std::string& name, const std::string& author) {
        libsiedler2::ArchivItem_Map_Header header;
        header.setWidth(0x120);
        header.setHeight(0x340);
        header.setName(name);
        header.setAuthor(author);
        std::ostringstream file;
        BOOST_TEST_REQUIRE(header.write(file) == 0);
        return file.str();
    };
    const auto loadHeader = [](const std::string& content) {
        std::istringstream file(content);
        libsiedler2::ArchivItem_Map_Header header;
        BOOST_TEST_REQUIRE(header.load(file) == 0);
        return header;
    };
    const auto oemUmlauts = [](size_t count) { return std::string(count, '\x84'); };

    // The length is limited by the characters in the file, not by the bytes in UTF-8.
    // Both texts always have a null terminator, and the name is followed by the map size
    for(const unsigned length : {1u, maxTextLength - 1, maxTextLength, maxTextLength + 1})
    {
        const std::string utf8Umlauts = libsiedler2::OemToUtf8(oemUmlauts(length));
        const std::string content = writeHeader(utf8Umlauts, utf8Umlauts);
        const std::string expectedOemText = oemUmlauts(std::min(length, maxTextLength));
        std::string expectedField = expectedOemText;
        expectedField.resize(textFieldSize);
        BOOST_TEST(content.substr(namePos, textFieldSize + sizeField.size()) == expectedField + sizeField);
        BOOST_TEST(content.substr(authorPos, textFieldSize) == expectedField);

        const auto header = loadHeader(content);
        BOOST_TEST(header.getName() == libsiedler2::OemToUtf8(expectedOemText));
        BOOST_TEST(header.getAuthor() == libsiedler2::OemToUtf8(expectedOemText));
    }

    // Texts without a null terminator are loaded completely
    std::string content = writeHeader("", "");
    content.replace(namePos, textFieldSize, oemUmlauts(textFieldSize));
    content.replace(authorPos, textFieldSize, oemUmlauts(textFieldSize));
    const auto fullHeader = loadHeader(content);
    BOOST_TEST(fullHeader.getName() == libsiedler2::OemToUtf8(oemUmlauts(textFieldSize)));
    BOOST_TEST(fullHeader.getAuthor() == libsiedler2::OemToUtf8(oemUmlauts(textFieldSize)));

    // Characters that don't exist in ANSI are kept too: Greek alpha and the block character
    content = writeHeader("Maps", "Author");
    content.replace(namePos, 4, "M\xE0\xDBs");
    content.replace(authorPos, 6, "\xDButho\xE0");
    const auto header = loadHeader(content);
    BOOST_TEST(header.getName() == "M\xCE\xB1\xE2\x96\x88s");
    BOOST_TEST(header.getAuthor() == "\xE2\x96\x88utho\xCE\xB1");
    std::ostringstream file;
    BOOST_TEST_REQUIRE(header.write(file) == 0);
    BOOST_TEST((file.str() == content));

    // Replaced characters are visible before saving, also when using the base class
    libsiedler2::ArchivItem_Map_Header header2;
    header2.setName("\xC3\x81vila \xE2\x82\xAC");
    header2.setAuthor("\xC3\x81vila \xE2\x82\xAC");
    BOOST_TEST(static_cast<const libsiedler2::ArchivItem&>(header2).getName() == "Avila ?");
    BOOST_TEST(header2.getAuthor() == "Avila ?");
}

BOOST_AUTO_TEST_CASE(RestoresSizeOverwrittenByName)
{
    constexpr size_t namePos = 10;
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(64);
    header.setHeight(96);
    header.setName("Countryside by a Riv");
    std::ostringstream okFile;
    BOOST_TEST_REQUIRE(header.write(okFile) == 0);

    // The name uses the 4 bytes of the size too
    std::string longName = "Countryside by a River";
    longName.resize(24);
    std::string content = okFile.str();
    content.replace(namePos, longName.size(), longName);
    std::istringstream faultyFile(content);
    libsiedler2::ArchivItem_Map_Header loadedHeader;
    BOOST_TEST_REQUIRE(loadedHeader.load(faultyFile) == 0);
    BOOST_TEST(loadedHeader.getName() == "Countryside by a River");
    BOOST_TEST(loadedHeader.getWidth() == 64);
    BOOST_TEST(loadedHeader.getHeight() == 96);

    std::ostringstream restoredFile;
    BOOST_TEST_REQUIRE(loadedHeader.write(restoredFile) == 0);
    BOOST_TEST((restoredFile.str() == okFile.str()));
}

BOOST_AUTO_TEST_CASE(ReadDamagedMap)
{
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(32);
    header.setHeight(32);
    libsiedler2::ArchivItem_Map map;
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    std::stringstream fullFile;
    BOOST_TEST_REQUIRE(map.write(fullFile) == 0);
    const std::string content = fullFile.str();

    const auto loadMap = [](const std::string& fileContent) {
        std::istringstream file(fileContent);
        return libsiedler2::ArchivItem_Map().load(file, false);
    };
    constexpr unsigned firstLayerPos = 2352;
    constexpr unsigned layerHeaderSize = 16;

    // The last layer is followed by the end marker of the animals.
    // Wrong sizes are tested there, because a wrong length in an earlier layer would also fail at the next layer
    const size_t lastLayerPos = content.size() - 1 - header.getWidth() * header.getHeight() - layerHeaderSize;
    // Offsets of the width, the height and the length in the header of the layer
    for(const unsigned offset : {6, 8, 12})
    {
        std::string wrongSize = content;
        wrongSize[lastLayerPos + offset]++;
        BOOST_TEST(loadMap(wrongSize) == libsiedler2::ErrorCode::WRONG_FORMAT);
    }

    // The unknown value before the map size is ignored
    std::string unknownValue = content;
    unknownValue[firstLayerPos - 8] = 1;
    BOOST_TEST(loadMap(unknownValue) == libsiedler2::ErrorCode::NONE);

    // A multiplier of 0 (offset 10) marks a layer as unused, so it must not have any data
    std::string unusedLayer = content;
    unusedLayer[firstLayerPos + 10] = 0;
    unusedLayer.erase(firstLayerPos + layerHeaderSize, header.getWidth() * header.getHeight());
    BOOST_TEST(loadMap(unusedLayer) == libsiedler2::ErrorCode::WRONG_FORMAT);
    // Set its length (offset 12) to 0
    unusedLayer.replace(firstLayerPos + 12, 4, 4, '\0');
    BOOST_TEST(loadMap(unusedLayer) == libsiedler2::ErrorCode::NONE);

    // Maps with unused layers can be written
    std::istringstream unusedLayerFile(unusedLayer);
    BOOST_TEST_REQUIRE(map.load(unusedLayerFile, false) == libsiedler2::ErrorCode::NONE);
    std::ostringstream writtenFile;
    BOOST_TEST(map.write(writtenFile) == libsiedler2::ErrorCode::NONE);
}

BOOST_AUTO_TEST_CASE(WriteMissingLayersAsUnused)
{
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(32);
    header.setHeight(32);
    libsiedler2::ArchivItem_Map map;
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));
    std::stringstream fullFile;
    BOOST_TEST_REQUIRE(map.write(fullFile) == 0);

    // With only the header loaded, the map has no layers
    BOOST_TEST_REQUIRE(map.load(fullFile, true) == 0);
    std::stringstream file;
    BOOST_TEST_REQUIRE(map.write(file) == 0);
    BOOST_TEST_REQUIRE(map.load(file, false) == 0);
    for(unsigned i = 0; i < libsiedler2::ArchivItem_Map::NUM_SWD_LAYERS; ++i)
        BOOST_TEST(!map.hasLayer(static_cast<libsiedler2::MapLayer>(i)));
}

BOOST_AUTO_TEST_CASE(DontWriteMapWithWrongSize)
{
    libsiedler2::ArchivItem_Map_Header header;
    header.setWidth(32);
    header.setHeight(32);
    libsiedler2::ArchivItem_Map map;
    map.init(std::make_unique<libsiedler2::ArchivItem_Map_Header>(header));

    std::stringstream file;
    map.getHeader().setWidth(30);
    BOOST_TEST(map.write(file) == libsiedler2::ErrorCode::WRONG_ARCHIVE);
    map.getHeader().setWidth(32);
    map.getLayer(libsiedler2::MapLayer::Lakes).pop_back();
    BOOST_TEST(map.write(file) == libsiedler2::ErrorCode::WRONG_ARCHIVE);

    map.getLayer(libsiedler2::MapLayer::Lakes).push_back(0);
    BOOST_TEST(map.write(file) == libsiedler2::ErrorCode::NONE);
}

BOOST_AUTO_TEST_SUITE_END()
