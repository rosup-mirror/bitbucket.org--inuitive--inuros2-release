#pragma once

/*
* File - CNNDefines.h
*
* This file is part of the Inuitive SDK
*
* Copyright (C) 2020 All rights reserved to Inuitive
*
*/
namespace InuDev
{
	///////////////////////////////////////////////////////////////////////
	/// \brief    CNN network parameters
	///////////////////////////////////////////////////////////////////////
	struct CCnnLoadParams
	{
		//////////////////////////////////////////////////////
		/// \brief    Defines the types od Cnn network engine
		//////////////////////////////////////////////////////
		enum ECnnNetworkEngineType
		{
			eCeva,
			eSynopsys
		};

		//////////////////////////////////////////////////////
		/// \brief    Defines Cnn input fraction bits
		//////////////////////////////////////////////////////
		enum ECnnInputImageRawScale
		{
			CNN_INPUT_IMAGE_RAW_SCALE_1,    ///< Sets the input fraction bits to 8
			CNN_INPUT_IMAGE_RAW_SCALE_256   ///< Sets the input fraction bits to 0
		};

		/////////////////////////////////////////////////////////////////////////////////
		/// \brief  Decides whether or not to swap the channel order of the input image
		/////////////////////////////////////////////////////////////////////////////////
		enum ECnnChannelSwap
		{
			CNN_NETWORK_CHANNEL_NO_SWAP,
			CNN_NETWORK_CHANNEL_SWAP
		};

		////////////////////////////////////////////////////////////////////////////////////////////////////
		/// \brief  Choose network output format between fixed-point 16 bit element to floating-point 32 bit
		////////////////////////////////////////////////////////////////////////////////////////////////////
		enum ECnnResultsFormat
		{
			CNN_FIXED_POINT_QUERY,
			CNN_FLOATING_POINT_QUERY
		};

		////////////////////////////////////////////////////////////////////////////////////////////////////
		/// \brief  The type of CNN network
		////////////////////////////////////////////////////////////////////////////////////////////////////
		enum ECnnNetType
		{
			CNN_OTHER_CNN,
			CNN_YOLO_CNN
		};

		////////////////////////////////////////////////////////////////////////////////////////////////////
		/// \brief  Network output format between fixed-point 16 bit element to floating-point 32 bit
		////////////////////////////////////////////////////////////////////////////////////////////////////
		enum ECNNBitAccuracy
		{
			CNN_BIT_ACCURACY_8BIT,
			CNN_BIT_ACCURACY_16BIT,
			CNN_BIT_ACCURACY_INVALID
		};

		/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		/// \brief  optional special pre/post processing for the images that are processed by the loaded CNN should be set to "CCnnLoadParams::ProcesssingFlags"
		/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		enum ECnnProcessingFlags
		{
			CNN_PROC_FLAGS_NONE = 0,
			// Performs the yoloV3 post-process on the arc processor within the module. The output is a list of bounding Boxes.
			// The first 4 bytes in the output blob contains number of boxes (int format), and the boxes of type BBOX follows.
			CNN_PROC_FLAGS_YOLO_V3_POSTPROCESS = 1,
			// Convert 12 bits to RGB 24 bits input  format to the CNN
			CNN_PROC_FLAGS_CONVERT_12_BITS_TO_888 = 2,
			//  Convert 12 bits to 8 bits grayscale input  format to the CNN
			CNN_PROC_FLAGS_CONVERT_12_BITS_TO_8 = 4,
			//  Convert RGB 24 bits to 8 bits grayscale input  format to the CNN
			CNN_PROC_FLAGS_CONVERT_888_BITS_TO_8 = 8,
			CNN_PROC_FLAGS_FACE_SSD_POSTPROCESS  = 16,
			CNN_PROC_FLAGS_FREE_ON_SWITCH        = 32,
			CNN_PROC_FLAGS_YOLACT_POSTPROCESS    = 64,
			CNN_PROC_FLAGS_SWAP_YUV              = 128,
			CNN_PROC_FLAGS_YOLO_V7_POSTPROCESS   = 256
		};

		enum ECnnVersion
		{
			CNN_VERSION_2017_0 = 20170,
			CNN_VERSION_2017_ED1 = 20171,
			CNN_VERSION_2017_ED2 = 20172,
			CNN_VERSION_2018_0 = 20180,
			CNN_VERSION_2018_3 = 20183,
			CNN_CURRENT_VERSION = CNN_VERSION_2018_3
		};

		/// \brief	Network unique ID
		std::string NetworkID;

		/// \brief	Network is loaded from this file.
		std::string NetworkFilename;

		/// \brief The cnn network attributes
		ECnnNetworkEngineType   CnnNetworkEngineType;
		ECnnInputImageRawScale  CnnInputImageRawScale;
		ECnnChannelSwap         CnnChannelSwap;
		ECnnResultsFormat       CnnResultsFormat;
		ECnnNetType             CnnNetType;
		ECNNBitAccuracy         BitAccuracy;
		uint32_t                DdrWorkspaceSize;
		uint32_t                InternalWorkspaceSize;
		ECnnVersion             Version;
		uint32_t                PipeDepth;
		uint32_t                ProcesssingFlags;

		CCnnLoadParams() :
			NetworkID(),
			NetworkFilename(),
			CnnNetworkEngineType(eSynopsys),
			CnnInputImageRawScale(CNN_INPUT_IMAGE_RAW_SCALE_1),
			CnnChannelSwap(CNN_NETWORK_CHANNEL_NO_SWAP),
			CnnResultsFormat(CNN_FIXED_POINT_QUERY),
			CnnNetType(CNN_OTHER_CNN),
			BitAccuracy(CNN_BIT_ACCURACY_16BIT),
			DdrWorkspaceSize(70000000),
			InternalWorkspaceSize(100000),
			Version(CNN_VERSION_2018_3),
			PipeDepth(1),
			ProcesssingFlags(CNN_PROC_FLAGS_NONE)
		{}
	};
}