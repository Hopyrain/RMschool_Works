#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <queue>
#include <algorithm>
#include <functional>
#include <climits>
//using namespace std;
//using namespace cv;

struct Point{
    int r, c;
    bool operator == (const Point& other) const { return r == other.r && c == other.c;}
};
struct Node{
    int cost, r, c;
    bool operator > (const Node& other) const {return cost >other.cost; }
};

cv::Mat monitor(cv::VideoCapture& cap){
    cv::Mat frame;
    cap >> frame;
    return frame;
}

// 方案 A：把 FPS 与单帧耗时画到画面左上角（不参与算法逻辑）
static void draw_fps(cv::Mat &img, double ms) {
    if (ms <= 0.0 || img.empty()) return;
    cv::putText(img, cv::format("FPS %.1f | %.1f ms/frame", 1000.0 / ms, ms),
                cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 0.8,
                cv::Scalar(0, 255, 0), 2);
}

bool parseData(const std::string& qrText, std::vector<std::vector<int>>& grid,Point& start, Point & end){
    size_t colonPos = qrText.find(':');
    if(colonPos == std::string::npos) return false;
    std::string headerStr = qrText.substr(0,colonPos);
    std::string dataStr = qrText.substr(colonPos + 1);
    std::stringstream ssHeader(headerStr);
    std::string item;
    std::vector<int> header;
    while(getline( ssHeader, item, ','))    header.push_back(stoi(item));

    if(header.size() < 6)  return false;
    int rows = header[0], cols = header[1];
    start = {header[2], header[3]};
    end = {header[4], header[5]};

    std::vector<int> flatData;
    std::stringstream ssData(dataStr);
    std::string chunk;
    while(ssData >> chunk){
        size_t dashPos = chunk.find('-');
        if(dashPos != std::string::npos){
            int val = std::stoi(chunk.substr(0, dashPos));
            int count = stoi(chunk.substr(dashPos + 1));
            for(int i=0;i<count;++i){
                flatData.push_back(val);
            }
        }
    }
    if(flatData.size() != rows * cols){
        std::cerr << "[Decode] NOT THE EXPECTED DATA LENGTH!EXPECTED:" <<rows * cols << ", REAL" << flatData.size() << std::endl;
        return false;
    }
    grid.assign(rows, std::vector<int>(cols, 0));
    for(int r=0;r<rows;++r){
        for(int c=0;c<cols;++c){
            grid[r][c] = flatData[r * cols + c];
        }
    }

    return true;
}
/*
bool decode(const cv::Mat& img, std::vector<std::vector<int>>& grid, Point& start, Point& end, std::string& rawString){
    if (img.empty()) {
        std::cerr << "[Decode] IMAGE IS EMPTY!" << std::endl;
        return false;
    }

    cv::QRCodeDetector qrDetector;
    rawString = qrDetector.detectAndDecode(img);

    if(rawString.empty()){
        std::cerr << "[Decode] NO QRCODE!" << std::endl;
        return false;
    }

    std::cout<< "[Decode] IDENTIFY PRIMITIVE DATA:" << rawString <<std::endl;
    return parseData(rawString, grid, start, end);
}
*/
/*
bool decode(const cv::Mat& img, std::vector<std::vector<int>>& grid, Point& start, Point& end, std::string& rawString){
    if (img.empty()) {
        std::cerr << "[Decode] PICTURE EMPTY" << std::endl;
        return false;
    }

    cv::QRCodeDetector qrDetector;

    // ---------------- 方案 1：直接扫原图 ----------------
    rawString = qrDetector.detectAndDecode(img);
    if (!rawString.empty()) {
        std::cout << "[Decode] IDENTIFY SUCCEED 1" << rawString << std::endl;
        return parseData(rawString, grid, start, end);
    }

    // ---------------- 方案 2：强行加白边 + 放大 3 倍 ----------------
    // OpenCV 要求二维码周围必须有足够的空白区域（Quiet Zone）
    cv::Mat padded, enlarged;
    cv::copyMakeBorder(img, padded, 50, 50, 50, 50, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));
    cv::resize(padded, enlarged, cv::Size(), 3.0, 3.0, cv::INTER_CUBIC);
    
    rawString = qrDetector.detectAndDecode(enlarged);
    if (!rawString.empty()) {
        std::cout << "[Decode] IDENTIFY SUCCEED 2" << rawString << std::endl;
        return parseData(rawString, grid, start, end);
    }

    // ---------------- 方案 3：找轮廓 -> 透视变换拉正 -> 再次识别 ----------------
    std::cerr << "[Decode] FAILED,DO PERSPECTIVE" << std::endl;
    
    cv::Mat gray, binary;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    // 二值化取反：让黑块变白，背景变黑
    cv::threshold(gray, binary, 100, 255, cv::THRESH_BINARY_INV | cv::THRESH_OTSU);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& cnt : contours) {
        double area = cv::contourArea(cnt);
        if (area < 1000) continue;

        std::vector<cv::Point> approx;
        cv::approxPolyDP(cnt, approx, 0.04 * cv::arcLength(cnt, true), true);

        // 如果逼近出了四个点，大概率是二维码的边框
        if (approx.size() == 4) {
            // 排序四个点 (左上, 右上, 右下, 左下)
            std::vector<cv::Point2f> srcPts;
            for (int i = 0; i < 4; i++) srcPts.push_back((cv::Point2f)approx[i]);
            
            std::vector<int> sum(4), diff(4);
            for (int i = 0; i < 4; i++) {
                sum[i] = srcPts[i].x + srcPts[i].y;
                diff[i] = srcPts[i].x - srcPts[i].y;
            }
            std::vector<cv::Point2f> ordered(4);
            ordered[0] = srcPts[std::min_element(sum.begin(), sum.end()) - sum.begin()];
            ordered[2] = srcPts[std::max_element(sum.begin(), sum.end()) - sum.begin()];
            ordered[1] = srcPts[std::max_element(diff.begin(), diff.end()) - diff.begin()];
            ordered[3] = srcPts[std::min_element(diff.begin(), diff.end()) - diff.begin()];

            // 透视变换拉正成 500x500
            std::vector<cv::Point2f> dstPts = { {0.0f, 0.0f}, {500.0f, 0.0f}, {500.0f, 500.0f}, {0.0f, 500.0f} };
            cv::Mat M = cv::getPerspectiveTransform(ordered, dstPts);
            cv::Mat warped;
            cv::warpPerspective(img, warped, M, cv::Size(500, 500));

            // 对拉正的图加上白边再扫一次
            cv::copyMakeBorder(warped, warped, 50, 50, 50, 50, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));
            rawString = qrDetector.detectAndDecode(warped);
            
            if (!rawString.empty()) {
                std::cout << "[Decode] IDENTIFY SUCCEED 3 " << rawString << std::endl;
                return parseData(rawString, grid, start, end);
            }
        }
    }

    std::cerr << "[Decode] ALL FAILED" << std::endl;
    return false;
}
*/
bool decode(const cv::Mat& img, std::vector<std::vector<int>>& grid, Point& start, Point& end, std::string& rawString){
    if (img.empty()) {
        std::cerr << "[Decode] PICTURE EMPTY" << std::endl;
        return false;
    }

    cv::QRCodeDetector qrDetector;

    // 🚨 第一步：强制转灰度图，洗掉所有的颜色和透明通道干扰
    cv::Mat gray;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);

    // 🚨 第二步：大津法二值化，把灰色的过渡边缘强行斩断，变成绝对的黑白
    cv::Mat binary;
    cv::threshold(gray, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

    // 🚨 第三步：加 100 像素巨宽白边（解决贴边问题）
    cv::Mat padded;
    cv::copyMakeBorder(binary, padded, 100, 100, 100, 100, cv::BORDER_CONSTANT, cv::Scalar(255));

    // 🚨 第四步：放大 2 倍，让特征点拉开距离
    cv::Mat enlarged;
    cv::resize(padded, enlarged, cv::Size(), 2.0, 2.0, cv::INTER_NEAREST);

    // ---------------- 方案 1：直接扫处理后的图 ----------------
    rawString = qrDetector.detectAndDecode(enlarged);
    if (!rawString.empty()) {
        std::cout << "[Decode] SUCCESS (Preprocessed): " << rawString << std::endl;
        return parseData(rawString, grid, start, end);
    }

    // ---------------- 方案 2：如果还不行，试试图3的透视变换 ----------------
    // （复用你写的透视变换逻辑，但传入的是我们处理好的图）
    std::cerr << "[Decode] FAILED, TRYING PERSPECTIVE" << std::endl;
    
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& cnt : contours) {
        double area = cv::contourArea(cnt);
        if (area < 1000) continue;

        std::vector<cv::Point> approx;
        cv::approxPolyDP(cnt, approx, 0.04 * cv::arcLength(cnt, true), true);

        if (approx.size() == 4) {
            std::vector<cv::Point2f> srcPts;
            for (int i = 0; i < 4; i++) srcPts.push_back((cv::Point2f)approx[i]);
            
            std::vector<int> sum(4), diff(4);
            for (int i = 0; i < 4; i++) {
                sum[i] = srcPts[i].x + srcPts[i].y;
                diff[i] = srcPts[i].x - srcPts[i].y;
            }
            std::vector<cv::Point2f> ordered(4);
            ordered[0] = srcPts[std::min_element(sum.begin(), sum.end()) - sum.begin()];
            ordered[2] = srcPts[std::max_element(sum.begin(), sum.end()) - sum.begin()];
            ordered[1] = srcPts[std::max_element(diff.begin(), diff.end()) - diff.begin()];
            ordered[3] = srcPts[std::min_element(diff.begin(), diff.end()) - diff.begin()];

            std::vector<cv::Point2f> dstPts = { {0.0f, 0.0f}, {500.0f, 0.0f}, {500.0f, 500.0f}, {0.0f, 500.0f} };
            cv::Mat M = cv::getPerspectiveTransform(ordered, dstPts);
            cv::Mat warped;
            cv::warpPerspective(img, warped, M, cv::Size(500, 500));

            cv::copyMakeBorder(warped, warped, 100, 100, 100, 100, cv::BORDER_CONSTANT, cv::Scalar(255, 255, 255));
            rawString = qrDetector.detectAndDecode(warped);
            
            if (!rawString.empty()) {
                std::cout << "[Decode] SUCCESS (Perspective): " << rawString << std::endl;
                return parseData(rawString, grid, start, end);
            }
        }
    }

    std::cerr << "[Decode] ALL FAILED" << std::endl;
    return false;
}
std::vector<Point> way_find(const std::vector<std::vector<int>>& grid, Point start,Point end, int& totalCost){
    int rows = grid.size(), cols = grid[0].size();
    std::vector<std::vector<int>> dist(rows, std::vector<int>(cols, INT_MAX));
    std::vector<std::vector<Point>> parent(rows, std::vector<Point>(cols, {-1, -1}));

    dist[start.r][start.c] = 0;

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;
    pq.push({0,start.r, start.c});
    
    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while(!pq.empty()){
        Node curr = pq.top();
        pq.pop();

        if(curr.r == end.r && curr.c == end.c)   break;
        if(curr.cost > dist[curr.r][curr.c])    continue;

        for(int i=0;i<4;++i){
            int nr = curr.r + dr[i];
            int nc = curr.c + dc[i];

            if(nr >= 0 && nr <rows && nc >=0&& nc < cols && grid[nr][nc] != 0){
                int newCost = curr.cost + grid[nr][nc];
                if(newCost < dist[nr][nc]){
                    dist[nr][nc] = newCost;
                    parent[nr][nc] = {curr.r, curr.c};
                    pq.push({newCost, nr, nc});
                }
            }
        }
    }
    totalCost = dist[end.r][end.c];
    std::vector<Point> path;
    if(totalCost == INT_MAX) return path;

    Point curr = end;
    while(curr.r != -1){
        path.push_back(curr);
        curr = parent[curr.r][curr.c];
    }
    std::reverse(path.begin(),path.end());
    return path;
}
void way_show(const std::vector<std::vector<int>>&grid, const std::vector<Point>& path, int totalCost){
    int rows = grid.size();
    int cols = grid[0].size();
    int cellSize = 80;

    int imgH = rows * cellSize;
    int imgW = cols * cellSize + 300;
    cv::Mat img(imgH, imgW, CV_8UC3, cv::Scalar(255, 255, 255));

    cv::Scalar colors[] = {
        cv::Scalar(46, 35, 26),
        cv::Scalar(112, 163, 32),
        cv::Scalar(12, 167, 247),
        cv::Scalar(67, 77, 225)
    };

    for(int r=0;r<rows;++r){
        for(int c=0;c<cols;++c){
            int val = grid[r][c];
            cv::Scalar color = (val == 0)? colors[0] : (val == 1)? colors[1] : (val == 3)? colors[2] : colors[3];


            cv::Point p1(c * cellSize, r * cellSize);
            cv::Point p2((c+1) * cellSize, (r+1) * cellSize);
            cv::rectangle(img, p1, p2, color, cv::FILLED);
            cv::rectangle(img, p1, p2,cv::Scalar(200, 200, 200), 2);

            if(val != 0){
                cv::putText(img, std::to_string(val), cv::Point(p1.x + 30, p1.y + 45),cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255),2);

            }
        }
    }  //draw background

    if(!path.empty()){
        for(size_t i=0;i<path.size()-1;++i){
            cv::Point pt1(path[i].c * cellSize + cellSize/2, path[i].r * cellSize + cellSize/2);
            cv::Point pt2(path[i+1].c * cellSize + cellSize/2, path[i+1].r * cellSize + cellSize/2);
            cv::line(img, pt1, pt2, cv::Scalar(200, 100, 200),6);
        }
        cv::circle(img, cv::Point(path[0].c * cellSize + cellSize/2, path[0].r * cellSize + cellSize/2),15,cv::Scalar(255, 0, 0), cv::FILLED);
        cv::circle(img, cv::Point(path.back().c * cellSize + cellSize/2, path.back().r * cellSize + cellSize/2),15,cv::Scalar(0, 0, 255), cv::FILLED);
    }  //draw line

    int panelX = cols * cellSize + 20;
    cv::putText(img, "Path Planner", cv::Point(panelX, 50),cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 0, 0), 2);
    cv::putText(img, "Total Cost: " + std::to_string(totalCost), cv::Point(panelX, 100), cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 0, 255), 2);

    cv::imshow("Optimal Path", img);
    cv::waitKey(0);
}
int main(){
    std::vector<std::vector<int>> grid;  //second dimension map
    Point start, end;
    std::string rawString;  //data in

    // ==========================================
    // 模式选择：0 = 实验模式 (传字符串), 1 = 实战模式 (开摄像头)
    // ==========================================
    int mode = 0; 

    // 实验模式（mode==0）用内置测试数据；实战模式（mode==1）直接开摄像头，
    // 不再依赖写死的本机图片路径。
    
    if (mode == 0) {
        std::cout << "--- TRIAL ---" << std::endl;
        // 赛规里给的测试数据
        std::string testQR = "10,10,0,0,9,9:1-4 3-2 1-1 3-1 1-2 3-2 8-1 3-1 1-1 8-1 3-2 0-1 3-1 8-1 1-2 0-1 8-1 1-1 3-3 8-1 0-2 1-1 0-1 3-1 1-1 3-2 0-1 1-1 0-2 1-1 0-1 3-1 1-1 0-1 8-1 3-2 3-1 1-1 3-1 1-2 3-2 1-2 8-1 3-1 0-1 3-1 8-1 3-1 1-1 3-2 1-2 1-1 3-1 8-1 3-2 0-1 8-3 1-1 3-1 0-1 1-2 3-3 0-1 1-2 3-2 1-1 0-1 1-3 3-1 1-2";
        if (!parseData(testQR, grid, start, end)) {
            return -1;
        }
        std::cout << "[Decode] TRIAL RIGHT!" << std::endl;
    }
    else {
        std::cout << "--- FIGHT ---" << std::endl;
        cv::VideoCapture cap(0);
        if(!cap.isOpened()){
            std::cerr << "CAMERA ERROR" << std::endl;
            return -1;
        }
        cap.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
        cap.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
        bool scan_success = false;

        cv::TickMeter meter;       // 方案 A：单帧耗时统计
        int warmup = 10;           // 前 10 帧不计（摄像头自动曝光、首帧缓存）

        while(!scan_success){
            cv::Mat img = monitor(cap);
            if(img.empty()) continue;

            meter.start();
            bool scanned = decode(img, grid, start, end, rawString);
            meter.stop();
            double ms = meter.getTimeMilli();
            meter.reset();

            if (warmup > 0) { --warmup; }
            else { draw_fps(img, ms); }

            cv::imshow("Scanning",img);

            if(scanned){
                scan_success = true;
                std::cout << "[Success] scan success" << std::endl;
            }
            if(cv::waitKey(30) == 27)   return -1;
        }

        cap.release();
        cv::destroyAllWindows();
        
    }

    // 寻路与展示
    int totalCost = -1;
    std::cout << "[Way_Find] COMPUTING THE BEST ROAD" << std::endl;
    std::vector<Point> path = way_find(grid, start, end, totalCost);

    if (!path.empty()) {
        std::cout << "[Way_Find] WAY_FIND SUCCEED!TOTALCOST:" << totalCost << std::endl;
        way_show(grid, path, totalCost);
    } else {
        std::cout << "[Way_Find] NO WAY!" << std::endl;
    }

    return 0;
}