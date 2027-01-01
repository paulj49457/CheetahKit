/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com> 
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_Version_h
#define _CK_Version_h 1

#define VERSION_BUILD_v1_0      040 // v1.0 Jan 2027


// if the code is being built on Appveyor, then its probably a build
// so set the versions string and build number, otherwise developer
#ifdef APP_BUILD_NUM
#define VERSION_STRING "v1.0"
#define BUILD_NUMBER APP_BUILD_NUM
#else
#define VERSION_STRING "Developer"
#define BUILD_NUMBER 000
#endif

#endif // _CK_Version_h
