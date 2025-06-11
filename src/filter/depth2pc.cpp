
#include <fstream>
#include <iostream>

#include "opencv2/opencv.hpp"
#include "depth2pc.h"


using namespace cv;
using namespace std;


void OptData::DumpOD(std::string &fname, const OptData& OD)
{
	std::ofstream mof(fname);
	mof << OD.focalRight[0] << "," << OD.focalRight[1] << std::endl;
	mof << OD.OpticalCenterRight[0] << "," << OD.OpticalCenterRight[1] << std::endl;

	mof << OD.focalWeb[0] << "," << OD.focalWeb[1] << std::endl;
	mof << OD.OpticalCenterWeb[0] << "," << OD.OpticalCenterWeb[1] << std::endl;

	mof << OD.KdWeb[0] << "," << OD.KdWeb[1] << "," << OD.KdWeb[2] << "," << OD.KdWeb[3] << "," << OD.KdWeb[4] << std::endl;
	mof << OD.uvWeb[0] << "," << OD.uvWeb[1] << std::endl;

	mof << OD.rotAngle.x << "," << OD.rotAngle.y << "," << OD.rotAngle.z << std::endl;

	mof << OD.WebcamTranslate[0] << "," << OD.WebcamTranslate[1] << "," << OD.WebcamTranslate[2] << std::endl;

	mof.close();

}


cv::Point2f OptData::Depth2Web(float Ix, float Iy, float Z, const OptData& OD, float& x3D, float& y3D)
{
	x3D = ((float)Ix - OD.OpticalCenterRight[0]) * Z / OD.focalRight[0];
	y3D = ((float)Iy - OD.OpticalCenterRight[1]) * Z / OD.focalRight[1];

	float* rdata = (float*)OD.RotRightWeb.data;
	float x_RGB = rdata[0] * x3D + rdata[1] * y3D + rdata[2] * Z + OD.WebcamTranslate[0];
	float y_RGB = rdata[3] * x3D + rdata[4] * y3D + rdata[5] * Z + OD.WebcamTranslate[1];
	float z_RGB = rdata[6] * x3D + rdata[7] * y3D + rdata[8] * Z + OD.WebcamTranslate[2];

	float xnorm = x_RGB / z_RGB;
	float ynorm = y_RGB / z_RGB;
	float xnorm2 = xnorm * xnorm;
	float ynorm2 = ynorm * ynorm;
	float distance2 = xnorm2 + ynorm2;
	float distance4 = distance2 * distance2;

	float radial_distort = 1.0f + OD.KdWeb[0] * distance2 + distance4 * (OD.KdWeb[1] + OD.KdWeb[4] * distance2);

	float xDistorted = xnorm * radial_distort;
	float yDistorted = ynorm * radial_distort;

	// Tangential distortion ...
	float xynorm = xnorm * ynorm;
	float xtangential = 2 * OD.KdWeb[2] * xynorm + OD.KdWeb[3] * (distance2 + 2 * xnorm2);
	float ytangential = 2 * OD.KdWeb[3] * xynorm + OD.KdWeb[2] * (distance2 + 2 * ynorm2);

	// Final re-distortion:
	xDistorted += xtangential;  yDistorted += ytangential;

	float u_distort = OD.OpticalCenterWeb[0] + OD.focalWeb[0] * xDistorted + OD.uvWeb[0];
	float v_distort = OD.OpticalCenterWeb[1] + OD.focalWeb[1] * yDistorted + OD.uvWeb[1];

	return cv::Point2f(u_distort, v_distort);
}

