#pragma once

#include <QString>

class QUAVLZMA
{
public:
    /// Decompresses the specified file to the specified directory
    ///     @param lzmaFilename         Fully qualified path to lzma file
    ///     @param decompressedFilename Fully qualified path to for file to decompress to
    static bool inflateLZMAFile(const QString& lzmaFilename, const QString& decompressedFilename);
};
