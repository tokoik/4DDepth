#include <iostream>
#include <vector>
using namespace std;

#include "config.h"
#include "SharedMemory.h"
#include "DsDevice.h"

// シングルトン
DsDevice *DsDevice::singleton = nullptr;

void DsDevice::DsNode::onNewDepthSample(DepthNode node, DepthNode::NewSampleReceivedData data, int devId)
{
#if CAPTURE_VERBOSE
  int32_t w, h;
  FrameFormat_toResolution(data.captureConfiguration.frameFormat, &w, &h);
  cout << "D(" << devId << ") " << data.vertices.size() << " (" << w << ", " << h << ")" << endl;
#endif

  // 頂点データ転送転送
  singleton->memory->storePoint(devId
#if CAPTURE_DEPTH
    , data.depthMapFloatingPoint
#endif
#if CAPTURE_POINT
    , data.verticesFloatingPoint
#endif
#if CAPTURE_UVMAP
    , data.uvMap
#endif
    );
}

// DepthSense カメラのデプスノードの初期化
void DsDevice::DsNode::configureDepthNode()
{
  // デプスノードのイベント発生時の処理の登録
  g_dnode.newSampleReceivedEvent().connect(&onNewDepthSample, g_devId);

  // デプスノードの初期設定
  DepthNode::Configuration config(g_dnode.getConfiguration());
  config.frameFormat = CAPTURE_FORMAT;
  config.framerate = capture_depth_fps[g_devId];
  config.mode = CAPTURE_MODE;
  config.saturation = true;

  // 頂点データ取得の有効化
#if CAPTURE_DEPTH
  g_dnode.setEnableDepthMapFloatingPoint(true);
#endif
#if CAPTURE_POINT
  g_dnode.setEnableVerticesFloatingPoint(true);
#endif
#if CAPTURE_UVMAP
  g_dnode.setEnableUvMap(true);
#endif

  // 設定実行
  try
  {
    singleton->g_context.requestControl(g_dnode, 0);
    g_dnode.setConfiguration(config);
  }
  catch (ArgumentException &e)
  {
    cout << "Argument Exception: " << e.what() << endl;
  }
  catch (UnauthorizedAccessException &e)
  {
    cout << "Unauthorized Access Exception: " << e.what() << endl;
  }
  catch (IOException& e)
  {
    cout << "IO Exception: " << e.what() << endl;
  }
  catch (InvalidOperationException &e)
  {
    cout << "Invalid Operation Exception: " << e.what() << endl;
  }
  catch (ConfigurationException &e)
  {
    cout << "Configuration Exception: " << e.what() << endl;
  }
  catch (StreamingException &e)
  {
    cout << "Streaming Exception: " << e.what() << endl;
  }
  catch (TimeoutException &)
  {
    cout << "TimeoutException" << endl;
  }
}

#if CAPTURE_COLOR
// DepthSense カメラのカラーノードのイベント発生時の処理
void DsDevice::DsNode::onNewColorSample(ColorNode node, ColorNode::NewSampleReceivedData data, int devId)
{
#  if CAPTURE_VERBOSE
  int32_t w, h;
  FrameFormat_toResolution(data.captureConfiguration.frameFormat, &w, &h);
  cout << "C(" << devId << ") " << data.colorMap.size() << " (" << w << ", " << h << ")" << endl;
#  endif

  // カラーデータ転送
  singleton->memory->storeColor(devId, data.colorMap);
}

