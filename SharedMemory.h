#pragma once
#include <windows.h>
#include "config.h"

/*
** 共有メモリの作成と書き込み
*/
class SharedMemory
{
  // 共有メモリの先頭へのポインタ
  SharedMemoryMap *pShare;

  // 共有メモリ用のミューテックスオブジェクト
  HANDLE hMutex;

  // 共有メモリのハンドル
  HANDLE hShare;

  // コンストラクタ
  SharedMemory() {}

  // シングルトン
  static SharedMemory *singleton;

public:

  // インスタンスの生成
  static SharedMemory *getInstance(int count, const LPCTSTR strMutexName, const LPCTSTR strShareName);

  // デストラクタ
  virtual ~SharedMemory();

  // point, uvmap のデータ保存
  void storePoint(int devId
#if CAPTURE_DEPTH
    , const void *d
#endif
#if CAPTURE_POINT
    , const void *p
#endif
#if CAPTURE_UVMAP
    , const void *t
#endif
    );

#if CAPTURE_COLOR
  // color のデータ保存
  void storeColor(int devId, const unsigned char *c) const;
#endif

  // ミューテックスオブジェクトを獲得する
  bool lock() const
  {
    return WaitForSingleObject(hMutex, INFINITE) != WAIT_TIMEOUT;
  }

  // ミューテックスオブジェクトを解放する
  void unlock() const
  {
    ReleaseMutex(hMutex);
  }

  // 共有メモリのポインタを得る
  const SharedMemoryMap *get() const
  {
    return pShare;
  }

  // 共有メモリのサイズを得る
  size_t query() const;
};
