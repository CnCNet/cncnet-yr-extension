#pragma once

#define _STR(x) _STR_(x)
#define _STR_(x) #x

#define VERSION_MAJOR 0
#define VERSION_MINOR 1
#define VERSION_REVISION 0
#define VERSION_PATCH 0

#define FILE_VERSION VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION, VERSION_PATCH
#define FILE_VERSION_STR _STR(VERSION_MAJOR) "." _STR(VERSION_MINOR) "." _STR(VERSION_REVISION) "." _STR(VERSION_PATCH)

// GIT_COMMIT and GIT_BRANCH are passed in by CnCNet-YR-Extension.props.
#ifndef GIT_COMMIT
	#define GIT_COMMIT unknown
#endif

#ifdef GIT_BRANCH
	#define GIT_INFO _STR(GIT_COMMIT) " @ " _STR(GIT_BRANCH)
#else
	#define GIT_INFO _STR(GIT_COMMIT)
#endif

#if defined(IS_RELEASE_VER)
	#define PRODUCT_VERSION FILE_VERSION_STR
#elif defined(IS_NIGHTLY_VER)
	#define PRODUCT_VERSION FILE_VERSION_STR " nightly (" GIT_INFO ")"
#else
	#define PRODUCT_VERSION FILE_VERSION_STR " debug (" GIT_INFO ")"
#endif

#define PRODUCT_NAME "CnCNet-YR-Extension"
#define PRODUCT_FILE_NAME PRODUCT_NAME ".dll"
#define FILE_DESCRIPTION "Yuri's Revenge engine extension for use with Ares, Phobos and the CnCNet Spawner"
