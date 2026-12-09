#include <opencv2/opencv.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

// 默认配图目录由 CMake 注入（cmake -B build -DRM_IMAGES_DIR=... 可覆盖）；
// 运行时还可以用环境变量 RM_IMAGES_DIR 覆盖。
#ifndef RM_IMAGES_DIR
#define RM_IMAGES_DIR "identify_photos"
#endif

static std::string imagePath(const std::string &name) {
    // 已经是绝对路径（Linux 的 /... 或 Windows 的 X:/...）就原样用
    if (!name.empty() && (name[0] == '/' || (name.size() > 1 && name[1] == ':'))) {
        return name;
    }
    const char *dir = std::getenv("RM_IMAGES_DIR");
    return std::string(dir != nullptr ? dir : RM_IMAGES_DIR) + "/" + name;
}

int main() {
    std::cout << "OpenCV version: " << CV_VERSION << std::endl;

    cv::Mat img = cv::imread(imagePath("right01.png"));
    if (img.empty()) {
        std::cerr << "无法读取图片，请检查 RM_IMAGES_DIR 或图片路径" << std::endl;
        return -1;
    }

    cv::imshow("OpenCV Test", img);
    cv::waitKey(0);
    return 0;
}
