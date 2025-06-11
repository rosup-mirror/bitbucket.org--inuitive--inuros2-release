#ifndef __DEPTH2PC_HPP__
#define __DEPTH2PC_HPP__

#include <opencv2/opencv.hpp>

class OptData {

public:
	/*********** Internal Right Camera Parameters ***************/
	float focalRight[2];
	float OpticalCenterRight[2];

	/*********** Internal Web Camera Parameters ***************/
	float focalWeb[2];
	float OpticalCenterWeb[2];
	float uvWeb[2];

	/****************Web Distortion parameters****************************/
	float KdWeb[5];

	/*********** ROTATION Right to Web ***************/
	cv::Mat RotRightWeb;
	cv::Point3f rotAngle;

	float WebcamTranslate[3];

public:
	static void DumpOD(std::string& fname, const OptData& OD);
	static cv::Point2f Depth2Web(float Ix, float Iy, float Z, const OptData& OD, float& x3D, float& y3D);
	static void LoadOD_InuBinning(OptData& OD);
	static void LoadOD_InuFull(OptData& OD);
	static cv::Mat buildRotation3D(cv::Point3f& angle);
};
#endif
