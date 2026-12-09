# RMschool 校赛作品

算法组新生选拔提交项目 —— OpenCV 视觉识别与循迹。

## a. 基本信息

| 专业 |  电子信息类 |
| 学号 | 0112601641 |
| 姓名 | 郑嘉豪 |
| 联系方式 | 手机号：17706888250  QQ：56792756 |

## b. 运行条件与运行方式

- **操作系统**：Ubuntu 22.04（本次开发/测试环境），Windows 10/11 亦可运行
- **第三方库**：OpenCV 4.5.4（Ubuntu：`sudo apt install libopencv-dev`；Windows：OpenCV 官方预编译包）
- **构建工具**：CMake ≥ 3.16、支持 C++17 的编译器（g++ ≥ 9 / MSVC 2019+）
- **构建**：

  ```bash
  cmake -B build -S .
  cmake --build build -j
  ```

- **运行**：

  ```bash
  ./build/opencv_demo    # 读图测试：验证 OpenCV 环境
  ./build/identify       # 摄像头识题（需 /dev/video0）
  ./build/road           # 实验模式：内置二维码测试数据 + A* 寻路
  ```

- **配图目录**：默认 `identify_photos/`，可用 `cmake -B build -DRM_IMAGES_DIR=...` 或运行时环境变量 `RM_IMAGES_DIR=...` 覆盖。

## c. 项目架构与目录说明

```
RMschool/
├── main.cpp               # opencv_demo：读取配图并显示，验证 OpenCV 环境
├── Programs/
│   ├── identify.cpp       # identify：摄像头抓帧 → 识题（二维码 / 图形）
│   └── road.cpp           # road：二维码数据解析 + A* 寻路 + 结果可视化
├── identify_photos/       # 测试图片（左右相机图、二维码）
├── CMakeLists.txt         # 构建脚本，三个可执行目标
├── .vscode/               # VS Code 调试 / 任务配置
├── 结果图片与视频/         # 运行效果视频与结果图片（提交用）
└── README.md
```

## d. 代码思路与具体运行

- **opencv_demo**：打印 OpenCV 版本，读取 `identify_photos/right01.png` 并显示，用于确认环境可用。
- **identify**：用 `cv::VideoCapture` 连续抓帧 → 预处理（灰度/二值/形态学）→ 轮廓与形状识别、二维码解码，逐帧显示识别结果。
- **road**：把二维码中的字符串解析成二维地图（`列,行,...:x-y` 形式的边信息），用 A* 求最短路径，在图上绘制路径并输出总代价。



## e. 已完成部分与未跑通部分

**已完成**

- 视觉识别和循迹，成功率尚未测试

**未跑通 / 未完成**

- 部分视觉处理过程有优化空间

## f. 与其他技术组联动

- 暂无

## 附：帧率显示（FPS / ms 每帧）

`road` 与 `identify` 运行时会在画面左上角实时叠加 `FPS xx.x | xx.x ms/frame`。
计时只覆盖单帧处理（`decode` / `perspective + color_filter + identify`），
不含摄像头采集与窗口渲染耗时；前 10 帧作为预热不计入。
录制效果视频时可直接拍到该读数，也可用 `-DCMAKE_BUILD_TYPE=Release` 构建后观察。
