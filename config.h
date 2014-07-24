#pragma once

// DepthSense カメラの種類
#define DS311                   0
#define DS325                   1

// 使用する DepthSense カメラ
#define CAPTURE_CAMERA          DS325

// 使用するカメラの数 (最大 3)
#define CAPTURE_MAX             3

// DepthSense カメラで取得するデータ
#define CAPTURE_DEPTH           0
#define CAPTURE_POINT           1
#define CAPTURE_UVMAP           0
#define CAPTURE_COLOR           0

// キャプチャ中のメッセージ出力
#define CAPTURE_VERBOSE         0

// DepthSense カメラの動作モード
#if CAPTURE_CAMERA == DS325
#  define CAPTURE_FORMAT FRAME_FORMAT_QVGA                    // DS325
#  define CAPTURE_MODE DepthNode::CAMERA_MODE_CLOSE_MODE      // DS325 & DS311
const unsigned int capture_depth_fps[CAPTURE_MAX] = { 60, 50, 30 };
const unsigned int capture_depth_width = 320;
const unsigned int capture_depth_height = 240;
#else
#  define CAPTURE_FORMAT FRAME_FORMAT_QQVGA                   // DS311
#  define CAPTURE_MODE DepthNode::CAMERA_MODE_LONG_RANGE      // DS311
const unsigned int capture_depth_fps[CAPTURE_MAX] = { 30, 30, 30 };
const unsigned int capture_depth_width = 160;
const unsigned int capture_depth_height = 120;
#endif
const unsigned int capture_depth_size = capture_depth_width * capture_depth_height;

// カラーカメラの設定
#if CAPTURE_COLOR
const unsigned int capture_color_fps = 30;
const unsigned int capture_color_width = 640;
const unsigned int capture_color_height = 480;
const unsigned int capture_color_size = capture_color_width * capture_color_height;
#endif

// 電源周波数
#define CAPTURE_LINE_FREQUENCY POWER_LINE_FREQUENCY_60HZ    // 関西
//#define CAPTURE_LINE_FREQUENCY POWER_LINE_FREQUENCY_50HZ    // 関東

// 共有メモリのレイアウト
struct SharedMemoryMap
{
#if CAPTURE_DEPTH
  typedef float DepthType;
  DepthType depth[capture_depth_size];
#endif
#if CAPTURE_POINT
  typedef float PointType[3];
  PointType point[capture_depth_size];
#endif
#if CAPTURE_UVMAP
  typedef float UvmapType[2];
  UvmapType uvmap[capture_depth_size];
#endif
#if CAPTURE_COLOR
  typedef unsigned char ColorType[3];
  ColorType color[capture_color_size];
#endif
};

#if CAPTURE_DEPTH
const unsigned int depth_map_size = capture_depth_size * sizeof (SharedMemoryMap::DepthType);
#endif
#if CAPTURE_POINT
const unsigned int point_map_size = capture_depth_size * sizeof (SharedMemoryMap::PointType);
#endif
#if CAPTURE_UVMAP
const unsigned int uvmap_map_size = capture_depth_size * sizeof (SharedMemoryMap::UvmapType);
#endif
#if CAPTURE_COLOR
const unsigned int color_map_size = capture_color_size * sizeof (SharedMemoryMap::ColorType);
#endif

// ファイルマッピングオブジェクト名
const wchar_t mutexName[] = L"4DSENSOR_MUTEX";
const wchar_t shareName[] = L"4DSENSOR_SHAREDMEM";
