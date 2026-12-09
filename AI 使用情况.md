# AI 使用情况

## 一、使用的 AI

- **AI 名称**：DeepSeek（网页端 / 客户端对话）
- **使用范围**：C++ 与 OpenCV 语法讲解、报错定位（编译红波浪线、运行时断言）、算法方案讨论（黑框定位、透视变换、二值化）、代码逐段审查。所有建议都在本地编译、运行、实测后才采纳，AI 给出的结论并非全部正确（见第三节）。

## 二、关键对话记录

### 1. 逐行理解颜色识别函数（color_identify）

- **我的问题**（原话）：「详细解释每一步内容，包括语法和作用」
- **AI 的回答**（要点）：逐个语法点拆解——`cv::moments` 求质心（`cx = m10/m00`、`cy = m01/m00`）、`static_cast<int>` 截断、`std::max/min` 夹取 ROI 防越界、`cv::Rect` + `Mat::operator()` 是**浅拷贝**（改 patch 会改原图）、`ptr<Vec3b>(r)` 逐行取像素比 `at<Vec3b>` 快、`Vec3b` 三通道分别是 H/S/V（8UC3 的 H 范围 0~179）、`std::max({a,b,c})` 是 C++11 的 initializer_list 重载、`continue` 用于「白色优先」跳过红蓝判断。
- **我的收获**：搞清楚了 `row[c][0/1/2]` 与 HSV 的对应关系，也发现了自己代码里把 `V` 写成 `row[c][0]` 的错误（后面据此改成 `row[c][2]`）。

### 2. IDE 报红与运行时断言（arcLength / getMat_）

- **我的问题**（原话）：「为什么红」（截图里 `color_identify`、`contour` 被标红），随后是两条运行时报错：`Assertion failed (count >= 0 && (depth == CV_32F || depth == CV_32S)) in arcLength`、`Assertion failed (0 <= i && i < (int)vv.size()) in getMat_`。
- **AI 的回答**（要点）：① 红波浪线是「找不到定义」——`color_identify` 未声明/拼错；② `cv::approxPolyDP` 和 `cv::arcLength` 的第一个参数必须是**单个轮廓** `std::vector<cv::Point>`，我传的是整个 `contours`（或传了灰度图 `contour` 这个 `cv::Mat`），类型不匹配才触发断言；③ `getMat_` 的越界是因为 `for(int i=2; i<5; i++)` 写死了上限，图片里轮廓不足 5 个时 `contours[i]` 越界。
- **我最终怎么改**：`cv::approxPolyDP(contours[i], count, 0.04 * cv::arcLength(contours[i], true), true);`，循环条件改成 `i < contours.size()`，并加 `if (contours[i].size() < 3) continue;` 保护。

### 3. 如何从实拍图里锁定那块黑框

- **我的问题**（原话）：「opencv 能锁定图中的黑框吗」「判断黑框：轮廓为 4 点，内部为黑色，且面积较大」
- **AI 的回答**（要点）：流程是 灰度 → 高斯模糊 → 反向二值化（`THRESH_BINARY_INV` 让黑框变白，`findContours` 只认白色前景）→ 面积过滤 → `approxPolyDP` 拟合四边形 → 用掩膜验证「内部为黑色」：`drawContours(..., -1)` 把四边形内部填满 → `inRange` 取黑色像素 → `bitwise_and` 求交集 → 黑色占比。并提醒：不能用「平均灰度 < 60」来判断，因为框里有白三角形、亮色方块会把均值拉高。
- **我最终怎么改**：判定条件改为黑色像素占比 `blackRatio > 0.4`，并用 `area > maxArea` 只保留最大的候选框。

### 4. 这个黑框的黑色占比到底是多少

- **我的问题**（原话）：「如图，黑框中黑色面积占比？」「？精确一点」
- **AI 的回答**（要点）：按 500×500 拉正后的几何面积估算——三角约 8.4%、圆形约 7.5%、正方形约 9.6%，剩余纯黑约 **74.5%（精确拆分到 74.81%）**；结论是这个值远大于 0.4 的阈值，即使实拍时因反光让部分黑像素发灰、占比掉到 45% 左右，判定依然成立。
- **我的用途**：据此确认 `blackRatio > 0.4` 不会误杀真实标靶，实拍调参时也敢把 `inRange` 的黑色上限从 60 放宽到 80~100。

