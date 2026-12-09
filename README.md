# RMschool 校赛作品

算法组新生选拔提交项目 —— OpenCV 视觉识别与寻迹。

## a. 基本信息

| 项目 | 内容 |
|---|---|
| 专业 | 电子信息类 |
| 学号 | 0112601641 |
| 姓名 | 郑嘉豪 |
| 联系方式 | 手机：17706888250　QQ：56792756 |

## b. 运行条件与运行方式

- **操作系统**：Ubuntu 22.04（本次开发与测试环境）；Windows 10/11 同样可用（路径与 CMake 命令一致）
- **第三方库**：OpenCV 4.5.4
  - Ubuntu：`sudo apt install libopencv-dev`
  - Windows：OpenCV 官方预编译包，并在 CMake 中指定 `OpenCV_DIR`
- **构建工具**：CMake ≥ 3.16、C++17 编译器（g++ ≥ 9 / MSVC 2019+）、C 编译器（gcc / cl）
- **二维码解码库**：项目内置 `3rdparty/quirc`（ISC 许可，源码随项目编译，**不需要额外安装系统库**）。Ubuntu 仓库版 OpenCV 在打包时关闭了 quirc 后端，`cv::QRCodeDetector::decode()` 是空实现（运行时会打印 `Library QUIRC is not linked. No decoding is performed.`），因此本项目自行内置 quirc 作为解码后端；OpenCV 的 `detect()`（四角检测）仍照常使用。
- **构建**：

  ```bash
  cmake -B build -S .
  cmake --build build -j
  ```

- **运行**：

  ```bash
  ./build/opencv_demo   # 读图测试：打印 OpenCV 版本并显示 identify_photos/right01.png
  ./build/identify      # 摄像头识题：1280x720 抓帧 → 透视矫正 → 三色判定，ESC 退出
  ./build/road          # 二维码解地图 + A* 寻路（模式由 road.cpp 中 int mode 控制：0=内置测试数据，1=摄像头）
  ```

- **配图目录**：默认 `identify_photos/`，可用 `cmake -B build -DRM_IMAGES_DIR=...` 在构建期覆盖，或运行时设环境变量 `RM_IMAGES_DIR=...`。

## c. 项目架构与目录说明

```
RMschool/
├── main.cpp                 # opencv_demo：读取配图并显示，验证 OpenCV 环境
├── Programs/
│   ├── identify.cpp         # identify：摄像头抓帧 → 黑框定位/透视 → 三色判定 → 输出 left/right
│   └── road.cpp             # road：二维码解码地图 → A* 寻路 → 可视化最优路径与总代价
├── 3rdparty/
│   └── quirc/               # 内置 QR 解码库（quirc.c / decode.c / identify.c / version_db.c 等）
├── identify_photos/         # 测试图片：左右相机标靶图（left01~04、right01~04）与二维码（QRCode*.png）
├── CMakeLists.txt           # 构建脚本：opencv_demo / identify / road 三个目标 + quirc 静态库
├── .vscode/                 # VS Code 调试、任务与智能提示配置
├── 结果图片与视频/           # 运行效果视频与结果图片（含 FPS/ms 读数的截图）
├── .gitignore               # 排除 build/、*.o、可执行文件与打包文件
└── README.md
```

## d. 代码思路与具体运行

- **opencv_demo（main.cpp）**：打印 `CV_VERSION`，读取 `identify_photos/right01.png` 并 `imshow`，用于确认 OpenCV 环境与配图目录可用。

- **identify（Programs/identify.cpp）**
  1. `VideoCapture(0)` 打开摄像头，固定 1280×720；
  2. `monitor()` 连续取帧；
  3. `perspective()`：高斯模糊（9×9）→ 转灰度 → 反向二值化（`threshold 100 + THRESH_BINARY_INV`）→ 找轮廓 → 取面积 ≥ `AREAFILTER`（1000 px，约占 1280×720 的 0.1%）、近似四边形、且**黑色像素占比 > 40%** 的轮廓作为标靶黑框（黑色占比在原始灰度图上用 `inRange(gray,0,60)` 统计，避免误用反向二值图）；`sortCorners` 四点排序后 `warpPerspective` 拉正为 500×500；
  4. `color_filter()`：在 HSV 空间按阈值分出红/蓝/白三类，分别生成掩膜，并做开/闭运算去噪；
  5. `identify()`：统计每类掩膜里面积占 **0.5%–60%** 的轮廓，按 `approxPolyDP(eps=0.04×周长)` 归类为三角（3 边）/ 四边形（4 边）/ 圆（≥5 边），三类都取到才成立；方向先由三角形指向（`triangle_direct`）给出，再用「四边形与圆是否同色」修正——同色取三角指向，异色取反向，最终在终端打印 `tri= / rec= / cir=` 与 `left` / `right`；
  6. 画面左上角实时叠加 `FPS xx.x | xx.x ms/frame`（前 10 帧预热不计入），识别成功后窗口保留，按任意键退出，过程中按 ESC 退出。

