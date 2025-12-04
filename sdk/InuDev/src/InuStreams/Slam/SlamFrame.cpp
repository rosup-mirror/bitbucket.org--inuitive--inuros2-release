#include "SlamFrame.h"

using namespace InuDev;
using namespace std;

void RotationMatrix2Quaternion_nativeC(float* rot, float* quaternion)
{
    // This algorithm comes from  "Quaternion Calculus and Fast Animation",
    // Ken Shoemake, 1987 SIGGRAPH course notes
    float t = rot[0] + rot[4] + rot[8];
    float q[4];
    float q_norm = 0;
    int k;

    if (t > 0)
    {
        t = sqrtf(t + 1.f);
        q[3] = (float)(0.5 * t);//w
        t = (float)(0.5 / t);
        q[0] = (rot[7] - rot[5]) * t;//x
        q[1] = (rot[2] - rot[6]) * t;//y
        q[2] = (rot[3] - rot[1]) * t;//z
    }
    else
    {
        int64_t i = 0;
        if (rot[4] > rot[0])
            i = 1;
        if (rot[8] > rot[3 * i + i])
            i = 2;
        int64_t j = (i + 1) % 3;
        int64_t k = (j + 1) % 3;

        t = (float)sqrtf(rot[3 * i + i] - rot[3 * j + j] - rot[3 * k + k] + 1.f);
        q[i] = (float)(0.5f * t);
        t = (float)(0.5f / t);
        q[3] = (rot[3 * k + j] - rot[3 * j + k]) * t;//w
        q[j] = (rot[3 * j + i] + rot[3 * i + j]) * t;
        q[k] = (rot[3 * k + i] + rot[3 * i + k]) * t;
    }

    //normalize rotation
    if (q[3] < 0)
    {
        q[0] *= -1;
        q[1] *= -1;
        q[2] *= -1;
        q[3] *= -1;
    }

    for (k = 0; k < 4; k++)
    {
        q_norm += q[k] * q[k];
    }
    q_norm = sqrtf(q_norm);
    for (k = 0; k < 4; k++)
    {
        quaternion[k] = (float)(q[k] / q_norm);
    }
}

void poseSetFromRT(float* rot, float* trans, float* posResTranslation, float* posResQuaternion) //???
{
    posResTranslation[0] = trans[0];
    posResTranslation[1] = trans[1];
    posResTranslation[2] = trans[2];
    RotationMatrix2Quaternion_nativeC(rot, posResQuaternion);
}

// The next routine trasforms the a 4x4 pose matrix into 4 elements quaternion and 3 elements translation
void convertPose4x4ToQT(const std::array<float, 16>& pose4x4, std::array<float, 4>& quaternion, std::array<float, 3>& translation)
{
    //	0	1	2	3
    //	4	5	6	7	
    //	8	9	10	11
    //	12	13	14	15

    float posResTranslation[3];
    float posResQuaternion[4];
    float rot[9], trans[3];
    rot[0] = pose4x4[0];
    rot[1] = pose4x4[1];
    rot[2] = pose4x4[2];
    rot[3] = pose4x4[4];
    rot[4] = pose4x4[5];
    rot[5] = pose4x4[6];
    rot[6] = pose4x4[8];
    rot[7] = pose4x4[9];
    rot[8] = pose4x4[10];
    trans[0] = pose4x4[3];
    trans[1] = pose4x4[7];
    trans[2] = pose4x4[11];
    poseSetFromRT(rot, trans, posResTranslation, posResQuaternion);

    translation[0] = posResTranslation[0];
    translation[1] = posResTranslation[1];
    translation[2] = posResTranslation[2];
    quaternion[0] = posResQuaternion[0];
    quaternion[1] = posResQuaternion[1];
    quaternion[2] = posResQuaternion[2];
    quaternion[3] = posResQuaternion[3];
}

void Quaternion2RotationMatrix(const std::array<float, 4>& quaternion, float* R)
{
    float ww = quaternion[3] * quaternion[3];
    float wx = 2 * quaternion[3] * quaternion[0];
    float wy = 2 * quaternion[3] * quaternion[1];
    float wz = 2 * quaternion[3] * quaternion[2];
    float xx = quaternion[0] * quaternion[0];
    float xy = 2 * quaternion[0] * quaternion[1];
    float xz = 2 * quaternion[0] * quaternion[2];
    float yy = quaternion[1] * quaternion[1];
    float yz = 2 * quaternion[1] * quaternion[2];
    float zz = quaternion[2] * quaternion[2];

    R[0] = ww + xx - yy - zz;
    R[1] = xy - wz;
    R[2] = xz + wy;
    R[3] = xy + wz;
    R[4] = ww - xx + yy - zz;
    R[5] = yz - wx;
    R[6] = xz - wy;
    R[7] = yz + wx;
    R[8] = ww - xx - yy + zz;

}

