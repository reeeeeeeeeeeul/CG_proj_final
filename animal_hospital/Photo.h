// =====================================================================
//  Photo.h : 접수대에서 손님을 확인하는 자료 (미믹 판별용)
//   - 카메라 : 창 앞 손님 사진 (characterN_pic.png / characterN_pic_mimic.png)
//   - 파일 철 : 손님 신분증 (characterN_ID.png / characterN_ID_wrong1·2.png)
//  고른 그림을 화면 가운데에 크게 띄운다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Camera.h"
#include "Character.h"

class Photo {
public:
    bool Create();
    // 플레이어가 접수실 안에서 카메라 / 파일 철을 바라보고 있고 손이 닿는 거리인지
    bool CameraInReach(const Camera& camera) const;
    bool FileInReach(const Camera& camera) const;
    // 창 앞 손님의 사진 / 신분증을 띄운다. 손님이 없으면 false
    bool Take(const Character& character);
    bool ShowId(const Character& character);
    void Close() { showing_ = 0; }
    bool IsShowing() const { return showing_ != 0; }
    GLuint Texture() const { return showing_; }     // 띄울 그림 (없으면 0)

private:
    static constexpr int COUNT = 5;                 // character1 ~ character5
    GLuint normal_[COUNT] = {};                     // 정상 환자 사진
    GLuint mimic_[COUNT] = {};                      // 미믹 사진
    GLuint id_[COUNT][3] = {};                      // 신분증 : 정상, wrong1, wrong2
    GLuint showing_ = 0;
};
