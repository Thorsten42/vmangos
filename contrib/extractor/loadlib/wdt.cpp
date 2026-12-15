#define _CRT_SECURE_NO_DEPRECATE

#include "wdt.h"
#include <string.h>

bool wdt_MWMO::prepareLoadedData()
{
    if (!isChunk(fcc_txt, "MWMO"))
        return false;
    return true;
}

bool wdt_MPHD::prepareLoadedData()
{
    if (!isChunk(fcc_txt, "MPHD"))
        return false;
    return true;
}

bool wdt_MAIN::prepareLoadedData()
{
    if (!isChunk(fcc_txt, "MAIN"))
        return false;
    return true;
}

WDT_file::WDT_file()
{
    mphd = 0;
    main = 0;
    wmo  = 0;
}

WDT_file::~WDT_file()
{
    free();
}

void WDT_file::free()
{
    mphd = 0;
    main = 0;
    wmo  = 0;
    FileLoader::free();
}

bool WDT_file::prepareLoadedData()
{
    // Check parent
    if (!FileLoader::prepareLoadedData())
        return false;

    mphd = (wdt_MPHD*)((uint8*)version + version->size + 8);
    if (!mphd->prepareLoadedData())
        return false;
    main = (wdt_MAIN*)((uint8*)mphd + mphd->size + 8);
    if (!main->prepareLoadedData())
        return false;
    // A WDT patched by the Turtle client may end after MAIN (no MWMO chunk at all); the chunk is not used by the extractor
    uint8* wmoPos = (uint8*)main + main->size + 8;
    if (wmoPos + 8 > GetData() + GetDataSize())
        wmo = 0;
    else
    {
        wmo = (wdt_MWMO*)wmoPos;
        if (!wmo->prepareLoadedData())
            return false;
    }
    return true;
}
