#pragma once
#include <string>

namespace caesar_gallery {
enum class Language : unsigned { System=0, Chinese=1, English=2 };
inline Language language=Language::System;
inline bool systemChinese=false;
inline bool zh() {
    return language==Language::Chinese || (language==Language::System&&systemChinese);
}
inline const char* tr(const char* english,const char* chinese) { return zh()?chinese:english; }
// Avoid losing focus or opening a different popup when the display language changes.
inline std::string ui_label(const char* english,const char* chinese) {
    std::string label=tr(english,chinese);
    if (label.find("##")==std::string::npos) label+="###"+std::string(english);
    return label;
}
} // namespace caesar_gallery

