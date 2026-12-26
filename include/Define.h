//-----------------------------------------------------------------------------
// File : Define.h
// Desc : Defines.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------
#pragma once

#define REIKA_DEVELOP (0)
#define REIKA_RELEASE (1)

#if CAMP_RELEASE == 1
    #define REIKA_TARGET  (REIKA_RELEASE)
#else
    #define REIKA_TARGET  (REIKA_DEVELOP)
#endif

#if REIKA_TARGET == REIKA_DEVELOP
#define REIKA_IS_DEVELOP    (1)
#define REIKA_IS_RELEASE    (0)
#else
#define REIKA_IS_DEVELOP    (0)
#define REIKA_IS_RELEASE    (1)
#endif


#if REIKA_IS_DEVELOP
    #define REIKA_DEBUG_CODE(code)    code
    #define REIKA_RESOURCE_DIR(x)     "../res/" x
#else
    #define REIKA_DEBUG_CODE(code)
    #define REIKA_RESOURCE_DIR(x)     "etc/" x
#endif


