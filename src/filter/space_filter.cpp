#include "space_filter.h"

//#define _ROS
#ifdef _ROS
#include <nodelet/nodelet.h>
#endif
//#include <ros/rate.h>

using namespace std;
using namespace cv;

std::string getName()
{
	return "zmx";

}
Space_Filter::Space_Filter()
{ }

cv::Mat Space_Filter::process_passthrough(const cv::Mat& frame,int zMin,int zMax,int xMin,int xMax,int yMin,int yMax)
{
	cv::Mat retImg = frame.clone();
	bool bConX =  (xMin>=0 && xMin < xMax);
	bool bConY =  (yMin>=0 && yMin < yMax);
	bool bConZ =  (zMin>=0 && zMin < zMax);
	for (int r = 0; r < retImg.rows; r++)
	{
		bool bValY = false;
		if (bConY)
			bValY = (r >= yMin && r <= yMax);
		else
			bValY = true;

		for (int c = 0; c < retImg.cols; c++)
		{
			ushort z = retImg.at<ushort>(r, c);
			if (z == 0)
				continue;
			bool bValX = false;
			if (bConX)
				bValX = (c >= xMin && c <= xMax);
			else
				bValX = true;

			bool bValZ = false;
			if (bConZ)
				bValZ = (z >= zMin && z <= zMax);
			else
				bValZ = true;

			if (!(bValZ && bValX && bValY))
				retImg.at<ushort>(r, c) = 0;

		}
	}
	return retImg;
}
#ifdef SPEED_OPT

cv::Mat Space_Filter::process_outlier_remove(const cv::Mat& frame, float fMaxPercent, int min_dist, int maxremove)
{

	cv::Mat retImg = frame.clone();
	cv::Mat flag(frame.size(), CV_8UC1, Scalar(0));

	int iThresh = min_dist;//mm
	std::vector< cv::Point2i > indices;
	std::vector<cv::Point2i> vHoles(retImg.rows * retImg.cols);
	indices.reserve(100);

	size_t idx = 0;
	for (int r = 1; r < retImg.rows - 1; r++)
	{
		for (int c = 1; c < retImg.cols - 1; c++)
		{
			if (retImg.at<ushort>(r, c) == 0) continue;
			if (flag.at<uchar>(r, c) == 1) continue;
			flag.at<uchar>(r, c) = 1;

			cv::Point2i piRange;
			piRange.x = idx;

			size_t c_idx = idx;//local idx
			vHoles[idx].x = r;
			vHoles[idx++].y = c;

			while (c_idx < idx)
			{
				Point2i &pCur = vHoles[c_idx];
				if (pCur.x == 0 || pCur.y == 0 || pCur.x == retImg.rows - 1 || pCur.y == retImg.cols - 1)
				{
					c_idx++;
					continue;
				}
				int zCur = retImg.at<ushort>(pCur.x, pCur.y);

				for (int rc = -1; rc <= 1; rc++)
				{
					int rx = rc + pCur.x;
					for (int cc = -1; cc <= 1; cc++)
					{
						int ry = cc + pCur.y;
						if (flag.at<uchar>(rx, ry) == 1 || retImg.at<ushort>(rx, ry) == 0)
							continue;

						if (abs(retImg.at<ushort>(rx, ry) - zCur) < iThresh)
						{
							vHoles[idx].x = rx;
							vHoles[idx++].y = ry;

							flag.at<uchar>(rx, ry) = 1;
						}
					}
				}
				c_idx++;
			}
			piRange.y = idx;

			if (piRange.y - piRange.x < maxremove)
			{
				for (vector<Point2i>::iterator it = vHoles.begin()+piRange.x; it != vHoles.begin()+piRange.y; it++)
				{
					retImg.at<ushort>((*it).x, (*it).y) = 0;
				}
			}
			else
				indices.push_back(piRange);

		}
	}
	if (indices.size() == 0)
		return retImg;
	int iMax = indices[0].y - indices[0].x;
	for (size_t i = 1; i < indices.size(); i++)
	{
		int tsize = indices[i].y - indices[i].x;
		if (iMax < tsize)
			iMax = tsize;
	}

	int iThresh2 = int(iMax * fMaxPercent);
	for (size_t i = 0; i < indices.size(); i++)
	{
		if (indices[i].y - indices[i].x < iThresh2)
		{
			for (vector<Point2i>::iterator it = vHoles.begin() + indices[i].x; it != vHoles.begin() + indices[i].y; it++)
			{
				retImg.at<ushort>((*it).x, (*it).y) = 0;
			}

		}
	}

	return retImg;
}