- **road（Programs/road.cpp）**
  1. `decode()` 解码二维码：依次尝试「原图 → quirc」「2 倍放大 → quirc」「OpenCV `detect()` 找四角 → 透视拉正（两种旋转顺序）→ quirc」，任一步成功即返回字符串；
  2. `parseData()` 把 `列,行,...,起终点:边信息` 形式的字符串解析成网格、起点、终点；
  3. `way_find()` 用 A* 求最短路径：四方向（上/下/左/右）扩展，代价取进入格子的 `grid` 值（1 / 3 / 8，不可通行格跳过）；
  4. `way_show()` 把网格、路径、`Total Cost` 画到窗口，终端打印 `[Way_Find] WAY_FIND SUCCEED!TOTALCOST:38` 一类结果；
  5. 模式：`int mode = 1;` 时开摄像头实战扫码，改为 0 则使用赛规给的测试数据直接寻路。

## e. 已完成部分与未跑通部分

**已完成**

- `identify`：黑框定位 → 透视矫正 →「三角 / 四边形 / 圆」三类图形的取色与方向判定链路已跑通；实机 1280×720 下约 11.7 ms/帧（≈85 FPS），终端能稳定输出 `tri= / rec= / cir=` 与最终 `left` / `right`；右相机标靶已实拍验证通过（截图见 `结果图片与视频/result_identify.png`）。
- `road`：二维码解码（quirc + 透视）已跑通，终端可见 `[Decode] SUCCESS (quirc + warp)`；A* 寻路与最优路径可视化正常，示例地图输出 `TotalCost: 38`（截图见 `结果图片与视频/result_road.png`）。
- 两个程序均接入 FPS / ms 每帧的实时叠加，可用于录制效果视频。
- 构建与运行文档、`3rdparty/quirc` 依赖已随项目提供，换机器只需 OpenCV。

**未跑通 / 待完善**

- 实车闭环循迹尚未接入：目前只输出识别结果与路径，未连电机、串口等下位机接口。
- 不同光照、距离、倾角下的识别成功率未做系统测试；现场遇到过黑框被画面边缘裁掉导致透视失败、以及白平衡偏蓝使标靶黑底落入蓝色阈值（整幅透视图被误判成蓝色）两种情况，目前靠固定白平衡与调整拍摄角度规避，尚未在代码中做自适应。
- 低分辨率或远距离时，方块边缘会被多边形逼近成 5 条边以上，导致 `rec` 统计不到；蓝色方块在画面偏暗时与掩膜粘连，也会影响判定。
- 扫描阶段逐帧全图处理，最坏情况（整幅无标靶）单帧可达 100 ms 以上，实时性有优化空间（如先降采样粗定位再精处理）。

## f. 与其他技术组联动

- 本次作品为独立完成，暂未参与自动炮台等跨技术组联动，无对外通信链路。
- 预留的接口形态：识别结果以 `left` / `right` 与路径终点坐标输出到终端，后续若要接入决策层或下位机，可直接从终端输出或改为写文件/串口发送。

## 附：帧率显示（FPS / ms 每帧）

`road` 与 `identify` 运行时会在画面左上角实时叠加 `FPS xx.x | xx.x ms/frame`。
计时只覆盖单帧处理（`decode` / `perspective + color_filter + identify`），
不含摄像头采集与窗口渲染耗时；前 10 帧作为预热不计入。
录制效果视频时可直接拍到该读数，也可用 `-DCMAKE_BUILD_TYPE=Release` 构建后观察。
