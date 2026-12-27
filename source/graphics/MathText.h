#pragma once
#include <cmath>
#include <cstdio>
#include <string>
namespace MathPresentation {
inline std::string decimal(double x){
    char buf[40];
    std::snprintf(buf,sizeof(buf),"%.4g",std::abs(x)<1.e-9?0.:x);
    return buf;
}
}