// DepthSense カメラのカラーノードの初期化
void DsDevice::DsNode::configureColorNode()
{
  // カラーノードのイベント発生時の処理の登録
  g_cnode.newSampleReceivedEvent().connect(&onNewColorSample, g_devId);

  // カラーノードの初期設定
  ColorNode::Configuration config(g_cnode.getConfiguration());
  config.frameFormat = FRAME_FORMAT_VGA;
  config.compression = COMPRESSION_TYPE_YUY2;
  config.powerLineFrequency = CAPTURE_LINE_FREQUENCY;
  config.framerate = capture_color_fps;

  // 色データの取得の有効化
  g_cnode.setEnableColorMap(true);

  try
  {
    singleton->g_context.requestControl(g_cnode, 0);
    g_cnode.setConfiguration(config);
  }
  catch (ArgumentException& e)
  {
    cout << "Argument Exception: " << e.what() << endl;
  }
  catch (UnauthorizedAccessException &e)
  {
    cout << "Unauthorized Access Exception:" << e.what() << endl;
  }
  catch (IOException &e)
  {
    cout << "IO Exception: " << e.what() << endl;
  }
  catch (InvalidOperationException &e)
  {
    cout << "Invalid Operation Exception: " << e.what() << endl;
  }
  catch (ConfigurationException &e)
  {
    cout << "Configuration Exception: " << e.what() << endl;
  }
  catch (StreamingException &e)
  {
    cout << "Streaming Exception: " << e.what() << endl;
  }
  catch (TimeoutException &)
  {
    cout << "TimeoutException" << endl;
  }
}
#endif

// DepthSense カメラのノードの登録
void DsDevice::DsNode::configureNode(Node node)
{
  if (node.is<DepthNode>() && !g_dnode.isSet())
  {
    g_dnode = node.as<DepthNode>();
    configureDepthNode();
    singleton->g_context.registerNode(node);
  }
#if CAPTURE_COLOR
  else if (node.is<ColorNode>() && !g_cnode.isSet())
  {
    g_cnode = node.as<ColorNode>();
    configureColorNode();
    singleton->g_context.registerNode(node);
  }
#endif
}

// DepthSense カメラの起動
DsDevice::DsNode::DsNode(Device &da)
: g_devId(singleton->g_count++)
{
  // DepthSense カメラのノードのイベントハンドラの登録
  da.nodeAddedEvent().connect(&onNodeConnected, this);
  da.nodeRemovedEvent().connect(&onNodeDisconnected);

  // DepthSense カメラのノードのリスト
  vector<Node> na = da.getNodes();

  cout << "Device " << g_devId << ": Found " << na.size() << " nodes." << endl;

  for (vector<Node>::iterator n = na.begin(); n != na.end(); ++n)
  {
    configureNode(*n);
  }
}

// DepthSense カメラのノードの停止
DsDevice::DsNode::~DsNode()
{
  cout << "Device " << g_devId << ": Deleted." << endl;
  --singleton->g_count;
}

// デストラクタ
DsDevice::~DsDevice()
{
  // DepthSense カメラを停止する
  g_context.quit();

  // ノードを停止する
  g_context.stopNodes();

  // 共有メモリを解放する
  delete memory;

  // シングルトンをリセット
  singleton = nullptr;
}

// DepthSense カメラの初期化
DsDevice *DsDevice::getInstance()
{
  if (singleton == nullptr)
  {
    // DepthSense カメラのサーバへの接続
    DepthSense::Context context(Context::createStandalone());

    // DepthSense カメラのリストを得る
    std::vector<Device> devices(context.getDevices());

    // DepthSense カメラの数を得る
    int count(devices.size());
    if (count > CAPTURE_MAX) count = CAPTURE_MAX;

    // カメラが１台以上接続されているとき
    if (count > 0)
    {
      // インスタンスのメモリ確保
      singleton = new DsDevice;

      // コンテキストをインスタンスに保存
      singleton->g_context = context;

      // DepthSense カメラのリストをインスタンスに保存
      singleton->g_devices = devices;

      // 共有メモリの確保
      singleton->memory = SharedMemory::getInstance(count, mutexName, shareName);
      const size_t size(singleton->memory->query());
      cout << size << " bytes (for " << size / sizeof (SharedMemoryMap) << " units) allocated.\n" << endl;

      // 各カメラのノードの初期化
      for (vector<Device>::iterator d = devices.begin(); d != devices.end(); ++d)
        singleton->cameras.push_back(new DsNode(*d));

      // DepthSense カメラのノードの起動
      singleton->g_context.startNodes();
    }
  }

  return singleton;
}

