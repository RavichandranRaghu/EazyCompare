/* Modified for Eazy Compare on 2026-12-23. Based on WinMerge (https://winmerge.org/). */ /** 
 * @file Constants.h
 *
 * @brief Eazy Compare constants, URLs, paths etc.
 *
 */
#pragma once

#include "utils/ctchar.h"

/** @brief URL for hyperlink in About-dialog. */
inline const tchar_t EazyCompareURL[] = _T("https://github.com/RavichandranRaghu/EazyCompare");

/**
 * @brief URL to help index in internet.
 * We use internet help when local help file is not found (not installed).
 */
inline const tchar_t DocsURL[] = _T("https://manual.winmerge.org/index.html");

/** @brief User guide of Eazy Compare. DocsURL is used for the help of single windows, which is still the Eazy Compare manual. */
inline const tchar_t GuideURL[] = _T("https://github.com/RavichandranRaghu/EazyCompare/blob/main/Docs/USER-GUIDE.md");

/** @brief URL to translations page in internet. */
inline const tchar_t TranslationsUrl[] = _T("https://github.com/RavichandranRaghu/EazyCompare/tree/main/Translations");

/** @brief URL of the GPL license. */
inline const tchar_t LicenceUrl[] = _T("http://www.gnu.org/licenses/gpl-2.0.html");

/** @brief Relative (to Eazy Compare executable ) path to local help file. */
inline const tchar_t DocsPath[] = _T("Docs/EazyCompare%s.chm");

/** @brief Contributors list. */
inline const tchar_t ContributorsPath[] = _T("contributors.txt");

/** @brief Release notes in HTML format. */
inline const tchar_t RelNotes[] = _T("\\Docs\\ReleaseNotes%s.html");

/** @brief GPL Licence local file name. */
inline const tchar_t LicenseFile[] = _T("Copying");

/** @brief Eazy Compare folder in My Folders-folder. */
inline const tchar_t EazyCompareUserDataFolder[] = _T("EazyCompare");

/** @brief Registry dir and user folder of Eazy Compare, read once to import settings. */
inline const tchar_t WinMergeRegDir[] = _T("Software\\Thingamahoochie\\WinMerge");
inline const tchar_t WinMergeOriginalUserDataFolder[] = _T("WinMerge");

/** @brief Temp folder name prefix for Eazy Compare temp folders. */
inline const tchar_t TempFolderPrefix[] = _T("EazyCompare_TEMP_");

/** @brief registry dir to Eazy Compare */
inline const tchar_t RegDir[] = _T("Software\\EazyCompare");

/** @brief Location for file compare specific help to open. */
inline const tchar_t OptionsHelpLocation[] = _T("::/htmlhelp/Configuration.html");

/** @brief Location for folder compare specific help to open. */
inline const tchar_t DirViewHelpLocation[] = _T("::/htmlhelp/Compare_dirs.html");

/** @brief Location for Open-dialog specific help to open. */
inline const tchar_t OpenDlgHelpLocation[] = _T("::/htmlhelp/Open_paths.html");

/** @brief Location for plugins specific help to open. */
inline const tchar_t PluginsHelpLocation[] = _T("::/htmlhelp/Plugins.html");

/** @brief Location for file compare specific help to open. */
inline const tchar_t MergeViewHelpLocation[] = _T("::/htmlhelp/Compare_files.html");

/** @brief Location for hex compare specific help to open. */
inline const tchar_t HexMergeViewHelpLocation[] = _T("::/htmlhelp/Compare_bin.html");

/** @brief Location for image compare specific help to open. */
inline const tchar_t ImgMergeFrameHelpLocation[] = _T("::/htmlhelp/Compare_images.html");

/** @brief Location for Webpage compare specific help to open. */
inline const tchar_t WebPageDiffFrameHelpLocation[] = _T("::/htmlhelp/Compare_webpages.html");

/** @brief Location for command line help to open. */
inline const tchar_t CommandLineHelpLocation[] = _T("::/htmlhelp/Command_line.html");

/** @brief Location for filters specific help to open. */
inline const tchar_t FilterHelpLocation[] = _T("::/htmlhelp/Filters.html");

/** @brief Location for display line filter specific help to open. */
inline const tchar_t DisplayLineFilterHelpLocation[] = _T("::/htmlhelp/Filters.html#Filters_DisplayLineFilter");

/** @brief Location for display folder filter specific help to open. */
inline const tchar_t DisplayFolderFilterHelpLocation[] = _T("::/htmlhelp/Filters.html#Filters_DisplayFolderFilter");
