#include <juce_graphics/juce_graphics.h>
#include <BinaryData.h>

#include <algorithm>
#include <cstdio>
#include <memory>

struct RequiredGuiAsset
{
    const char* name;
    int x, y, width, height;
};

static const RequiredGuiAsset requiredGuiAssets[] =
{
    { "IMPUT/IMPUT_GAIN_L.png", 1162, 234, 401, 404 },
    { "IMPUT/IMPUT_GAIN_R.png", 1162, 1053, 401, 405 },
    { "AC_THRESHOLD/AC_THRESHOLD_L.png", 1596, 233, 402, 403 },
    { "AC_THRESHOLD/AC_THRESHOLD_R.png", 1594, 1052, 401, 404 },
    { "TIME_CONST/TIME_CONST_L.png", 2547, 201, 237, 271 },
    { "TIME_CONST/TIME_CONST_R.png", 2548, 1022, 237, 271 },
    { "METERING/metering_L.png", 843, 250, 299, 401 },
    { "METERING/metering_R.png", 843, 1072, 299, 408 },
    { "vu/FONDO_VU/fondo_vu_L.png", 311, 247, 358, 241 },
    { "vu/FONDO_VU/fondo_vu_R.png", 262, 1065, 407, 368 },
    { "vu/DIBUJO_VU_L__GROUP.png", 320, 303, 344, 112 },
    { "vu/DIBUJO_VU_R__GROUP.png", 320, 1122, 344, 112 },
    { "vu/AGUJA/aguja_L.png", 319, 385, 162, 138 },
    { "vu/AGUJA/aguja_R.png", 318, 1203, 164, 140 },
    { "vu/TAPA_vU/tapa_Vu_L.png", 211, 139, 572, 597 },
    { "vu/TAPA_vU/tapa_Vu_R.png", 211, 957, 572, 597 },
    { "luz_POWER/luz_power_OFF.png", 278, 736, 221, 220 },
    { "luz_POWER/luz_power_ON.png", 273, 733, 226, 223 },
    { "PALANCA/palanca_oFF.png", 518, 755, 184, 191 },
    { "PALANCA/palanca_ON.png", 518, 760, 184, 191 },
    { "link_vert_lat_vert_link_ind/link_vert_lat_vert_link_ind.png", 2430, 725, 255, 248 }
};

int main()
{
    using namespace juce;

    MemoryInputStream memory(BinaryData::PanelArtwork_zip,
                             static_cast<size_t>(BinaryData::PanelArtwork_zipSize),
                             false);
    ZipFile archive(&memory, false);
    if (archive.getNumEntries() <= 0)
    {
        std::fprintf(stderr, "ERROR: embedded artwork archive is empty or invalid.\n");
        return 2;
    }

    std::printf("Embedded artwork archive: %d entries\n", archive.getNumEntries());

    bool allReadable = true;
    int pngCount = 0;
    int decodedCount = 0;
    int requiredFound = 0;

    for (const auto& asset : requiredGuiAssets)
    {
        if (archive.getIndexOfFileName(asset.name) >= 0)
            ++requiredFound;
        else
        {
            std::fprintf(stderr, "ERROR missing GUI artwork: %s\n", asset.name);
            allReadable = false;
        }
    }

    std::printf("Required GUI artwork: %d/%d entries found\n",
                requiredFound, static_cast<int>(sizeof(requiredGuiAssets) / sizeof(requiredGuiAssets[0])));

    for (int i = 0; i < archive.getNumEntries(); ++i)
    {
        const auto* entry = archive.getEntry(i);
        if (entry == nullptr || !entry->filename.endsWithIgnoreCase(".png"))
            continue;

        ++pngCount;
        std::unique_ptr<InputStream> input(archive.createStreamForEntry(i));
        if (!input)
        {
            std::fprintf(stderr, "ERROR stream: %s\n", entry->filename.toRawUTF8());
            allReadable = false;
            continue;
        }

        auto image = ImageFileFormat::loadFrom(*input);
        if (!image.isValid())
        {
            std::fprintf(stderr, "ERROR decode: %s\n", entry->filename.toRawUTF8());
            allReadable = false;
            continue;
        }

        ++decodedCount;
        int minX = image.getWidth(), minY = image.getHeight();
        int maxX = -1, maxY = -1;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                if (image.getPixelAt(x, y).getAlpha() > 8)
                {
                    minX = std::min(minX, x);
                    minY = std::min(minY, y);
                    maxX = std::max(maxX, x);
                    maxY = std::max(maxY, y);
                }

        if (maxX < minX || maxY < minY)
        {
            std::printf("EMPTY  %s canvas=%dx%d\n", entry->filename.toRawUTF8(),
                        image.getWidth(), image.getHeight());
            allReadable = false;
            continue;
        }

        const int alphaWidth = maxX - minX + 1;
        const int alphaHeight = maxY - minY + 1;
        std::printf("IMAGE  %s canvas=%dx%d alpha=(%d,%d)-(%d,%d) size=%dx%d\n",
                    entry->filename.toRawUTF8(), image.getWidth(), image.getHeight(),
                    minX, minY, maxX, maxY, alphaWidth, alphaHeight);

        for (const auto& asset : requiredGuiAssets)
            if (entry->filename == asset.name
                && (minX != asset.x || minY != asset.y
                    || alphaWidth != asset.width || alphaHeight != asset.height))
            {
                std::fprintf(stderr,
                    "ERROR alpha bounds mismatch for %s: got (%d,%d %dx%d), expected (%d,%d %dx%d)\n",
                    asset.name, minX, minY, alphaWidth, alphaHeight,
                    asset.x, asset.y, asset.width, asset.height);
                allReadable = false;
            }
    }

    std::printf("Artwork PNGs: %d found, %d decoded\n", pngCount, decodedCount);
    if (pngCount == 0 || decodedCount != pngCount || requiredFound != static_cast<int>(sizeof(requiredGuiAssets) / sizeof(requiredGuiAssets[0])))
        allReadable = false;

    return allReadable ? 0 : 2;
}
