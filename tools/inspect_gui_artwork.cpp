#include <juce_graphics/juce_graphics.h>
#include <BinaryData.h>

#include <algorithm>
#include <cstdio>
#include <memory>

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

    static const char* requiredGuiAssets[] =
    {
        "IMPUT/IMPUT_GAIN_L.png", "IMPUT/IMPUT_GAIN_R.png",
        "AC_THRESHOLD/AC_THRESHOLD_L.png", "AC_THRESHOLD/AC_THRESHOLD_R.png",
        "TIME_CONST/TIME_CONST_L.png", "TIME_CONST/TIME_CONST_R.png",
        "METERING/metering_L.png", "METERING/metering_R.png",
        "vu/FONDO_VU/fondo_vu_L.png", "vu/FONDO_VU/fondo_vu_R.png",
        "vu/DIBUJO_VU_L__GROUP.png", "vu/DIBUJO_VU_R__GROUP.png",
        "vu/AGUJA/aguja_L.png", "vu/AGUJA/aguja_R.png",
        "vu/TAPA_vU/tapa_Vu_L.png", "vu/TAPA_vU/tapa_Vu_R.png",
        "luz_POWER/luz_power_OFF.png", "luz_POWER/luz_power_ON.png",
        "PALANCA/palanca_oFF.png", "PALANCA/palanca_ON.png",
        "link_vert_lat_vert_link_ind/link_vert_lat_vert_link_ind.png"
    };

    int requiredFound = 0;
    for (const auto* name : requiredGuiAssets)
    {
        if (archive.getIndexOfFileName(name) >= 0)
            ++requiredFound;
        else
        {
            std::fprintf(stderr, "ERROR missing GUI artwork: %s\n", name);
            allReadable = false;
        }
    }
    std::printf("Required GUI artwork: %d/%d entries found\\n",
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
        }
        else
        {
            std::printf("IMAGE  %s canvas=%dx%d alpha=(%d,%d)-(%d,%d) size=%dx%d\n",
                        entry->filename.toRawUTF8(), image.getWidth(), image.getHeight(),
                        minX, minY, maxX, maxY, maxX - minX + 1, maxY - minY + 1);
        }
    }

    std::printf("Artwork PNGs: %d found, %d decoded\n", pngCount, decodedCount);
    if (pngCount == 0 || decodedCount != pngCount)
        allReadable = false;

    return allReadable ? 0 : 2;
}
