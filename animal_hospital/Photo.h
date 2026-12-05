// =====================================================================
//  Photo.h : 접수대 카메라로 창 앞 손님 사진 찍기 (미믹 판별용)
//  정상 환자면 characterN_pic.png, 미믹이면 characterN_pic_mimic.png 를 화면 가운데에 띄운다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Camera.h"
#include "Character.h"

class Photo {
public:
    bool Create();
    // 플레이어가 접수실 안에서 카메라를 바라보고 있고 손이 닿는 거리인지
    bool CameraInReach(const Camera& camera) const;
    // 창 앞 손님을 찍어 사진을 띄운다. 손님이 없으면 false
    bool Take(const Character& character);
    void Close() { showing_ = 0; }
    bool IsShowing() const { return showing_ != 0; }
    GLuint Texture() const { return showing_; }     // 띄울 사진 (없으면 0)

private:
    static constexpr int COUNT = 5;                 // character1 ~ character5
    GLuint normal_[COUNT] = {};                     // 정상 환자 사진
    GLuint mimic_[COUNT] = {};                      // 미믹 사진
    GLuint showing_ = 0;
};
