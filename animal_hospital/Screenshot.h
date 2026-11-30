// =====================================================================
//  Screenshot.h : 현재 프레임버퍼를 BMP 파일로 저장
// =====================================================================
#pragma once
#include <string>

void SaveScreenshot(const std::string& path, int width, int height);
