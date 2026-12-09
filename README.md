# RMschool 校赛作品

RM 校赛的视觉识别与寻迹工程：OpenCV 4 + CMake，三个可执行程序。

| 可执行文件 | 源文件 | 作用 |
|---|---|---|
| `opencv_demo` | `main.cpp` | 读取配图并显示，验证 OpenCV 环境 |
| `identify` | `Programs/identify.cpp` | 摄像头识题（二维码 / 图形，需 `/dev/video0`） |
| `road` | `Programs/road.cpp` | 二维码数据解析 + A* 寻路，实验模式用内置测试数据 |

## 依赖

- **OpenCV 4.x**（Ubuntu 22.04：`sudo apt install libopencv-dev`；Windows 用预编译包即可）
- CMake ≥ 3.16
- 支持 C++17 的编译器（g++ ≥ 9 / MSVC 2019+）

## 构建

```bash
cmake -B build -S .
cmake --build build -j
```

产物在 `build/` 下：`opencv_demo`、`identify`、`road`。

## 运行

```bash
./build/opencv_demo    # 打开 identify_photos/right01.png
./build/identify       # 需要摄像头
./build/road           # 实验模式：使用内置二维码测试数据
```

## 图片目录怎么配

图片默认从仓库内的 `identify_photos/` 读取，构建时目录会被写进程序（`RM_IMAGES_DIR` 宏）：

```bash
cmake -B build -S . -DRM_IMAGES_DIR=/home/you/photos   # 构建期指定
```

也可以运行时临时覆盖（优先级最高）：

```bash
RM_IMAGES_DIR=/home/you/photos ./build/opencv_demo
```

代码里仍然是直接写绝对路径也能用（`/...` 或 `E:/...` 都会被原样接受），所以 Windows 下不需要额外配置。

## 常见问题

- **`无法读取图片`**：确认 `identify_photos/right01.png` 存在，或用 `-DRM_IMAGES_DIR` / 环境变量指到正确目录。
- **没有图形界面**（SSH、容器里）：`imshow` 会失败，把显示部分换成 `cv::imwrite("out.png", img)` 即可。
- **`identify` 打不开摄像头**：检查 `/dev/video0` 权限（`sudo usermod -aG video $USER` 后重新登录），VM 里还要在虚拟机设置中把摄像头接入。
