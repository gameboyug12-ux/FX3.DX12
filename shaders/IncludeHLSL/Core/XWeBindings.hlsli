#ifndef XWE_BINDINGS_HLSLI
#define XWE_BINDINGS_HLSLI
#define XWE_FRAME_CBV b0
#define XWE_OBJECT_CBV b1
#define XWE_TEXTURE_SPACE space1
cbuffer XWeFrameConstants : register(XWE_FRAME_CBV) {
 row_major XWeMat4 XWeView;
 row_major XWeMat4 XWeProjection;
 row_major XWeMat4 XWeViewProjection;
 XWeFloat4 XWeCameraPosition_Time;
};
cbuffer XWeObjectConstants : register(XWE_OBJECT_CBV) {
 row_major XWeMat4 XWeWorld;
 row_major XWeMat4 XWeWorldInverseTranspose;
};
#endif
