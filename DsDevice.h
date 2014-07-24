#pragma once

#include <iostream>
#include <vector>
using namespace std;

#include "config.h"
#include "SharedMemory.h"

/*
** DepthSense SDK
*/
#pragma comment (lib, "DepthSense.lib")
#include <DepthSense.hxx>
using namespace DepthSense;

/*
** DepthSense カメラデバイス
*/
class DsDevice
{
  // カメラの数
  int g_count;

  // DepthSense カメラのコンテキスト
  Context g_context;

  // DepthSense カメラのリスト
  vector<Device> g_devices;

  // 共有メモリ
  SharedMemory *memory;

  // ノードデータ
  class DsNode
  {
    // カメラ番号
    int g_devId;

    // ノード
    DepthNode g_dnode;
    ColorNode g_cnode;

    // DepthSense カメラのデプスノードのイベント発生時の処理
    static void onNewDepthSample(DepthNode node, DepthNode::NewSampleReceivedData data, int devId);

    // DepthSense カメラのデプスノードの初期化
    void configureDepthNode();

#if CAPTURE_COLOR
    // DepthSense カメラのカラーノードのイベント発生時の処理
    static void onNewColorSample(ColorNode node, ColorNode::NewSampleReceivedData data, int devId);

    // DepthSense カメラのカラーノードの初期化
    void configureColorNode();
#endif

    // DepthSense カメラのノードの登録
    void configureNode(Node node);

    // DepthSense カメラのノードの削除
    static void unregisterNode(Node node)
    {
      node.unset();
      singleton->g_context.unregisterNode(node);
    }

    // DepthSense カメラのノードが接続された時の処理
    static void onNodeConnected(Device device, Device::NodeAddedData data, DsNode *cam)
    {
      // ノードの初期化
      cam->configureNode(data.node);
    }

    // DepthSense カメラのノードの接続が解除された時の処理
    static void onNodeDisconnected(Device device, Device::NodeRemovedData data)
    {
      unregisterNode(data.node);
    }

  public:

    // DepthSense カメラの起動
    DsNode(Device &da);

    // DepthSense カメラの停止
    virtual ~DsNode();
  };

  // ノードデータのリスト
  vector<DsNode *> cameras;

  // コンストラクタ
  DsDevice() : g_count(0), memory(nullptr) {}

  // シングルトン
  static DsDevice *singleton;

public:

  // デストラクタ
  virtual ~DsDevice();

  // DepthSense カメラの初期化
  static DsDevice *getInstance();

  // 実行開始
  void run()
  {
    g_context.run();
  }

  // 実行停止
  void stop()
  {
    g_context.quit();
  }

  // 共有メモリのポインタを得る
  const SharedMemory *get() const
  {
    return memory;
  }
};
