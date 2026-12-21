#pragma once
#include "BbaLanguage.h"

namespace Sand::Language {
// The delivered 24fps opening carries subtitles in the lower matte. Keep
// the original edit and score intact, including on a seek or dropped frame.
struct BookLine {int first,last;const wchar_t* line;};
inline constexpr BookLine vow[]={
    {109,184,L"The Vow of Bbaebius"},
    {207,280,L"In the village of Ajureudaero Gajaro, a family worked another man's land."},
    {285,394,L"Bbaebius was their youngest child and only son."},
    {414,542,L"He was still a little boy when his mother died."},
    {589,722,L"Then his father ran away, leaving the boy behind."},
    {744,902,L"From that day on, his grandmother fed him, clothed him and raised him."},
    {957,1030,L"The year Bbaebius turned eighteen,"},
    {1034,1132,L"his grandmother spoke with her last breath."},
    {1148,1190,L"“Bbaebius, my boy,"},
    {1194,1265,L"scatter my ashes at the top of the world."},
    {1269,1349,L"I know you can do it.”"},
    {1388,1456,L"That day, Bbaebius made her a promise."},
    {1461,1537,L"“I'll climb to the top of the world."},
    {1542,1680,L"I'll scatter your ashes from the highest step of the Colosseum.”"},
    {1713,1864,L"And so began the journey of Bbaebius."}
};
inline const wchar_t* opening(double seconds){
    if(!english||!(seconds>0&&seconds<82))return nullptr;
    const int frame=int(seconds*24.+.00001);
    for(const auto& beat:vow)if(frame>=beat.first&&frame<beat.last)return beat.line;
    return nullptr;
}
inline bool matte(double seconds){
    if(!english)return false;
    return (seconds>=8.49&&seconds<23.04)||(seconds>=24.43&&seconds<37.71)||
           (seconds>=39.72&&seconds<56.36)||(seconds>=57.76&&seconds<70.20)||
           (seconds>=71.23&&seconds<77.72);
}
}