### 5. 只要取图与透视变换的那一段

- **我的问题**（原话）：「只要取图及透视变换片段」「详细解释」
- **AI 的回答**（要点）：抽出 `sortCorners()` 与 `findAndWarpBlackBox()` 两个函数；解释了四点排序为什么不能省——用 `x+y` 的极小/极大定左上/右下，用 `x−y` 的极大/极小定右上/左下，否则 `warpPerspective` 会得到「蝴蝶结」；以及 `getPerspectiveTransform(srcQuad, dstQuad)` 把歪斜的四边形映射到 500×500 正方形，`warpPerspective` 按矩阵重采样。
- **我的最终代码**：`sortCorners` + `perspective()` 保留至今；`dstQuad` 固定为 500×500，后续所有面积阈值都按这个尺寸设定。

### 6. 一次被 AI 指出的致命逻辑错误（blackrate 用错图）

- **背景**：我在 `perspective()` 里判断黑底时，用了 `THRESH_BINARY_INV` 之后的图去 `inRange(0,60)` 找黑色。
- **AI 的回答**（要点）：反向二值化后「原图的黑色已经变成 255、原图的白色变成 0」，所以 `inRange` 抓到的是原图的白底/白色图形，`blackRatio` 永远到不了 0.4，黑框永远找不到；必须在**原始灰度图**上找黑色，二值图只用来找轮廓。
- **我最终怎么改**：保留 `gray = cvtColor(pimg, BGR2GRAY)` 专门算黑色占比；`contour = GaussianBlur(gray)` 后再 `threshold` 专门找轮廓。此后黑框定位一次就过。

### 7. 实拍屏幕时的两个识别问题

- **问题一**（原话：「读不出来」）：拍屏幕有摩尔纹和反光，二值图边缘全是毛刺，`approxPolyDP` 拟合不出 4 个点，红圆和蓝方都框不上。
  - **AI 的建议**：固定阈值 50 太低 —— 改 `cv::threshold(gray, contour, 0, 255, THRESH_BINARY | THRESH_OTSU)` 自动阈值，加 `morphologyEx(..., MORPH_OPEN, 5×5)` 开运算去小白点，`approxPolyDP` 容差从 0.04 放宽到 0.06。
  - **结果**：contour 窗口立刻变干净，三角形和正方形被准确框出。
- **问题二**（新现象：红色圆形在二值图里整个消失）：红色转灰度后偏暗，Otsu 的全局阈值把它当背景切掉了。
  - **AI 的建议**：改成转 HSV 后取 **V（亮度）通道** 二值化，因为黑底 V 很低、彩色图形 V 都高，红/蓝/白都能保留。
  - **结果**：三个图形全部保留，`tri= / rec= / cir=` 与 `left/right` 稳定输出。

> 说明：以上两轮是在测试版单文件上验证的。提交版工程里，`identify.cpp` 走的是 HSV 三色掩膜路线（`inRange` 分出红/蓝/白 + `morphologyEx` 开闭运算）；`perspective()` 的黑底判定已改为在**原始灰度图**上统计（`inRange(gray, 0, 60, blackPixels)`），`blackrate > 0.4` 保留；`road.cpp` 的二维码二值化采用了本轮讨论到的 Otsu（`THRESH_BINARY | THRESH_OTSU`）。

## 三、说明

- 以上记录按实际使用过程整理，问题一栏是当时的原话或原意。
- **AI 的建议并非都是对的**：例如第 6 节那个「blackrate 用错图」的问题，就是先按 AI 给的写法跑不通、把现象反馈回去后，AI 才定位到是反向二值化导致找错了对象；改对之后才稳定。所以每条建议我都在本地编译、运行、看窗口输出后才决定是否保留。
- AI 只承担「解释原理、给方案、分析报错」的角色；选哪条路、怎么写进工程由我决定。
