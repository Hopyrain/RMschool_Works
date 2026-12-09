
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
//using namespace cv;
//using namespace std;
const int  AREAFILTER = 1000;
//#define white_identify_S
bool areadown(const std::vector<cv::Point>&a, const std::vector<cv::Point>&b){
    return cv::contourArea(a) > cv::contourArea(b);
}
enum ColorType { COLOR_UNKNOW, COLOR_WHITE, COLOR_BLUE, COLOR_RED};
enum Direct {left, right};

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
//camera call;done.
ColorType color_identify(const cv::Mat&hsvimg, const std::vector<cv::Point>& contour, int boxsize = 15){
    cv::Moments M = cv::moments(contour);
    if(M.m00 == 0) return COLOR_UNKNOW;
    int cx = static_cast<int>(M.m10 / M.m00);
    int cy = static_cast<int>(M.m01 / M.m00);  //质心

    int half = boxsize / 2;
    int x = std::max(0, cx - half);
    int y = std::max(0, cy - half);
    int w = std::min(hsvimg.cols - x, boxsize);
    int h = std::min(hsvimg.rows - y, boxsize);
    if(w <= 0 || h <= 0) return COLOR_UNKNOW;  //if not exist

    cv::Rect roi(x,y,w,h);
    cv::Mat patch = hsvimg(roi);//asked part of "hsvimg"(around the center)
    long int red=0,blue=0,white=0;
    long int total = patch.rows*patch.cols;

    for(int r=0;r<patch.rows;++r){
        const cv::Vec3b* row = patch.ptr<cv::Vec3b>(r);
        for(int c=0;c<patch.cols;++c){
            int H = row[c][0];
            int S = row[c][1];
            int V = row[c][2];

            if(S < 40 && V > 200){
                white += 255-S;
                continue;
            }
            if(S > 40 && V > 40){
                if(H <= 30 || H >= 160){
                    red += S;
                }
                else if(H >= 80 && H <=140){
                    blue += S;
                }
            }
        }
    }

    long best = std::max({white,blue,red});
    if(best == 0)   return COLOR_UNKNOW;

    double effective = static_cast<double>(best) / 255.0 / total;
    if(effective < 0.1) return COLOR_UNKNOW;

    if(best == red) return COLOR_RED;
    else if(best == blue) return COLOR_BLUE;
    else return COLOR_WHITE;

}//判断轮廓内颜色
//almost done;data is still not sure,needed to be corrected and optimize
Direct triangle_direct(const std::vector<cv::Point>& tri_points){
    cv::Point p0 = tri_points[0];
    cv::Point p1 = tri_points[1];
    cv::Point p2 = tri_points[2];
    cv::Point top;
    double len01 = cv::norm(p0 - p1);
    double len02 = cv::norm(p0 - p2);
    double len12 = cv::norm(p1 - p2);
    
    if(len01 > len02 && len01 > len12)
        top = p2;
    else if(len02 > len01 && len02 > len12)
        top = p1;
    else
        top = p0;
    cv::Point center;
    center.x = (p0.x + p1.x + p2.x)/3;
    center.y = (p0.y + p1.y + p2.y)/3;
    if(center.x < top.x)
        return right;
    else
        return left;
    
}//判断钝角方向
//not sure done?maybe.
void color_filter(const cv::Mat& pimg, cv::Mat& mask_all, cv::Mat& result){
    if(pimg.empty())    return;
    mask_all = cv::Mat::zeros(pimg.size(), CV_8UC1);
    
    cv::Mat hsvimg;
    cv::cvtColor(pimg, hsvimg, cv::COLOR_BGR2HSV);
    //turn BGR to HSV img
    // cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    // cv::morphologyEx(hsvimg, hsvimg, cv::MORPH_OPEN, kernel,cv::Point(-1, -1), 1);
    // cv::morphologyEx(hsvimg, hsvimg, cv::MORPH_CLOSE, kernel,cv::Point(-1, -1), 1);



    cv::Mat mask_red1, mask_red2, mask_red;
    cv::inRange(hsvimg, cv::Scalar(0, 20, 50), cv::Scalar(35, 255, 255), mask_red1);
    cv::inRange(hsvimg, cv::Scalar(130, 20, 50), cv::Scalar(180, 255, 255), mask_red2);
    cv::bitwise_or(mask_red1, mask_red2, mask_red);
    cv::Mat mask_blue;
    cv::inRange(hsvimg, cv::Scalar(70, 30, 30), cv::Scalar(160, 255, 255), mask_blue);
    cv::Mat mask_white;
    cv::inRange(hsvimg, cv::Scalar(0, 0, 180), cv::Scalar(180, 60, 255), mask_white);
    //take the mask of color" white, blue, red" 

    cv::Mat kernel_3 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::Mat kernel_15 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(15, 15));
    cv::morphologyEx(mask_white, mask_white, cv::MORPH_CLOSE, kernel_3); 
    cv::morphologyEx(mask_white, mask_white, cv::MORPH_OPEN, kernel_3); 
    cv::morphologyEx(mask_red, mask_red, cv::MORPH_CLOSE, kernel_3); 
    cv::morphologyEx(mask_red, mask_red, cv::MORPH_OPEN, kernel_3); 
    cv::morphologyEx(mask_blue, mask_blue, cv::MORPH_CLOSE, kernel_15); 
    cv::morphologyEx(mask_blue, mask_blue, cv::MORPH_OPEN, kernel_15); 
    cv::dilate(mask_blue, mask_blue, kernel_15);


    std::vector<std::vector<cv::Point>> whiteContours;
    cv::findContours(mask_white, whiteContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    cv::Mat clean_mask_white = cv::Mat::zeros(mask_white.size(), CV_8UC1);
    for(const auto& cnt : whiteContours) {
        double area = cv::contourArea(cnt);
        if(area > 500 && area < 100000) { 
            cv::drawContours(clean_mask_white, std::vector<std::vector<cv::Point>>{cnt}, -1, 255, -1);
        }
    }
    //deal with the white background


    cv::bitwise_or(mask_red, mask_blue, mask_all);
    cv::bitwise_or(mask_all, clean_mask_white, mask_all);
    //combine masks
    
    pimg.copyTo(result, mask_all);

    //cv::imshow("mask_all", mask_all); 

}
//reserve only white,blue,red with black background;
//almost done.data is still not sure,needed to be corrected and optimize
bool identify(cv::Mat mask,cv::Mat result){
    cv::Mat contour = mask.clone(),out = result.clone();

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hieracrhy;
    cv::findContours(contour,contours,hieracrhy,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
    sort(contours.begin(),contours.end(),areadown);

    cv::Mat hsvimg;
    cv::cvtColor(result,hsvimg,cv::COLOR_BGR2HSV,0);
    ColorType rec,tri,cir;rec=tri=cir = COLOR_UNKNOW;
    Direct highmark_direct = right;
    //if(!out.empty())    cv::imshow("contour",contour);
    double pimg_area = result.rows * result.cols;
    for(int i=0;i<contours.size();i++){
        double area = cv::contourArea(contours[i]);
        
        if(area < pimg_area*0.005 || area > pimg_area*0.6) continue;
        cv::drawContours(out,contours,i,cv::Scalar(0,255,0),2,8);
        std::vector<cv::Point> count;
        cv::approxPolyDP(contours[i],count,0.04 * cv::arcLength(contours[i], true),true);
        if(count.size() == 3 && tri == COLOR_UNKNOW){
            tri = color_identify(hsvimg,contours[i]);
            highmark_direct = triangle_direct(count);
            cv::drawContours(out, contours, i, cv::Scalar(0, 255, 0), 2);
            continue;
        }
        if(count.size() == 4 && rec == COLOR_UNKNOW){
            rec = color_identify(hsvimg,contours[i]);
            cv::drawContours(out, contours, i, cv::Scalar(0, 255, 0), 2);
            continue;
        }
        else if(count.size()>=5 && cir == COLOR_UNKNOW){
            cir = color_identify(hsvimg,contours[i]);
            continue;
        }
    }
    cv::imshow("Identify Result", out);
    std::string final_result[3]={"left","right","NONE"};
    if(rec != COLOR_UNKNOW && cir != COLOR_UNKNOW && tri != COLOR_UNKNOW){
        std::cout<<"tri= "<<tri<<std::endl;
        std::cout<<"rec= "<<rec<<std::endl;
        std::cout<<"cir= "<<cir<<std::endl;
        if(rec == cir)
            std::cout<<final_result[highmark_direct]<<std::endl;
        else
            std::cout<<final_result[static_cast<Direct>(1-highmark_direct)]<<std::endl;
        return true;
    }
    else{
        return false;
    }
    
}//识别高分区

std::vector<cv::Point2f> sortCorners(const std::vector<cv::Point>& corners){
    std::vector<cv::Point2f> quad(4);
    std::vector<int> sum(4),diff(4);
    for(int i=0;i<4;i++){
        sum[i] = corners[i].x + corners[i].y;
        diff[i] = corners[i].x - corners[i].y;
    }
    quad[0] = corners[std::min_element(sum.begin(),sum.end()) - sum.begin()];
    quad[2] = corners[std::max_element(sum.begin(), sum.end()) - sum.begin()];
    quad[1] = corners[std::max_element(diff.begin(), diff.end()) - diff.begin()];
    quad[3] = corners[std::min_element(diff.begin(), diff.end()) - diff.begin()];
    return quad;
}//判断四点
//assist function for "perspective";already done.
cv::Mat perspective(const cv::Mat& pimg){
    cv::Mat gray;
    cv::Mat contour = pimg.clone();
    cv::GaussianBlur(contour,contour,cv::Size(9,9),0);
    cv::cvtColor(contour,contour,cv::COLOR_BGR2GRAY);//灰度
    cv::threshold(contour,contour,100,255,cv::THRESH_BINARY_INV);//二值
    cv::cvtColor(pimg, gray, cv::COLOR_BGR2GRAY);//
    
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hieracrhy;
    cv::findContours(contour,contours,cv::RETR_LIST,cv::CHAIN_APPROX_SIMPLE);
    double maxarea = 0;
    std::vector<cv::Point> targetarea;

    for(int i=0;i<contours.size();i++){
        double area = cv::contourArea(contours[i]);
        if(area < AREAFILTER){
            continue;
        }
        std::vector<cv::Point> approx_points;
        cv::approxPolyDP(contours[i],approx_points,0.02 * cv::arcLength(contours[i],true),true);

        if(approx_points.size() != 4 ){
            continue;
        }
        cv::Mat mask = cv::Mat::zeros(contour.size(), CV_8UC1);
        cv::drawContours(mask,std::vector<std::vector<cv::Point>>{approx_points},-1,255,-1);
        //黑底白图
        cv::Mat blackPixels;
        cv::inRange(gray,0,60,blackPixels);
        cv::Mat intersectMask;
        cv::bitwise_and(mask,blackPixels,intersectMask);
        double blackrate = (double)cv::countNonZero(intersectMask) / area;
        if(blackrate > 0.4 && area > maxarea){
            maxarea = area;
            targetarea = approx_points;
        }
    }
    //找黑框，并且面积最大 
    if(targetarea.empty())  return cv::Mat();
    std::vector<cv::Point2f> srcQuad = sortCorners(targetarea);
    std::vector<cv::Point2f> dstQuad = { {0.0f,0.0f}, {500.0f,0.0f}, {500.0f,500.0f}, {0.0f,500.0f} };

    cv::Mat M = cv::getPerspectiveTransform(srcQuad, dstQuad);;
    cv::Mat wrapedimg;

    cv::warpPerspective(pimg,wrapedimg, M, cv::Size(500,500));
    if(!wrapedimg.empty())  cv::imshow("Wraped Result", wrapedimg);

    return wrapedimg;
}
//function "perspective" is for locate the signal with balck rectangle;seems it's already done
//imshow called "Wraped Result".

int main(){
    cv::Mat result,mask_all;
    cv::VideoCapture cap(0);
    if(!cap.isOpened()){
        std::cerr << "CAMERA ERROR" << std::endl;
        return -1;
    }
    cap.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
    bool scan_success = false;

    cv::TickMeter meter;       // 方案 A：单帧耗时统计
    int warmup = 10;           // 前 10 帧不计

    while(!scan_success){
        cv::Mat img = monitor(cap);
        if(img.empty()) continue;

        meter.start();
        cv::Mat pimg = perspective(img);
        bool identified = false;
        if(!pimg.empty()){
            result = cv::Mat::zeros(pimg.size(), pimg.type());
            color_filter(pimg,mask_all,result);
            identified = identify(mask_all,result);
        }
        meter.stop();
        double ms = meter.getTimeMilli();
        meter.reset();

        if(warmup > 0){
            --warmup;
        } else {
            draw_fps(img, ms);
        }

        if(pimg.empty()){
            cv::putText(img,"Searching for Tag...",cv::Point(50,50),cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 225),2);
            cv::imshow("Scanning",img);
            if(cv::waitKey(30) == 27) return -1;
            continue;
        }

        if(identified){
            break;
        }
        if(cv::waitKey(30) == 27)   return -1;
    }
    cv::waitKey(0);
    return 0;
}

