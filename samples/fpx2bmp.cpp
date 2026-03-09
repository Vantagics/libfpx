#include <direct.h>
#include <io.h>
#include <locale.h>
#include <stdio.h>
#include <sys/stat.h>

#include <string>
#include <vector>

#include "fpxlib.h"
#include "buffdesc.h"

namespace {

void PutU16(unsigned char* dst, unsigned short value)
{
  dst[0] = static_cast<unsigned char>(value & 0xFF);
  dst[1] = static_cast<unsigned char>((value >> 8) & 0xFF);
}

void PutU32(unsigned char* dst, unsigned int value)
{
  dst[0] = static_cast<unsigned char>(value & 0xFF);
  dst[1] = static_cast<unsigned char>((value >> 8) & 0xFF);
  dst[2] = static_cast<unsigned char>((value >> 16) & 0xFF);
  dst[3] = static_cast<unsigned char>((value >> 24) & 0xFF);
}

std::string WideToAnsi(const std::wstring& value)
{
  if (value.empty()) {
    return std::string();
  }

  const size_t required = wcstombs(NULL, value.c_str(), 0);
  if (required == static_cast<size_t>(-1)) {
    return std::string();
  }

  std::string result(required, '\0');
  wcstombs(&result[0], value.c_str(), required + 1);
  return result;
}

std::wstring JoinPath(const std::wstring& left, const std::wstring& right)
{
  if (left.empty()) {
    return right;
  }
  if (left[left.size() - 1] == L'\\' || left[left.size() - 1] == L'/') {
    return left + right;
  }
  return left + L"\\" + right;
}

std::wstring BaseNameWithoutExtension(const std::wstring& path)
{
  size_t slash = path.find_last_of(L"\\/");
  size_t dot = path.find_last_of(L'.');
  if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) {
    dot = path.size();
  }
  const size_t start = (slash == std::wstring::npos) ? 0 : slash + 1;
  return path.substr(start, dot - start);
}

bool EnsureDirectory(const std::wstring& path)
{
  if (path.empty()) {
    return false;
  }

  struct _stat info;
  if (_wstat(path.c_str(), &info) == 0) {
    return (info.st_mode & _S_IFDIR) != 0;
  }

  size_t pos = path.find_last_of(L"\\/");
  if (pos != std::wstring::npos) {
    const std::wstring parent = path.substr(0, pos);
    if (!parent.empty() && parent != path) {
      if (!EnsureDirectory(parent)) {
        return false;
      }
    }
  }

  return _wmkdir(path.c_str()) == 0 || errno == EEXIST;
}

bool WriteBmp(const std::wstring& outputPath, const std::vector<unsigned char>& pixels,
              unsigned int width, unsigned int height)
{
  const unsigned int fileHeaderSize = 14;
  const unsigned int infoHeaderSize = 40;
  const unsigned int pixelDataOffset = fileHeaderSize + infoHeaderSize;
  const unsigned int rowStride = ((width * 3u) + 3u) & ~3u;
  const unsigned int imageSize = rowStride * height;

  FILE* file = _wfopen(outputPath.c_str(), L"wb");
  if (!file) {
    return false;
  }

  unsigned char fileHeaderBytes[14] = {0};
  unsigned char infoHeaderBytes[40] = {0};

  PutU16(fileHeaderBytes + 0, 0x4D42);
  PutU32(fileHeaderBytes + 2, pixelDataOffset + imageSize);
  PutU32(fileHeaderBytes + 10, pixelDataOffset);

  PutU32(infoHeaderBytes + 0, infoHeaderSize);
  PutU32(infoHeaderBytes + 4, width);
  PutU32(infoHeaderBytes + 8, height);
  PutU16(infoHeaderBytes + 12, 1);
  PutU16(infoHeaderBytes + 14, 24);
  PutU32(infoHeaderBytes + 16, 0);
  PutU32(infoHeaderBytes + 20, imageSize);
  PutU32(infoHeaderBytes + 24, 2835);
  PutU32(infoHeaderBytes + 28, 2835);
  PutU32(infoHeaderBytes + 32, 0);
  PutU32(infoHeaderBytes + 36, 0);

  if (fwrite(fileHeaderBytes, 1, sizeof(fileHeaderBytes), file) != sizeof(fileHeaderBytes)) {
    fclose(file);
    return false;
  }

  if (fwrite(infoHeaderBytes, 1, sizeof(infoHeaderBytes), file) != sizeof(infoHeaderBytes)) {
    fclose(file);
    return false;
  }

  std::vector<unsigned char> row(rowStride, 0);
  for (unsigned int y = 0; y < height; ++y) {
    const unsigned int srcY = height - 1 - y;
    const unsigned char* src = &pixels[srcY * width * 4u];
    for (unsigned int x = 0; x < width; ++x) {
      row[x * 3u + 0] = src[x * 4u + 3];
      row[x * 3u + 1] = src[x * 4u + 2];
      row[x * 3u + 2] = src[x * 4u + 1];
    }
    if (fwrite(&row[0], 1, rowStride, file) != rowStride) {
      fclose(file);
      return false;
    }
  }

  fclose(file);
  return true;
}

