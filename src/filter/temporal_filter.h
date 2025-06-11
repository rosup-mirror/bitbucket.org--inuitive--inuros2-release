/*
 * Temporal Filter.hpp
 *
 *
 */

#ifndef __TEMPORAL_FILTER_HPP__
#define __TEMPORAL_FILTER_HPP__

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <vector>

#include <thread>
#include <numeric>


// Class definition

class TemporalFilter
{
public:
    /*
    * filter_length(8): how many previous frames are used for filter
    * bALL(false):      whether process every frame, false just invalid pixels
    * nThread(1):       how many threads are used
    */
    TemporalFilter(int filter_length=8,bool bAll=false, int nThread=2);
    cv::Mat process_frame(const cv::Mat &frame);

protected:
    void filter_worker(cv::Mat& imgDst, int nbegin, int nend);

	void init_median_lists(int size);
    cv::Mat mFrame;
    int mnFilterlength;
    int mnImgSize;
    bool mbInit;
    bool mbAll;
    int mnFrameid;
    int mnThreadNum;
    std::vector< std::vector<ushort> > mvHistoryLists;
};


#endif
