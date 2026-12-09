#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    std::cout << "OpenCV version: " << CV_VERSION << std::endl;

    // 用绝对路径，避免工作目录问题
    cv::Mat img = cv::imread("E:/OpenCV4.11_mingw13.1.0/RMschool/identify_photos/右01.png");
    if (img.empty()) {
        std::cerr << "无法读取图片，请检查路径" << std::endl;
        return -1;
    }

    cv::imshow("OpenCV Test", img);
    cv::waitKey(0);
    return 0;
}