inline cv::Mat OptData::buildRotation3D(cv::Point3f& angle)
{
	//cv::Mat Rx = (cv::Mat_<T>(3,3) << 1, 0, 0, 0, cos(Ax), -sin(Ax), 0, sin(Ax), cos(Ax));
	//cv::Mat Ry = (cv::Mat_<T>(3,3) << cos(Ay), 0, sin(Ay), 0, 1, 0, -sin(Ay), 0, cos(Ay));
	//cv::Mat Rz = (cv::Mat_<T>(3,3) << cos(Az), -sin(Az), 0, sin(Az), cos(Az), 0, 0, 0, 1);

	//return Rz*Ry*Rx;
	float Ax = angle.x;
	float Ay = angle.y;
	float Az = angle.z;

	cv::Mat X = cv::Mat_<float>::eye(3, 3);
	cv::Mat Y = cv::Mat_<float>::eye(3, 3);
	cv::Mat Z = cv::Mat_<float>::eye(3, 3);

	X.at<float>(1, 1) = cos(Ax);
	X.at<float>(1, 2) = -sin(Ax);
	X.at<float>(2, 1) = sin(Ax);
	X.at<float>(2, 2) = cos(Ax);

	Y.at<float>(0, 0) = cos(Ay);
	Y.at<float>(0, 2) = sin(Ay);
	Y.at<float>(2, 0) = -sin(Ay);
	Y.at<float>(2, 2) = cos(Ay);

	Z.at<float>(0, 0) = cos(Az);
	Z.at<float>(0, 1) = -sin(Az);
	Z.at<float>(1, 0) = sin(Az);
	Z.at<float>(1, 1) = cos(Az);

	return Z * Y * X;
}
void OptData::LoadOD_InuBinning(OptData& OD)
{
	OD.focalRight[0] = 503.775f;
	OD.focalRight[1] = 503.775f;

	OD.OpticalCenterRight[0] = 320;
	OD.OpticalCenterRight[1] = 191;

	OD.focalWeb[0] = 835.48;
	OD.focalWeb[1] = 835.48;
	OD.OpticalCenterWeb[0] = 332.398;
	OD.OpticalCenterWeb[1] = 235.216;

	OD.KdWeb[0] = 0.248056456;
	OD.KdWeb[1] = -1.82682383;
	OD.KdWeb[2] = 0.000503205694;
	OD.KdWeb[3] = -1.01053502e-05;
	OD.KdWeb[4] = 3.60589123;


	OD.rotAngle.x = -0.00143676437f;
	OD.rotAngle.y = 0.0188078284f;
	OD.rotAngle.z = 0.00119589223f;
	OD.RotRightWeb = buildRotation3D(OD.rotAngle);

	OD.WebcamTranslate[0] = 10.3701601;
	OD.WebcamTranslate[1] = 0.103884622;
	OD.WebcamTranslate[2] = 0.258537173;

	OD.uvWeb[0] = OD.uvWeb[1] = 0;
}
void OptData::LoadOD_InuFull(OptData& OD)
{
	OD.focalRight[0] = 1007.55042f;
	OD.focalRight[1] = 1007.55042f;

	OD.OpticalCenterRight[0] = 640;
	OD.OpticalCenterRight[1] = 382;

	OD.focalWeb[0] = 1670.95959;
	OD.focalWeb[1] = 1670.95959;
	OD.OpticalCenterWeb[0] = 664.296021;
	OD.OpticalCenterWeb[1] = 469.93161;

	OD.KdWeb[0] = 0.248056456;
	OD.KdWeb[1] = -1.82682383;
	OD.KdWeb[2] = 0.000503205694;
	OD.KdWeb[3] = -1.01053502e-05;
	OD.KdWeb[4] = 3.60589123;
	OD.uvWeb[0] = 0;
	OD.uvWeb[1] = 0;

	OD.rotAngle.x = -0.00143676437f;
	OD.rotAngle.y = 0.0188078284f;
	OD.rotAngle.z = 0.00119589223f;
	OD.RotRightWeb = buildRotation3D(OD.rotAngle);

	OD.WebcamTranslate[0] = 10.3701601;
	OD.WebcamTranslate[1] = 0.103884622;
	OD.WebcamTranslate[2] = 0.258537173;

}
void Depth2Ply(const cv::Mat& dep, int idx)
{
	int x0 = 540;
	int y0 = 360;
	float fx = 1.0F / 540;
	float fy = 1.0F / 510;
	std::vector<cv::Point3i> vAll;
	for (int y = 0; y < dep.rows; y++)
	{
		for (int x = 0; x < dep.cols; x++)
		{
			int z = dep.at<ushort>(y, x);
			if (z < 50) continue;

			int xw = z * (x - x0) * fx;
			int yw = z * (y - y0) * fy;
			vAll.emplace_back(cv::Point3i(xw, yw, z));

		}

	}

	if (vAll.size() == 0)
		return;

	std::ostringstream pcname;
	pcname << "../pc/pc_" << idx;


	cv::imwrite(pcname.str() + "_depth.tiff", dep);
	//cv::imwrite(pcname.str() + "_rgb.tiff", rgb);
	std::cout << "output: " << pcname.str() + ".ply" << std::endl;
	//std::ostringstream RfileName;
	std::ofstream  recordFile(pcname.str() + ".ply");

	recordFile << "ply" << endl;
	recordFile << "format ascii 1.0" << endl;
	recordFile << "element vertex " << vAll.size() << endl;
	recordFile << "property float x" << endl;
	recordFile << "property float y" << endl;
	recordFile << "property float z" << endl;
	recordFile << "property uchar red" << endl;
	recordFile << "property uchar green" << endl;
	recordFile << "property uchar blue" << endl;
	recordFile << "end_header" << endl;

	for (size_t i = 0; i < vAll.size(); i++)
	{
		recordFile << vAll[i].x << " " << vAll[i].y << " " << vAll[i].z << " 255 255 255" << std::endl;
	}

	recordFile.close();


}