cv::Mat Space_Filter::process_hole_fill(const cv::Mat& frame, int max_radius)
{

	cv::Mat retImg = frame.clone();

	//cv::Mat flag(frame.size(), CV_8UC1, char(0));
	std::vector<uchar> vec(frame.cols, 0);
	std::vector< std::vector<uchar> > flag = std::vector< std::vector<uchar> >(frame.rows, vec);

	std::vector<cv::Point2i> vHoles(retImg.rows * retImg.cols);

	for (int r = 1; r < retImg.rows - 1; r++)
	{
		for (int c = 1; c < retImg.cols - 1; c++)
		{
			if (retImg.at<ushort>(r, c) > 0) continue;
			if (flag[r][c] == 1) continue;
			float fMean = 0.0f;
			int nMean = 0;
			flag[r][c] = 1;
			size_t idx = 0;
			size_t c_idx = idx;//local idx

			vHoles[idx].x = r;
			vHoles[idx++].y = c;

			int rmin(r), rmax(r);
			int cmin(c), cmax(c);
			while (c_idx < idx)
			{
				Point2i& pCur = vHoles[c_idx];
				if (pCur.x <= 0 || pCur.y <= 0 || pCur.x >= retImg.rows - 1 || pCur.y >= retImg.cols - 1)
				{
					c_idx++;
					continue;
				}
				for (int rc = -1; rc <= 1; rc++)
				{
					int rx = rc + pCur.x;
					for (int cc = -1; cc <= 1; cc++)
					{
						int ry = cc + pCur.y;

						if (retImg.at<ushort>(rx, ry) == 0 && flag[rx][ry] == 0)
						{
							vHoles[idx].x = rx;
							vHoles[idx++].y = ry;
							flag[rx][ry] = 1;
							if (rx > rmax) rmax = rx;
							if (rx < rmin) rmin = rx;
							if (ry > cmax) cmax = ry;
							if (ry < cmin) cmin = ry;

						}
						else if (frame.at<ushort>(rx, ry) > 0)
						{
							nMean++;
							fMean = fMean * (nMean - 1) + frame.at<ushort>(rx, ry);
							fMean /= nMean;
						}
					}
				}
				c_idx++;
			}

			//std::cout << "or hole: " << vHoles[0].x << "," << vHoles[0].y << ", wh: " << rcHole.width << "," << rcHole.height << std::endl;
			if (rmax - rmin > max_radius || cmax - cmin > max_radius)
				continue;

			for (vector<Point2i>::iterator it = vHoles.begin(); it != vHoles.begin() + idx; it++)
			{
				retImg.at<ushort>((*it).x, (*it).y) = (int)fMean;
			}

		}
	}

	return retImg;
}



#else
cv::Mat Space_Filter::process_outlier_remove(const cv::Mat& frame,float fMaxPercent,int min_dist,int maxremove)
{

	cv::Mat retImg = frame.clone();
	cv::Mat flag(frame.size(), CV_8UC1, Scalar(0));

	int iThresh = min_dist;//mm
	std::vector< std::vector<cv::Point2i> > indices;

	for (int r = 0; r < retImg.rows; r++)
	{
		for (int c = 0; c < retImg.cols; c++)
		{
			if (retImg.at<ushort>(r, c) == 0) continue;
			if (flag.at<uchar>(r, c) == 1) continue;
			vector<cv::Point2i> vHoles;
			vHoles.emplace_back(Point2i(r, c));
			flag.at<uchar>(r, c) = 1;

			size_t idx = 0;
			while (idx < vHoles.size())
			{
				Point2i pCur = vHoles[idx];
				int zCur = retImg.at<ushort>(pCur.x, pCur.y);

				for (int rc = -1; rc <= 1; rc++)
				{
					int rx = rc + pCur.x;
					if (rx < 0 || rx >= retImg.rows)
						continue;
					for (int cc = -1; cc <= 1; cc++)
					{
						int ry = cc + pCur.y;
						if (ry < 0 || ry >= retImg.cols)
							continue;
						if (flag.at<uchar>(rx, ry) == 1 || retImg.at<ushort>(rx, ry) == 0)
							continue;

						if (abs(retImg.at<ushort>(rx, ry) - zCur) < iThresh)
						{
							vHoles.emplace_back(Point2i(rx, ry));
							flag.at<uchar>(rx, ry) = 1;
						}
					}
				}
				idx++;
			}
			if (vHoles.size() < maxremove)
			{
				for (vector<Point2i>::iterator it = vHoles.begin(); it != vHoles.end(); it++)
				{
					retImg.at<ushort>((*it).x, (*it).y) = 0;
				}
			}
			else
				indices.push_back(vHoles);

		}
	}
	if (indices.size() == 0)
		return retImg;
	int iMax = indices[0].size();
	for (size_t i = 1; i < indices.size(); i++)
	{
		if (iMax < indices[i].size())
			iMax = indices[i].size();
	}
	int iThresh2 = int(iMax * fMaxPercent);
#ifdef _ROS
	RCLCPP_WARN_STREAM(logger,"Max Point Thresh: " << iThresh2);
#endif
	for (size_t i = 0; i < indices.size(); i++)
	{
#ifdef _ROS
		RCLCPP_WARN_STREAM(logger,"\t cl " << i << "," << indices[i].size());
#endif
		if (indices[i].size() < iThresh2)
		{
			for (vector<Point2i>::iterator it = indices[i].begin(); it != indices[i].end(); it++)
			{
				retImg.at<ushort>((*it).x, (*it).y) = 0;
			}

		}
	}

	return retImg;
}