void convertPoseQTTo4x4(const std::array<float, 4>& quaternion, const std::array<float, 3>& translation, std::array<float, 16>& pose4x4)
{
    float R[9];
    int m, n;
    pose4x4[12] = 0.f;
    pose4x4[13] = 0.f;
    pose4x4[14] = 0.f;
    pose4x4[15] = 1.f;

    Quaternion2RotationMatrix(quaternion, R);
    for (m = 0; m < 3; m++)
    {
        pose4x4[4 * m + 3] = translation[m];
        for (n = 0; n < 3; n++)
            pose4x4[4 * m + n] = R[m * 3 + n];
    }
}

//the next routine converts a 3D point in the SLAM coordinate sytem into a 3D point in the OPEN GL coordinate system
void convertMapPointSlamToOpenGLCoordSys(const std::array<float, 3>& slamMp, std::array<float, 3>& openGLMp)
{
    openGLMp[0] = slamMp[0];
    openGLMp[1] = -slamMp[1];
    openGLMp[2] = -slamMp[2];
}

//the next routine converts a 3D point in the OPEN GL coordinate sytem into a 3D point in the SLAM coordinate system
void convertMapPointOpenGLToSLAMCoordSys(const std::array<float, 3>& openGLMp, std::array<float, 3>& slamMp)
{
    slamMp[0] = openGLMp[0];
    slamMp[1] = -openGLMp[1];
    slamMp[2] = -openGLMp[2];
}

//the next routine converts a pose in the SLAM coordinate system into OPEN GL coordinate system
void convertPoseSlamToOpenGLCoordSys(const std::array<float, 16>& slamPose, std::array<float, 16>& openGLPose)
{
    // the conversion between these 2 coordinate systems, given a 4x4 matrix of slamPose is as follow:
    // matA * slamPose *matA_Invers
    // while matA = {1,0,0,0,  0,-1,0,0,   0,0,-1,0    0,0,0,1}
    // hence to simplify the calculation the result is a multyplication of : {1,-1,-1,1,   -1,1,1,-1,  -1,1,1,-1,  1,-1,-1,1}   
    openGLPose[0] = slamPose[0];
    openGLPose[1] = -slamPose[1];
    openGLPose[2] = -slamPose[2];
    openGLPose[3] = slamPose[3];

    openGLPose[4] = -slamPose[4];
    openGLPose[5] = slamPose[5];
    openGLPose[6] = slamPose[6];
    openGLPose[7] = -slamPose[7];

    openGLPose[8] = -slamPose[8];
    openGLPose[9] = slamPose[9];
    openGLPose[10] = slamPose[10];
    openGLPose[11] = -slamPose[11];

    openGLPose[12] = slamPose[12];
    openGLPose[13] = -slamPose[13];
    openGLPose[14] = -slamPose[14];
    openGLPose[15] = slamPose[15];
}


//the next routine converts a pose in the OPEN_GL coordinate system into SLAM  coordinate system
void convertPoseOpenGLToSLAMCoordSys(const std::array<float, 16>& openGLPose, std::array<float, 16>& slamPose)
{
    //the convertion between the OPEN_GL coordinate system into SLAM  coordinate system is equivalent to the ibvers conversion
    convertPoseSlamToOpenGLCoordSys(openGLPose, slamPose);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                      CSlamFrame static methods implementation
// 

//the next routine converts a pose in the OPEN_GL coordinate system into SLAM  coordinate system
void CSlamFrame::ConvertPoseSlamToOpenGLCoordSystem(
    const std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& iSlamPoseo,
    std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& oOpenGLPose
)
{
    //the convertion between the OPEN_GL coordinate system into SLAM  coordinate system is equivalent to the ibvers conversion
    convertPoseSlamToOpenGLCoordSys(iSlamPoseo, oOpenGLPose);
}

void CSlamFrame::ConvertMapPointSlamToOpenGLCoordSystem(
    const std::array<float, 3>& iSlamMap,
    std::array<float, 3>& oOpenGLMap
)
{
    convertMapPointSlamToOpenGLCoordSys(iSlamMap, oOpenGLMap);
}

void CSlamFrame::ConvertPoseOpenGLToSlamCoordSystem(
    const std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& iOpenGLPose,
    std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& oSlamPose
)
{
    convertPoseSlamToOpenGLCoordSys(iOpenGLPose, oSlamPose);
}

void CSlamFrame::ConvertMapPointOpenGLToSlamCoordSystem(
    const std::array<float, 3>& iOpenGLMap,
    std::array<float, 3>& oSlamMap
)
{
    convertMapPointOpenGLToSLAMCoordSys(iOpenGLMap, oSlamMap);
}

void CSlamFrame::ConvertPose4x4ToQuaternionTranslation(
    const std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& iPose4x4,
    std::array<float, 4>& oQuaternion,
    std::array<float, 3>& oTranslation
)
{
    convertPose4x4ToQT(iPose4x4, oQuaternion, oTranslation);
}

void CSlamFrame::ConvertQuaternionTranslationToPose4x4(
    const std::array<float, 4>& iQuaternion,
    const std::array<float, 3>& iTranslation,
    std::array<float, InuDev::Slam::TRANS_MATRIX_SIZE>& oPose4x4
)
{
    convertPoseQTTo4x4(iQuaternion, iTranslation, oPose4x4);
}
