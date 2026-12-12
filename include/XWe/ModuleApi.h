#pragma once

#if defined(_WIN32)
#  if defined(XWE_DX_BUILD)
#    define XWE_DX_API __declspec(dllexport)
#  else
#    define XWE_DX_API __declspec(dllimport)
#  endif
#else
#  define XWE_DX_API
#endif
