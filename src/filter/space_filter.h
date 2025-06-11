#ifndef __SPACE_FILTER_H__
#define __SPACE_FILTER_H__

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <vector>

#define SPEED_OPT


class Space_Filter
{
public:

	Space_Filter();

	/*
	:param max_radius : int, maximum radius for the neighboring area pixels
	:min_dist: gap between neighbor(mm)
	:maxremove: number of holes less than this will be remove directly
	*/
	cv::Mat process_outlier_remove(const cv::Mat& frame,float fMaxPercent = 0.1f,int min_dist = 30,int maxremove = 50);
	cv::Mat process_hole_fill(const cv::Mat& frame,int max_radius = 25);
	cv::Mat process_passthrough(const cv::Mat& frame,int zMin=40,int zMax=8000,int xMin=-1,int xMax=-1,int yMin=-1,int yMax=-1);

	cv::Mat guassian_filter(const cv::Mat& img, int ksize = 5, double sigma = 0.1);
	cv::Mat anisotropic_filter(const cv::Mat& img, int iterationSum = 5, float k = 30, float lambda = 0.2);
private:

};


#endif