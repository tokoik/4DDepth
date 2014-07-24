#include "SharedMemory.h"
#include <new>

/*
** 共有メモリの作成と書き込み
*/

// シングルトン
SharedMemory *SharedMemory::singleton = nullptr;

// インスタンスの生成
SharedMemory *SharedMemory::getInstance(int devices, const LPCTSTR strMutexName, const LPCTSTR strShareName)
{
  if (singleton == nullptr)
  {
    // 共有メモリのサイズ
    const DWORD size(devices * sizeof (SharedMemoryMap));

    // ミューテックスオブジェクトを作成する
    const HANDLE hMutex(CreateMutex(NULL, FALSE, strMutexName));

    // ファイルマッピングオブジェクトを作成する
    const HANDLE hShare(CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, size, strShareName));

    // ファイルマッピングオブジェクトをメモリにマップする
    if (hShare)
    {
      SharedMemoryMap *pShare(static_cast<SharedMemoryMap *>(MapViewOfFile(hShare, FILE_MAP_WRITE, 0, 0, 0)));

      if (pShare)
      {
        // インスタンスのメモリ確保
        singleton = new(std::nothrow) SharedMemory;

        if (singleton)
        {
          singleton->hMutex = hMutex;
          singleton->hShare = hShare;
          singleton->pShare = pShare;
        }
      }
    }
  }

  return singleton;
}

// デストラクタ
SharedMemory::~SharedMemory()
{
  UnmapViewOfFile(pShare);
  CloseHandle(hShare);
  CloseHandle(hMutex);
  singleton = nullptr;
}

// point, uvmap のデータ保存
void SharedMemory::storePoint(int devId
#if CAPTURE_DEPTH
  , const void *d
#endif
#if CAPTURE_POINT
  , const void *p
#endif
#if CAPTURE_UVMAP
  , const void *t
#endif
  )
{
  if (lock())
  {
#if CAPTURE_DEPTH
    memcpy(pShare[devId].depth, d, sizeof pShare[devId].depth);
#endif
#if CAPTURE_POINT
    memcpy(pShare[devId].point, p, sizeof pShare[devId].point);
#endif
#if CAPTURE_UVMAP
    memcpy(pShare[devId].uvmap, t, sizeof pShare[devId].uvmap);
#endif
    unlock();
  }
}

#if CAPTURE_COLOR
// color のデータ保存
void SharedMemory::storeColor(int devId, const unsigned char *c) const
{
  const int size(sizeof pShare[devId].color / sizeof pShare[devId].color[0]);

  if (lock())
  {
    for (int i = 0; i < size; ++i)
    {
      const int j = i * 2, k = (j & ~3) + 1;

      pShare[devId].color[i][0] = c[j];
      pShare[devId].color[i][1] = c[k];
      pShare[devId].color[i][2] = c[k + 2];
    }
    unlock();
  }
}
#endif

// 共有メモリのサイズを得る
size_t SharedMemory::query() const
{
  MEMORY_BASIC_INFORMATION info;

  if (VirtualQuery(pShare, &info, sizeof info))
    return info.RegionSize;

  return 0;
}
