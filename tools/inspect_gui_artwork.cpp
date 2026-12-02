#include <juce_graphics/juce_graphics.h>
#include <BinaryData.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>

int main()
{
    using namespace juce;
    auto* memory = new MemoryInputStream(BinaryData::PanelArtwork_zip,
                                         (size_t) BinaryData::PanelArtwork_zipSize,
                                         false);
    ZipFile archive(memory, true);
    std::printf("Embedded artwork archive: %d entries\\n", archive.getNumEntries());

    bool allReadable = true;
    for (int i = 0; i < archive.getNumEntries(); ++i)
    {
        const auto* entry = archive.getEntry(i);
        if (entry == nullptr || !entry->filename.endsWithIgnoreCase(".png"))
            continue;

        std::unique_ptr<InputStream> input(archive.createStreamForEntry(i));
        if (!input)
        {
            std::printf("ERROR stream: %s\\n", entry->filename.toRawUTF8());
            allReadable = false;
            continue;
        }

        auto image = ImageFileFormat::loadFrom(input.get());
        if (!image.isValid())
        {
            std::printf("ERROR decode: %s\\n", entry->filename.toRawUTF8());
            allReadable = false;
            continue;
        }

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
            std::printf("EMPTY  %s canvas=%dx%d\\n", entry->filename.toRawUTF8(),
                        image.getWidth(), image.getHeight());
        else
            std::printf("IMAGE  %s canvas=%dx%d alpha=(%d,%d)-(%d,%d) size=%dx%d\\n",
                        entry->filename.toRawUTF8(), image.getWidth(), image.getHeight(),
                        minX, minY, maxX, maxY, maxX - minX + 1, maxY - minY + 1);
    }

    return allReadable ? 0 : 2;
}
