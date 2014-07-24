#include <memory>
#include <iostream>
#include <Windows.h>
#include "DsDevice.h"
#include "tinythread.h"
using namespace tthread;

/*
** キャプチャ開始
*/
void worker(void *dsc)
{
  // 実行開始
  static_cast<DsDevice *>(dsc)->run();
}

/*
** メインプログラム
*/
int main()
{
  // DepthSense カメラの初期設定
  DsDevice *const dsc(DsDevice::getInstance());

  if (dsc)
  {
    // スレッド生成
    thread capture(worker, dsc);

    // 終了ボタン
    MessageBox(NULL, TEXT("取り込みを終了するときは OK をクリックしてください。"), TEXT("DepthSense カメラ取り込み中"), MB_OK);

    // 実行終了
    delete dsc;

    // スレッドの停止待ち
    capture.join();
  }
  else
  {
    MessageBox(NULL, TEXT("カメラが接続されていません"), TEXT("DepthSense カメラ取り込み中"), MB_OK);
  }
}
