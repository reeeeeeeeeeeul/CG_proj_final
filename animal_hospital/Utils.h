// =====================================================================
//  Utils.h : 파일 경로 / 문자열 관련 보조 함수
// =====================================================================
#pragma once
#include <string>

std::string DirOf(const std::string& path);       // "a/b/c.obj" → "a/b/"
std::string BaseOf(const std::string& path);      // "a/b/c.obj" → "c.obj"
bool FileExists(const std::string& path);
std::string Trim(const std::string& s);
std::string ReadTextFile(const std::string& path);

// VS 에서 실행하든 exe 를 직접 실행하든 찾을 수 있도록 상위 폴더들을 차례로 검색
// 못 찾으면 빈 문자열
std::string FindAsset(const std::string& relPath);
