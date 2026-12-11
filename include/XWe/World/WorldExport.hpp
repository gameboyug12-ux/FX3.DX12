#pragma once
#if defined(_WIN32)
# if defined(XWE_WORLD_BUILD)
#  define XWE_WORLD_API __declspec(dllexport)
# else
#  define XWE_WORLD_API __declspec(dllimport)
# endif
#else
# define XWE_WORLD_API
#endif