bool ConvertOne(const std::wstring& inputPath, const std::wstring& outputPath)
{
  const std::string ansiInput = WideToAnsi(inputPath);
  if (ansiInput.empty()) {
    fprintf(stderr, "encode_failed\n");
    return false;
  }

  unsigned int width = 0;
  unsigned int height = 0;
  unsigned int tileWidth = 0;
  unsigned int tileHeight = 0;
  FPXColorspace colorspace;
  FPXImageHandle* image = NULL;

  FPXStatus status = FPX_OpenImageByFilename(
    ansiInput.c_str(),
    NULL,
    &width,
    &height,
    &tileWidth,
    &tileHeight,
    &colorspace,
    &image
  );
  if (status != FPX_OK || image == NULL) {
    fprintf(stderr, "open_failed status=%d path=%s\n", static_cast<int>(status), ansiInput.c_str());
    return false;
  }

  FPXResolution resolutionInfo;
  status = FPX_GetResolutionInfo(image, &resolutionInfo);
  if (status != FPX_OK) {
    fprintf(stderr, "resolution_failed status=%d path=%s\n", static_cast<int>(status), ansiInput.c_str());
    FPX_CloseImage(image);
    return false;
  }

  std::vector<unsigned char> pixels(width * height * 4u, 0);
  FPXBufferDesc desc(&pixels[0], static_cast<long>(width), static_cast<long>(height), SPACE_32_BITS_RGB);

  unsigned int highestResolution = 0;
  if (resolutionInfo.numberOfResolutions > 0) {
    highestResolution = static_cast<unsigned int>(resolutionInfo.numberOfResolutions - 1);
  }

  status = FPX_ReadImageRectangle(
    image,
    0,
    0,
    width - 1,
    height - 1,
    highestResolution,
    desc.GetFPXdesc()
  );
  FPX_CloseImage(image);

  if (status != FPX_OK) {
    fprintf(stderr, "read_failed status=%d path=%s\n", static_cast<int>(status), ansiInput.c_str());
    return false;
  }

  if (!WriteBmp(outputPath, pixels, width, height)) {
    fprintf(stderr, "write_failed path=%s\n", ansiInput.c_str());
    return false;
  }

  fprintf(stdout, "converted path=%s width=%u height=%u\n", ansiInput.c_str(), width, height);
  return true;
}

int ConvertDirectory(const std::wstring& inputDir, const std::wstring& outputDir)
{
  if (!EnsureDirectory(outputDir)) {
    fwprintf(stderr, L"无法创建输出目录: %ls\n", outputDir.c_str());
    return 1;
  }

  const std::wstring pattern = JoinPath(inputDir, L"*.fpx");
  struct _wfinddata_t findData;
  intptr_t handle = _wfindfirst(pattern.c_str(), &findData);
  if (handle == -1) {
    fwprintf(stderr, L"No .fpx files found in: %ls\n", inputDir.c_str());
    return 1;
  }

  int failures = 0;
  do {
    if ((findData.attrib & _A_SUBDIR) != 0) {
      continue;
    }

    const std::wstring inputPath = JoinPath(inputDir, findData.name);
    const std::wstring outputPath = JoinPath(outputDir, BaseNameWithoutExtension(findData.name) + L".bmp");
    if (!ConvertOne(inputPath, outputPath)) {
      ++failures;
    }
  } while (_wfindnext(handle, &findData) == 0);

  _findclose(handle);
  return failures;
}

}  // namespace

int wmain(int argc, wchar_t** argv)
{
  setlocale(LC_ALL, "");

  std::wstring inputPath = L"samples";
  std::wstring outputPath = L"samples\\bmp";

  if (argc >= 2) {
    inputPath = argv[1];
  }
  if (argc >= 3) {
    outputPath = argv[2];
  }

  struct _stat info;
  if (_wstat(inputPath.c_str(), &info) != 0) {
    fwprintf(stderr, L"Input path does not exist: %ls\n", inputPath.c_str());
    return 1;
  }

  const FPXStatus initStatus = FPX_InitSystem();
  if (initStatus != FPX_OK) {
    fwprintf(stderr, L"Initialization failed (status=%d)\n", static_cast<int>(initStatus));
    return 1;
  }

  int failures = 0;
  if ((info.st_mode & _S_IFDIR) != 0) {
    failures = ConvertDirectory(inputPath, outputPath);
  } else {
    size_t pos = outputPath.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
      EnsureDirectory(outputPath.substr(0, pos));
    }
    failures = ConvertOne(inputPath, outputPath) ? 0 : 1;
  }

  FPX_ClearSystem();
  return failures;
}
