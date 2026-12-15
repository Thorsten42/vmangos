#define _CRT_SECURE_NO_DEPRECATE

#include "loadlib.h"
#include "libmpq/mpq_libmpq.h"

#include <stdio.h>
#include <string.h>

class MPQFile;

FileLoader::FileLoader()
{
    data = 0;
    data_size = 0;
    version = 0;
}

FileLoader::~FileLoader()
{
    free();
}

bool FileLoader::loadFile(char* filename, bool log)
{
    free();
    MPQFile mf(filename);
    if (mf.isEof())
    {
        if (log)
            printf("No such file %s\n", filename);
        return false;
    }

    data_size = mf.getSize();

    data = new uint8 [data_size];
    mf.read(data, data_size);
    mf.close();
    if (prepareLoadedData())
        return true;

    printf("Error loading %s", filename);
    mf.close();
    free();
    return false;
}

bool FileLoader::prepareLoadedData()
{
    // Check version
    version = (file_MVER*) data;
    if (!isChunk(version->fcc_txt, "MVER"))
        return false;
    // Eight Azeroth tiles of the Turtle client (Azeroth_28_49 .. 29_52) carry MVER 19, the chunk layout the extractor reads is the same
    if (version->ver != FILE_FORMAT_VERSION && version->ver != FILE_FORMAT_VERSION_TURTLE)
        return false;
    return true;
}

void FileLoader::free()
{
    if (data) delete[] data;
    data = 0;
    data_size = 0;
    version = 0;
}
