#ifndef XWE_MATH_HLSLI
#define XWE_MATH_HLSLI
static const float XWE_PI = 3.14159265358979323846;
static const float XWE_EPSILON = 1.0e-6;
float XWeSafeRcp(float x) { return abs(x) > XWE_EPSILON ? rcp(x) : 0.0; }
float3 XWeSafeNormalize(float3 v) { float l2=dot(v,v); return l2>XWE_EPSILON ? v*rsqrt(l2) : float3(0,1,0); }
float XWeLuminance(float3 c) { return dot(c,float3(0.2126,0.7152,0.0722)); }
float XWeRemap01(float x,float a,float b) { return saturate((x-a)*XWeSafeRcp(b-a)); }
#endif