cv::Mat Space_Filter::process_hole_fill(const cv::Mat& frame,int max_radius)
{

	cv::Mat retImg = frame.clone();
	//cv::Mat flag(frame.size(), CV_8UC1, char(0));
	std::vector<uchar> vec(frame.cols, 0);
	std::vector< std::vector<uchar> > flag = std::vector< std::vector<uchar> >(frame.rows, vec);

	for (int r = 0; r < retImg.rows ; r++)
	{
		for (int c = 0; c < retImg.cols; c++)
		{
			if (retImg.at<ushort>(r, c) > 0) continue;
			if (flag[r][c] == 1) continue;
			vector<cv::Point2i> vHoles;
			float fMean = 0.0f;
			int nMean = 0;
			vHoles.emplace_back(Point2i(r, c));
			flag[r][c] = 1;

			size_t idx = 0;
			while (idx < vHoles.size())
			{
				Point2i pCur = vHoles[idx];
				for (int rc = -1; rc <= 1; rc++)
				{
					int rx = rc + pCur.x;
					if (rx < 0 || rx >= retImg.rows)
						continue;
					for (int cc = -1; cc <= 1; cc++)
					{
						int ry = cc + pCur.y;
						if (ry < 0 || ry >= retImg.cols)
							continue;

						if (retImg.at<ushort>(rx, ry) == 0 && flag[rx][ry] == 0)
						{
							vHoles.emplace_back(Point2i(rx, ry));
							flag[rx][ry] = 1;
						}
						else if (frame.at<ushort>(rx, ry) > 0)
						{
							nMean++;
							fMean = fMean * (nMean - 1) + frame.at<ushort>(rx, ry);
							fMean /= nMean;
						}
					}
				}
				idx++;
			}
			//we get the holes
			cv::Rect rcHole = cv::boundingRect(vHoles);
			if (rcHole.width > max_radius || rcHole.height > max_radius)
				continue;

			for (vector<Point2i>::iterator it = vHoles.begin(); it != vHoles.end(); it++)
			{
				retImg.at<ushort>((*it).x, (*it).y) = (int)fMean;
			}

		}
	}

	return retImg;
}

#endif

cv::Mat Space_Filter::guassian_filter(const cv::Mat& img, int ksize, double sigma)
{
	cv::Mat retMat;
	cv::GaussianBlur(img, retMat, cv::Size(ksize, ksize), sigma);


	return retMat;
}


cv::Mat Space_Filter::anisotropic_filter(const cv::Mat& imgSrc, int iterationSum, float k, float lambda)
{
	//iterationSum
	//k
	//lambda
	cv::Mat img = imgSrc.clone();
	cv::Mat retMat(img.size(), img.type(), Scalar(0));

	int nImgWidth = img.cols;
	int nImgHeight = img.rows;


	for (int iter = 0; iter < iterationSum; ++iter)
	{
		if (iter > 0)
			img = retMat.clone();
		for (int i = 0; i < nImgHeight; ++i)
		{
			const ushort* ppafScan = img.ptr<ushort>(i);
			ushort* outppafScan = retMat.ptr<ushort>(i);

			for (int j = 0; j < nImgWidth; ++j)
			{
				if (i == 0 || i == nImgHeight - 1 || j == 0 || j == nImgWidth - 1)
				{
					outppafScan[j] = ppafScan[j];
					continue;
				}
				const ushort* ppafScan_pre = img.ptr<ushort>(i - 1);
				const ushort* ppafScan_nex = img.ptr<ushort>(i + 1);
				float NI = ppafScan[j - 1] - ppafScan[j];
				float EI = ppafScan_pre[j] - ppafScan[j];
				float WI = ppafScan_nex[j] - ppafScan[j];
				float SI = ppafScan[j + 1] - ppafScan[j];

				float cN = exp(-NI * NI / (k * k));
				float cE = exp(-EI * EI / (k * k));
				float cW = exp(-WI * WI / (k * k));
				float cS = exp(-SI * SI / (k * k));

				outppafScan[j] = ppafScan[j] + lambda * (cN * NI + cS * SI + cE * EI + cW * WI);
			}
		}
	}

	return retMat;
}
